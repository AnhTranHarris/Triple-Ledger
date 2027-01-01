// Included after inherited Q, Pref, SourceQuoteView and standard headers.
// Cumulative records only at eight-quote block boundaries. The current
// partial block is extended once; exact edge arithmetic uses received data.
// Retain 5-minute checkpoints plus the original two-quote read guard,
// not raw historical quotes or a per-quote prefix array.
#include "ring.hpp"
struct ContinuityState {
 static constexpr int stride=8;
 tl_frontier::Ring<Pref> p;
 Pref current{};int base=0,done=0;int64_t first=0;
 ContinuityState(){p.push_back(Pref{});}
 static void increment(Pref&z,const SourceQuoteView&q,int j){
  z.spread+=q[j].a-q[j].b;
  if(j){auto dt=q[j].t-q[j-1].t;z.a+=dt>250;z.b+=dt>1000;z.c+=dt>2000;z.gap+=max(int64_t(0),dt-250);if(dt>2000)z.last=j;}
 }
 Pref at(const SourceQuoteView&q,int i)const{
  if(i<base||i>done)throw runtime_error("continuity frontier");
  if(i==done)return current;
  int l=i/stride*stride;Pref z=p[(l-base)/stride];
  for(int j=l;j<i;++j)increment(z,q,j);
  return z;
 }
 void receive(const SourceQuoteView&q,int d){
  if(done==0)first=q[0].t;
  if(q[0].t!=first)throw runtime_error("continuity tape changed");
  for(int j=done;j<=d;j++){increment(current,q,j);done=j+1;if(done%stride==0)p.push_back(current);}
  int safe=max(0,d-2);
  int l=lower_bound(q.begin(),q.begin()+safe+1,q[safe].t-300000,[](const Q&v,int64_t t){return v.t<t;})-q.begin();
  while(base+stride<=l){p.pop_front();base+=stride;}
 }
};
