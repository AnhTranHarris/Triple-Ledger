#pragma once
#include <array>
#include <vector>
#include <deque>
#include "frontier_ring.hpp"
#include "minute_buckets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <initializer_list>
#include <utility>
namespace tl_continuity {
constexpr int64_t horizon=3600000,bucket_ms=5000;
inline int64_t key(int64_t t){return t/bucket_ms*bucket_ms;}
// Finite weighted moments: actual inherited sample-count recurrence, retained
// as aggregate impulses. Normalize surviving weight, preserving the scale of
// spread, price and activity after natural expiry. No periodic reset.
template<size_t N>struct EMA{
 using A=std::array<double,N>;
 struct B{int64_t key;uint64_t seq;A sum{};double weight=0;};
 A sum{};double weight=0;tl_frontier::Ring<B> bins;uint64_t seq=0;
 void seed(int64_t t,const A&initial){sum=initial;weight=1;bins.clear();seq=0;bins.push_back({key(t),seq,initial,1});}
 void expire(int64_t t,double alpha){
  double decay=1-alpha;
  while(!bins.empty()&&bins.front().key<t-horizon){auto&b=bins.front();double w=std::pow(decay,double(seq-b.seq));for(size_t i=0;i<N;i++)sum[i]-=w*b.sum[i];weight-=w*b.weight;bins.pop_front();}
  if(bins.empty()){sum.fill(0);weight=0;seq=0;}
 }
 void add(int64_t t,double alpha,const A&x,int64_t anchor=-1){
  expire(t,alpha);if(anchor<0)anchor=t;auto k=key(anchor);if(k<t-horizon)return;
  if(!bins.empty()&&bins.back().key>k)throw std::logic_error("rolling EMA chronology");
  ++seq;double rate=1-alpha;
  if(bins.empty()||bins.back().key!=k)bins.push_back({k,seq,{},0});
  auto&b=bins.back();auto elapsed=seq-b.seq;double d=elapsed==0?1.:elapsed==1?rate:std::pow(rate,double(elapsed));b.seq=seq;
  for(size_t i=0;i<N;i++){sum[i]+=alpha*(x[i]-sum[i]);b.sum[i]=d*b.sum[i]+alpha*x[i];}
  weight+=alpha*(1-weight);b.weight=d*b.weight+alpha;
 }
 double get(size_t i,double neutral=0)const{return weight>1e-14?sum[i]/weight:neutral;}
};
// Sparse decayed counts. One scale per cell; only observed coordinates are
// changed, independently for each global/coarse/fine authority. All buckets
// live in the same coordinate system. Renormalization is rare, not a reset.
template<size_t N>struct SparseCount{
 using A=std::array<double,N>;
 struct B{int64_t t;A raw{};};A total{};double scale=1;
 tl_minute::Buckets<B> bins;uint64_t updates=0,rebases=0;
 static int64_t slot(int64_t t){return t/60000*60000;}
 void expire(int64_t now){
  if(bins.empty())return;
  while(!bins.empty()&&bins.front().t<now-horizon){for(size_t j=0;j<N;j++)total[j]-=bins.front().raw[j];bins.pop_front();}
  if(bins.empty()){total.fill(0);scale=1;}
 }
 void add(int64_t now,int64_t anchor,double rate,std::initializer_list<std::pair<size_t,double>>x){
  expire(now);auto t=slot(anchor);if(t<now-horizon)return;
  scale*=rate;if(scale<0x1p-256){for(auto&v:total)v*=scale;for(size_t j=0;j<bins.size();j++)for(auto&v:bins[j].raw)v*=scale;scale=1;++rebases;}
  auto&bin=bins.find_or_insert(t,B{t,{}});
  double inv=1/scale;for(auto [i,v]:x){double delta=v*inv;total[i]+=delta;bin.raw[i]+=delta;}++updates;
 }
 double get(size_t i)const{return std::max(0.,scale*total[i]);}
};
// Four-state original Bayesian renewal filter as associative projective matrix
// products. Bucket products contain no per-quote marks. Two-stack queue makes
// expiry amortized constant in the number of buckets, no historical replay.
using Matrix=std::array<double,16>;
inline Matrix eye(){Matrix a{};for(int i=0;i<4;i++)a[5*i]=1;return a;}
inline void normalize(Matrix&a){double z=0;for(auto v:a)z+=v;if(!(z>0))throw std::logic_error("posterior matrix mass");const double inv=1/z;for(auto&v:a)v*=inv;}
inline Matrix mul(const Matrix&a,const Matrix&b){Matrix r{};for(int i=0;i<4;i++)for(int k=0;k<4;k++)for(int j=0;j<4;j++)r[4*i+j]+=a[4*i+k]*b[4*k+j];normalize(r);return r;}
struct Posterior{
 struct Node{int64_t key;Matrix m,product;};std::vector<Node>front,back;
 int64_t open=-1;Matrix current=eye();std::array<double,4> p{.25,.25,.25,.25};
 uint64_t transitions=0,expired=0,republishes=0;
 void push(int64_t t,const Matrix&m){auto product=back.empty()?m:mul(m,back.back().product);back.push_back({t,m,product});}
 void transfer(){if(!front.empty())return;while(!back.empty()){auto n=back.back();back.pop_back();n.product=front.empty()?n.m:mul(front.back().product,n.m);front.push_back(n);}}
 void refresh(){Matrix m=current;if(!back.empty())m=mul(m,back.back().product);if(!front.empty())m=mul(m,front.back().product);double sum=0;for(int i=0;i<4;i++){p[i]=0;for(int j=0;j<4;j++)p[i]+=m[4*i+j];sum+=p[i];}for(auto&x:p)x/=sum;++republishes;}
 bool expire(int64_t now){bool changed=false;auto cutoff=now-horizon;while(true){transfer();if(front.empty()||front.back().key>=cutoff)break;front.pop_back();++expired;changed=true;}
  if(open>=0&&open<cutoff){open=-1;current=eye();++expired;changed=true;}if(changed)refresh();return changed;}
 void add(int64_t t,const std::array<double,4>&likelihood){
  auto k=key(t);if(open!=k){if(open>=0)push(open,current);open=k;current=eye();}
  expire(t);std::array<double,4> a{};double z=0;for(int i=0;i<4;i++){a[i]=(.97*p[i]+.03*.25)*likelihood[i];z+=a[i];}for(int i=0;i<4;i++)p[i]=a[i]/z;
  // left multiply diag(likelihood) * (.97 I + .0075 11^T)
  std::array<double,4> col{};
  for(int i=0;i<4;i++)for(int j=0;j<4;j++)col[j]+=current[4*i+j];
  for(int i=0;i<4;i++)for(int j=0;j<4;j++)current[4*i+j]=likelihood[i]*(.97*current[4*i+j]+.0075*col[j]);
  normalize(current);++transitions;
 }
};
}
namespace tl_continuity {
struct Witness{int64_t t=0;double value=0;};
template<bool Maximum>struct Extreme{
 tl_frontier::Ring<Witness> q;
 void clear(){q.clear();}
 void add(int64_t t,double x){
  while(!q.empty()&&key(q.front().t)<t-horizon)q.pop_front();
  while(!q.empty()&&(Maximum?q.back().value<=x:q.back().value>=x))q.pop_back();
  // only the most extreme observation can represent a five-second bucket.
  if(!q.empty()&&key(q.back().t)==key(t))return;
  q.push_back({t,x});
 }
 const Witness& get()const{if(q.empty())throw std::logic_error("empty structural extreme");return q.front();}
};
struct Range{Extreme<false> lo;Extreme<true> hi;void clear(){lo.clear();hi.clear();}void add(int64_t t,double x){lo.add(t,x);hi.add(t,x);}
 std::pair<Witness,Witness> signed_range(bool invert)const{auto l=lo.get(),h=hi.get();if(invert){l.value=-l.value;h.value=-h.value;return {h,l};}return {l,h};}
};
}
namespace tl_continuity {
struct Streak{
 struct B{int64_t key,count;};tl_frontier::Ring<B>q;int direction=0;int64_t total=0;
 void clear(){q.clear();direction=0;total=0;}
 int64_t add(int64_t t,int sign){
  while(!q.empty()&&q.front().key<t-horizon){total-=q.front().count;q.pop_front();}
  if(!total)direction=0;
  if(sign){if(sign!=direction){clear();direction=sign;}auto k=key(t);if(q.empty()||q.back().key!=k)q.push_back({k,0});++q.back().count;++total;}
  return direction*total;
 }
};
}
