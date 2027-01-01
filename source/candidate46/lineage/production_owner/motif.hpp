#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace peak10 {
constexpr int CX=32, EK=16, BK=8192, PK=12, PB=4096;
inline int bin(float x){return x<-.55f?0:x<-.12f?1:x<.12f?2:x<.55f?3:4;}
inline int pos(float x){return x<.15f?0:x<.35f?1:x<.65f?2:x<.85f?3:4;}
inline int amp(float x){return x<.5f?0:x<1.f?1:x<2.f?2:x<4.f?3:4;}
inline int code(int a,int b,int c,int d){return ((a*5+b)*5+c)*5+d;}
inline int group(int g){return std::clamp(g,1,5)-1;}
inline int ix(int a,int g){return a+625*group(g);}
inline std::array<int,EK> entry_keys(const float*c,int g,bool source){
 std::array<int,EK> z{};int k=0;
 for(int h=0;h<4;h++){
  const float*p=c+16+4*h;
  z[k++]=ix(code(bin(p[0]),pos(p[1]),bin(p[2]),amp(p[3])),g);
 }
 for(int h=0;h<3;h++){
  const float*a=c+16+4*h,*b=a+4;
  z[k++]=ix(code(bin(a[0]),bin(b[0]),pos(a[1]),pos(b[1])),g);
  z[k++]=ix(code(bin(a[2]),bin(b[2]),bin(a[0]-b[0]),amp(b[3])),g);
 }
 auto native=bin(std::tanh((c[0]-c[1])*.5f));
 auto profit=bin(std::tanh(c[4]-c[5])),loss=bin(c[6]-c[7]),winner=bin(std::tanh(c[8]+c[9]));
 z[k++]=ix(code(native,profit,loss,winner),g);
 z[k++]=ix(code(bin(c[16]),bin(c[24]),profit,winner),g);
 z[k++]=ix(code(bin(c[20]),bin(c[28]),native,loss),g);
 z[k++]=ix(code(pos(c[17]),pos(c[29]),bin(c[18]),profit),g);
 z[k++]=ix(code(bin(c[16]-c[28]),bin(c[20]-c[24]),amp(c[27]),winner),g);
 z[k++]=ix(code(native,profit,bin(c[28]),amp(c[31])),g)+(source?3125:0);
 return z;
}
inline int code8(int a,int b,int c,int d){return ((a*8+b)*8+c)*8+d;}
inline float unsoft(float x){return x/std::max(.0001f,1.f-std::abs(x));}
inline int cashbin(float x){float v=unsoft(x);return v< -2?0:v< -.5f?1:v<0?2:v<.5f?3:v<1.5f?4:v<3?5:v<5?6:7;}
inline int normalbin(float x){return std::clamp(int((x+1.f)*4.f),0,7);}
inline int probbin(float x){return std::clamp(int(x*8.f),0,7);}
inline std::array<int,PK> path_keys(const float*x){
 float ms=30000.f*unsoft(x[1]);
 auto age=ms<10000?0:ms<13000?1:ms<16000?2:ms<19000?3:ms<22000?4:ms<25000?5:ms<28000?6:7;
 auto mark=cashbin(x[3]),hi=cashbin(x[4]),lo=cashbin(x[5]),pull=cashbin(x[6]),recovery=cashbin(x[7]),peakage=probbin(x[8]);
 auto velocity=normalbin(x[14]),slow=normalbin(x[20]),acc=normalbin(x[24]),vol=probbin(x[15]),ctx=normalbin(x[29]),loss=normalbin(x[31]);
 return {code8(age,mark,hi,lo),code8(age,pull,recovery,peakage),code8(age,velocity,slow,acc),
 code8(age,mark,velocity,vol),code8(age,hi,pull,slow),code8(age,lo,recovery,ctx),
 code8(age,mark,pull,peakage),code8(age,mark,ctx,loss),code8(age,lo,velocity,slow),
 code8(age,mark,hi,velocity),code8(age,pull,slow,ctx),code8(age,hi,lo,peakage)};
}
struct Cell {float n=0,mean=0,second=0,aux=0;};
inline float confidence(const Cell&c){return c.n>0?c.n/(c.n+24.f):0.f;}
struct PathVote {int support=0;float continuation=0,oracle=0,terminal=0,weight=0;};
inline PathVote path_vote(const Cell*tab,const float*x,int side,bool normalized){
 auto keys=path_keys(x);PathVote v;
 for(int i=0;i<PK;i++){const auto&c=tab[(side*PK+i)*PB+keys[i]];
  if(c.n<12)continue;float w=confidence(c),d=normalized?1.f:c.n;
  v.continuation+=w*c.mean/d;v.oracle+=w*c.second/d;v.terminal+=w*c.aux/d;v.weight+=w;++v.support;
 }
 return v;
}
inline int stopping_action(PathVote v,const float*x){
 if(v.support<4||v.weight<=0)return 0;
 float target=v.oracle/v.weight,mark=unsoft(x[3]),hi=unsoft(x[4]);
 // Dollar-valued absolute teacher target, conditioned on the current
 // geometry and adverse path; never settle for a small arbitrary dollar
 // target when the learned feasible peak is materially larger.
 if(target>0.f&&mark>0.f&&mark>=.95f*target)return 2;
 if(target>0.f&&hi<.95f*target)return 1;
 // If the predicted peak was already missed, use the learned causal
 // continuation rather than demanding an expired historical maximum.
 if(v.continuation>0.f)return 1;
 if(v.continuation<0.f)return 2;
 return v.terminal<.5f*v.weight?1:2;
}
}
