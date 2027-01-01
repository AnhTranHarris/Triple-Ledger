#include <dlfcn.h>
#include <array>
#include <vector>
#include <random>
#include <cstdint>
#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
using L=int64_t;using P=void*;
template<class F> F symbol(P l,const char*n){auto p=dlsym(l,n);if(!p)throw std::runtime_error(n);return reinterpret_cast<F>(p);}
struct Result{std::array<std::vector<int8_t>,5> side;std::array<std::vector<float>,5> ev;std::vector<float> probe;std::array<uint64_t,20> stats{};double elapsed=0;};
struct Data{std::vector<L>dt,t;std::vector<int8_t>p;std::vector<int32_t>y,k;std::vector<float>z;};
Result run(const char*lib,const Data&d,bool compact){
 P h=dlopen(lib,RTLD_LOCAL|RTLD_NOW);if(!h)throw std::runtime_error(dlerror());
 auto cn=symbol<P(*)()>(h,"v18_finite_cohort_new"),pn=symbol<P(*)()>(h,"v18_finite_probe_new");auto cs=symbol<int(*)(P,int,const L*,const L*,const int8_t*,const int32_t*,const int32_t*,const float*,int8_t**,float**,int)>(h,"v18_finite_cohort_step");auto ps=symbol<int(*)(P,int,const L*,const L*,const int32_t*,const int32_t*,float*,int)>(h,"v18_finite_probe_step");auto cc=symbol<int(*)(P)>(h,"v18_finite_cohort_cursor"),pc=symbol<int(*)(P)>(h,"v18_finite_probe_cursor");auto ct=symbol<uint64_t(*)(P,int)>(h,"v18_finite_cohort_stat"),pt=symbol<uint64_t(*)(P,int)>(h,"v18_finite_probe_stat");auto cf=symbol<void(*)(P)>(h,"v18_finite_cohort_free"),pf=symbol<void(*)(P)>(h,"v18_finite_probe_free");
 P c=cn(),p=pn();if(!c||!p)throw std::runtime_error("V18 construction");Result r;int n=d.dt.size();for(int j=0;j<5;++j){r.side[j].assign(n,-1);r.ev[j].resize(6*n);}r.probe.resize(6*n);int base=0;auto t0=std::chrono::steady_clock::now();
 for(int i=0;i<n;++i){int8_t*out[5];float*ev[5];for(int j=0;j<5;++j){out[j]=r.side[j].data()+base;ev[j]=r.ev[j].data()+6*base;}
  if(!cs(c,i-base,d.dt.data()+base,d.t.data()+base,d.p.data()+base,d.y.data()+3*base,d.k.data()+6*base,d.z.data()+base,out,ev,base)||!ps(p,i-base,d.dt.data()+base,d.t.data()+base,d.y.data()+3*base,d.k.data()+6*base,r.probe.data()+6*base,base))throw std::runtime_error("V18 step "+std::to_string(i));if(compact&&i%17==0)base=std::min(cc(c),pc(p));}
 r.elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();for(int i=0;i<10;++i){r.stats[i]=ct(c,i);r.stats[10+i]=pt(p,i);}cf(c);pf(p);dlclose(h);return r;
}
int main(int argc,char**argv){if(argc!=3)return 2;std::mt19937 rng(287);uint64_t fields=0;for(int run_id=0;run_id<3;++run_id){Data d;int n=run_id==0?100000:run_id==1?35000:2000;L now=100000;for(int i=0;i<n;++i){now+=run_id==2?(i%17==0?4000000:5000):500+rng()%2200;if(i%9973==0)now+=4000000;d.dt.push_back(now);d.t.push_back(now+100);d.p.push_back(rng()%2);d.y.push_back(rng()%3!=0);d.y.push_back(int(rng()%2501)-1200);d.y.push_back(int(rng()%2501)-1200);for(int j=0;j<6;j++)d.k.push_back(j==0?0:rng()%(run_id==1?4096:36));d.z.push_back((int(rng()%401)-200)/1000.f);}
 auto a=run(argv[1],d,true),b=run(argv[2],d,true),c=run(argv[2],d,false);if(a.side!=b.side||b.side!=c.side||a.ev!=b.ev||b.ev!=c.ev||a.probe!=b.probe||b.probe!=c.probe||a.stats!=b.stats||b.stats!=c.stats)throw std::runtime_error("V18 parity");fields+=uint64_t(n)*41;std::cout<<"rows="<<n<<" fields="<<uint64_t(n)*41<<" original_s="<<a.elapsed<<" direct_s="<<b.elapsed<<" peak_cohort_cells="<<b.stats[6]<<" peak_probe_cells="<<b.stats[16]<<" expired="<<b.stats[2]+b.stats[12]<<"\n";}
 std::cout<<"exact_fields="<<fields<<" all_stats_identical=1 compaction_exact=1\n";
}
