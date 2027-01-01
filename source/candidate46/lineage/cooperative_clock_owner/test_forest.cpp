#include <bits/stdc++.h>
using namespace std;
using I=int64_t;
constexpr I TTL=120000;
struct Q{int64_t t;int b,a;};
#include "../reciprocal/inherited_r123.hpp"
namespace reference {
#include "reference_legacy_forest.hpp"
}
int main(int argc,char**argv){
 mt19937 rng(8);vector<array<float,228>> x(10000);for(auto&v:x)for(auto&z:v)z=int(rng()%20001)*.001f-10.f;
 for(size_t i=0;i<x.size();i+=31)x[i][i%228]=numeric_limits<float>::quiet_NaN();
 size_t fields=0;double a=0,b=0;using Clock=chrono::steady_clock;
 for(auto&file:filesystem::directory_iterator(argv[1])){
  if(file.path().extension()!=".txt")continue;
  reference::LegacyBooster old(file.path());LegacyBooster now(file.path());vector<double> p(x.size()),q(x.size());
  auto t=Clock::now();for(size_t i=0;i<x.size();++i)p[i]=old.predict(x[i].data());a+=chrono::duration<double>(Clock::now()-t).count();
  t=Clock::now();for(size_t i=0;i<x.size();++i)q[i]=now.predict(x[i].data());b+=chrono::duration<double>(Clock::now()-t).count();
  if(memcmp(p.data(),q.data(),p.size()*8))throw runtime_error(file.path());fields+=p.size();
 }
 cout<<"FOREST_ORACLE bit_identical="<<fields<<" parent_s="<<a<<" candidate_s="<<b<<"\n";
}
