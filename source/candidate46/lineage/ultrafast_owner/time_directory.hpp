#pragma once
// Received-only directory, no retained raw quote records. Per 64ms bucket:
// ordinal immediately before bucket, including empty buckets. Only 524288ms
// of directory metadata; all consumers must also supply an authorized base.
struct BroadTimeDirectory {
 static constexpr int Shift=6, Slots=8192;
 std::array<int64_t,Slots> before{};
 int64_t bucket=-1,front=-1,first_bucket=-1;
 uint64_t seeded=0,queries=0,local_visits=0;
 void receive(const Q* q,int64_t i){
  if(i!=front+1||q[i].t<0||(i&&q[i].t<q[i-1].t))throw std::logic_error("time directory frontier");
  int64_t b=q[i].t>>Shift;
  if(!i){bucket=first_bucket=b;before[b&(Slots-1)]=-1;++seeded;}
  else if(b!=bucket){
   for(auto k=std::max(bucket+1,b-Slots+1);k<=b;++k){before[k&(Slots-1)]=i-1;++seeded;}
   bucket=b;
  }
  front=i;
 }
 // Equivalent to upper_bound in [base,front+1), minus one, clamped to base.
 int64_t predecessor(const Q*q,int64_t base,int64_t target){
  ++queries;if(base<0||base>front)throw std::logic_error("time directory base");
  if(target<q[base].t)return base;
  if(target>=q[front].t)return front;
  int64_t b=target>>Shift;
  // Explicit horizon authorization. Never use stale ring slots.
  if(b<first_bucket||b<bucket-Slots+1||b>bucket)throw std::logic_error("time directory horizon");
  int64_t l=std::max(base,before[b&(Slots-1)]+1);
  int64_t r=b==bucket?front+1:before[(b+1)&(Slots-1)]+1;
  if(r<l)return l-1;
  // Usually zero or one quote in 64ms. Binary search preserves equal timestamps
  // and worst-case behavior during market bursts.
  while(l<r){++local_visits;auto m=l+(r-l)/2;if(q[m].t<=target)l=m+1;else r=m;}
  return std::max(base,l-1);
 }
};
struct BroadSamplingPlan {
 static constexpr int V7[7]={250,1000,5000,15000,45000,180000,420000};
 static constexpr int V11[4]={500,5000,30000,180000};
 static constexpr int N=179; // unique nonzero V7/V11 time offsets
 std::array<int,N> offsets{};
 int v7[7][32]{},v11[4][8]{};
 BroadSamplingPlan(){
  std::array<int,256> a{};size_t n=0;
  for(int w:V7)for(int j=0;j<32;j++)a[n++]=w*(32-j)/32;
  for(int w:V11)for(int j=0;j<8;j++)a[n++]=w*(8-j)/8;
  if(n!=a.size())throw std::logic_error("sample plan width");
  std::sort(a.begin(),a.end());auto e=std::unique(a.begin(),a.end());
  if(e-a.begin()!=N)throw std::logic_error("sample offset count");
  std::copy_n(a.begin(),N,offsets.begin());
  for(int w=0;w<7;w++)for(int j=0;j<32;j++)v7[w][j]=std::lower_bound(offsets.begin(),offsets.end(),V7[w]*(32-j)/32)-offsets.begin();
  for(int w=0;w<4;w++)for(int j=0;j<8;j++)v11[w][j]=std::lower_bound(offsets.begin(),offsets.end(),V11[w]*(8-j)/8)-offsets.begin();
 }
};
struct BroadSamples {
 int v7[7][32]{},v11[4][8]{};
 void build(BroadTimeDirectory& clock,const Q*q,int64_t base,int64_t i){
  static const BroadSamplingPlan plan;
  if(clock.front!=i)throw std::logic_error("sample received frontier");
  int local[BroadSamplingPlan::N];
  for(int k=0;k<BroadSamplingPlan::N;k++)local[k]=int(clock.predecessor(q,base,q[i].t-plan.offsets[k])-base);
  for(int w=0;w<7;w++)for(int j=0;j<32;j++)v7[w][j]=local[plan.v7[w][j]];
  for(int w=0;w<4;w++)for(int j=0;j<8;j++)v11[w][j]=local[plan.v11[w][j]];
 }
};
