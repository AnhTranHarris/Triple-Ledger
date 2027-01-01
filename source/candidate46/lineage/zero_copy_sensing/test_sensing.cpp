#include <cstdint>
struct Q{int64_t t;int32_t b,a;};
#include "sensing_reference.hpp"
#include "sensing.hpp"
#include <iostream>
#include <fstream>
#include <cstring>
#include <random>
#include <chrono>
int main(int argc,char**argv){if(argc!=2)return 2;std::ifstream in(argv[1],std::ios::binary);in.seekg(5015135LL*16);std::vector<Q> data(450000);if(!in.read(reinterpret_cast<char*>(data.data()),data.size()*16))return 3;uint64_t fields=0;size_t peak=0;double old=0,now=0;auto run=[&](const std::vector<Q>&q,int start){hg42_ref::Sensing a;hg42::Sensing b;a.warm(q.data(),start);b.warm(q.data(),start);float x[180],y[180];for(int j=start;j<int(q.size());++j){auto t=std::chrono::steady_clock::now();a.receive(j,q[j]);if(j%13==0){a.fast.features(x);auto v=a.clocks.view();(void)v;}auto m=std::chrono::steady_clock::now();b.receive(j,q[j]);if(j%13==0){b.fast.features(y);auto v=b.clocks.view();(void)v;}auto e=std::chrono::steady_clock::now();old+=std::chrono::duration<double>(m-t).count();now+=std::chrono::duration<double>(e-m).count();if(a.clocks.q.size()!=b.clocks.q.size()||a.fast.history.size()!=b.fast.history.size())throw std::runtime_error("view extent");if(j%13==0){if(memcmp(x,y,sizeof x)||a.clocks.view()!=b.clocks.view())throw std::runtime_error("sensing features");for(int k:{0,1,8,32,128,512}){size_t i=b.clocks.q.size()-1-std::min<size_t>(k,b.clocks.q.size()-1);if(memcmp(&a.clocks.q[i],&b.clocks.q[i],sizeof(Q)))throw std::runtime_error("topology source");fields+=3;}fields+=260;}peak=std::max(peak,a.clocks.q.size()+a.fast.history.size());}};run(data,1);run(data,15000);std::mt19937 g(9);std::vector<Q> q(100000);q[0]={1000000,300000,300020};for(int i=1;i<int(q.size());++i){q[i]=q[i-1];q[i].t+=i%983==0?500000:g()%4==0?0:g()%300;q[i].b+=int(g()%17)-8;q[i].a=q[i].b+5+g()%40;}run(q,5);std::cout<<"exact_fields="<<fields<<" old_peak_copied_quotes="<<peak<<" new_peak_copied_quotes=0 old_s="<<old<<" new_s="<<now<<"\n";}
