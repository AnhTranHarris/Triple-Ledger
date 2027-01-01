#include <cstdint>
#include <array>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>
struct Q{int64_t t;int32_t b,a;};
#include "../frontier_constraints/recovery_source/sequence_owner.hpp"
#include "sequence_aggregate_reference.hpp"
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){if(argc!=2)return 2;std::ifstream in(argv[1],std::ios::binary);in.seekg(5015135LL*16);std::vector<Q>q(450000);if(!in.read((char*)q.data(),q.size()*16))return 3;std::mt19937 g(447);
 uint64_t checks=0,oldvis=0,newvis=0;double old=0,now=0;
 auto run=[&](std::vector<Q>&q,bool synth){tl_seq_ref::Owner ref;tl_seq_aggregate::Owner fast;
  for(int d=0;d<int(q.size());++d){if(d%13!=0)continue;int left[6],n=d%49==0||synth?6:3;left[0]=std::max(0,d-8);left[1]=std::max(0,d-32);left[2]=std::max(0,d-128);left[3]=std::max(0,d-512);left[4]=std::max(0,d-int(g()%550));left[5]=std::max(0,d-int(g()%550));if(synth&&d%17==0)left[0]=d;
   float a[6][35],b[6][35],c[35];float*dest[6];for(int k=0;k<n;k++)dest[k]=b[k];auto t=Clock::now();for(int k=0;k<n;k++)ref.feature(q.data(),d,left[k],a[k],tl_sequence::feat<Q>);auto m=Clock::now();for(int k=0;k<n;k++)fast.feature(q.data(),d,left[k],b[k],tl_sequence::feat<Q>);auto e=Clock::now();old+=std::chrono::duration<double>(m-t).count();now+=std::chrono::duration<double>(e-m).count();for(int k=0;k<n;k++){tl_sequence::feat(q.data(),d,left[k],c);if(memcmp(c,b[k],sizeof c)||memcmp(a[k],b[k],sizeof c)){for(int j=0;j<35;j++)if(memcmp(c+j,b[k]+j,4))std::cerr<<"mismatch "<<d<<" "<<left[k]<<" "<<j<<" "<<c[j]<<" "<<b[k][j]<<"\n";exit(4);}checks+=35;}}
  oldvis+=ref.raw_visits;newvis+=fast.raw_visits;ref.report();fast.report();};
 run(q,false);std::vector<Q>s(50000);s[0]={1000000,300000,300009};for(int i=1;i<int(s.size());i++){s[i]=s[i-1];s[i].t+=i%877==0?400000:i%11?g()%300:0;s[i].b+=i%467==0?60000:i%313==0?-60000:int(g()%21)-10;s[i].a=s[i].b+int(g()%10);}run(s,true);std::cout<<"exact_fields="<<checks<<" old_visits="<<oldvis<<" new_visits="<<newvis<<" old_s="<<old<<" new_s="<<now<<"\n";}
