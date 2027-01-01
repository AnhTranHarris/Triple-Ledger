#include <cstdint>
#include <array>
#include <vector>
#include <random>
#include <cstring>
#include <iostream>
#include <fstream>
struct Q{int64_t t;int32_t b,a;};
#include "../frontier_constraints/recovery_source/shared_evidence.hpp"
struct V{const Q*p;size_t n;const Q&operator[](size_t i)const{return p[i];}size_t size()const{return n;}const Q*begin()const{return p;}const Q*end()const{return p+n;}const Q&back()const{return p[n-1];}};
struct G{int valid;std::array<int32_t,2> y;};
bool equal(const tlevidence::Witness&a,const tlevidence::Witness&b){return a.v9==b.v9&&a.v10==b.v10&&a.v12==b.v12&&a.v16==b.v16&&a.v19==b.v19&&!std::memcmp(a.v18.data(),b.v18.data(),sizeof(a.v18));}
G grade(const V&v,int f){auto w=tlevidence::scan_witness(v,f,f);return G{w.v12[0],{w.v12[1],w.v12[2]}};}
int main(int argc,char**argv){if(argc!=2)return 2;std::mt19937 rng(713);uint64_t comparisons=0,grade_checks=0,causal=0;std::vector<Q> q(200000);std::ifstream in(argv[1],std::ios::binary);in.seekg(5015135LL*16);if(!in.read((char*)q.data(),q.size()*16))return 3;
 auto test=[&](const std::vector<Q>&a){tlevidence::Plane<V,G> owner;int f=1;for(int j=0;j<int(a.size());++j){owner.begin(j,a[j].t);while(f<j&&a[f].t+30000<a[j].t){int start=std::max(0,f-1-int(rng()%24));V v{a.data()+start,size_t(j-start+1)};auto ref=tlevidence::scan_witness(v,f-start,f);auto g=owner.path(v,f-start,f,j,grade);if(g.valid!=ref.v12[0]||g.y[0]!=ref.v12[1]||g.y[1]!=ref.v12[2])throw std::runtime_error("grade parity");grade_checks+=3;auto result=owner.packet(v,f-start,f,j);if(!equal(ref,result))throw std::runtime_error("witness parity");comparisons+=69;if(!equal(result,owner.packet(v,f-start,f,j)))throw std::runtime_error("cache parity");comparisons+=69;++f;}}
 // Verify that received quotes after the path horizon cannot influence its result.
 for(int k=0;k<3000;++k){int f=1+rng()%(a.size()-1500);auto e=std::upper_bound(a.begin()+f+1,a.end(),a[f].t+30000,[](int64_t t,const Q&v){return t<v.t;});int end=int(e-a.begin());if(end+32>=int(a.size()))continue;int begin=std::max(0,f-int(rng()%25));std::vector<Q> b(a.begin()+begin,a.begin()+end+32);auto x=tlevidence::scan_witness(V{b.data(),size_t(end-begin+1)},f-begin,f);for(int z=end-begin;z<int(b.size());++z){b[z].b+=1000000;b[z].a-=200000;}tlevidence::MaturityBlocks m;auto y=m.scan(V{b.data(),b.size()},f-begin,f);if(!equal(x,y))throw std::runtime_error("post-horizon mutation");causal+=69;}
 };
 test(q);std::vector<Q> dense(6000);dense[0]={100000,200000,200002};for(int i=1;i<int(dense.size());++i){dense[i]=dense[i-1];dense[i].t+=i%71==0?2001:i%7==0?0:13+rng()%35;dense[i].b+=i%19==0?22:i%11==0?-22:int(rng()%7)-3;dense[i].a=dense[i].b+int(rng()%7);}
 test(dense);std::cout<<"witness_fields="<<comparisons<<" grade_fields="<<grade_checks<<" post_horizon_mutation_fields="<<causal<<" exact=1\n";
}
