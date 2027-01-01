#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
// A single causal path state, identical for native Actual and offline
// Max Profit retrospective labels. No history array or lookahead.
namespace mpwinner {
constexpr int PN=32;
inline float soft(float a){return a/(1.f+std::abs(a));}
struct Path {
 int side=0, mark=0,hi=0,lo=0,last=0,spread=0,n=0;
 int64_t fill=0,t=0,peak=0;int64_t elapsed=0;
 int32_t fb=0,fa=0;
 float drift[5]{},vol[5]{},cadence=0,entry[4]{};
 template<class Q> void start(const Q&q,int s) {
  *this=Path{};side=s;fill=t=peak=q.t;fb=q.b;fa=q.a;spread=q.a-q.b;mark=hi=lo=last=-spread-2;
 }
 void context(const float*c){float sign=side?-1.f:1.f;
  entry[0]=sign*(c[0]-c[1]);entry[1]=sign*(c[4]-c[5]);entry[2]=sign*(c[8]+c[9]);entry[3]=sign*(c[6]-c[7]);
 }
 template<class Q> void receive(const Q&q){
  int64_t dt=std::max<int64_t>(1,q.t-t);int m=side?fb-q.a-2:q.b-fa-2;float d=(m-last)*.01f;
  constexpr float tau[5]={250,1000,2000,5000,10000};
  for(int k=0;k<5;k++){float a=float(dt)/(tau[k]+float(dt));drift[k]=(1-a)*drift[k]+a*d;vol[k]=(1-a)*vol[k]+a*std::abs(d);}
  float a=float(dt)/(1000.f+float(dt));cadence=(1-a)*cadence+a*float(dt);
  last=mark=m;lo=std::min(lo,m);if(m>hi){hi=m;peak=q.t;}
  t=q.t;elapsed=t-fill;spread=q.a-q.b;++n;
 }
 std::array<float,PN> basis()const {
  std::array<float,PN> z{};int k=0;auto put=[&](float v){z[k++]=soft(v);};
  z[k++]=1;put(elapsed/30000.f);put((30000-elapsed)/10000.f);
  put(mark*.01f);put(hi*.01f);put(lo*.01f);put((hi-mark)*.01f);put((mark-lo)*.01f);put((t-peak)/5000.f);put(spread*.01f);
  put(cadence/100.f);put(n/100.f);put(mark/float(std::max(1,std::max(hi,mark))));
  put((hi-mark)/float(std::max(1,std::max(hi,mark))));
  for(int j=0;j<5;j++){put(drift[j]/(.01f+vol[j]));put(vol[j]);}
  for(int j=0;j<4;j++)put((drift[j]-drift[j+1])/(.01f+vol[j]+vol[j+1]));
  for(float c:entry)put(c);
  return z;
 }
};
}
