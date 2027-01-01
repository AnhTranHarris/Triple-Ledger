#include "shadow_teacher.hpp"
#include "../production_owner/winner_path.hpp"
#include "../production_owner/motif.hpp"
extern "C" int tl_entry_keys(const float*c,int g,int src,int*out){auto a=peak10::entry_keys(c,g,src);std::copy(a.begin(),a.end(),out);return a.size();}
extern "C" int tl_path_keys(const float*x,int n,int*out){for(int j=0;j<n;j++){auto a=peak10::path_keys(x+j*mpwinner::PN);std::copy(a.begin(),a.end(),out+j*peak10::PK);}return n;}
extern "C" int tl_winner_case(const shadow20::Quote*q,int n,int f,int r,int32_t*out,float*features,int32_t*target,int capacity,const float*context){
 using namespace shadow20;
 if(!out||!features||!target||capacity<cap)return -1;
 try{
  auto z=at_maturity(q,n,f,r);out[0]=z.status;out[1]=z.fill;out[2]=z.ready;out[3]=z.best[0];out[4]=z.exit[0];out[5]=z.best[1];out[6]=z.exit[1];out[7]=z.preferred();out[8]=z.grade_side();
  int s=z.preferred();if(s<0)return 0;
  // Work backwards from the terminal window through every feasible received
  // quote, including the section AFTER the unique absolute winning peak.
  // Compute suffix best one time; not one full scan per path row.
  std::array<int,cap> suffix{};int best=absent;
  for(int j=r-1;j>f;--j){if(q[j].t-q[f].t>=lower_ms)best=std::max(best,mark(q[f],q[j],s));suffix[j-f]=best;}
  mpwinner::Path p;p.start(q[f],s);p.context(context);int rows=0;
  for(int j=f;j+1<r;j++){
   if(j>f)p.receive(q[j]);auto x=p.basis();std::copy(x.begin(),x.end(),features+rows*mpwinner::PN);
   int immediate=mark(q[f],q[j+1],s),age=int(q[j].t-q[f].t);int late=(j+2<r)?suffix[j+2-f]:absent;
   bool eligible=q[j+1].t-q[f].t>=lower_ms;
   int later=late==absent?immediate:late;
   int edge=later-immediate;bool exit=eligible&&(late==absent||immediate>=later);
   target[4*rows]=age;target[4*rows+1]=immediate;target[4*rows+2]=edge;target[4*rows+3]=exit?1:0;++rows;
  }
  return rows;
 }catch(...){return -1;}
}
extern "C" int tl_fit_path(const float*x,const int32_t*t,int n,int s,int absolute,float*tab,int32_t*out){
 using namespace peak10;
 if(n<=0||n>shadow20::cap)return -1;
 struct Local {int n=0;double gain=0,oracle=0,exit=0;};
 static thread_local std::array<Local,PK*PB> a{};static thread_local std::array<int,PK*PB> touched{};int nt=0;
 // Backward policy evaluation. Every future decision uses ONLY the old
 // bank and its received prefix, never a future price or this trade's label.
 // The payoff of that continuation is known at training maturity, which
 // supplies the economic target. Oracle regret stays a separate objective.
 int payoff=t[(n-1)*4+1],exit_row=n-1,consult=0;if(absolute<=0)return -1;
 const auto*cells=reinterpret_cast<const Cell*>(tab);
 for(int j=n-1;j>=0;j--){
  int age=t[j*4],immediate=t[j*4+1],oracle=t[j*4+2];const float*z=x+j*mpwinner::PN;
  int act=stopping_action(path_vote(cells,z,s,false),z);consult+=act!=0;
  int causal_gain=payoff-immediate;
  auto k=path_keys(z);for(int i=0;i<PK;i++){
   int p=i*PB+k[i];auto&v=a[p];if(!v.n)touched[nt++]=p;
   ++v.n;v.gain+=std::clamp(causal_gain*.01,-20.,20.);v.oracle+=absolute*.01;v.exit+=t[j*4+3];
  }
  if(j==n-1||age>=28000||(age>=10000&&act==2&&z[3]>0)){payoff=immediate;exit_row=j;}
 }
 out[0]=payoff;out[1]=exit_row;out[2]=consult;
 // Commit AFTER the whole prior-policy rollout, not during it. A single
 // actual trade gives one observation to each touched contextual state.
 for(int i=0;i<nt;i++){int p=touched[i],k=p/PB,id=p%PB;auto&v=a[p];float*c=tab+((s*PK+k)*PB+id)*4;
  c[0]+=1;c[1]+=float(v.gain/v.n);c[2]+=float(v.oracle/v.n);c[3]+=float(v.exit/v.n);v=Local{};
 }
 return n;
}
