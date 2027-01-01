#include "../reciprocal/clean_geometry.hpp"
#include <dlfcn.h>
#include <cstring>
#include <random>
using F1=int(*)(const Q*,int,float*);using F3=int(*)(const Q*,int,int,float*,float*,float*);using Stat=uint64_t(*)(int);
struct Lib {void*h;F1 f[3];F3 broad;Stat stat;Lib(const char* path){h=dlopen(path,RTLD_NOW|RTLD_LOCAL);if(!h)throw runtime_error(dlerror());const char* n[]={"aovl6_geometry_received","aovl7_geometry_received","aovl11_event_received"};for(int i=0;i<3;++i)f[i]=(F1)dlsym(h,n[i]);broad=(F3)dlsym(h,"tl_shared_broad_sensors");stat=(Stat)dlsym(h,"tl_sensor_stat");}~Lib(){dlclose(h);}};
int main(int argc,char**argv){if(argc!=6)return 2;Tape t(argv[1]);const Q*q=t.q+stoll(argv[2]);int n=stoi(argv[3]);Lib a(argv[4]),b(argv[5]);std::mt19937 rng(7);double times[2]{};uint64_t checks=0;float x[742],y[742];
auto comp=[&](int d,int floor,bool source){bool first=(checks&1);for(int k=0;k<2;k++){int r=first?1-k:k;auto&l=r?b:a;auto out=r?y:x;auto st=chrono::steady_clock::now();if(source){if(!l.f[0](q,d,out)||!l.f[1](q,d,out+180)||!l.f[2](q,d,out+372))exit(3);}else if(!l.broad(q,d,floor,out,out+180,out+372))exit(3);times[r]+=chrono::duration<double>(chrono::steady_clock::now()-st).count();}if(memcmp(x,y,sizeof x)){for(int i=0;i<742;i++)if(memcmp(x+i,y+i,4)){cerr<<"mismatch "<<d<<" "<<floor<<" "<<i<<" "<<x[i]<<" "<<y[i]<<"\n";break;}exit(1);}++checks;};
for(int d=1;d<=n;){int step=1+rng()%19;int floor=std::max(0,d-1-int(600+rng()%600));if(rng()%5==0)comp(d,0,true);comp(d,floor,false);if(d>2&&rng()%400==0)comp(d-1,0,true);d+=step;}
cout<<"requests="<<checks<<" exact_fields="<<checks*742<<" old_s="<<times[0]<<" new_s="<<times[1]<<" old_stats";for(int k=0;k<26;k++)cout<<" "<<a.stat(k);cout<<" new_stats";for(int k=0;k<26;k++)cout<<" "<<b.stat(k);cout<<"\n";}
