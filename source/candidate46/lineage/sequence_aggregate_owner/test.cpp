#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <vector>
#include <random>
#include <chrono>
#include <cassert>
#include "sequence_owner.hpp"
#include "sequence_aggregate.hpp"
struct Q{int64_t t;int32_t b,a;};
struct Range{int d,l;};
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
 if(argc!=2)return 2;
 std::ifstream in(argv[1],std::ios::binary);in.seekg(5015135LL*sizeof(Q));
 std::vector<Q> q(450000);if(!in.read((char*)q.data(),q.size()*sizeof(Q)))return 3;
 std::mt19937 rng(12345);
 auto run=[&](const std::vector<Q>&q,bool bench){
  std::vector<Range> r;
  for(int d=0;d<int(q.size());++d){
   if(d%49==0){for(int k:{8,32,128,512})r.push_back({d,std::max(0,d-k)});
    for(int ms:{5000,30000}){int l=int(std::lower_bound(q.data()+std::max(0,d-512),q.data()+d+1,q[d].t-ms,[](Q a,int64_t t){return a.t<t;})-q.data());r.push_back({d,l});}}
   if(d%13==0){for(int k:{int(rng()%50)+1,32,128})r.push_back({d,std::max(0,d-k)});}
   if(!bench&&d%11==0)for(int k:{0,1,15,16,31,32,33,63,64,65,127,128,129,511,512,513,1200,1600})r.push_back({d,std::max(0,d-k)});
  }
  std::vector<std::array<float,35>> ref(r.size());tl_seq_aggregate::Owner own;
  const auto t0=Clock::now();
  for(size_t i=0;i<r.size();i++)tl_sequence::feat(q.data(),r[i].d,r[i].l,ref[i].data());
  const auto t1=Clock::now();
  for(size_t i=0;i<r.size();i++){float got[35];own.feature(q.data(),r[i].d,r[i].l,got,tl_sequence::feat<Q>);if(memcmp(got,ref[i].data(),sizeof got)){
    for(int j=0;j<35;j++)if(memcmp(got+j,&ref[i][j],4))std::fprintf(stderr,"mismatch query=%zu d=%d l=%d feature=%d old=%a new=%a\n",i,r[i].d,r[i].l,j,ref[i][j],got[j]);return false;}}
  const auto t2=Clock::now();own.report();
  auto sec=[](auto a,auto b){return std::chrono::duration<double>(b-a).count();};
  std::printf("EXACT queries=%zu fields=%zu old_s=%.6f new_s=%.6f speedup=%.4f\n",r.size(),r.size()*35,sec(t0,t1),sec(t1,t2),sec(t0,t1)/sec(t1,t2));return true;
 };
 if(!run(q,true))return 4;
 std::vector<Q> synth(15000);synth[0]={100000,300000,300003};
 for(size_t i=1;i<synth.size();i++){Q a=synth[i-1];a.t+=i%437==0?30001:i%15==0?0:rng()%250;a.b+=i%467==0?60000: i%313==0?-60000:int(rng()%21)-10;a.a=a.b+int(rng()%10);synth[i]=a;}
 if(!run(synth,false))return 5;
 std::puts("PASS exact chronological aggregates");
}
