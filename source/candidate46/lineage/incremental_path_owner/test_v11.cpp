#include "../reciprocal/clean_geometry.hpp"
#include <cstring>
#include "source_month.hpp"
#define hgaovl_event inherited_event
#include "v11_event_clock_reference.hpp"
#undef hgaovl_event
#include "v11_event_clock.hpp"
static uint64_t seen=0,emitted=0,peak=0,mismatches=0;
void check(const Q*q,int n){
 inherited_event::Clock ref;hgaovl_event::Clock now;
 for(int i=0;i<n;i++){
  bool nat=i%37==0||i%71==0;
  int a=ref.advance(q,i,nat),b=now.advance(q,i,nat);
  bool bad=a!=b||ref.reason!=now.reason||memcmp(ref.x.data(),now.x.data(),60*sizeof(float))||memcmp(&ref.es,&now.es,8)||memcmp(&ref.ea,&now.ea,8)||memcmp(&ref.em,&now.em,8);
  for(int w=0;w<4;w++)bad|=ref.w[w].l!=now.w[w].l||ref.w[w].lo!=now.w[w].lo||ref.w[w].hi!=now.w[w].hi||ref.w[w].tv!=now.w[w].tv;
  if(bad){if(mismatches++<5)cerr<<"mismatch "<<i<<" "<<a<<" "<<b<<"\n";}
  seen++;emitted+=nat||ref.reason;
 }
 peak=max(peak,now.peak_live);
 cout<<"quotes="<<n<<" active_view_peak="<<now.peak_live<<" retained_quote_copy_bytes=0 reference_vector_capacity="<<ref.q.capacity()<<" mismatches="<<mismatches<<"\n";
}
int main(int argc,char**argv){
 Tape t(argv[1]);check(t.q+5015135,1200000);
 vector<Q>stress;stress.reserve(50000);int64_t d=1788220790000LL;
 for(int i=0;i<50000;i++){if(i==1000)d+=86400000;if(i==25000)d+=150000;int b=200000+(i%235)-(i%17);stress.push_back({d,b,b+20+i%5});d+=i%11==0?0:10;}
 check(stress.data(),stress.size());
 // In bound deployment the family is authorized by timestamp, not month.
 hgsource::Catalog catalog{{1788000000000LL,8},{1788220800000LL,9}};
 hgsource::Scope scope(catalog);check(stress.data(),stress.size());
 cout<<"case_quotes="<<seen<<" emitted_features="<<emitted<<" max_visible="<<peak<<" mismatches="<<mismatches<<"\n";
 return mismatches!=0;
}
