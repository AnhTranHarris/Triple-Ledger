#include <cstdint>
#include <array>
#include <vector>
#include <fstream>
#include <random>
#include <cstring>
#include <iostream>
struct Q{int64_t t;int32_t b,a;};
#include "../frontier_constraints/recovery_source/shared_evidence.hpp"
struct V{const Q*p;size_t n;const Q&operator[](size_t i)const{return p[i];}size_t size()const{return n;}const Q*begin()const{return p;}const Q*end()const{return p+n;}const Q&back()const{return p[n-1];}};
int main(int argc,char**argv){if(argc!=2)return 2;std::ifstream in(argv[1],std::ios::binary);in.seekg(5015135LL*16);std::vector<Q>q(450000);if(!in.read((char*)q.data(),q.size()*16))return 3;std::mt19937 g(129);uint64_t checks=0,old_reads=0,new_reads=0;double old=0,now=0;
 auto run=[&](std::vector<Q>&q){tlevidence::MaturityBlocks o;for(int f=1;f<int(q.size());f+=1+g()%7){int e=std::upper_bound(q.begin()+f+1,q.end(),q[f].t+30000,[](int64_t t,const Q&z){return t<z.t;})-q.begin();if(e==int(q.size()))break;int start=std::max(0,f-int(g()%100));V v{q.data()+start,size_t(e-start+1)};old_reads+=e-f-1;auto t=std::chrono::steady_clock::now();auto a=tlevidence::scan_witness(v,f-start,f);auto m=std::chrono::steady_clock::now();auto b=o.scan(v,f-start,f);auto z=std::chrono::steady_clock::now();old+=std::chrono::duration<double>(m-t).count();now+=std::chrono::duration<double>(z-m).count();if(a.v9!=b.v9||a.v10!=b.v10||a.v12!=b.v12||a.v16!=b.v16||a.v19!=b.v19||memcmp(a.v18.data(),b.v18.data(),sizeof(a.v18))){std::cerr<<"mismatch "<<f<<" start "<<start<<"\n";exit(4);}checks+=69;}new_reads+=o.scalar_visits+o.build_visits;o.report();};
 run(q);std::vector<Q>s(100000);s[0]={1000000,300000,300010};for(int i=1;i<int(s.size());i++){s[i]=s[i-1];s[i].t+=i%977==0?500000:i%8?g()%300:0;s[i].b+=i%467==0?150000:i%313==0?-150000:int(g()%21)-10;s[i].a=s[i].b+int(g()%20);}run(s);std::cout<<"exact_fields="<<checks<<" old_raw_reads="<<old_reads<<" new_raw_reads="<<new_reads<<" old_s="<<old<<" new_s="<<now<<"\n";}
