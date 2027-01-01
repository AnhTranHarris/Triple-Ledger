#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <vector>
#include <stdexcept>
namespace hg42 {
using namespace std;
using Q=::Q;using Quote=::Q;
constexpr int F=180;
template<class Received> void feat(const Received& q,int d,float* out){int j=0;auto add=[&](double v){out[j++]=float(v);};const auto cur=q[d];double den=1.+max(0,cur.a-cur.b);
for(int k=0;k<12;k++){int i=max(0,d-k),p=max(0,i-1);auto a=q[i],b=q[p];add((a.b-b.b)/den);add((a.a-b.a)/den);add(log1p(double(a.t-b.t)));add((a.a-a.b)/den);add((a.b-cur.b)/den);add((a.a-cur.a)/den);}
for(int w:{50,100,250,500,1000,2000}){int l=lower_bound(q.begin(),q.begin()+d+1,cur.t-w,[](Q a,int64_t t){return a.t<t;})-q.begin();int bl=cur.b,bh=cur.b,al=cur.a,ah=cur.a;double bv=0,av=0,upb=0,dna=0,bu=0,ad=0,bu_a=0,ad_b=0;int lastb=l,lasta=l,nb=0,na=0;double bought=0,sold=0;
 for(int i=l;i<=d;i++){auto z=q[i];bl=min(bl,z.b);bh=max(bh,z.b);al=min(al,z.a);ah=max(ah,z.a);if(i==l)continue;int db=z.b-q[i-1].b,da=z.a-q[i-1].a;bv+=abs(db);av+=abs(da);if(db){lastb=i;nb++;}if(da){lasta=i;na++;}if(db>0){upb+=db;bu++;if(da<=0)bu_a++;}if(da<0){dna-=da;ad++;if(db>=0)ad_b++;}bought+=max(0,z.b-cur.a);sold+=max(0,cur.b-z.a);}
 add((cur.a-al)/den);add((ah-cur.a)/den);add((cur.b-bl)/den);add((bh-cur.b)/den);add((cur.b-q[l].b)/den);add((cur.a-q[l].a)/den);add(upb/(1+bv));add(dna/(1+av));add(bu_a/(1+bu));add(ad_b/(1+ad));add(log1p(double(cur.t-q[lastb].t)));add(log1p(double(cur.t-q[lasta].t)));add((nb-na)/double(1+nb+na));add(log1p(double(d-l)));add(bought/(den*(d-l+1)));add(sold/(den*(d-l+1)));add((bh-cur.a)/den);add((cur.b-al)/den);
}if(j!=F)throw runtime_error("count");}
// Zero copied raw quotes, zero per-event scratch copies. Each consumer
// holds only its authorized received interval into one source-owned tape.
// The replay provider, not this specialist, owns physical input bytes.
struct SourceWindow {
 const Q*source=nullptr;int64_t first=0,last=0;
 void bind(const Q*p,int64_t at){if(!p||at<0)throw logic_error("sensing source bind");source=p;first=last=at;}
 size_t size()const{return size_t(last-first);}
 bool empty()const{return first==last;}
 const Q*begin()const{return source+first;}const Q*end()const{return source+last;}
 const Q&operator[](size_t i)const{return source[first+i];}
 const Q&front()const{return source[first];}const Q&back()const{return source[last-1];}
 void receive(){if(!source)throw logic_error("sensing source missing");++last;}
 void pop_front(){if(empty())throw logic_error("sensing expired view");++first;}
 void retire(int64_t n){if(n<0||n>last-first)throw logic_error("sensing view expiry");first+=n;}
};
struct FastEntry {
 SourceWindow history;int64_t ordinal=-1;size_t high_water=0;
 void bind(const Q*p,int64_t start){history.bind(p,start);}
 void receive(Q q){
  if(!history.empty()&&q.t<history.back().t)throw runtime_error("unordered quote");
  ++ordinal;history.receive();
  while(history.size()>13&&history.front().t<q.t-2000)history.pop_front();
  high_water=max(high_water,history.size());
 }
 void features(float*out){if(history.empty())throw runtime_error("no received quote");feat(history,int(history.size())-1,out);}
};
constexpr array<int64_t,12> W={50,100,250,500,1000,2000,5000,15000,30000,45000,180000,420000};
// Original V6 fast clocks plus the complete user-specified physical-time stack.
struct Witness {
 SourceWindow q;mutable array<int64_t,W.size()> left{};int64_t d=-1,base=0,last_gap=0;size_t peak=0;
 void receive(Quote z){
  if(!q.empty()&&z.t<q.back().t)throw runtime_error("out of order");++d;
  if(!q.empty()&&z.t-q.back().t>2000)last_gap=d;
  q.receive();
  // Only the maximum authorized market horizon owns continuous expiry.
  // Shorter independent windows have no policy side effects before view().
  auto&oldest=left.back();if(oldest<d&&q[oldest-base].t<z.t-W.back()){
    if(d>0&&q[d-1-base].t<z.t-W.back())oldest=d;
    else oldest=base+(lower_bound(q.begin()+(oldest-base),q.end(),z.t-W.back(),[](Q a,int64_t t){return a.t<t;})-q.begin());
  }
  int64_t next=max(base,min(oldest,d-512));q.retire(next-base);base=next;peak=max(peak,q.size());
 }
 std::array<int64_t,80> view()const{std::array<int64_t,80> out{};auto now=q.back();
 for(size_t k=0;k+1<W.size();++k){auto &l=left[k];l=max(l,base);if(l<d&&q[l-base].t<now.t-W[k])l=base+(lower_bound(q.begin()+(l-base),q.end(),now.t-W[k],[](Q a,int64_t t){return a.t<t;})-q.begin());}
 for(size_t k=0;k<W.size();++k){auto z=q.back(),p=q[left[k]-base];array<int64_t,5> x={d-left[k],z.t-p.t,int64_t(z.b)-p.b,int64_t(z.a)-p.a,int64_t(last_gap>left[k])};std::copy(x.begin(),x.end(),out.begin()+5*k);} for(size_t k=0;k<4;++k){int64_t span=std::array<int64_t,4>{8,32,128,512}[k];auto l=std::max(base,d-span);auto z=q.back(),p=q[l-base];std::array<int64_t,5> x={d-l,z.t-p.t,int64_t(z.b)-p.b,int64_t(z.a)-p.a,int64_t(last_gap>l)};std::copy(x.begin(),x.end(),out.begin()+60+5*k);}return out;}
};
struct Sensing {
 bool enabled=false;int64_t ordinal=-1;FastEntry fast;Witness clocks;
 void receive(int j,Q q){if(ordinal>=0&&j!=ordinal+1)throw std::logic_error("noncontiguous sensing");ordinal=j;fast.receive(q);clocks.receive(q);}
 void warm(const Q*q,int start){if(start<1)throw std::logic_error("start");auto t=q[start-1].t;auto i=std::lower_bound(q,q+start,t-420000,[](const Q&a,int64_t b){return a.t<b;})-q;int64_t from=std::min<int64_t>(i,std::max(0,start-513));fast.bind(q,from);clocks.q.bind(q,from);for(int64_t j=from;j<start;++j)receive(j,q[j]);enabled=true;}
};
}
