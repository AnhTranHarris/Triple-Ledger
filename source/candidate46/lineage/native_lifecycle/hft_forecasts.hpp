#include "../native_frontier_owner/ring.hpp"
// External research witness only; no operational path retention.
namespace hold_witness {
 inline thread_local int fill=-1,quote=-1,side=-1;
 struct Scope {int f,j,s;Scope(bool actual,int F,int J,int S):f(fill),j(quote),s(side){fill=F;quote=J;side=S;}~Scope(){fill=f;quote=j;side=s;}};
 inline FILE*stream(){static FILE*file=[](){const char*path=getenv("TL_STOP_CAPTURE");return path?fopen(path,"ab"):nullptr;}();return file;}
 template<int D> inline void record(const float*z,const float*a,const float*extra,float margin){
  if(fill<0)return;FILE*file=stream();
  if(!file){if(getenv("TL_WF_TRACE")){fprintf(stderr,"WF_DESIGN %d %d %d %d",fill,quote,side,D);for(int k=0;k<D-3;++k)fprintf(stderr," %.9g",z[k]);for(int k=0;k<3;++k)fprintf(stderr," %.9g",a[k]);for(int k=0;k<65;++k)fprintf(stderr," %.9g",extra?extra[k]:0.f);fprintf(stderr," %.9g\n",margin);}return;}const int32_t head[]={fill,quote,side,D};fwrite(head,sizeof(head),1,file);fwrite(z,sizeof(float),D-3,file);fwrite(a,sizeof(float),3,file);float zero[65]{};fwrite(extra?extra:zero,sizeof(float),65,file);fwrite(&margin,4,1,file);
 }
}

#pragma once
#include "hft_path.hpp"
#include "buy_temporal_value.hpp"
// Original frozen HFT07 and HFT09 reference models, separate output heads.
// Native event packet reuses the original HFT07 design row for all 71
// contracts and its three persistence-latency heads. No generic score.
struct HftMenu{
 int count=0,trend=0;int8_t fixed[4]{},action[70]{};float pred[210]{};
 float score9[13]{},pred9[13]{};uint8_t mask9[13]{};float native_ref=0,native_immediate=0,native_continuation=0,native_anchor=0,native_stop=0,native_stop_ready=0;
};
struct HftBank{
 vector<float> teacher,co,ref,tab,persist,ptab,tc,peak,action,tail;
 int month=0;static constexpr int SD7=159,SD9=133,SH=64,SC=8;vector<float> stop7,stop9,settle7,settle9;bool stop_owner=false,settle_owner=false;
 HftBank(const string&file){ifstream f(file,ios::binary);int a[2];f.read((char*)a,sizeof a);if(!f||a[0]!=0x48465437)throw runtime_error("HFT bank");month=a[1];
  auto r=[&](vector<float>&v,size_t n){v.resize(n);if(!f.read((char*)v.data(),n*4))throw runtime_error("HFT bank width");};
  r(teacher,4*131*71);r(co,4*156*71*5);r(ref,4*156);r(tab,4*71*5);r(persist,4*156*71*3);r(ptab,4*71*3*5);r(tc,2*120*10);r(peak,2*130*18);r(action,2*13*130*6);r(tail,2*130*3);if(f.peek()!=EOF){uint32_t tag=0;f.read((char*)&tag,4);if(!f||tag!=0x53544f50)throw runtime_error("HFT stopping bank");r(stop7,2*(SD7*SH+SH+1));r(stop9,2*(SD9*SH+SH+1));stop_owner=true;
   if(f.peek()!=EOF){uint32_t tag2=0,n=0;f.read((char*)&tag2,4);f.read((char*)&n,4);if(!f||tag2!=0x53484c44||n!=SC)throw runtime_error("HFT settlement stop bank");r(settle7,2*SC*(SH+1));r(settle9,2*SC*(SH+1));for(float v:settle7)if(!std::isfinite(v))throw runtime_error("settle7 finite");for(float v:settle9)if(!std::isfinite(v))throw runtime_error("settle9 finite");if(f.peek()!=EOF)throw runtime_error("HFT bank trailing bytes");settle_owner=true;}}
 }
 void settlement_weights(int side,const float*c,float*e7,float*e9)const{
  fill_n(e7,SH+1,0.f);fill_n(e9,SH+1,0.f);
  if(!settle_owner||!c)return;
  const float*a=settle7.data()+side*SC*(SH+1),*b=settle9.data()+side*SC*(SH+1);
  for(int j=0;j<SC;++j)for(int k=0;k<=SH;++k){e7[k]+=c[j]*a[j*(SH+1)+k];e9[k]+=c[j]*b[j*(SH+1)+k];}
 }
 static void dot(const float*x,const float*w,int n,int k,float*y){fill_n(y,k,0.f);for(int i=0;i<n;i++){float a=x[i];for(int j=0;j<k;j++)y[j]+=a*w[i*k+j];}}
 static float cp(float v){return clamp(v,0.f,1.f);}
 static int sg(float v){return (v>0)-(v<0);}
 static int bin(float v){return min(4,int(cp(v)*5));}
 template<int D> static float stop_margin(const float*z,float mark,float anchor,const vector<float>&w,int s,const float*extra=nullptr,tl_temporal_buy::Value*value=nullptr,int age=-1,int head=-1){
  float h[SH]{};const float*p=w.data()+s*(D*SH+SH+1);
  anchor=std::isfinite(anchor)&&anchor>0?anchor:0.f;
  const float a[3]={tanh(anchor*.25f),tanh((mark-anchor)*.5f),clamp(mark/std::max(.25f,anchor),-2.f,2.f)*.5f};
  for(int i=0;i<D;++i){float v=i<D-3?z[i]:a[i-(D-3)];for(int k=0;k<SH;++k)h[k]+=v*p[i*SH+k];}
  float v=p[D*SH+SH]+(extra?extra[SH]:0.f);
  if(s==0&&value&&age>=10000&&age<28000){float u[SH],settlement=extra?extra[SH]:0.f;for(int k=0;k<SH;++k){u[k]=tanh(h[k]);v+=u[k]*(p[D*SH+k]+(extra?extra[k]:0.f));if(extra)settlement+=u[k]*extra[k];}*value=tl_temporal_buy::read(u,v,settlement,age,head);}
  else{if(value)*value={};for(int k=0;k<SH;++k)v+=tanh(h[k])*(p[D*SH+k]+(extra?extra[k]:0.f));}
  hold_witness::record<D>(z,a,extra,v);return v;
 }
 void seven(const float*x,const float*g,int side,int age,HftMenu&m,float anchor=0,const float*extra=nullptr,tl_temporal_buy::Value*value=nullptr)const{
  float z[156]{},u[84];int p=0;for(int i=0;i<96;i++)if(i<44||i>=56)u[p++]=tanh(x[i]);p=0;z[p++]=1;for(float v:u)z[p++]=v;for(int i=0;i<8;i++)z[p++]=u[i]*u[i];for(int i=1;i<8;i++)z[p++]=u[0]*u[i];
  float aa=float(age)/26500;z[p++]=aa;z[p++]=aa*aa;
  for(int k=0;k<5;k++)for(int i=0;i<4;i++){float v=g[5*i+k];z[p++]=k==0?tanh(v):(k==2||k==3)?tanh(log1p(v)):v;}
  for(int k:{0,1,2})for(int i=0;i<3;i++){float a=g[5*i+k],b=g[5*(i+1)+k];z[p++]=k==0?tanh(b-a):k==1?b-a:tanh(log1p(b)-log1p(a));}
  if(p!=131)throw runtime_error("HFT07 design");int group=2*side+(x[0]>0);float t[71];dot(z,teacher.data()+group*131*71,131,71,t);
  for(int k=0;k<5;k++)for(int h:{1,3,4,5,6})z[p++]=cp(t[1+k*14+h]);
  if(stop_owner){m.native_stop=stop_margin<SD7>(z,x[0],anchor,stop7,side,extra,value,age,0);m.native_stop_ready=1;}
  float out[71][5],ps[71][3],rr;dot(z,co.data()+group*156*71*5,156,71*5,&out[0][0]);dot(z,ref.data()+group*156,156,1,&rr);dot(z,persist.data()+group*156*71*3,156,71*3,&ps[0][0]);
  out[0][0]+=x[0];
  for(int a=0;a<71;a++){for(int k=1;k<=3;k++)out[a][k]=cp(out[a][k]);for(int k=0;k<3;k++)ps[a][k]=a?ptab[(((group*71+a)*3+k)*5)+bin(ps[a][k])]:0;out[a][1]=tab[(group*71+a)*5+bin(out[a][1])];}
  for(int a=1;a<71;a++)if((a-1)%7){for(int k:{1,2})out[a][k]=max(out[a][k],out[a-1][k]);for(int k=0;k<3;k++)ps[a][k]=max(ps[a][k],ps[a-1][k]);}
  for(int a=0;a<71;a++)out[a][1]=ps[a][0]*.45f+ps[a][1]*.35f+ps[a][2]*.20f; // calibrated latency, replaces first probability as original.
  constexpr int targets[]={0,100,200,300,500},hz[]={250,500,1000,2000,5000,10000,30000},prev[]={0,200,300,500};
  float best[4]={-1e10,-1e10,-1e10,-1e10};int mark=lround(x[0]*100);m.native_ref=rr;m.native_immediate=out[0][0];m.native_continuation=out[0][0];m.trend=sg(x[24])*3+sg(x[36]);
  for(int a=1;a<71;a++){int target=targets[(a-1)/14],h=hz[(a-1)%7];float gain=out[a][0]-out[0][0],risk=.10f*max(0.f,out[a][4]),s0=gain-risk-.15f*max(0.f,rr-out[a][0]),s1=gain-risk-.10f*max(0.f,rr-out[a][0]),pr=out[a][1];
   bool ok=target>=200&&target>mark+10&&target>=min(500,int(lround(.87f*max(0.f,rr)*100)))&&out[a][3]>=.94&&age<29000&&min(h,29000-age)>=250;
   if(out[a][3]>=.94)m.native_continuation=max(m.native_continuation,out[a][0]);
   if(!ok)continue;
   if(max(s0,s1)+.35001f>=.30f){int k=m.count++;m.action[k]=a;m.pred[3*k]=s0;m.pred[3*k+1]=s1;m.pred[3*k+2]=pr;}
   if(pr>=.35)for(int k=0;k<4;k++){float score=k?s1:s0;if(target>prev[k]&&score>=.30&&score>best[k]){best[k]=score;m.fixed[k]=a;}}
  }
  // SELL HFT07 remaining executable opportunity: recalibrate its original
  // native reference to the legal next-quote teacher horizon. Its action
  // contract grid and native stop projection retain their original roles.
  if(side==1&&age>=10000&&age<28000){
   static constexpr float k[8]={4.670431854e-02f,3.180700032e-01f,-8.697277931e-01f,-5.631474383e-02f,1.683933488e-01f,-9.924506545e-02f,-3.161954454e-04f,-6.119651160e-03f};
   const float mark=x[0],remaining=(28000-age)/18000.f;
   const float d[8]={1.f,remaining,m.native_ref-mark,m.native_continuation-mark,z[102],z[103],z[104],z[105]};
   float adj=0.f;for(int i=0;i<8;++i)adj+=k[i]*d[i];
   if(std::isfinite(adj))m.native_ref+=adj;
  }
 }
 void nine(const float*x,int side,HftMenu&m,float anchor=0,const float*extra=nullptr,float*timed=nullptr,int age_ms=-1,tl_temporal_buy::Value*value=nullptr)const{
  float u[90],z[130];copy_n(x,90,u);u[1]/=15;u[5]/=5;u[8]/=15;u[11]/=6;for(int i=12;i<16;i++)u[i]/=5;for(int i=0;i<12;i++)for(int j:{2,3})u[16+5*i+j]=log1p(u[16+5*i+j]);for(float&v:u)v=tanh(v);
  int p=0;z[p++]=1;for(float v:u)z[p++]=v;for(int j:{0,1,2,3,4,5,6,7,8,84,85})z[p++]=u[j]*u[j];for(int j:{1,4,5,6,7,26,31,41,56,61,66,71,84,85})z[p++]=u[0]*u[j];for(int j:{26,31,41,56})z[p++]=u[j]*u[j+1];if(p!=120)throw runtime_error("HFT09 basis");
  float t[10];dot(z,tc.data()+side*120*10,120,10,t);for(int i=0;i<10;i++)z[p++]=(i==0||i==7)?clamp(t[i],-20.f,20.f)/10:cp(t[i]);
  if(stop_owner){m.native_stop=stop_margin<SD9>(z,x[0],anchor,stop9,side,extra,value,age_ms,1);m.native_stop_ready=1;}
  float y[18],a[13][6],tl[3];dot(z,peak.data()+side*130*18,130,18,y);dot(z,tail.data()+side*130*3,130,3,tl);for(int i=0;i<13;i++)dot(z,action.data()+((side*13+i)*130)*6,130,6,a[i]);
  // Existing HFT09 horizon peaks and predicted time-to-peak: publish
  // their already-computed causal values to the shared current-quote memo.
  // Do not promote a horizon whose full latency arm would exceed the
  // inherited 28-second request frontier.
  if(timed){timed[0]=y[1];timed[1]=-std::numeric_limits<float>::infinity();
   constexpr int delay[]={500,2000,5000,10000};
   if(side==0&&age_ms>=10000&&age_ms<28000){
    // Existing BUY HFT09 timing readout, fitted to the remaining legal
    // executable-request interval using earlier actual trade paths only.
    // Reuse the existing 130-coordinate native basis; no new market history.
    static constexpr float timing[131]={5.190173747e-01f,2.795652539e-02f,-5.231217028e-02f,3.234815527e-04f,-8.058102180e-02f,-1.097621945e-02f,-1.780535031e-03f,5.249061362e-03f,1.801554382e-02f,2.228922683e-02f,-2.396305755e-02f,0.000000000e+00f,-2.595208488e-02f,-6.791529783e-03f,-3.500472521e-02f,5.945496888e-02f,-5.032501897e-02f,-3.282247132e-04f,-1.452419140e-02f,-2.021083170e-03f,-1.991291796e-03f,-1.385646831e-02f,1.537277500e-03f,2.489173865e-03f,-6.609580832e-03f,-6.619220053e-03f,-7.081174522e-03f,-2.355421066e-03f,-7.089936190e-03f,1.213892099e-04f,4.884379355e-04f,2.937428332e-02f,-1.427767819e-02f,2.528871920e-04f,6.492916454e-04f,-4.658183672e-05f,1.272098035e-02f,-5.786034945e-03f,-1.467659853e-03f,-6.090676187e-03f,-5.370930313e-03f,6.694874564e-04f,4.062547116e-03f,-1.537646392e-02f,1.874760474e-03f,-3.232478257e-03f,3.489926810e-02f,-7.746496896e-03f,1.920376633e-03f,-7.199758521e-03f,-1.822857860e-02f,8.794568120e-03f,-7.722573711e-03f,4.854307419e-03f,-1.275864281e-02f,-1.926164919e-02f,1.562460848e-03f,1.203031519e-02f,-6.708083622e-03f,-2.150241303e-02f,-8.860115730e-03f,6.886529566e-03f,-1.292763141e-02f,1.024065485e-02f,-3.515885406e-03f,1.585579304e-02f,6.033273071e-04f,-1.435335865e-02f,5.118268666e-02f,-5.028745528e-02f,-6.490772090e-02f,-3.334469260e-02f,1.806617200e-02f,-6.887076000e-05f,-2.874741469e-02f,1.162327656e-02f,9.768073302e-02f,3.793169349e-03f,2.932230273e-03f,-6.815189281e-04f,1.997874506e-02f,1.460249697e-02f,-1.298661078e-02f,-2.873983843e-03f,-3.547740309e-02f,7.432366556e-03f,6.159318627e-03f,-1.304416759e-02f,-1.326813720e-02f,4.264615301e-02f,3.938201588e-03f,-5.885305309e-02f,-9.808333290e-02f,-1.915252551e-02f,7.548673959e-02f,1.784260804e-02f,2.403813635e-02f,-1.559517047e-03f,1.623301781e-02f,1.254788713e-02f,-5.632317072e-04f,-2.077443801e-03f,2.924862566e-02f,1.447466282e-04f,7.893537926e-03f,-4.079937161e-03f,2.442197242e-02f,-9.700519853e-03f,-1.363249774e-02f,-1.337923178e-02f,3.731308799e-02f,3.175425727e-02f,-2.443671549e-02f,2.199156648e-02f,-9.412291055e-03f,-1.851322186e-02f,-8.132007599e-03f,-9.006480033e-03f,-1.480629886e-02f,-3.706464742e-02f,2.787582338e-02f,1.728671051e-02f,5.242026752e-02f,-7.718190684e-03f,-8.370391263e-03f,-1.343892615e-02f,-1.423487389e-02f,2.921049900e-02f,-8.836280885e-03f,-7.783681292e-03f,7.825245378e-03f};
    const float remaining=(28000-age_ms)*.001f;
    float fraction=timing[130]*std::clamp(y[1]/std::max(.25f,remaining),-2.f,2.f);
    for(int k=0;k<130;k++)fraction+=timing[k]*z[k];
    if(std::isfinite(fraction))timed[0]=remaining*std::clamp(fraction,0.f,1.f);
    // The selected profit continuation must cover the same interval as
    // the forecast time, including the original 1-second latency arm.
    // A global forecast may support a time beyond the 10s menu only if
    // the request itself remains feasible; HFT07 still corroborates it.
    if(std::isfinite(timed[0])&&timed[0]>=0.f&&age_ms+1000.f+1000.f*timed[0]<=28000.f){
     const float wait=timed[0]*1000.f;
     for(int k=0;k<4;k++)if(wait<=delay[k]&&age_ms+delay[k]+1000<=28000&&std::isfinite(y[3+k])){timed[1]=y[3+k];break;}
     if(wait>10000.f&&std::isfinite(y[0]))timed[1]=y[0];
    }
   }else if(side==0&&age_ms>=0)for(int k=0;k<4;k++)if(age_ms+delay[k]+1000<=28000&&std::isfinite(y[3+k]))timed[1]=std::max(timed[1],y[3+k]);
  }
  a[0][0]+=x[0];
  for(int i=7;i<16;i++)y[i]=cp(y[i]);for(int i=8;i<12;i++)y[i]=min(y[i],y[i-1]);for(int i=13;i<15;i++)y[i]=max(y[i],y[i-1]);for(int i=12;i<15;i++)y[i]=min(y[i],y[9]);
  constexpr int target[]={0,0,0,0,0,300,300,500,500,700,700,1000,1000};
  // A missing positive selected-side Max Profit objective is not an
  // authorization to chase an unbounded future peak. HFT09's existing
  // executable adverse quantile and adaptive liquidation scale identify
  // a fragile profitable recovery following an adverse excursion.
  // A normal positive objective and profitable trends remain untouched.
  if(side==1&&value&&age_ms>=10000&&age_ms<28000&&anchor<=0.f){
   const float mark=x[0],hi=x[2],low=x[3],adaptive=x[84],adverse=x[88];
   if(std::isfinite(mark)&&std::isfinite(hi)&&std::isfinite(low)&&std::isfinite(adaptive)&&std::isfinite(adverse)&&mark>0.f&&adaptive>0.f&&adverse>0.f&&mark>=adverse&&mark<=adaptive&&hi<=adaptive&&-low>adaptive)
    *value={mark,adverse,true};
  }
  m.native_ref=y[0];m.native_immediate=a[0][0];m.native_continuation=a[0][0];for(int i=0;i<13;i++){for(int j:{2,3,5})a[i][j]=cp(a[i][j]);m.score9[i]=a[i][0]-a[0][0]+.5f*(a[i][2]-a[0][2])+.12f*a[i][4]+.20f*y[9]*max(0.f,tl[0]-5)*(target[i]>=500);m.pred9[i]=a[i][0];if(a[i][5]>=.94)m.native_continuation=max(m.native_continuation,a[i][0]);m.mask9[i]=i>0&&a[i][5]>=.94&&x[0]>=1&&(target[i]==0||target[i]>x[0]*100+10)&&y[9]>=.15;}
  // SELL HFT09 execution cash and peak reference recalibrated separately
  // from HFT07. Existing 130-coordinate native geometry is reused.
  // Preserve original execution forecast and adverse allowance in the
  // current-quote memo; never retain historical student/teacher rows.
  if(side==1&&age_ms>=10000&&age_ms<28000){
   static constexpr float ki[8]={1.511185413e-01f,-8.831809548e-02f,-2.109327332e-01f,5.163712211e-03f,-3.731530521e-04f,0.000000000e+00f,-1.368161617e-02f,-1.883263362e-02f}, kp[8]={-2.186453633e-02f,1.853155871e-01f,-7.092223195e-01f,-2.127141620e-02f,1.113825836e-01f,-5.864267359e-02f,-4.572319773e-02f,-1.801602269e-02f};
   const float mark=x[0],remaining=(28000-age_ms)/18000.f;
   const float di[8]={1.f,remaining,m.native_immediate-mark,z[7],z[8],z[17],z[22],z[27]};
   const float dp[8]={1.f,remaining,m.native_ref-mark,m.native_continuation-mark,z[57],z[62],z[67],z[72]};
   float ai=0.f,ap=0.f;for(int i=0;i<8;++i){ai+=ki[i]*di[i];ap+=kp[i]*dp[i];}
   if(timed){timed[0]=m.native_immediate;timed[1]=x[88];}
   if(std::isfinite(ai))m.native_immediate+=ai;
   if(std::isfinite(ap))m.native_ref+=ap;
  }
 }
};
// Shared rolling market-prefix values. 180s is inherited *market* geometry,
// not a ledger evidence window. Retain tick counts and true gap boundary.
struct HftMarket{
 const Q*q;struct Sum{double travel,sq;};tl_frontier::Ring<Sum> prefix;int first=0,j=-1,gap=0;double tr=0,sq=0;
 HftMarket(const Q*p):q(p){}
 void advance(int at){if(at!=j+1)throw runtime_error("HFT market clock");j=at;if(j){double d=.005*(double(q[j].b)+q[j].a)-.005*(double(q[j-1].b)+q[j-1].a);tr+=abs(d);sq+=d*d;if(q[j].t-q[j-1].t>2000)gap=j;}prefix.push_back({tr,sq});while(first+32<j&&q[first].t<q[j].t-180000){prefix.pop_front();++first;}}
 int lower(int w)const{return max(gap,int(lower_bound(q+first,q+j+1,q[j].t-w,[](Q z,int64_t t){return z.t<t;})-q));}
 double travel(int l)const{if(l<first)throw runtime_error("HFT expired sensor");return tr-prefix[l-first].travel;}
 void geom(int side,int w,float*g)const{int l=lower(w);double d=(side?-1:1)*.005*(double(q[j].b)+q[j].a-q[l].b-q[l].a),p=travel(l),v=sq-prefix[l-first].sq;g[0]=d;g[1]=d/max(.01,p);g[2]=p;g[3]=sqrt(max(0.,v));g[4]=double(q[j].t-q[l].t)/w;}
 void seven(int side,float*g)const{int k=0;for(int w:{7000,14000,45000,180000}){geom(side,w,g+5*k);++k;}}
 void nine(int f,int s,const hftgeom::Path&path,float*x)const{
  int mark=hftgeom::cash(q,f,j,s),age=q[j].t-q[f].t,peak=path.hi,low=path.lo;const auto&firsthit=path.firsthit;int64_t pt=peak==mark?q[j].t:path.ht;constexpr int tiers[]={100,200,300,500,700,1000,1500};int next=0;while(next<6&&tiers[next]<max(200,mark+15))next++;
  x[0]=mark/100.;x[1]=age/1000.;x[2]=peak/100.;x[3]=low/100.;x[4]=(peak-mark)/100.;x[5]=(q[j].t-pt)/1000.;x[6]=(q[j].a-q[j].b)/100.;x[7]=(q[j].t-q[j-1].t)/1000.;x[8]=(j-f)/(1.+age/1000.);x[9]=double(q[j].t%86400000)/86400000.;x[10]=s;x[11]=next;for(int k=0;k<4;k++)x[12+k]=firsthit[k]<0?-1:(q[j].t-q[firsthit[k]].t)/1000.;
  int k=0;for(int w:{50,100,250,500,750,1000,2000,3000,7000,14000,45000,180000}){geom(s,w,x+16+5*k);++k;}
  k=0;for(int t:{2,5,13,32}){int l=max(gap,j-t+1);double d=(s?-1:1)*.005*(double(q[j].b)+q[j].a-q[l].b-q[l].a);x[76+2*k]=d;x[77+2*k]=d/max(.01,travel(l));++k;}
  int spread=q[j].a-q[j].b;int adaptive=clamp(int(lround(8+.3*spread+60*x[34]+8*x[7])),5,60),retreat=clamp(int(lround(25+100*x[44])),30,120);x[84]=adaptive/100.;x[85]=retreat/100.;x[86]=x[26]-x[41];x[87]=x[57]-x[62];
  int losses[128],nl=0;for(int w:{7000,14000,45000,180000}){int l=lower(w);for(int n=0;n<16;n++){int u=l+(j-l)*n/16;for(int dur:{250,1000}){int v=hftgeom::lower(q,u,j+1,q[u].t+dur);if(v<=j&&q[v].t-q[u].t<=dur+1000){int dv=s?q[v].a-q[u].a:q[u].b-q[v].b;losses[nl++]=max(0,dv);}}}}int qt=15;if(nl){int k=(nl-1)*4/5;nth_element(losses,losses+k,losses+nl);qt=clamp(losses[k],5,80);}x[88]=qt/100.;x[89]=nl/128.;

 }
};
