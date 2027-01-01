#include "../reciprocal/clean_geometry.hpp"
#include "../reciprocal/rolling_broad_path.hpp"
#include <random>
#include <cstring>
#include <chrono>
using namespace rolling_broad;
int main(int argc,char**argv){
 if(argc!=4)return 2;Tape t(argv[1]);const Q*q=t.q+stoll(argv[2]);int n=stoi(argv[3]);
 std::mt19937 rng(1023);uint64_t count=0;double base_s=0,new_s=0;uint64_t fallbacks=0,visits=0,blocks=0,raw=0,rank_builds=0,rank_build_visits=0,rank_summary_queries=0;
 auto test=[&](const Q*q,int n,int mode){
 auto a=make_unique<DyadicReference>();auto b=make_unique<PrefixOwner>();int base=0;
 for(int i=0;i<n;i++){if(mode==1&&i%97==0)base=max(base,i-int(rng()%1025));if(mode==2&&i%173==0)base=i;
 if(mode!=3&&rng()%13)continue;
 float x[246],y[246];auto st=chrono::steady_clock::now();a->features(q,base,i,x,x+72,x+136,x+196);auto mt=chrono::steady_clock::now();b->features(q,base,i,y,y+72,y+136,y+196);auto et=chrono::steady_clock::now();
 base_s+=chrono::duration<double>(mt-st).count();new_s+=chrono::duration<double>(et-mt).count();
 if(memcmp(x,y,sizeof x)){for(int j=0;j<246;j++)if(memcmp(x+j,y+j,4)){cerr<<"mismatch i="<<i<<" base="<<base<<" field="<<j<<" old="<<x[j]<<" new="<<y[j]<<" mode="<<mode<<"\n";break;}exit(1);}++count;}
 fallbacks+=b->fall_back;visits+=b->rank_visits;blocks+=b->rank_blocks;raw+=b->raw;rank_builds+=b->rank_builds;rank_build_visits+=b->rank_build_visits;rank_summary_queries+=b->rank_summary_queries;
 };
 test(q,n,0);test(q,min(100000,n),1);test(q,min(20000,n),2);
 vector<Q> z(60000);for(int mode=0;mode<5;mode++){Q p=q[0];for(int i=0;i<int(z.size());i++){p.t+=mode==2?0:mode==1&&i%997==0?500000:60;p.b+=(mode==0?0:mode==4?(i%2?200000:-200000):int(rng()%101)-50);p.a=p.b+30+rng()%12;z[i]=p;}test(z.data(),z.size(),mode==3?3:0);}
 cout<<"cases="<<count<<" fields="<<count*246<<" bit_exact=true parent_s="<<base_s<<" prefix_s="<<new_s<<" fixed_bytes="<<sizeof(PrefixOwner)<<" dyadic_bytes="<<sizeof(DyadicReference)<<" raw_updates="<<raw<<" rank_visits="<<visits<<" rank_blocks="<<blocks<<" rank_builds="<<rank_builds<<" rank_build_visits="<<rank_build_visits<<" rank_summary_queries="<<rank_summary_queries<<" fallbacks="<<fallbacks<<"\n";
}
