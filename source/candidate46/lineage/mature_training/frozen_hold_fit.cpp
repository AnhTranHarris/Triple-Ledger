// Offline only. Actual fill's unique winner and native HFT07/09 geometry.
// All original chronological action clocks and threshold crossings, including
// adverse prefixes. No stored path rows after the current matured trade.
#include "../reciprocal/clean_geometry.hpp"
#include "../native_lifecycle/hft_forecasts.hpp"
#include "../reciprocal/inherited_r123.hpp"
#include "shadow_teacher.hpp"
#include <memory>
using namespace std;
namespace fit {
static unique_ptr<HftMarket> base;
static const Q* tape=nullptr;
static int lastfill=-1;
static unique_ptr<InheritedBank> heritage;
static vector<uint64_t> hits[3][2][2];
static void design7(const float*x,const float*g,int age,float*z){
 float u[84];int p=0;for(int i=0;i<96;i++)if(i<44||i>=56)u[p++]=tanh(x[i]);p=0;z[p++]=1;for(float v:u)z[p++]=v;for(int i=0;i<8;i++)z[p++]=u[i]*u[i];for(int i=1;i<8;i++)z[p++]=u[0]*u[i];
 float aa=float(age)/26500;z[p++]=aa;z[p++]=aa*aa;
 for(int k=0;k<5;k++)for(int i=0;i<4;i++){float v=g[5*i+k];z[p++]=k==0?tanh(v):(k==2||k==3)?tanh(log1p(v)):v;}
 for(int k:{0,1,2})for(int i=0;i<3;i++){float a=g[5*i+k],b=g[5*(i+1)+k];z[p++]=k==0?tanh(b-a):k==1?b-a:tanh(log1p(b)-log1p(a));}
 if(p!=131)throw runtime_error("H7 design");
}
static void design9(const float*x,float*z){
 float u[90];copy_n(x,90,u);u[1]/=15;u[5]/=5;u[8]/=15;u[11]/=6;for(int i=12;i<16;i++)u[i]/=5;for(int i=0;i<12;i++)for(int j:{2,3})u[16+5*i+j]=log1p(u[16+5*i+j]);for(float&v:u)v=tanh(v);
 int p=0;z[p++]=1;for(float v:u)z[p++]=v;for(int j:{0,1,2,3,4,5,6,7,8,84,85})z[p++]=u[j]*u[j];for(int j:{1,4,5,6,7,26,31,41,56,61,66,71,84,85})z[p++]=u[0]*u[j];for(int j:{26,31,41,56})z[p++]=u[j]*u[j+1];if(p!=120)throw runtime_error("H9 design");
}
static int bucket(int age){return age<4000?age/250:16+(age-4000)/500;}
static int lb(const Q*q,int l,int r,int64_t t){return int(lower_bound(q+l,q+r,t,[](Q z,int64_t v){return z.t<v;})-q);}
static float dollars(int c){return clamp(c*.01f,-20.f,40.f);}
}
extern "C" int tl_heritage_open(const char*p){try{fit::heritage=make_unique<InheritedBank>(p);for(int g=0;g<3;g++)for(int s=0;s<2;s++)for(int a=0;a<2;a++)fit::hits[g][s][a].assign(fit::heritage->m[g][s][a].leaves.size(),0);return 1;}catch(...){return 0;}}
extern "C" int tl_heritage_fit(const float*x,const float*label){
 try{for(int g=0;g<3;g++)for(int s=0;s<2;s++)for(int a=0;a<2;a++){
 auto&b=fit::heritage->m[g][s][a];float target=g<2?(a?label[8*s]:float(label[8*s]>0)):(a?label[8*s+7]:label[8*s]);
 if(b.logistic)target=label[8*s]>0;
 double error=clamp(double(target)-b.predict(x),-20.,20.);
 for(int node:b.roots){while(node>=0)node=b.advance(node,x);int i=-node-1;auto&n=fit::hits[g][s][a][i];++n;
 // Direct terminal-leaf calibration, original tree routes retained.
 b.leaves[i]+=(b.logistic?.16:.10)*error/(b.roots.size()*sqrt(1.+n/30.));}
 }return 1;}catch(...){return 0;}}
extern "C" int tl_heritage_leaves(int g,int s,int a,double*out,int cap){if(!fit::heritage||g<0||g>=3||s<0||s>1||a<0||a>1)return -1;auto&v=fit::heritage->m[g][s][a].leaves;if(out&&cap>=int(v.size()))copy(v.begin(),v.end(),out);return int(v.size());}
extern "C" int tl_native_path_events(const Q*q,int f,int r,int s,float*x7,float*y7,float*x9,float*y9,int*group,int cap,int*ord,bool all){
 using namespace fit;
 try{
 if(!q||f<1||r<=f||r-f>=1200||s<0||s>1||f<=lastfill)return -2;
 if(!base){tape=q;base=make_unique<HftMarket>(q);}if(tape!=q)return -3;
 while(base->j<f)base->advance(base->j+1);lastfill=f;
 HftMarket market=*base;hftgeom::Path path;path.init(q,f,s);
 const int64_t origin=q[f].t,end=origin+30000,earliest=origin+10000;
 const int first=lb(q,f+1,r,earliest);
 if(first>=r)return 0;
 // Immediate execution must be a later, received physical quote and legal
 // age. Three latency arms remain independent instead of replacing them
 // with a future-known best fill.
 auto fills=[&](int j,int64_t due,int out[3]){
  for(int l=0;l<3;l++)out[l]=lb(q,max(j+1,first),r,max(earliest,due)+array<int,3>{0,250,1000}[l]);
 };
 const int cnt=r-f;
 array<int,1200> cash{},sf{},bestidx{},robust{};
 for(int j=f;j<r;j++)cash[j-f]=hftgeom::cash(q,f,j,s);
 int best=INT32_MIN,bi=-1;
 for(int j=r-1;j>=f;--j){if(j>=first&&cash[j-f]>=best){best=cash[j-f];bi=j;}sf[j-f]=best;bestidx[j-f]=bi;}
 for(int j=f;j<r;j++){int zz[3];fills(j,q[j].t,zz);robust[j-f]=zz[2]<r?min({cash[zz[0]-f],cash[zz[1]-f],cash[zz[2]-f]}):INT32_MIN;}
 int rows=0;
 for(int j=f+1;j<r-1;j++){
  market.advance(j);path.receive(j);
  int age=q[j].t-origin,prevAge=q[j-1].t-origin,mark=cash[j-f],prev=cash[j-f-1];
  bool anchor=j==f+1||bucket(age)!=bucket(prevAge);for(int a:{0,100,200,215,300,315,500,700,1000})anchor|=(mark>=a&&prev<a)||(mark<a&&prev>=a);
  if(!anchor&&!all)continue;
  if(rows>=cap)return -4;if(ord)ord[rows]=j;
  float frame[96],g[20],n[90];path.emit(frame);market.seven(s,g);market.nine(f,s,path,n);
  design7(frame,g,age,x7+131*rows);design9(n,x9+120*rows);group[rows]=2*s+(mark>0);
  float*o=y7+640*rows;fill_n(o,640,0.f);
  float*p=y9+110*rows;fill_n(p,110,0.f);
  // Per native H7 action: first crossing, three independent terminal fills,
  // robust cash, hit, observation, coverage, shortfall and persistence.
  int imm[3];fills(j,q[j].t,imm);int iv=imm[2]<r?min({cash[imm[0]-f],cash[imm[1]-f],cash[imm[2]-f]}):cash[imm[0]-f];
  int firstcross[5][2];for(auto&v:firstcross)for(int&u:v)u=-1;
  constexpr int tar[5]={0,100,200,300,500},hz[7]={250,500,1000,2000,5000,10000,30000};
  for(int u=j;u<r-1;u++)for(int k=0;k<5;k++)for(int c=0;c<2;c++)if(firstcross[k][c]<0&&cash[u-f]>=tar[k]+15*c)firstcross[k][c]=u;
  for(int a=0;a<71;a++){int k=a?(a-1)/14:0,c=a?((a-1)/7)%2:0,h=a?(a-1)%7:0;
   // The 10s floor and 30s absolute deadline override the original
   // 26.5s synthetic label cutoff. Timers leave time for latency, no
   // fabricated execution if the final quote cannot be reached.
   int64_t due=a?min(end-1000,q[j].t+hz[h]):q[j].t;
   int u=a?firstcross[k][c]:j;bool cross=a&&u>=0&&q[u].t<due;int z[3];fills(cross?u:j,cross?q[u].t:due,z);
   int worst=INT32_MAX;bool hit=a&&cross,known=true;
   for(int l=0;l<3;l++){bool ok=z[l]<r;known&=ok;int v=ok?cash[z[l]-f]:0;hit&=ok&&v>=tar[k];if(ok)worst=min(worst,v);o[71+355+a*3+l]=a&&cross&&ok&&v>=tar[k];}
   if(worst==INT32_MAX)worst=iv;
   o[a]=hit;o[71+a*5]=dollars(worst);o[71+a*5+1]=hit;o[71+a*5+2]=cross;o[71+a*5+3]=known;o[71+a*5+4]=max(0.f,dollars(iv-worst));
  }
  // Reference is the absolute next-executable winner peak after this
  // conditional state, never the actual wrong-side exit.
  o[639]=dollars(sf[j+1-f]);o[71]=dollars(cash[imm[0]-f]-mark);
  // HFT09 absolute peak, short horizon peaks, time, adverse depth and
  // high-profit tiers. Its robust contracts remain separately executable.
  int nextbest=sf[j+1-f],bj=bestidx[j+1-f],low=INT32_MAX,rb=INT32_MIN,hp[4]={INT32_MIN,INT32_MIN,INT32_MIN,INT32_MIN};
  int first5=-1,first7=-1,firstplus=-1,lastplus=-1;constexpr int hz9[4]={500,2000,5000,10000};
  for(int u=j;u<r-1;u++){
   int v=robust[u-f],dt=q[u].t-q[j].t;low=min(low,cash[u-f]);if(v==INT32_MIN)continue;rb=max(rb,v);
   for(int h=0;h<4;h++)if(dt<=hz9[h])hp[h]=max(hp[h],v);
   if(v>=500&&first5<0)first5=dt;if(v>=700&&first7<0)first7=dt;if(v>=mark+50){if(firstplus<0)firstplus=dt;lastplus=dt;}
  }
  if(rb==INT32_MIN)rb=iv;
  float dt=float(q[bj].t-q[j].t)/1000;
  p[0]=max(0.f,dollars(nextbest));p[1]=max(0.f,dt)/30;p[2]=nextbest>=300;p[3]=nextbest>=500;p[4]=nextbest>=700;p[5]=nextbest>=500&&dt<=5;p[6]=nextbest>=500&&dt<=10;p[7]=dollars(rb);p[8]=rb>=500;p[9]=rb>=700;
  float*y=p+10;y[0]=dollars(nextbest);y[1]=dt;y[2]=dollars(low);for(int h=0;h<4;h++)y[3+h]=dollars(hp[h]==INT32_MIN?iv:hp[h]);
  for(int h=0;h<5;h++)y[7+h]=nextbest>=array<int,5>{200,300,500,700,1000}[h];
  y[12]=first5>=0&&first5<=2000;y[13]=first5>=0&&first5<=5000;y[14]=first5>=0&&first5<=10000;y[15]=firstplus>=0;y[16]=max(0,lastplus)/1000.f;y[17]=first7>=0;
  float*a=p+28;
  for(int ac=0;ac<13;ac++){
   int64_t due=ac==0?q[j].t:ac<=4?min(end-1000,q[j].t+hz9[ac-1]):end-1000;int req=j;
   if(ac>=5){int target=array<int,4>{300,500,700,1000}[(ac-5)/2],cushion=clamp((q[j].a-q[j].b)/2,5,30),floor=mark-max(45,mark/4);
    for(int u=j+1;u<r-1&&q[u].t<due;u++)if(cash[u-f]>=target+cushion||((ac-5)%2&&cash[u-f]<=floor)){req=u;due=q[u].t;break;}}
   int z[3];fills(req,due,z);int worst=INT32_MAX,total=0,nvalid=0;for(int l=0;l<3;l++)if(z[l]<r){int v=cash[z[l]-f];worst=min(worst,v);total+=v;nvalid++;}
   if(!nvalid)worst=iv;
   a[6*ac]=dollars(worst);a[6*ac+1]=nvalid?total*.01f/nvalid:dollars(iv);a[6*ac+2]=nvalid==3&&worst>=500;a[6*ac+3]=nvalid==3&&worst>=700;a[6*ac+4]=min(0.f,dollars(worst-iv));a[6*ac+5]=nvalid==3;
  }
  a[0]=dollars(cash[imm[0]-f]-mark);
  p[106]=max(5.f,dollars(nextbest));p[107]=dt;p[108]=y[16];p[109]=nextbest>=500;
  rows++;
 }
 return rows;
 }catch(const std::exception&e){fprintf(stderr,"native path: %s\n",e.what());return -1;}
}

extern "C" int tl_native_label(const Q*q,int n,int f,int r,int32_t*out){
 auto z=shadow20::at_maturity(reinterpret_cast<const shadow20::Quote*>(q),n,f,r);
 out[0]=z.status;out[1]=z.fill;out[2]=z.ready;out[3]=z.best[0];out[4]=z.exit[0];out[5]=z.best[1];out[6]=z.exit[1];out[7]=z.preferred();out[8]=z.grade_side();return 1;
}

extern "C" int tl_native_path(const Q*q,int f,int r,int s,float*x7,float*y7,float*x9,float*y9,int*group,int cap){return tl_native_path_events(q,f,r,s,x7,y7,x9,y9,group,cap,nullptr,false);}
extern "C" void tl_native_fit_reset(){fit::base.reset();fit::tape=nullptr;fit::lastfill=-1;}
