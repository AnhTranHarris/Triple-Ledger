#pragma once
#include <span>
namespace tl_v7_compact{ constexpr int W=8;
inline thread_local uint64_t tl_v7_fast_moments=0,tl_v7_exact_fallbacks=0;
void features(std::span<const Q> q,int d,float*o,const int (*samples)[32]=nullptr){
 const int win[]={250,1000,5000,15000,45000,180000,420000};
 for(int w=0;w<W;w++){
  array<int,33> idx{};idx[32]=d;auto cur=q[d];
  for(int i=0;i<32;i++){
   if(w==7)idx[i]=max(0,d-(32-i)*2);
   else if(samples)idx[i]=samples[w][i];
   else {int64_t t=cur.t-int64_t(win[w])*(32-i)/32;auto it=upper_bound(q.begin()+(i?idx[i-1]:0),q.begin()+d+1,t,[](int64_t t,const Q&x){return t<x.t;});idx[i]=it==q.begin()?0:int(it-q.begin()-1);}
  }
  double sampled[2][33]{};double lo[2]={1e30,1e30},hi[2]={-1e30,-1e30},rv[2]{},absd[2]{},sum[2]{},reversal[2]{},last[2]{},corr[2]{},old[2]{},span[2]{};int il[2]{},ih[2]{};double spr=0;
  for(int j=0;j<=32;j++){
   auto z=q[idx[j]];if(j&&idx[j]==idx[j-1]){sampled[0][j]=sampled[0][j-1];sampled[1][j]=sampled[1][j-1];spr+=z.a-z.b;last[0]=last[1]=0.;continue;}double x[2]={double(z.b),-double(z.a)};sampled[0][j]=x[0];sampled[1][j]=x[1];double prev[2]={sampled[0][max(0,j-1)],sampled[1][max(0,j-1)]};spr+=z.a-z.b;
   for(int s=0;s<2;s++){if(x[s]<lo[s]){lo[s]=x[s];il[s]=j;}if(x[s]>hi[s]){hi[s]=x[s];ih[s]=j;}double dx=x[s]-prev[s];rv[s]+=dx*dx;absd[s]+=abs(dx);sum[s]+=dx;corr[s]+=last[s]*dx;if(last[s]<0&&dx>0)reversal[s]+=min(-last[s],dx);last[s]=dx;if(j<17)old[s]+=dx;else span[s]+=dx;}
  }
  const double spread_den=1+log1p(spr/33.);
  for(int s=0;s<2;s++){
   double x=s?-double(cur.a):double(cur.b);double range=hi[s]-lo[s],den=1+sqrt(rv[s])+max(0,cur.a-cur.b);double band=max(1.,range*.15);int count=0,tests=0;bool below=false;double path_sum=0;
   for(int j=0;j<=32;j++){double z=sampled[s][j];bool near=z<=lo[s]+band;count+=near;if(near&&!below)tests++;below=near;path_sum+=z-x;}
   // The 33 integer deviations sum exactly in binary64. Move the common
   // denominator outside the summation. A conservative forward-error bound
   // encloses the inherited order's normalized sum, including final division.
   // When its binary32 rounding could differ, evaluate the original pathway.
   double path=path_sum/den;
   double normal=path/33.,err=(range/den)*1e-13;
   ++tl_v7_fast_moments;
   if(range!=0&&(normal==0.||float(normal-err)!=float(normal+err))){
    ++tl_v7_exact_fallbacks;path=0;
    for(int j=0;j<=32;j++)path+=(sampled[s][j]-x)/den;
   }
   *o++=sum[s]/den;*o++=(x-lo[s])/(1+range);*o++=(hi[s]-x)/den;*o++=(32-il[s])/32.;*o++=(ih[s]-il[s])/32.;*o++=(span[s]-old[s])/den;*o++=reversal[s]/(1+absd[s]);*o++=corr[s]/(1+rv[s]);*o++=count/33.;*o++=tests/33.;*o++=path/33.;*o++=tl_integer_math::log1p_int(int64_t(range))/spread_den;
  }
 }
}
}
