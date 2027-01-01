#pragma once
#include "constraint_dominance.hpp"
#include <deque>
namespace hgaovl_event {
using namespace std;
// Only the shared received source is referenced. Month-local ordinals preserve
// the inherited warmup and feature widths; the lower frontier is enforced.
// The 16-quote lag is separate from the time windows, and retains no raw copy.
struct EventView {
 const Q* source=nullptr;int origin=-1,front=0,count=0;
 void clear(){source=nullptr;origin=-1;front=count=0;}
 void receive(const Q*all,int j){if(origin<0)origin=j;if(j!=origin+count)throw logic_error("V11 received frontier");source=all+origin;++count;}
 int size()const{return count;}
 const Q& operator[](int i)const{if(i<front||i>=count)throw logic_error("V11 read outside active event view");return source[i];}
 void expire(int i){if(i<front||i>=count)throw logic_error("V11 event retirement frontier");front=i;}
};
struct Window{int64_t ms;int l=0,lo=0,hi=0;double tv=0;Window(int64_t t):ms(t){}
 void add(const EventView&q,int i,double change){tv+=change;while(l<i&&q[l].t<q[i].t-ms){tv-=abs(double(q[l+1].b)+q[l+1].a-q[l].b-q[l].a);l++;}}
};
void emitfeat(const EventView&q,int i,const array<Window,4>&w,double es,double ea,double em,float*out){double b=q[i].b,a=q[i].a,m=.5*(a+b),sp=a-b;for(auto&v:w){double low=q[v.lo].a,high=q[v.hi].b,den=1+max(0.,high-low)+sp;double old=.5*(q[v.l].a+q[v.l].b);*out++=(a-low)/den;*out++=(high-b)/den;*out++=(m-old)/(1+v.tv*.5+sp);*out++=(a-q[v.l].a)/den;*out++=(b-q[v.l].b)/den;*out++=log1p(max(0.,high-low))/8;*out++=log1p(max(0.,v.tv*.5))/10;*out++=log1p(i-v.l)/10;*out++=log1p(double(q[i].t-q[v.lo].t))/12;*out++=log1p(double(q[i].t-q[v.hi].t))/12;*out++=(m-old)/den;*out++=sp/den;}
 *out++=log1p(sp)/5;*out++=(sp-es)/(1+es);*out++=log1p(max(0.,ea))/6;*out++=em/(1+ea);*out++=i?log1p(double(q[i].t-q[i-1].t))/12:0;*out++=i?(b-q[i-1].b)/(1+es+ea):0;*out++=i?(a-q[i-1].a)/(1+es+ea):0;*out++=sin(6.283185307179586*(q[i].t%86400000)/86400000.);*out++=cos(6.283185307179586*(q[i].t%86400000)/86400000.);*out++=log1p(double(q[i].t-q[w[3].l].t))/12;*out++=i>=4?(m-.5*(q[i-4].a+q[i-4].b))/(1+ea*4+sp):0;*out++=i>=16?(m-.5*(q[i-16].a+q[i-16].b))/(1+ea*16+sp):0;}
struct Clock {
 EventView q;uint64_t peak_live=0;array<Window,4>w{Window(2000),Window(10000),Window(30000),Window(120000)};ConstraintDominance<int,false,4> lows;ConstraintDominance<int,true,4> highs;double es=0,ea=0,em=0;int64_t last=-1000000000000LL;int month=-1,ordinal=-1;array<float,60>x{};int reason=0;
 int advance(const Q*all,int j,bool nat){int m=aovl_source_month(all[j].t);if(m!=month){q.clear();lows.clear();highs.clear();w={Window(2000),Window(10000),Window(30000),Window(120000)};es=all[j].a-all[j].b;ea=em=0;last=-1000000000000LL;month=m;}if(ordinal>=0&&ordinal+1!=j)throw logic_error("V11 event clock frontier");ordinal=j;q.receive(all,j);int i=int(q.size())-1;
double b=q[i].b,a=q[i].a,sp=a-b,dm=i?.5*(b+a-q[i-1].b-q[i-1].a):0;double change=i?abs(double(q[i].b)+q[i].a-q[i-1].b-q[i-1].a):0.;for(auto&v:w)v.add(q,i,change);lows.append(i,[&](int k){return q[k].a;});highs.append(i,[&](int k){return q[k].b;});lows.retire(w[3].l);highs.retire(w[3].l);for(int k=0;k<4;++k){w[k].lo=lows.read(k,w[k].l);w[k].hi=highs.read(k,w[k].l);}double alpha=i?1-exp(-max(1.,double(q[i].t-q[i-1].t))/3000.):1.;es+=alpha*(sp-es);ea+=.025*(abs(dm)-ea);em+=.025*(dm-em);

reason=0; // independent clocks: extreme acquisition/distribution and first recovery of executable side.
 if(i>=16&&q[i].t-last>=10000&&q[i].t-q[w[1].l].t>=8000){double range=max(0.,double(q[w[1].hi].b)-q[w[1].lo].a);double d=1+range+sp;bool buy_ext=a-q[w[1].lo].a<=.12*d&&dm<0;bool sell_ext=q[w[1].hi].b-b<=.12*d&&dm>0;bool buy_recovery=dm>0&&a-q[w[0].lo].a<.28*d&&q[i].b>q[i-1].b;bool sell_recovery=dm<0&&q[w[0].hi].b-b<.28*d&&q[i].a<q[i-1].a;
  if(buy_ext||sell_ext)reason=1;if(buy_recovery||sell_recovery)reason|=2; // not an entry-side label, model chooses one direction.
  if(reason&&sp>1.5*es+2)reason=0;
 }
if(nat||reason)emitfeat(q,i,w,es,ea,em,x.data());if(reason)last=q[i].t;q.expire(min(w[3].l,max(0,i-16)));peak_live=max(peak_live,uint64_t(q.size()-q.front));return nat?0:reason;}
};
}
