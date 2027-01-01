#include "protection_forest.hpp"
#include <cassert>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <iostream>
#include <random>
#include <vector>
#include <iomanip>
using namespace std;
template<class F>F fn(void*h,const char*name){auto a=dlsym(h,name);if(!a)throw runtime_error(name);return reinterpret_cast<F>(a);}
int main(int argc,char**argv){
 if(argc!=3)throw runtime_error("usage: test <original_plerci> <lib_lightgbm>");
 void*h=dlopen(argv[2],RTLD_NOW|RTLD_LOCAL);if(!h)throw runtime_error(dlerror());
 auto load=fn<int(*)(const char*,int*,void**)>(h,"LGBM_BoosterCreateFromModelfile");
 auto dim=fn<int(*)(void*,int*)>(h,"LGBM_BoosterGetNumFeature");
 auto count=fn<int(*)(void*,int*)>(h,"LGBM_BoosterGetNumClasses");
 auto trees=fn<int(*)(void*,int*)>(h,"LGBM_BoosterNumberOfTotalModel");
 auto init=fn<int(*)(void*,int,int,int,int,int32_t,const char*,void**)>(h,"LGBM_BoosterPredictForMatSingleRowFastInit");
 auto predict=fn<int(*)(void*,const void*,int64_t*,double*)>(h,"LGBM_BoosterPredictForMatSingleRowFast");
 auto freefast=fn<int(*)(void*)>(h,"LGBM_FastConfigFree");auto freemodel=fn<int(*)(void*)>(h,"LGBM_BoosterFree");
 mt19937 gen(616283);normal_distribution<float> random(0,8);uint64_t models=0,cases=0,values=0;
 for(const auto& ent:filesystem::recursive_directory_iterator(argv[1])){
  if(!ent.is_regular_file()||ent.path().extension()!=".txt")continue;
  auto fname=ent.path().filename().string(),dir=ent.path().parent_path().filename().string();
  bool leaf=(dir=="plerci"&&fname.find("_partition.txt")!=string::npos)||(dir=="plerci_next"&&fname.find("_partition")!=string::npos);
  bool multi=dir=="plerci_seq"&&fname.find("_transition")!=string::npos;if(!leaf&&!multi)continue;
  int it=0,w=0,c=0,n=0;void*m=nullptr,*fast=nullptr;
  if(load(ent.path().c_str(),&it,&m)||dim(m,&w)||count(m,&c)||trees(m,&n))throw runtime_error("model load");
  if(leaf)c=n;
  tl_reuse::ProtectionForest f;if(!f.bind(ent.path().string(),w,c,leaf))throw runtime_error("unsupported expected "+ent.path().string());
  if(init(m,leaf?2:0,0,-1,0,w,"num_threads=1",&fast))throw runtime_error("init");
  vector<float>x(w);vector<double>a(c),b(c);
  auto check=[&](){int64_t len=0;if(predict(fast,x.data(),&len,a.data())||len!=c)throw runtime_error("prediction");
   f.evaluate(x.data(),b.data());if(memcmp(a.data(),b.data(),c*sizeof(double))){
    for(int k=0;k<c;k++)if(memcmp(&a[k],&b[k],sizeof(double))){cerr<<fname<<" case "<<cases<<" output "<<k<<" "<<setprecision(17)<<a[k]<<" vs "<<b[k]<<"\n";if(leaf){int q=f.roots[k].node;while(q>=0){auto n=f.nodes[q];cerr<<" split "<<q<<" feature "<<n.feature<<" val "<<x[n.feature]<<" threshold "<<n.threshold<<"\n";q=f.step(q,x.data());}}break;}throw runtime_error("numeric mismatch");
   }++cases;values+=c;};
  for(int i=0;i<256;i++){for(auto&v:x)v=random(gen);check();}
  // Exercise each unique split around its representable boundary.
  for(size_t i=0;i<f.nodes.size();i+=7){auto&s=f.nodes[i];for(auto&v:x)v=random(gen);for(float z:{nextafterf(s.threshold,-INFINITY),s.threshold,nextafterf(s.threshold,INFINITY)}){x[s.feature]=z;check();}}
  freefast(fast);freemodel(m);++models;
 }
 if(!models)throw runtime_error("no models");
 cout<<"PROTECTION exact models="<<models<<" cases="<<cases<<" scalar_outputs="<<values<<"\n";
}
