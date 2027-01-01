#pragma once
#include <algorithm>
#include <array>
#include "frontier_ring.hpp"
#include <cmath>
#include <stdexcept>
namespace hgaovl17 {
using namespace std;
// Nested windows share one monotonic bid/ask extreme directory. Each window
// still owns its independent path variation, total variation and signed flow.
// Quotes are read only at an expiry, never traversed to reconstruct a window.
struct W {
 int64_t ms;int l=0;double rv=0,tv=0,spread=0,up=0,down=0;
 explicit W(int64_t t):ms(t){}
 void add(const SourceQuoteView&q,int i,double ds,double d2,double ad,double du,double dn){
  spread+=ds;rv+=d2;tv+=ad;up+=du;down+=dn;
  const int64_t cutoff=q[i].t-ms;
  while(l<i&&q[l].t<cutoff){
   const auto&a=q[l];const auto&b=q[l+1];
   double d=.5*(b.a+b.b-a.a-a.b);
   rv-=d*d;tv-=abs(d);up-=max(d,0.);down-=max(-d,0.);
   spread-=a.a-a.b;++l;
  }
 }
};
struct WindowOwner {
 array<W,6>w;
 struct Extreme{int index;int value;int64_t time;};
 array<tl_frontier::Ring<Extreme>,4> extremes;
 explicit WindowOwner(int64_t longest):w{W(30000),W(180000),W(900000),W(1800000),W(3600000),W(longest)}{}
 void add(const SourceQuoteView&q,int i){
  const auto&z=q[i];double d=0;
  if(i){const auto&p=q[i-1];d=.5*(z.a+z.b-p.a-p.b);}
  double ds=z.a-z.b,d2=d*d,ad=abs(d),du=max(d,0.),dn=max(-d,0.);
  size_t n=w[4].ms==w[5].ms?5:6;
  for(size_t k=0;k<n;++k)w[k].add(q,i,ds,d2,ad,du,dn);
  int lo=w[n-1].l;int val[4]={z.b,z.b,z.a,z.a};
  for(int k=0;k<4;++k){
   auto&e=extremes[k];while(!e.empty()&&e.front().index<lo)e.pop_front();
   if(k&1){while(!e.empty()&&e.back().value<=val[k])e.pop_back();}
   else{while(!e.empty()&&e.back().value>=val[k])e.pop_back();}
   e.push_back({i,val[k],z.t});
  }
 }
 const Extreme& at(int k,int l)const{
  const auto&e=extremes[k];size_t lo=0,hi=e.size();while(lo<hi){size_t m=lo+(hi-lo)/2;if(e[m].index<l)lo=m+1;else hi=m;}
  if(lo==e.size())throw logic_error("V17 shared extreme frontier");
  return e[lo];
 }
 void feat(const SourceQuoteView&q,int i,float*&p)const{
  const auto&z=q[i];
  for(size_t k=0;k<w.size();++k){
   if(k==5&&w[4].ms==w[5].ms){copy_n(p-14,14,p);p+=14;continue;}
   const auto&s=w[k];int l=s.l;int64_t ms=s.ms;
   const auto&bl=at(0,l);const auto&bh=at(1,l);const auto&al=at(2,l);const auto&ah=at(3,l);
   double sb=z.a-z.b,db=z.b-q[l].b,da=z.a-q[l].a,rb=bh.value-bl.value,ra=ah.value-al.value,den=1+sqrt(max(0.,s.rv))+sb;
   *p++=db/den;*p++=da/den;*p++=(z.b-bl.value)/(1+rb);*p++=(ah.value-z.a)/(1+ra);
   *p++=(db+da)/(2+2*max(0.,s.tv));*p++=log1p(max(0.,s.rv))/12;*p++=log1p(rb)/10;*p++=log1p(ra)/10;
   *p++=(s.up-s.down)/(1+s.up+s.down);*p++=double(bh.time-bl.time)/ms;*p++=double(ah.time-al.time)/ms;
   *p++=log1p(i-l)/16;*p++=(sb-s.spread/(i-l+1))/(1+s.spread/(i-l+1));*p++=double(z.t-q[l].t)/ms;
  }
 }
};
}
