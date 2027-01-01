// Test the actual release index against the original global distance ordering.
// Frozen synthetic supports deliberately include duplicates and flat axes.
#include "../native_trailing/execution_core.hpp"
#include "../native_protection/protection.hpp"
#include "../native_protection/release.hpp"
#include <random>
#include <cassert>
#include <iostream>
int main(){
 std::mt19937 rng(4621);uint64_t checks=0,visits=0;using A=ReleasePolicy::Analog;using P=A::Pair;constexpr int T=ReleasePolicy::T;
 for(int mode=0;mode<5;++mode){
  A a;a.n=4096;a.z.resize(a.n*T);a.order.resize(a.n);a.axis.resize(a.n);std::iota(a.order.begin(),a.order.end(),0);
  for(int i=0;i<a.n;++i)for(int j=0;j<T;++j){double v=int(rng()%1000)-500;if(mode==1&&j>3)v=0;if(mode==2)v=i%15;if(mode==3)v=0;if(mode==4)v=(i%31)*(j+1);a.z[i*T+j]=v;}
  a.build(0,a.n,0);
  for(int z=0;z<100;++z){double x[T];for(int j=0;j<T;++j)x[j]=mode==3?0:int(rng()%1000)-500;
   if(z%3==0)std::copy_n(a.z.data()+T*(rng()%a.n),T,x);
   std::priority_queue<P> h,ref;a.query(x,0,a.n,0,256,h);
   for(int i=0;i<a.n;++i){double d=0;for(int j=0;j<T;++j){double v=x[j]-a.z[i*T+j];d+=v*v;}P p{d,i};if(ref.size()<256)ref.push(p);else if(p<ref.top()){ref.pop();ref.push(p);}}
   assert(h.size()==ref.size());while(!h.empty()){assert(h.top()==ref.top());h.pop();ref.pop();++checks;}
  }
  visits+=a.visits;
 }
 std::cout<<"ANALOG exact_neighbors="<<checks<<" candidate_nodes="<<visits<<" brute_nodes="<<uint64_t(5)*100*4096<<"\n";
}
