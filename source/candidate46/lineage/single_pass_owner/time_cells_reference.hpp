#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <stdexcept>
namespace tl_finite_policy {
constexpr int64_t horizon=3600000, bucket_ms=5000;
// Compact sufficient statistics. A bucket is a <=5s aggregate, not a quote,
// trade or feature history. Drop the entire crossing bucket (strict horizon).
template<size_t N>struct TimeCell{
 struct Bucket{int64_t key,at;std::array<double,N> v{};};
 std::array<double,N> v{};std::vector<Bucket> bins;size_t first=0;int64_t last=-1;
 unsigned preview_depth=0;
 // A preview can touch the aggregate and the tail bucket only; expiry
 // advances the logical front. Keep the physical bins until rollback.
 struct Snap{std::array<double,N> v;size_t size,first;int64_t last;Bucket tail;unsigned depth;};
 Snap checkpoint(){Snap s{v,bins.size(),first,last,bins.empty()?Bucket{}:bins.back(),preview_depth};++preview_depth;return s;}
 void rollback(const Snap&s){
  if(preview_depth!=s.depth+1||bins.size()<s.size)throw std::logic_error("finite cell rollback frontier");
  bins.resize(s.size);if(s.size)bins.back()=s.tail;v=s.v;first=s.first;last=s.last;preview_depth=s.depth;
 }
 static int64_t key(int64_t t){return t/bucket_ms*bucket_ms;}
 void age(int64_t t,double tau){
  if(last>t)throw std::logic_error("finite cell time reversal");
  // Empty context has exactly zero sufficient statistics. Only the
  // chronology advances; there is no exponentiation or bucket traversal.
  if(first==bins.size()){last=t;v.fill(0);if(!preview_depth){bins.clear();first=0;}return;}
  double e=last<0||last==t?1:std::exp(-double(t-last)/tau);for(auto&x:v)x*=e;last=t;
  while(first<bins.size()&&bins[first].key<t-horizon){const auto&b=bins[first++];double k=std::exp(-double(t-b.at)/tau);for(size_t i=0;i<N;i++)v[i]-=k*b.v[i];}
  if(first==bins.size()){if(!preview_depth){bins.clear();first=0;}v.fill(0);}
  else if(!preview_depth&&first>=32&&first*2>=bins.size()){bins.erase(bins.begin(),bins.begin()+first);first=0;}
 }
 void add(int64_t now,int64_t anchor,double tau,const std::array<double,N>&x){
  age(now,tau);auto k=key(anchor);if(k<now-horizon)return;
  if(first==bins.size()||bins.back().key!=k){if(first<bins.size()&&bins.back().key>k)throw std::logic_error("finite cell anchor reversal");bins.push_back({k,now,{}});}
  auto&b=bins.back();double e=std::exp(-double(now-b.at)/tau);b.at=now;for(size_t i=0;i<N;i++){v[i]+=x[i];b.v[i]=e*b.v[i]+x[i];}
 }
 size_t resident()const{return bins.size()-first;}
};
}
