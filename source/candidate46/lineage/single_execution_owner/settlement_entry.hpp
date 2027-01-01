#pragma once
#include <array>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
namespace tl_settle {
constexpr size_t F=1714,D=2*F+2*32+16+12,MD=F+16+6;
using Design=std::array<float,D>;
inline float z(float v){return std::isfinite(v)?v/(1.f+std::abs(v)):0.f;}
struct State {
 int64_t time=-1;int side=-1;float cash=0,prior=0;
 void finished(int64_t t,int s,int c,double p){time=t;side=s;cash=.01f*c;prior=std::isfinite(p)?float(p):0.f;}
 void expire(int64_t t){if(time>=0&&t-time>120000){time=-1;side=-1;cash=prior=0;}}
 bool ready(int64_t t)const{return time>=0&&t>=time&&t-time<=120000;}
};
struct Bank {
 std::array<float,D>w{};std::array<float,MD>market_w{};bool fitted=false,trace=false,market_fitted=false;
 Bank(){trace=std::getenv("TL_SETTLEMENT_TRACE")!=nullptr;if(const char* p=std::getenv("TL_SETTLEMENT_MODEL")){std::ifstream f(p,std::ios::binary);uint32_t magic=0,n=0;f.read((char*)&magic,4);f.read((char*)&n,4);if(magic!=0x53455431||n!=D||!f.read((char*)w.data(),sizeof w)||f.peek()!=EOF)throw std::runtime_error("settlement model");for(float g:w)if(!std::isfinite(g))throw std::runtime_error("settlement coefficients");fitted=true;}if(const char* p=std::getenv("TL_MARKET_DIRECTION_MODEL")){std::ifstream f(p,std::ios::binary);uint32_t magic=0,n=0;f.read((char*)&magic,4);f.read((char*)&n,4);if(magic!=0x4d4b5431||n!=MD||!f.read((char*)market_w.data(),sizeof market_w)||f.peek()!=EOF)throw std::runtime_error("market direction model");for(float g:market_w)if(!std::isfinite(g))throw std::runtime_error("market direction coefficients");market_fitted=true;}}
 static Design design(const State&st,int64_t t,const float*x,bool broad,const float*c,const float*src,bool source,double bm,double sm,double base){
  Design v{};size_t k=0;const float a=1.f/(1.f+float(t-st.time)/30000.f), surprise=z(st.cash-st.prior),dir=st.side==0?1.f:-1.f;
  for(size_t i=0;i<F;++i)v[k++]=broad?a*z(x[i]):0.f;
  for(size_t i=0;i<F;++i)v[k++]=broad?a*dir*surprise*z(x[i]):0.f;
  for(int i=0;i<32;++i)v[k++]=a*z(c[i]);
  for(int i=0;i<32;++i)v[k++]=a*dir*surprise*z(c[i]);
  for(int i=0;i<16;++i)v[k++]=source?a*z(src[i]):0.f;
  const float extra[]={a,a*dir,a*surprise,a*z(st.cash),a*z(st.prior),a*z(float(t-st.time)*.001f),a*z(float(bm)),a*z(float(sm)),a*z(float(base)),a*float(broad),a*float(source),a*dir*surprise};
  for(float e:extra)v[k++]=e;
  if(k!=D)throw std::runtime_error("settlement design");return v;
 }
 // Reuse the single already materialized settlement design. Strip its
 // decay and never read settlement side, cash, surprise, age or ledger
 // context fields into the independent market-direction readout.
 double market_score(const Design&v)const{
  if(!market_fitted||v[D-12]<=0)return 0.;
  size_t k=0;double r=0;
  for(size_t i=0;i<F;++i)r+=double(v[i])*market_w[k++];
  for(size_t i=2*F+64;i<2*F+80;++i)r+=double(v[i])*market_w[k++];
  for(size_t i:{D-12,D-6,D-5,D-4,D-3,D-2})r+=double(v[i])*market_w[k++];
  if(k!=MD)throw std::runtime_error("market direction width");
  return r/v[D-12];
 }
 double score(const Design&v)const{double r=0;for(size_t i=0;i<D;++i)r+=double(v[i])*w[i];return r;}
};
}
