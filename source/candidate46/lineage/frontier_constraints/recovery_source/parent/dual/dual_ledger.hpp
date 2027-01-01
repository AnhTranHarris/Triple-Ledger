#pragma once
#include <array>
#include <vector>
#include <deque>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <algorithm>
#include "persistence.hpp"
#include "rolling_storage.hpp"
namespace hg41 {
constexpr int64_t none=-1000000000;
constexpr std::array<int64_t,13> clocks={50,100,250,500,1000,2000,5000,15000,30000,45000,120000,180000,420000};
constexpr std::array<int64_t,4> events={8,32,128,512};
// Matched keys and entry anchors are immutable. Each book is written only by its own event stream.
struct Actual {int64_t id,fill,ms,side,units,bid,ask,settle=-1,settle_ms=-1,unit_cash=none,total_cash=none;};
struct Virtual {int64_t id,fill,ms,units,bid,ask,mature=-1,mature_ms=-1,gap=0;std::array<int64_t,2> peak={none,none},exit={-1,-1},strict_peak={none,none},strict_exit={-1,-1};int64_t covered=0,strict_covered=0; int64_t early_mature=-1,early_covered=0; std::array<int64_t,2> early_peak={none,none},early_exit={-1,-1},first_positive={-1,-1}; hg49::Run persistence[2][2]; hg49::Executable executable[2][2];};
using Row=std::array<int64_t,23>; // joined audit export only
using View=std::array<int64_t,17*20>;
struct Ledger {
 tl_rolling::Book<Actual> actual;tl_rolling::Book<Virtual> perfect;
 tl_rolling::Ids by_id; std::deque<size_t> pending;
 int64_t last=-1,last_ms=-1;bool enabled=false;int64_t quote_count=0,max_pending=0;
private:
 struct Archived {Actual a;Virtual v;};
 tl_rolling::Audit<Archived> report;
 // Only open broker positions can have a late settlement after eviction.
 std::unordered_map<int64_t,size_t> awaiting_settlement;
 std::unordered_map<int64_t,Actual> live_late_settlement;
 int64_t highest_fill_id=-1;
public:
 size_t first_index()const{return actual.first_index();}
 size_t resident()const{return actual.resident();}
 size_t size()const{return actual.size();}
 size_t evicted()const{return report.size();}
 int64_t peak_resident=0;
 void expire(int64_t t){
  while(resident()&&tl_rolling::expired(t,actual[first_index()].ms,last,actual[first_index()].fill)){
   const size_t i=first_index();const auto&a=actual[i];
   if(a.settle<0){if(report.retaining())awaiting_settlement.emplace(a.id,i);else live_late_settlement.emplace(a.id,a);}
   report.append({a,perfect[i]});by_id.erase(a.id);actual.pop_front();perfect.pop_front();
  }
  while(!pending.empty()&&pending.front()<first_index())pending.pop_front();
 }
 Virtual audit_virtual_at(size_t i)const{return i<first_index()?report.read(i).v:perfect.at(i);}
 Row audit_row_at(size_t i)const{if(i>=first_index())return row_at(i);auto z=report.read(i);return joined(z.a,z.v);}

 Row row_at(size_t i)const{return joined(actual.at(i),perfect.at(i));}
 static Row joined(const Actual&a,const Virtual&v){if(a.id!=v.id||a.fill!=v.fill||a.ms!=v.ms||a.units!=v.units||a.bid!=v.bid||a.ask!=v.ask)throw std::logic_error("ledger identity mismatch");return {a.fill,a.ms,a.side,a.units,a.bid,a.ask,a.settle,a.settle_ms,a.unit_cash,a.total_cash,v.mature,v.mature_ms,v.gap,v.peak[0],v.peak[1],v.exit[0],v.exit[1],v.strict_peak[0],v.strict_peak[1],v.strict_exit[0],v.strict_exit[1],v.covered,v.strict_covered};}
 void init(size_t n){enabled=true;by_id.assign(n,-1);}
 void quote(int j,int64_t t,int64_t b,int64_t a){
  if(!enabled)return;
  if(j<=last||t<last_ms)throw std::logic_error("nonmonotone ledger quote");
  bool gap=last>=0&&t-last_ms>2000;last=j;last_ms=t;++quote_count;
  // Only the virtual book evolves here; the actual book is never revised by a virtual outcome.
  for(auto it=pending.begin();it!=pending.end();){auto&v=perfect[*it];if(gap)v.gap=1;
   if(t>v.ms+15000 && v.early_mature<0){v.early_mature=j;v.early_covered=!v.gap&&v.early_exit[0]>=0&&v.early_exit[1]>=0;}
   if(t>v.ms+30000){v.mature=j;v.mature_ms=t;v.covered=!v.gap&&v.exit[0]>=0&&v.exit[1]>=0;v.strict_covered=!v.gap&&v.strict_exit[0]>=0&&v.strict_exit[1]>=0;it=pending.erase(it);continue;}
   std::array<int64_t,2> mark={b-v.ask-2,v.bid-a-2};
   for(int s=0;s<2;++s){if(mark[s]>v.peak[s]){v.peak[s]=mark[s];v.exit[s]=j;}if(!v.gap&&j>=v.fill+2&&mark[s]>v.strict_peak[s]){v.strict_peak[s]=mark[s];v.strict_exit[s]=j;}if(!v.gap&&j>=v.fill+2){if(t<=v.ms+15000&&mark[s]>v.early_peak[s]){v.early_peak[s]=mark[s];v.early_exit[s]=j;}if(mark[s]>0&&v.first_positive[s]<0)v.first_positive[s]=j; if(t<=v.ms+15000){v.persistence[0][s].observe(int32_t(t-v.ms),int32_t(mark[s]));v.executable[0][s].observe(j,t,int32_t(mark[s]),v.persistence[0][s].first[1]>=0);} v.persistence[1][s].observe(int32_t(t-v.ms),int32_t(mark[s]));v.executable[1][s].observe(j,t,int32_t(mark[s]),v.persistence[1][s].first[1]>=0);}}
   ++it;
  }
  expire(t);
 }
 void fill(int id,int j,int64_t t,int64_t b,int64_t a,int s,int units){
  if(!enabled)return;
  if(j!=last||t!=last_ms||id<0||size_t(id)>=by_id.size()||by_id[id]>=0||s<0||s>1||units<1)throw std::logic_error("bad ledger fill");
  if(id<=highest_fill_id||awaiting_settlement.count(id)||live_late_settlement.count(id))throw std::logic_error("duplicate/nonmonotone order");highest_fill_id=id;by_id[id]=actual.size();pending.push_back(perfect.size());actual.push_back({id,j,t,s,units,b,a});perfect.push_back({id,j,t,units,b,a});max_pending=std::max(max_pending,int64_t(pending.size()));peak_resident=std::max(peak_resident,int64_t(resident()));
 }
 void settle(int id,int j,int64_t t,int net){
  if(!enabled)return;
  if(id<0||size_t(id)>=by_id.size()||j!=last||t!=last_ms)throw std::logic_error("bad ledger settle");
  auto settle_row=[&](Actual&a){if(a.settle>=0||j<=a.fill)throw std::logic_error("duplicate/early settlement");a.settle=j;a.settle_ms=t;a.unit_cash=net;a.total_cash=net*a.units;};
  int64_t i=by_id[id];if(i>=0){settle_row(actual[size_t(i)]);return;}
  if(!report.retaining()){auto it=live_late_settlement.find(id);if(it==live_late_settlement.end())throw std::logic_error("unknown late operational settlement");settle_row(it->second);live_late_settlement.erase(it);return;}
  auto it=awaiting_settlement.find(id);if(it==awaiting_settlement.end())throw std::logic_error("unknown expired settlement");
  auto z=report.read(it->second);settle_row(z.a);report.patch(it->second,z);awaiting_settlement.erase(it);
 }
 // At decision d, only witnesses with ordinal strictly less than d are visible.
 // Per window: actual count, unit cash, positive count, total cash (each B/S);
 // virtual covered count, B/S peak sums, B/S unique positive winner count and peak sums;
 // paired count, actual-side extraction gap, opposite-direction advantage, tie/nonpositive count, invalid mature count.
 View view(int64_t decision,int64_t now)const{
  View out{};if(!enabled)return out;if(decision>last||now>last_ms)throw std::logic_error("future view");
  for(size_t i=actual.size();i>actual.first_index();){--i;const auto&a=actual[i];const auto&v=perfect[i];int64_t age=now-a.ms,ordage=decision-a.fill;if(age>tl_rolling::ttl||ordage>=tl_rolling::quote_limit)break;if(ordage<=0||age<0)continue;
   bool ac=a.settle>=0&&a.settle<decision,vc=v.mature>=0&&v.mature<decision;
   for(size_t w=0;w<clocks.size()+events.size();++w){if(w<clocks.size()?age>clocks[w]:ordage>events[w-clocks.size()])continue;auto*z=out.data()+20*w;int s=int(a.side);
    if(ac){z[s]++;z[2+s]+=a.unit_cash;z[4+s]+=a.unit_cash>0;z[6+s]+=a.total_cash;}
    if(vc){if(!v.covered){z[19]++;continue;}z[8]++;z[9]+=v.peak[0];z[10]+=v.peak[1];int best=v.peak[1]>v.peak[0];if(v.peak[0]!=v.peak[1]&&v.peak[best]>0){z[11+best]++;z[13+best]+=v.peak[best];}else z[18]++;
     if(ac){z[15]++;z[16]+=v.peak[s]-a.unit_cash;z[17]+=v.peak[1-s]-v.peak[s];}}
   }
  }return out;
 }
};
}
