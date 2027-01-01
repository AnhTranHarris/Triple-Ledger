#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// Common causal economics for native HFT07/HFT09 and the entry Max Profit prior.
// Neither trade identities nor retrospective teacher labels enter this rule.
namespace tl_profit {
struct View {float target=0, immediate=0, continuation=0,stop=0,stop_ready=0;};
inline View cooperate(float anchor,float r7,float i7,float c7,float r9,float i9,float c9,bool have9,float stop7=0,float stop9=0,bool enabled=false){
 if(!have9){r9=r7;i9=i7;c9=c7;}
 const float ref=std::max(0.f,.5f*(r7+r9));
 const float prior=std::isfinite(anchor)&&anchor>0?anchor:ref;
 // Only correlated native evidence may extend the entry objective. Contract
 // estimates are bounded by their own conditional absolute-peak forecasts.
 const float credible=std::max(0.f,std::min({r7,r9,c7,c9}));
 return {std::max(prior,credible),.5f*(i7+i9),credible,stop7+stop9,float(have9&&enabled)};
}
inline int advice(const View&v,float mark,int64_t age,bool fresh,int task){
 if(!std::isfinite(v.target)||!std::isfinite(v.immediate)||!std::isfinite(v.continuation))return 0;
 // Path-specific causal stopping advantage is supervised against the
 // best executable quote before the existing timer, not fixed cash tiers.
 // The shared Max Profit objective is in both native stop designs.
 // A fresh positive stop margin owns ordinary hold/profit arbitration;
 // account protection and the absolute timer retain their original authority.
 if(v.stop_ready>0&&std::isfinite(v.stop)&&age>=10000){
  const bool exit=mark>0&&v.stop>=0;
  if(task==1)return exit?0:1;
  if(task==2)return fresh&&exit?2:0;
 }
 if(task==1){
  if(age<10000)return 1;
  // A lower fixed profit or a temporary adverse direction must not
  // extinguish a high-profit opportunity; only credible economics can.
  if(v.target>0&&std::max(mark,v.immediate)<.95f*v.target)return 1;
  if(v.continuation>std::max(mark,v.immediate)/.95f)return 1;
 }
 if(task==2&&fresh&&age>=10000&&mark>0&&v.immediate>0&&
    mark>=.87f*std::max(.01f,v.target)&&v.immediate>=.95f*std::max(.01f,v.target))return 2;
 return 0;
}
// Respect the original accepted 2-second received-quote gap bound.
template<class Q> inline int64_t deadline(const Q*q,int f){return q[f].t+28000;}
}
