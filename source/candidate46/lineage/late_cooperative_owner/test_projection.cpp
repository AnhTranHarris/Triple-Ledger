// Floating point parity: independent scalar sum in exact inherited order.
#include "../native_source_graph/graph.cpp"
#include <random>
#include <chrono>
int main(){
 std::mt19937 rng(1224);std::uniform_real_distribution<float> u(-3,3);
 uint64_t coordinates=0,cases=0;double original=0,cooperative=0;
 for(int k:{8,12,16,18,20,24,26,28,32,48,64,80,96}){
  int n=k==80?342:k==96?166:213;Vec w(n*k),x(n),a(k),b(k);
  for(auto&v:w)v=u(rng);
  for(int z=0;z<512;z++){
   for(auto&v:x)v=u(rng);
   auto s=std::chrono::steady_clock::now();
   fill(a.begin(),a.end(),0.f);for(int i=0;i<n;i++)for(int j=0;j<k;j++)a[j]+=x[i]*w[i*k+j];
   auto t=std::chrono::steady_clock::now();dot(x.data(),n,w,k,b.data());
   auto e=std::chrono::steady_clock::now();
   if(memcmp(a.data(),b.data(),k*4))throw runtime_error("projection arithmetic changed");
   original+=std::chrono::duration<double>(t-s).count();cooperative+=std::chrono::duration<double>(e-t).count();coordinates+=k;cases++;
  }
 }
 printf("cases=%llu coordinates=%llu bit_identical=true reference_ms=%.3f cooperative_ms=%.3f\n",(unsigned long long)cases,(unsigned long long)coordinates,original*1000,cooperative*1000);
}
