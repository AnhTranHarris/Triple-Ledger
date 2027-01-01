#pragma once
#include <immintrin.h>
// Feature-major layout: one feature delivered to all 16 outputs.
// Same floating-point operations and per-output addition order as Head::eval.
// No FMA, no reassociation, no quantization.
namespace ultrafast {
template<int Y> struct CooperativeHead {
 static_assert(Y==16);
 std::vector<float> feature_major;
 static constexpr int order[Y]={0,1,2,3,8,9,10,11,4,7,12,15,5,6,13,14};
 template<int K>static std::array<double,Y> restore(const double*r){
  std::array<double,Y> result{};for(int i=0;i<K;i++)result[order[i]]=r[i];return result;
 }
 void bind(const std::vector<float>&w,int width){
  feature_major.resize(size_t(width+1)*Y);
  for(int j=0;j<=width;j++)for(int k=0;k<Y;k++)feature_major[j*Y+k]=w[order[k]*(width+1)+j];
 }
 template<int K=Y> std::array<double,Y> portable_k(const float*x,int width)const{
  std::array<double,K> r;
  for(int k=0;k<K;k++)r[k]=feature_major[k];
  for(int j=0;j<width;j++){const float*p=feature_major.data()+(j+1)*Y;double v=x[j];for(int k=0;k<K;k++)r[k]+=double(p[k])*v;}
  return restore<K>(r.data());
 }
 std::array<double,Y> portable(const float*x,int width)const{return portable_k<Y>(x,width);}
 #if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
 template<int K=Y> __attribute__((target("avx2"))) std::array<double,Y> avx(const float*x,int width)const{
  const float*w=feature_major.data();__m256d a=_mm256_cvtps_pd(_mm_loadu_ps(w)),b=_mm256_cvtps_pd(_mm_loadu_ps(w+4)),c=_mm256_cvtps_pd(_mm_loadu_ps(w+8)),d=_mm256_setzero_pd();if constexpr(K==Y)d=_mm256_cvtps_pd(_mm_loadu_ps(w+12));
  for(int j=0;j<width;j++){w+=Y;__m256d v=_mm256_set1_pd(double(x[j]));a=_mm256_add_pd(a,_mm256_mul_pd(_mm256_cvtps_pd(_mm_loadu_ps(w)),v));b=_mm256_add_pd(b,_mm256_mul_pd(_mm256_cvtps_pd(_mm_loadu_ps(w+4)),v));c=_mm256_add_pd(c,_mm256_mul_pd(_mm256_cvtps_pd(_mm_loadu_ps(w+8)),v));if constexpr(K==Y)d=_mm256_add_pd(d,_mm256_mul_pd(_mm256_cvtps_pd(_mm_loadu_ps(w+12)),v));}
  std::array<double,K> r;_mm256_storeu_pd(r.data(),a);_mm256_storeu_pd(r.data()+4,b);_mm256_storeu_pd(r.data()+8,c);if constexpr(K==Y)_mm256_storeu_pd(r.data()+12,d);return restore<K>(r.data());
 }
 template<int K=Y> __attribute__((target("avx512f,avx2"))) std::array<double,Y> wide(const float*x,int width)const{
  const float*w=feature_major.data();
  __m512d a=_mm512_cvtps_pd(_mm256_loadu_ps(w));
  __m256d b=_mm256_cvtps_pd(_mm_loadu_ps(w+8)),c=_mm256_setzero_pd();
  if constexpr(K==Y)c=_mm256_cvtps_pd(_mm_loadu_ps(w+12));
  for(int j=0;j<width;j++){w+=Y;double z=double(x[j]);__m512d v=_mm512_set1_pd(z);__m256d u=_mm256_set1_pd(z);
   a=_mm512_add_pd(a,_mm512_mul_pd(_mm512_cvtps_pd(_mm256_loadu_ps(w)),v));
   b=_mm256_add_pd(b,_mm256_mul_pd(_mm256_cvtps_pd(_mm_loadu_ps(w+8)),u));
   if constexpr(K==Y)c=_mm256_add_pd(c,_mm256_mul_pd(_mm256_cvtps_pd(_mm_loadu_ps(w+12)),u));
  }
  std::array<double,K>r;_mm512_storeu_pd(r.data(),a);_mm256_storeu_pd(r.data()+8,b);if constexpr(K==Y)_mm256_storeu_pd(r.data()+12,c);return restore<K>(r.data());
 }
 #endif
 template<int K=Y> std::array<double,Y> eval_k(const float*x,int width)const{
 #if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
  static const bool simd=__builtin_cpu_supports("avx2");static const bool simd_wide=__builtin_cpu_supports("avx512f");if(simd_wide)return wide<K>(x,width);if(simd)return avx<K>(x,width);
 #endif
  return portable_k<K>(x,width);
 }
 std::array<double,Y> eval(const float*x,int width)const{return eval_k<Y>(x,width);}
 std::array<double,Y> active(const float*x,int width)const{return eval_k<12>(x,width);}
};
}
