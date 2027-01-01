// One received-frontier owner for the original V6/V7/V11 market sensors.
// Bounded current-event packets and time-directory metadata only; no quote copies.
#include "../reciprocal/clean_geometry.hpp"
#include "../reciprocal/inherited_geometry.hpp"
#include "../ultrafast_owner/time_directory.hpp"
#include "../reciprocal/rolling_broad_path.hpp"
#include <cstring>
#include "v7_compact.hpp"
namespace {
constexpr int widths[]={180,192,370};
struct Packet {int base=-1; bool valid=false; std::array<float,370> value{};};
struct SensorOwner {
 const Q* source=nullptr;int frontier=-1;BroadTimeDirectory dir;
 rolling_broad::TransitionOwner transitions;
 std::array<Packet,3> packets;
 std::array<int64_t,BroadSamplingPlan::N> sample{};
 // Each bucket stores the first observed time offset (0..63), not an
 // archived quote. Empty/singleton queries need no historical quote visit.
 std::array<uint8_t,BroadTimeDirectory::Slots> first_intra{};
 uint64_t ordinal_answers=0,quote_probes=0; bool sampled[BroadSamplingPlan::N]{};bool all_ready=false;
 uint64_t calls[3][2]{}, builds[3]{}, hits[3]{}, fallback=0, sample_builds=0, sample_hits=0, bracket_reuses=0, adjacent_reuses=0, backward_queries=0, step_reuses=0;
 ~SensorOwner(){if(std::getenv("TL_NATIVE_RETENTION_REPORT"))fprintf(stderr,"SENSOR_INTERVAL_QC index_answers=%llu actual_quote_search_visits=%llu V7_path_moments=%llu V7_rounding_fallbacks=%llu fixed_bytes=%zu\n",(unsigned long long)ordinal_answers,(unsigned long long)quote_probes,(unsigned long long)tl_v7_compact::tl_v7_fast_moments,(unsigned long long)tl_v7_compact::tl_v7_exact_fallbacks,sizeof(*this));}
 void receive(const Q*q,int d){
  if(source!=q){source=q;frontier=-1;dir=BroadTimeDirectory{};transitions={};sample.fill(-1);first_intra.fill(0);}
  if(d<=frontier)return;
  for(int j=frontier+1;j<=d;++j){auto b=q[j].t>>BroadTimeDirectory::Shift;if(b!=dir.bucket)first_intra[b&(BroadTimeDirectory::Slots-1)]=uint8_t(q[j].t&63);dir.receive(q,j);}
  frontier=d;all_ready=false;for(auto&p:packets)p.valid=false;std::fill_n(sampled,BroadSamplingPlan::N,false);
 }
 int predecessor(const Q*q,int d,int64_t target){
  if(target<q[0].t)return 0;
  if(target>=q[d].t)return d;
  int64_t b=target>>BroadTimeDirectory::Shift;
  if(b>=dir.first_bucket&&b>=dir.bucket-BroadTimeDirectory::Slots+1&&b<=dir.bucket)return direct_sample(q,d,target);
  // Only the rare request outside the bounded directory may use the
  // received-prefix oracle. Account for it separately; never access future.
  ++directory_exceptions;
  auto it=std::upper_bound(q,q+d+1,target,[](int64_t t,const Q&v){return t<v.t;});
  return int(std::max<int64_t>(0,it-q-1));
 }
 int base_for(const Q*q,int d,int floor,int kind){
  // Earliest dependency, not arbitrarily shortened lookback. V6 needs
  // lower_bound and its last 12 predecessor differences; V7/V11 use as-of
  // predecessors plus count windows. A different authorized floor splits.
  int tbase;
  if(kind==0)tbase=int(std::lower_bound(q+floor,q+d+1,q[d].t-2000,[](const Q&v,int64_t t){return v.t<t;})-q);
  else tbase=predecessor(q,d,q[d].t-(kind==1?420000:180000));
  int count=kind==0?12:kind==1?64:1024;
  return max(floor,min(max(0,d-count),tbase));
 }
 // The received directory answers every target without searching older
 // sample brackets or building per-specialist time-index state. Duplicate
 // timestamps and bursts are resolved inside the one authorized bucket.
 uint64_t direct_empty=0,direct_single=0,local_searches=0,local_visits=0,directory_exceptions=0;
 int direct_sample(const Q*q,int d,int64_t target){
  if(target<q[0].t)return 0;
  if(target>=q[d].t)return d;
  auto bucket=target>>BroadTimeDirectory::Shift;auto mask=BroadTimeDirectory::Slots-1;
  if(bucket<dir.first_bucket||bucket<dir.bucket-BroadTimeDirectory::Slots+1||bucket>dir.bucket)throw std::logic_error("sample directory horizon");
  int64_t before=dir.before[bucket&mask];
  int64_t end=min<int64_t>(d,bucket==dir.bucket?dir.front:dir.before[(bucket+1)&mask]);
  auto n=end-before;++ordinal_answers;
  if(n<=1){
   direct_empty+=n==0;direct_single+=n==1;
   // First timestamp is available because the bucket is received. A past
   // one-quote query may exclude the singleton, in which case n is zero.
   return int(max<int64_t>(0,before+((n==1)&(uint8_t(target&63)>=first_intra[bucket&mask]))));
  }
  ++local_searches;int64_t l=before+1,r=end+1;
  while(l<r){++local_visits;++quote_probes;auto m=l+(r-l)/2;if(q[m].t<=target)l=m+1;else r=m;}
  return int(max<int64_t>(0,l-1));
 }
 void resolve(const Q*q,int d,int k){
  static const BroadSamplingPlan plan;
  if(sampled[k])return;
  sample[k]=predecessor(q,d,q[d].t-plan.offsets[k]);++sample_builds;sampled[k]=true;
 }
 int sample_at(const Q*q,int d,int floor,int k){
  static const BroadSamplingPlan plan;
  if(d!=frontier){++backward_queries;return max(floor,predecessor(q,d,q[d].t-plan.offsets[k]))-floor;}
  if(sampled[k])++sample_hits;else resolve(q,d,k);
  return int(max<int64_t>(floor,sample[k])-floor);
 }
 // Broad requests all three sensors; resolve ordered sample targets exactly
 // once, reusing the previous bracket across neighboring offsets and frontiers.
 void prepare_all(const Q*q,int d){
  receive(q,d);
  if(d!=frontier)return;
  if(!all_ready){static const BroadSamplingPlan plan;auto now=q[d].t;
   for(int k=0;k<BroadSamplingPlan::N;k++)if(!sampled[k]){sample[k]=direct_sample(q,d,now-plan.offsets[k]);++sample_builds;}
   std::fill_n(sampled,BroadSamplingPlan::N,true);all_ready=true;
  }
 }
 void compute(const Q*q,int d,int base,int kind,float*x){
  static const BroadSamplingPlan plan;
  std::span<const Q>v(q+base,d-base+1);int j=d-base;
  if(kind==0)inherited_V6::feat(v,j,x);
  else if(kind==1){int s[7][32];if(d==frontier&&all_ready){for(int w=0;w<7;w++)for(int k=0;k<32;k++)s[w][k]=int(max<int64_t>(base,sample[plan.v7[w][k]])-base);sample_hits+=224;}else for(int w=0;w<7;w++)for(int k=0;k<32;k++)s[w][k]=sample_at(q,d,base,plan.v7[w][k]);tl_v7_compact::features(v,j,x,s);}
  else {int s[4][8];if(d==frontier&&all_ready){for(int w=0;w<4;w++)for(int k=0;k<8;k++)s[w][k]=int(max<int64_t>(base,sample[plan.v11[w][k]])-base);sample_hits+=32;}else for(int w=0;w<4;w++)for(int k=0;k<8;k++)s[w][k]=sample_at(q,d,base,plan.v11[w][k]);inherited_V11::trajectory(v,j,x,false,s);
   if(d==frontier)transitions.features(q,base,d,x+320);
   else inherited_V11::trajectory(v,j,x,true,s);
  }
 }
 int get(const Q*q,int n,int floor,int kind,int broad,float*x){
  if(!q||!x||n<1||floor<0||floor>=n)return 0;int d=n-1;++calls[kind][broad];receive(q,d);
  int base=base_for(q,d,floor,kind);
  if(d!=frontier){++fallback;compute(q,d,base,kind,x);return 1;}
  auto&p=packets[kind];if(p.valid&&p.base==base){++hits[kind];}
  else{compute(q,d,base,kind,p.value.data());p.base=base;p.valid=true;++builds[kind];}
  std::copy_n(p.value.data(),widths[kind],x);return 1;
 }
};
thread_local SensorOwner owner;
}
extern "C" int aovl6_geometry_received(const Q*q,int n,float*x){try{return owner.get(q,n,0,0,0,x);}catch(...){return 0;}}
extern "C" int aovl7_geometry_received(const Q*q,int n,float*x){try{return owner.get(q,n,0,1,0,x);}catch(...){return 0;}}
extern "C" int aovl11_event_received(const Q*q,int n,float*x){try{return owner.get(q,n,0,2,0,x);}catch(...){return 0;}}
extern "C" int tl_shared_broad_sensors(const Q*q,int n,int base,float*v6,float*v7,float*v11){try{if(!q||n<1||base<0||base>=n)return 0;owner.prepare_all(q,n-1);return owner.get(q,n,base,0,1,v6)&&owner.get(q,n,base,1,1,v7)&&owner.get(q,n,base,2,1,v11);}catch(...){return 0;}}
extern "C" uint64_t tl_sensor_stat(int k){
 if(k<0)return 0;if(k<12){int i=k/4;switch(k%4){case 0:return owner.calls[i][0];case 1:return owner.calls[i][1];case 2:return owner.builds[i];default:return owner.hits[i];}}
 if(k==12)return owner.fallback;if(k==13)return owner.sample_builds;if(k==14)return owner.sample_hits;if(k==15)return sizeof(owner);if(k==16)return owner.transitions.updates;if(k==17)return owner.bracket_reuses;if(k==18)return owner.adjacent_reuses;if(k==19)return owner.backward_queries;if(k==20)return owner.step_reuses;if(k==21)return owner.direct_empty;if(k==22)return owner.direct_single;if(k==23)return owner.local_searches;if(k==24)return owner.local_visits;if(k==25)return owner.directory_exceptions;if(k==26)return tl_v7_compact::tl_v7_fast_moments;if(k==27)return tl_v7_compact::tl_v7_exact_fallbacks;if(k==28)return owner.ordinal_answers;if(k==29)return owner.quote_probes;return 0;
}
