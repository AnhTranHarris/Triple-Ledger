#pragma once
#include <immintrin.h>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace tl_constraints {
inline float scalar_transform(float x){if(!std::isfinite(x))throw std::runtime_error("nonfinite source coordinate");return x/(1+std::abs(x));}
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("avx"))) inline void avx_transform(float*x,size_t n){
 const __m256 sign=_mm256_set1_ps(-0.f),one=_mm256_set1_ps(1.f),mx=_mm256_set1_ps(std::numeric_limits<float>::max());
 size_t i=0;for(;i+8<=n;i+=8){auto v=_mm256_loadu_ps(x+i);auto a=_mm256_andnot_ps(sign,v);if(_mm256_movemask_ps(_mm256_cmp_ps(a,mx,_CMP_LE_OQ))!=255)throw std::runtime_error("nonfinite source coordinate");_mm256_storeu_ps(x+i,_mm256_div_ps(v,_mm256_add_ps(one,a)));}
 for(;i<n;++i)x[i]=scalar_transform(x[i]);
}
#endif
inline void transform(float*x,size_t n){
 #if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
 static const bool avx=__builtin_cpu_supports("avx");if(avx){avx_transform(x,n);return;}
 #endif
 for(size_t i=0;i<n;++i)x[i]=scalar_transform(x[i]);
}
}
