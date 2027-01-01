#include "center_owner.hpp"
#include <chrono>
#include <cstring>
#include <iostream>
#include <random>
#include <cassert>
template<class T,int N,int K> double run(){
 tl_centers::Centers<T,N,K> p;std::mt19937_64 rng(N*K);std::uniform_real_distribution<double> u(-20,20);
 std::array<T,N*K> c;std::array<T,N> x;double a[K],b[K];double ref=0,fast=0;volatile double sink=0;
 auto orig=[&](){for(int j=0;j<K;j++){double v=0;for(int i=0;i<N;i++){double d=double(x[i])-c[j*N+i];v+=d*d;}a[j]=v;}};
 using clock=std::chrono::steady_clock;
 for(int i=0;i<5000;i++){
  if(i%100==0){for(auto&v:c)v=T(u(rng));if(i%200==0)std::copy_n(c.data(),N,c.data()+N);p.bind(c.data());}
  for(auto&v:x)v=T(u(rng));
  auto t=clock::now();orig();ref+=std::chrono::duration<double>(clock::now()-t).count();
  t=clock::now();p.evaluate(x.data(),b);fast+=std::chrono::duration<double>(clock::now()-t).count();sink+=b[0];assert(!std::memcmp(a,b,sizeof a));
  p.scalar(x.data(),b);assert(!std::memcmp(a,b,sizeof a));
#if TL_CENTER_X86
  if(__builtin_cpu_supports("avx2")){p.medium(x.data(),b);assert(!std::memcmp(a,b,sizeof a));}
  if(__builtin_cpu_supports("avx512f")){p.wide(x.data(),b);assert(!std::memcmp(a,b,sizeof a));}
#endif
 }
 std::cout<<"n="<<N<<" k="<<K<<" cases=5000 values="<<5000*K<<" exact=1 scalar_s="<<ref<<" packed_s="<<fast<<" speedup="<<ref/fast<<" sink="<<sink<<"\n";
 return fast;
}
int main(){run<double,105,32>();run<float,110,64>();run<float,128,96>();}
