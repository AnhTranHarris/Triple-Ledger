#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <dlfcn.h>
#include <cassert>
#include <cstring>
#include <sequence_owner.hpp>
struct Q{int64_t t;int32_t b,a;};
template<class T>T sym(void*h,const char*n){auto f=dlsym(h,n);if(!f)throw std::runtime_error(n);return reinterpret_cast<T>(f);}
int main(int argc,char**argv){
 if(argc!=4)return 2;
 void*s=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL),*t=dlopen(argv[2],RTLD_NOW|RTLD_LOCAL);if(!s||!t)throw std::runtime_error(dlerror());
 auto seq=sym<int(*)(const Q*,int,float*)>(s,"aovl5_sequence_received");
 auto trig=sym<int(*)(const Q*,int,int,int,float*)>(t,"aovl5_transition_trigger");
 auto path=sym<int(*)(const Q*,int,int,int32_t*)>(t,"aovl5_transition_path");
 std::ifstream in(argv[3],std::ios::binary);in.seekg(5015135LL*sizeof(Q));
 std::vector<Q> q(100000);if(!in.read((char*)q.data(),q.size()*sizeof(Q)))return 3;
 std::mt19937 r(12345);uint64_t features=0,targets=0,paths=0;
 auto run=[&](const std::vector<Q>&data){
  tl_sequence::Owner owner;
  for(int d=0;d<int(data.size());d+=11){
   float a[210],b[210];assert(seq(data.data(),d+1,a)&&owner.sequence(data.data(),d,b));
   assert(!memcmp(a,b,sizeof a));features+=210;
   // Three independent transition clocks, overlapping ranges and repeated
   // deliveries; exercise both returned state and all triggered coordinates.
   for(int k=0;k<3;k++)for(int n:{1,3,10,23,50}){
    int l=std::max(0,d-n);if(l==d)continue;
    float a[105],b[105];int x=trig(data.data(),l,d,k,a),y=owner.trigger(data.data(),l,d,k,b);
    assert(x==y);++targets;
    if(x==1){assert(!memcmp(a,b,sizeof a));features+=105;assert(owner.trigger(data.data(),l,d,k,b)==1&&!memcmp(a,b,sizeof a));}
   }
   for(int lag:{1,20,70,200}){
    int f=std::max(0,d-lag);int32_t a[12],b[12];
    assert(path(data.data(),d+1,f,a)&&owner.path(data.data(),d,f,b));assert(!memcmp(a,b,sizeof a));paths+=12;
    assert(owner.path(data.data(),d,f,b)&&!memcmp(a,b,sizeof a));
   }
  }
  owner.report();
 };
 run(q);
 std::vector<Q> synthetic(15000);synthetic[0]={1789967276548,300000,300003};
 for(size_t j=1;j<synthetic.size();++j){auto z=synthetic[j-1];z.t+=(j%437==0?30001:j%15==0?0:r()%250);z.b+=int(r()%21)-10;z.a=z.b+int(r()%10);synthetic[j]=z;}
 run(synthetic);
 std::vector<Q> burst(4000);burst[0]={100000,300000,300002};
 for(size_t j=1;j<burst.size();++j){auto z=burst[j-1];z.t+=(j%500==0?15000:j%5==0?0:1);z.b+=int(r()%9)-4;z.a=z.b+int(r()%5);burst[j]=z;}
 tl_range_path::Owner stress;
 for(int j=1;j<int(burst.size());j+=7)for(int lag:{1,32,550,1200,1600,3000}){
   int f=std::max(0,j-lag);int32_t a[12];assert(path(burst.data(),j+1,f,a));
   auto b=stress.path(burst.data(),j,f);assert(!memcmp(a,b.data(),sizeof a));paths+=12;
 }
 std::cout<<"PASS sequence and transition fields "<<features<<", trigger states "<<targets<<", path fields "<<paths<<"\n";
}
