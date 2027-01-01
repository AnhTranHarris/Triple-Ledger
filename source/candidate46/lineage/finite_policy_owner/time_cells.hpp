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
// Two inline aggregates cover short-lived and preview-only contexts.
// Spill once only when genuine live occupancy exceeds two, then reuse capacity.
template<class T> class BucketBuffer {
 std::array<T,2> small{};size_t n=0;bool spilled=false;std::vector<T> large;
public:
 size_t size()const{return spilled?large.size():n;}
 bool empty()const{return !size();}
 T&operator[](size_t i){return spilled?large[i]:small[i];}const T&operator[](size_t i)const{return spilled?large[i]:small[i];}
 T&back(){return (*this)[size()-1];}const T&back()const{return (*this)[size()-1];}
 void push_back(T x){if(!spilled&&n<small.size()){small[n++]=x;return;}if(!spilled){large.reserve(4);large.assign(small.begin(),small.begin()+n);spilled=true;}large.push_back(x);}
 void resize(size_t k){if(k>size())throw std::logic_error("bucket rollback growth");if(spilled)large.resize(k);else n=k;}
 void clear(){if(spilled)large.clear();else n=0;}
 void erase_prefix(size_t k){if(spilled)large.erase(large.begin(),large.begin()+k);else{for(size_t i=k;i<n;++i)small[i-k]=small[i];n-=k;}}
};
template<size_t N>struct TimeCell{
 struct Bucket{int64_t key,at;std::array<double,N> v{};};
 std::array<double,N> v{};BucketBuffer<Bucket> bins;size_t first=0;int64_t last=-1;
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
  else if(!preview_depth&&first>=32&&first*2>=bins.size()){bins.erase_prefix(first);first=0;}
 }
 void add(int64_t now,int64_t anchor,double tau,const std::array<double,N>&x){
  age(now,tau);auto k=key(anchor);if(k<now-horizon)return;
  if(first==bins.size()||bins.back().key!=k){if(first<bins.size()&&bins.back().key>k)throw std::logic_error("finite cell anchor reversal");bins.push_back({k,now,{}});}
  auto&b=bins.back();double e=now==b.at?1.:std::exp(-double(now-b.at)/tau);b.at=now;for(size_t i=0;i<N;i++){v[i]+=x[i];b.v[i]=e*b.v[i]+x[i];}
 }
 size_t resident()const{return bins.size()-first;}
};
}
