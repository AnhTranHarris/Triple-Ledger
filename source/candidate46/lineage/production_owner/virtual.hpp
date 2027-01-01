#pragma once
#ifdef TL_MATURE_STREAM
#include "../mature_training/sink.hpp"
#include "winner_entry.hpp"
#endif
// The live broad decision consumes the parent profit residual, NOT the
// observer's six-edge regression matrix. Keep independent BUY/SELL peak and
// loss evidence; do not construct disconnected early/late receipt packets.
struct ProductionVirtual {
 struct Ticket {size_t d;uint64_t gap;int parent_group;double pred[2];

 };
 QuoteRange market;
#ifdef TL_MATURE_STREAM
 mpwinner::RoleBook winner;
 struct ActualAnchor{int f,g;uint64_t gap;bool broad;double pred[2];};std::deque<ActualAnchor> actual;
 void actual_fill(int f,int g,bool broad,const double*pred){if(f<1||market.q[f].t-market.q[f-1].t>2000)return;actual.push_back({f,g,market.gaps,broad,{pred[0],pred[1]}});}
 void geometry(float*c)const{
  if(!market.next)return; const auto*q=market.q;size_t d=market.next-1;const auto now=q[d].t;
  int k=16;for(int ms:{1000,5000,15000,60000}){
   size_t a=market.lower(market.front,d+1,now-ms),m=market.lower(a,d+1,now-ms/2);
   auto e=market.range(a,d+1);double mid=.5*(q[d].a+q[d].b),start=.5*(q[a].a+q[a].b),half=.5*(q[m].a+q[m].b);
   double lo=.5*(e.bmin+e.amin),hi=.5*(e.bmax+e.amax),spread=std::max(1,q[d].a-q[d].b),r=std::max(1.,hi-lo);
   c[k++]=(mid-start)/(r+spread);c[k++]=(mid-lo)/r;
   c[k++]=(mid-2*half+start)/(r+spread);c[k++]=r/(spread+1);
  }
 }
 void mature_actual(size_t i,SharedDirection&parent){
  const auto*q=market.q;
  winner.expire(q[i].t);
  while(!actual.empty()){auto v=actual.front();
   if(size_t(v.f)<market.front||v.gap!=market.gaps){actual.pop_front();continue;}
   if(q[i].t<=q[v.f].t+30000)break;
   auto start=market.lower(v.f+1,i,q[v.f].t+10000),end=market.upper(v.f+1,i,q[v.f].t+30000);
   if(start<end&&q[i].t-q[v.f].t<=120000){auto r=market.range(start,end);
    float b=(r.bmax-q[v.f].a-2)*.01f,s=(q[v.f].b-r.amin-2)*.01f;
    winner.add(q[v.f].t,v.g,b-s);
    if(v.broad){auto all=market.range(v.f+1,end);
      double peak[2]={b,s};double low[2]={min(0.,.01*(all.bmin-q[v.f].a)-ENTRY_COST),min(0.,.01*(q[v.f].b-all.amax)-ENTRY_COST)};
      parent.mature(q[v.f].t,q[i].t,v.g,v.pred,peak,low);
    }
   }
   actual.pop_front();
  }
 }
#endif

 std::deque<Ticket> pending;
 size_t censored=0,capacity_censored=0;
 explicit ProductionVirtual(const Q*q):market(q){}
 void add(size_t d,int grp,double a,double b

 ){
  if(d+1!=market.next)throw std::runtime_error("virtual issue frontier");
  pending.push_back({d,market.gaps,grp,{a,b}

 });
 }
 void advance(size_t i,SharedDirection&parent){
  market.append(i);const Q*q=market.q;
#ifdef TL_MATURE_STREAM
  mature_actual(i,parent);
#endif
  while(!pending.empty()){
   const auto&v=pending.front();size_t f=v.d+1;
   if(f<market.front){++censored;++capacity_censored;pending.pop_front();continue;}
   if(f>=i||q[i].t<=q[f].t+30000)break;
   if(v.gap!=market.gaps||q[i].t-q[f].t<30001){++censored;pending.pop_front();continue;}
   size_t l15=market.lower(f+1,i,q[f].t+10000),e30=market.upper(f+1,i,q[f].t+30000),l30=e30;
   if(l15>=l30){++censored;pending.pop_front();continue;}
   auto late=market.range(l15,l30),all=market.range(f+1,e30);
   double lp[2]={.01*(late.bmax-q[f].a)-ENTRY_COST,.01*(q[f].b-late.amin)-ENTRY_COST};
   double ml[2]={min(0.,.01*(all.bmin-q[f].a)-ENTRY_COST),min(0.,.01*(q[f].b-all.amax)-ENTRY_COST)};
#ifdef TL_MATURE_STREAM
   // Virtual ledger remains operational, but is never an actual training row.
#endif
   parent.mature(q[f].t,q[i].t,v.parent_group,v.pred,lp,ml);
   pending.pop_front();
  }
  parent.expire(q[i].t);
 }
};
