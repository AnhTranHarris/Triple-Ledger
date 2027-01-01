#pragma once
#include <array>
#include <algorithm>
#include <limits>
#include <type_traits>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define TL_CENTER_X86 1
#endif
namespace tl_centers {
// Center lanes are independent. In each lane accumulate coordinates in precisely
// the inherited order and dtype; never approximate a distance or change ties.
template<class T, int N, int K> struct Centers {
 static_assert(K%8==0);
 std::array<T,N*K> packed{};
 bool ready=false;
 void bind(const T* c){
  for(int g=0;g<K/8;g++)for(int f=0;f<N;f++)for(int j=0;j<8;j++)
   packed[(g*N+f)*8+j]=c[(g*8+j)*N+f];
  ready=true;
 }
 void scalar(const T*x,double*out) const{
  for(int g=0;g<K/8;g++){
   double v[8]{};
   for(int f=0;f<N;f++)for(int j=0;j<8;j++){double d=double(x[f])-packed[(g*N+f)*8+j];v[j]+=d*d;}
   std::copy_n(v,8,out+g*8);
  }
 }
#if TL_CENTER_X86
 __attribute__((target("avx512f"))) void wide(const T*x,double*out) const{
  for(int g=0;g<K/8;g++){
   __m512d v=_mm512_setzero_pd();
   for(int f=0;f<N;f++){
    const T*p=packed.data()+(g*N+f)*8;__m512d c;
    if constexpr(std::is_same_v<T,float>)c=_mm512_cvtps_pd(_mm256_loadu_ps(p));else c=_mm512_loadu_pd(p);
    const __m512d d=_mm512_sub_pd(_mm512_set1_pd(double(x[f])),c);
    v=_mm512_add_pd(v,_mm512_mul_pd(d,d));
   }
   _mm512_storeu_pd(out+g*8,v);
  }
 }
 __attribute__((target("avx2"))) void medium(const T*x,double*out) const{
  for(int g=0;g<K/8;g++){
   __m256d a=_mm256_setzero_pd(),b=a;
   for(int f=0;f<N;f++){
    const T*p=packed.data()+(g*N+f)*8;__m256d c,e;
    if constexpr(std::is_same_v<T,float>){c=_mm256_cvtps_pd(_mm_loadu_ps(p));e=_mm256_cvtps_pd(_mm_loadu_ps(p+4));}
    else{c=_mm256_loadu_pd(p);e=_mm256_loadu_pd(p+4);}
    const auto z=_mm256_set1_pd(double(x[f]));c=_mm256_sub_pd(z,c);e=_mm256_sub_pd(z,e);
    a=_mm256_add_pd(a,_mm256_mul_pd(c,c));b=_mm256_add_pd(b,_mm256_mul_pd(e,e));
   }
   _mm256_storeu_pd(out+g*8,a);_mm256_storeu_pd(out+g*8+4,b);
  }
 }
#endif
 void evaluate(const T*x,double*out) const{
#if TL_CENTER_X86
  static const int mode=__builtin_cpu_supports("avx512f")?2:__builtin_cpu_supports("avx2")?1:0;
  if(mode==2){wide(x,out);return;}if(mode==1){medium(x,out);return;}
#endif
  scalar(x,out);
 }
 int nearest(const T*x)const{
  double v[K];evaluate(x,v);int idx=0;double best=std::numeric_limits<double>::infinity();
  for(int j=0;j<K;j++)if(v[j]<best){idx=j;best=v[j];}return idx;
 }
};
}
