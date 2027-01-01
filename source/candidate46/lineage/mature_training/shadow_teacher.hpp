#pragma once
// Offline-only extension of WU03 absolute_profit_teacher.
// Quote marks, executable next-tick action labels, no order callback.
// Prices in integer cents for XAUUSD, 0.01 lot, inherited 2-cent round trip.
// The 10..30s interval is inclusive in physical quote time.
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
namespace shadow20 {
struct Quote { int64_t t; int32_t b,a; };
static_assert(sizeof(Quote)==16);
constexpr int64_t lower_ms=10000,upper_ms=30000,ttl_ms=120000,gap_limit=2000;
constexpr int cap=1200,cost_cents=2;
constexpr int32_t absent=std::numeric_limits<int32_t>::min();
enum Status:int { ok=0, no_window=1, gap=2, expired=3, unready=4, invalid=5 };
enum Side:int { buy=0,sell=1 };
struct Label {
 Status status=unready; int fill=-1,ready=-1; int best[2]={absent,absent},exit[2]={-1,-1};
 int preferred() const {return status!=ok||std::max(best[0],best[1])<=0||best[0]==best[1]?-1:int(best[1]>best[0]);}
 int grade_side()const{return status==ok&&best[0]!=best[1]?int(best[1]>best[0]):-1;}
};
inline int mark(Quote f,Quote z,int s){
 int64_t v=s?int64_t(f.b)-z.a-cost_cents:int64_t(z.b)-f.a-cost_cents;
 if(v<INT32_MIN+1LL||v>INT32_MAX)throw std::overflow_error("label cash domain");
 return int(v);
}
inline Label at_maturity(const Quote*q,int n,int fill,int ready) {
 Label z;z.fill=fill;z.ready=ready;
 if(!q||fill<1||fill>=n||ready<=fill||ready>=n){z.status=invalid;return z;}
 auto f=q[fill];auto end=f.t+upper_ms;
 if(q[ready].t<=end){z.status=unready;return z;}
 // Exactly first later received quote; never permit future clock leakage.
 if(q[ready-1].t>end){z.status=invalid;return z;}
 if(ready-fill+2>cap||q[ready].t-q[fill-1].t>ttl_ms){z.status=expired;return z;}
 for(int j=fill;j<=ready;++j){
  int64_t dt=q[j].t-q[j-1].t;
  if(dt<0){z.status=invalid;return z;}
  if(dt>gap_limit){z.status=gap;return z;}
 }
 for(int j=fill+1;j<ready;++j){
  if(q[j].t-f.t<lower_ms)continue;
  for(int s=0;s<2;++s){int v=mark(f,q[j],s);if(v>z.best[s])z.best[s]=v,z.exit[s]=j;}
 }
 z.status=z.exit[0]>=0?ok:no_window;
 return z;
}
enum Action:int { defer_early_exit=0,hold=1,profit_exit=2,no_eligible_action=3 };
struct ActionLabel {
 Action action=no_eligible_action;
 int request=-1, immediate_fill=-1, immediate_cash=absent, best_later_cash=absent,best_later_fill=-1;
};
// Only supplied a genuinely captured issue-time hold frame by the external
// learner. A next-quote executable exit is modeled independently of the
// absolute price-mark ceiling. Negative/no-window paths never alter Early Exit.
// No action at or after the mature frontier. This never emits an order.
inline ActionLabel action_at_maturity(const Quote*q,int n,const Label&z,int side,int request){
 ActionLabel a;a.request=request;
 if(z.status!=ok||side<buy||side>sell||request<z.fill||request>=z.ready||z.ready>=n)return a;
 const auto f=q[z.fill];int first=request+1;
 if(first>=z.ready||q[first].t>f.t+upper_ms)return a;
 if(z.best[side]<=0){a.action=defer_early_exit;return a;}
 if(q[first].t-f.t>=lower_ms){a.immediate_fill=first;a.immediate_cash=mark(f,q[first],side);}
 for(int j=first+1;j<z.ready;++j){
  if(q[j].t-f.t<lower_ms)continue;
  int v=mark(f,q[j],side);
  if(v>a.best_later_cash)a.best_later_cash=v,a.best_later_fill=j;
 }
 if(a.immediate_cash>0&&a.immediate_cash>=a.best_later_cash){a.action=profit_exit;return a;}
 if(a.best_later_cash>0&&a.best_later_cash>a.immediate_cash){a.action=hold;return a;}
 // Do not label a pre-window exit as profit-exit. A viable first eligible
 // quote one tick ahead cannot be reached by holding another received tick.
 a.action=defer_early_exit;return a;
}
}
