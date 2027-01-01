#include "transform.hpp"
#include <random>
#include <iostream>
#include <cstring>
#include <chrono>
#include <cstdint>
#include <vector>
int main(){std::mt19937 g(143);constexpr size_t n=1714;std::vector<float>a(n),b(n);double ts=0,tv=0;for(int j=0;j<10000;j++){for(auto&x:a){uint32_t u=g();if((u&0x7f800000)==0x7f800000)u^=0x00800000;memcpy(&x,&u,4);}b=a;auto s=std::chrono::steady_clock::now();for(auto&x:a)x=tl_constraints::scalar_transform(x);auto m=std::chrono::steady_clock::now();tl_constraints::transform(b.data(),b.size());auto e=std::chrono::steady_clock::now();ts+=std::chrono::duration<double>(m-s).count();tv+=std::chrono::duration<double>(e-m).count();if(memcmp(a.data(),b.data(),n*4))return 1;}for(auto f:{INFINITY,-INFINITY,NAN}){std::fill(b.begin(),b.end(),0);b[3]=f;try{tl_constraints::transform(b.data(),b.size());return 2;}catch(const std::runtime_error&){}}std::cout<<"exact_fields="<<n*10000<<" scalar_s="<<ts<<" vector_s="<<tv<<" nonfinite_guards=3\n";}
