#pragma once
// Exact original LN15/LN16/LN04/LN12 market mathematics and original fitted
// specialists. This research adapter retains one current feature frame and
// no historical trade records. No assessment ordinal or teacher label.
#include "ln_original_math.hpp"
namespace ln_current {
struct Frame {int64_t ordinal=-1,time=-1;float ln15[320]{},ln16[416]{},ln04[360]{},ln12[112]{};double raw15[8]{},raw16[8]{},raw04[3]{},raw12[3]{},fusion[4]{};};
class Source {
 ln15::Market m15;ln16::Market m16;lnr1::Market m1;lnr1::Observer obs;
 std::array<ln15::Forest,5> f15;std::array<ln16::Forest,4> f16;lnr1::Forest f04,f12;
 int64_t last=-1,t=-1,grid=-1,prior=-1,committed=-1,scored=-1;int b=0,a=0;double origin=0;Frame latest;
 template<class T>static void fusion(const double*p,const int*ix,const T*mu,const T*sd,const T*w0,const T*b0,const T*w1,const T*b1,int n,double*out){double x[8],h[24],z[3];for(int i=0;i<n;i++){double q=std::clamp(p[ix[i]],1e-6,1.-1e-6);x[i]=(log(q/(1-q))-mu[i])/sd[i];}for(int i=0;i<24;i++){double v=b0[i];for(int j=0;j<n;j++)v+=w0[i*n+j]*x[j];h[i]=v/(1+exp(-v));}for(int i=0;i<3;i++){z[i]=b1[i];for(int j=0;j<24;j++)z[i]+=w1[i*24+j]*h[j];}double m=*std::max_element(z,z+3),sum=0;for(auto&v:z)sum+=(v=exp(v-m));out[0]=z[1]/sum;out[1]=z[2]/sum;}
 void score(Frame&f){double p[3];f15[0].score(f.ln15,p);f.raw15[0]=p[1];f.raw15[1]=p[2];for(int j=1;j<4;j++){f15[j].score(f.ln15,p);f.raw15[j+1]=1/(1+exp(-p[0]));}f15[4].score(f.ln15,p);f.raw15[5]=p[1];f.raw15[6]=p[2];f.raw15[7]=p[0];for(int j=0;j<4;j++){f16[j].score(f.ln16,p);f.raw16[2*j]=p[1];f.raw16[2*j+1]=p[2];}f04.score(f.ln04,f.raw04);f12.score(f.ln12,f.raw12);
 {using namespace specialists_original;fusion(f.raw15,ix,mu,sd,w0,b0,w1,b1,sizeof(ix)/sizeof(int),f.fusion);}
 {using namespace hybrid_original;fusion(f.raw15,ix,mu,sd,w0,b0,w1,b1,sizeof(ix)/sizeof(int),f.fusion+2);}}
 void advance(int64_t next_time){if(t<0||next_time==t)return;if(next_time<t)throw std::logic_error("source clock reversed");if(committed==t)return;committed=t;double mid=.5*(b+a)-origin;m15.push(t,mid,a-b);m16.push(t,mid,a-b);m1.push(t,mid,a-b);if(t/250==grid)return;grid=t/250;Frame f;f.ordinal=last;f.time=t;m15.feat(t,f.ln15);m16.feat(t,f.ln16);lnr1::features(obs,m1,t,prior<0?0:t-prior,f.ln04,f.ln12);prior=t;latest=f;}
public:
 explicit Source(const std::string& root){auto a=root+"/original/LN15_LN16/",b=root+"/original/LN04_LN12_R1/trained/";const char* x[]={"direct.txt","arrival.txt","direction.txt","formation.txt","barrier.txt"};const char*y[]={"rolling_control.txt","fib_grid.txt","lattice.txt","lattice_only.txt"};for(int i=0;i<5;i++)f15[i].read((a+x[i]).c_str());for(int i=0;i<4;i++)f16[i].read((a+y[i]).c_str());f04.read((b+"LN04_R1.txt").c_str());f12.read((b+"LN12_R1.txt").c_str());}
 void receive(int64_t ordinal,int64_t time,int bid,int ask){if(ordinal!=last+1||bid<=0||ask<bid||time<t)throw std::logic_error("source quote order");if(last<0)origin=.5*(bid+ask);else advance(time);obs.push({time,bid,ask});t=time;b=bid;a=ask;last=ordinal;}
 const Frame& frame(){if(latest.ordinal>=0&&scored!=latest.ordinal){score(latest);scored=latest.ordinal;}return latest;}
};
}
