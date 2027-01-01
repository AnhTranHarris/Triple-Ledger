// Native binding of the existing exact float32 ufunc and BLAS implementation.
// No coefficients, masks, gain/quality hypotheses or threshold guards changed.
namespace r99_exact {
using Loop=int(*)(void*,char*const*,const intptr_t*,const intptr_t*,void*);
using Gemv=void(*)(int,int,int64_t,int64_t,float,const float*,int64_t,const float*,int64_t,float,float*,int64_t);
struct Kernels{Loop tanh=nullptr,cos=nullptr;void*tctx=nullptr,*taux=nullptr,*cctx=nullptr,*caux=nullptr;Gemv gemv=nullptr;uint64_t calls=0;};
static Kernels k;
bool unary(Loop loop,void*ctx,void*aux,float*x,float*y,intptr_t n){const intptr_t stride[]={4,4};char*data[]={reinterpret_cast<char*>(x),reinterpret_cast<char*>(y)};return loop(ctx,data,&n,stride,aux)==0;}
bool basis(const F*x,const int32_t*mask,F*out){
 alignas(64) float v[140],u[140];for(int j=0;j<140;j++)v[j]=x[j]/(j<4?3.f:2.f);
 if(!unary(k.tanh,k.tctx,k.taux,v,u,140))return false;
 for(int s=0;s<2;s++){float*z=out+s*239;z[0]=1;copy_n(u,140,z+1);int i=141;
  for(int a:{s,1-s}){int k=mask[a]&255;if(k>=128)k-=256;for(int j=0;j<9;j++)z[i++]=(k>>j)&1;}
  alignas(64) float proj[48]={};k.gemv(101,112,158,48,1.f,bank.projection[0].data(),48,z+1,1,0.f,proj,1);
  for(int j=0;j<48;j++)proj[j]+=bank.phase[j];
  if(!unary(k.cos,k.cctx,k.caux,proj,z+i,48))return false;i+=48;float sg=s?-1.f:1.f;
  for(int part=0;part<4;part++)for(int j=4;j<140;j+=17)z[i++]=part==0?u[j+s]*u[j+4+s]*sg:part==1?u[j+8]*u[j+9]*sg:part==2?u[j+11]*u[j+13]:u[j+s]*u[j+12]*sg;
 }return true;
}
}
extern "C" int native_r99_bind_exact(r99_exact::Loop t,void*tc,void*ta,r99_exact::Loop c,void*cc,void*ca,r99_exact::Gemv g){
 if(!t||!tc||!c||!cc||!g)return 0;r99_exact::k={t,c,tc,ta,cc,ca,g,0};return 1;
}
extern "C" int native_r99_exact_basis(const F*x,const int32_t*mask,F*out){return r99_exact::k.tanh&&r99_exact::basis(x,mask,out);}
extern "C" uint64_t native_r99_direct_fallbacks(){return r99_exact::k.calls;}
