#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "minute_buckets.hpp"
namespace tl_market {
constexpr int64_t horizon=3600000, span=60000;
inline int64_t key(int64_t t){return t/span*span;}
// Sufficient-statistic buckets, not raw quotes. Count decay is lazy per
// bucket; only an actual event advances the respective specialist clock.
template<size_t N>struct Count {
 struct B{int64_t t;uint64_t seq;std::array<double,N> v{};};
 std::array<double,N> v{};tl_minute::Buckets<B> b;uint64_t seq=0;
 void expire(int64_t now,double rate){
  while(!b.empty()&&b.front().t<now-horizon){auto&x=b.front();double a=std::pow(rate,double(seq-x.seq));for(size_t i=0;i<N;i++)v[i]-=a*x.v[i];b.pop_front();}
  if(b.empty()){v.fill(0);seq=0;}
 }
 void add(int64_t now,int64_t anchor,double rate,const std::array<double,N>&x){
  expire(now,rate);auto t=key(anchor);if(t<now-horizon)return;
  ++seq;for(auto&z:v)z*=rate;
  // Maturities can arrive in a different order; only up to two minute
  // buckets can overlap in the V20 passage clocks.
  auto&bin=b.find_or_insert(t,B{t,seq,{}});
  uint64_t elapsed=seq-bin.seq;double a=elapsed==0?1.:elapsed==1?rate:std::pow(rate,double(elapsed));bin.seq=seq;
  for(size_t i=0;i<N;i++){v[i]+=x[i];bin.v[i]=a*bin.v[i]+x[i];}
 }
};
template<size_t N>struct Halving{
 struct B{int64_t t;uint64_t epoch;std::array<double,N> v{};};
 std::array<double,N> v{};tl_minute::Buckets<B>b;uint64_t epoch=0;
 static double weight(uint64_t d){return d>1074?0:std::ldexp(1.,-int(d));}
 void expire(int64_t now){
  while(!b.empty()&&b.front().t<now-horizon){auto&x=b.front();double a=weight(epoch-x.epoch);for(size_t i=0;i<N;i++)v[i]-=a*x.v[i];b.pop_front();}
  if(b.empty()){v.fill(0);epoch=0;}
 }
 void add(int64_t now,int k,int j,int db,int da){
  expire(now);auto t=key(now);if(b.empty()||b.back().t!=t)b.push_back({t,epoch,{}});
  auto&x=b.back();if(x.epoch!=epoch){double a=weight(epoch-x.epoch);for(auto&z:x.v)z*=a;x.epoch=epoch;}
  auto inc=[&](int i,double a){v[i]+=a;x.v[i]+=a;};
  inc(k,1);inc(18+j,db);inc(24+j,da);inc(30+j,1);inc(36,1);
  if(v[36]>20000){++epoch;for(auto&z:v)z*=.5;}
 }
};
}
