#pragma once
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <stdexcept>
namespace tl_chrono {
// One causal due-frontier owner. A quote advances the group once.
// Mutations publish the changed subscription, including those between phases;
// this preserves same-quote ordering without precomputing stale wake masks.
class Dispatch {
 static constexpr int64_t never=std::numeric_limits<int64_t>::max();
 std::array<int64_t,6> deadlines{never,never,never,never,never,never};
 int64_t earliest=never,now=-1;
 uint8_t always=0,gaps=0,mask=0;bool gap=false;
 void recompute(){earliest=*std::min_element(deadlines.begin(),deadlines.end());}
public:
 bool bound=false;uint64_t quotes=0,deliveries=0;
 void begin(int64_t t,bool g){now=t;gap=g;++quotes;mask=always|(gap?gaps:0);if(earliest<=t)for(unsigned k=0;k<6;++k)if(deadlines[k]<=t)mask|=uint8_t(1u<<k);}
 void update(unsigned k,int64_t t,uint8_t flags){
  auto bit=uint8_t(1u<<k);auto old=deadlines[k];deadlines[k]=t;
  always=uint8_t((always&~bit)|((flags&3)?bit:0));
  gaps=uint8_t((gaps&~bit)|((flags&4)?bit:0));
  if(t<earliest)earliest=t;else if(old==earliest&&t>old)recompute();
  mask=uint8_t((mask&~bit)|(((always&bit)||(gap&&(gaps&bit))||t<=now)?bit:0));
 }
 bool due(unsigned k)const{return (mask&(1u<<k))!=0;}
 void report()const{std::fprintf(stderr,"CHRONO_DISPATCH quotes=%llu delivered=%llu skipped=%llu\n",(unsigned long long)quotes,(unsigned long long)deliveries,(unsigned long long)(6*quotes>=deliveries?6*quotes-deliveries:0));}
};

// Ordered resident slots; all deadlines and wake flags share a single slot.
// Exactly the same source identities, next-quote behavior, tie order and gap
// semantics. Storage grows only to concurrent high water, never quote count.
class Agenda {
 struct Slot {size_t id;int64_t deadline;uint8_t flags;};
 enum:uint8_t {Next=1,Movement=2,Gap=4};
 std::vector<Slot> slots;
 std::vector<size_t> due;
 int64_t earliest=never;
 uint8_t any=0;Dispatch* dispatch=nullptr;unsigned subscription=0;
 void publish(){if(dispatch)dispatch->update(subscription,earliest,any);}
 auto lower(size_t id){return std::lower_bound(slots.begin(),slots.end(),id,[](const Slot&a,size_t b){return a.id<b;});}
 void summarize(){earliest=never;any=0;for(const auto&s:slots){earliest=std::min(earliest,s.deadline);any|=s.flags;}publish();}
public:
 static constexpr int64_t never=std::numeric_limits<int64_t>::max();
 uint64_t quotes=0,wakes=0,old_visits=0,peak=0,gap_wakes=0,fast_empty=0,slot_visits=0;
 Agenda(){slots.reserve(32);due.reserve(32);}
 size_t size()const{return slots.size();}
 void erase(size_t id){auto it=lower(id);if(it!=slots.end()&&it->id==id){slots.erase(it);summarize();}}
 void clear(){slots.clear();earliest=never;any=0;publish();}
 void schedule(size_t id,int64_t time,bool n=false,bool m=false,bool g=false){
  uint8_t mask=(n?Next:0)|(m?Movement:0)|(g?Gap:0);
  auto it=lower(id);bool exists=it!=slots.end()&&it->id==id;
  if(time==never&&!mask){if(exists){slots.erase(it);summarize();}return;}
  if(exists){*it={id,time,mask};summarize();}
  else{slots.insert(it,{id,time,mask});earliest=std::min(earliest,time);any|=mask;peak=std::max<uint64_t>(peak,size());publish();}
 }
 void expect(size_t id){schedule(id,never,true);}
 const std::vector<size_t>& ready(int64_t t,bool gap=false){
  ++quotes;old_visits+=size();due.clear();
  const uint8_t wake_mask=Next|Movement|(gap?Gap:0);
  if(!(any&wake_mask)&&earliest>t){++fast_empty;return due;}
  earliest=never;any=0;slot_visits+=slots.size();
  for(auto&s:slots){
   if(gap&&(s.flags&Gap))++gap_wakes;
   bool deadline=s.deadline<=t&&s.deadline!=never;
   if(deadline||(s.flags&wake_mask))due.push_back(s.id);
   if(deadline)s.deadline=never;
   s.flags&=~Next;
   earliest=std::min(earliest,s.deadline);any|=s.flags;
  }
  wakes+=due.size();publish();return due;
 }
 void bind(Dispatch&d,unsigned k){dispatch=&d;subscription=k;publish();}
 const std::vector<size_t>& deliver(int64_t t,bool gap=false,bool force=false){
  static const std::vector<size_t> empty;
  if(dispatch&&!force&&!dispatch->due(subscription))return empty;
  if(dispatch)++dispatch->deliveries;
  return ready(t,gap);
 }
 template<class Needs>void verify(Needs needs)const{
  for(const auto&s:slots)if(needs(s.id)&&!std::binary_search(due.begin(),due.end(),s.id))
   throw std::logic_error("chronological delivery skipped authorized evidence");
 }
 void report(const char* name)const{std::fprintf(stderr,"CHRONO_AGENDA %s quotes=%llu legacy_visits=%llu wakes=%llu avoided=%llu gap_wakes=%llu peak=%llu pending=%zu fast_empty=%llu slot_visits=%llu capacity=%zu\n",name,(unsigned long long)quotes,(unsigned long long)old_visits,(unsigned long long)wakes,(unsigned long long)(old_visits>=wakes?old_visits-wakes:0),(unsigned long long)gap_wakes,(unsigned long long)peak,size(),(unsigned long long)fast_empty,(unsigned long long)slot_visits,slots.capacity());}
};
}
