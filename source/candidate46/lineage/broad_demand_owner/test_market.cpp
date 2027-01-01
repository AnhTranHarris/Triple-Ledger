#include "clean_geometry.hpp"
#include <random>
#include <cstring>
#include <chrono>
uint64_t digest=14695981039346656037ULL;
void hash_bytes(const void*p,size_t n){auto*b=(const unsigned char*)p;while(n--){digest^=*b++;digest*=1099511628211ULL;}}
void run(const Q*q,int n){
 Market m;uint64_t decisions=0,fields=0;auto t=std::chrono::steady_clock::now();
 for(int i=0;i<n;i++){m.advance(q[i]);hash_bytes(&m.events,sizeof m.events);if(m.events||i%19==0){array<SamplePath16,8>samples;auto f=m.features(&samples);hash_bytes(f.data(),sizeof f);for(auto&v:samples){hash_bytes(&v.start,sizeof v.start);hash_bytes(&v.end,sizeof v.end);hash_bytes(v.value.data(),sizeof v.value);hash_bytes(v.bid.data(),sizeof v.bid);hash_bytes(v.ask.data(),sizeof v.ask);}++decisions;fields+=f.size();}}
 std::printf("MARKET quotes=%d decisions=%llu fields=%llu digest=%llu seconds=%.6f\n",n,(unsigned long long)decisions,(unsigned long long)fields,(unsigned long long)digest,std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count());
}
int main(int argc,char**argv){if(argc!=2)return 2;Tape t(argv[1]);run(t.q+5015135,450000);std::vector<Q>z(60000);std::mt19937 r(7);z[0]={1789967276548,300000,300003};for(int i=1;i<int(z.size());i++){auto q=z[i-1];q.t+=i%2000==0?130000:i%501==0?2345:i%17==0?0:r()%250;q.b+=int(r()%21)-10;q.a=q.b+r()%10;z[i]=q;}run(z.data(),z.size());}
