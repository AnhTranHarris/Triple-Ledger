#include <array>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <random>
#include <cstring>
#include <iostream>
struct Q{int64_t t;int b,a;};
class SourceQuoteView{const std::vector<Q>&q;public:explicit SourceQuoteView(const std::vector<Q>&x):q(x){}const Q&operator[](int i)const{return q.at(i);}};
#define hgaovl17 reference17
#include "reference_v17_window.hpp"
#undef hgaovl17
#include "v17_regime_received.hpp"
int main(){
 std::mt19937 rng(432);uint64_t fields=0;std::vector<Q> q;int64_t t=0;int b=190000;
 for(auto longest:{3600000,14400000}){
  q.clear();hgaovl17::WindowOwner w(longest);
  std::array<reference17::W,6> ref{reference17::W(30000),reference17::W(180000),reference17::W(900000),reference17::W(1800000),reference17::W(3600000),reference17::W(longest)};
  for(int i=0;i<200000;i++){
   t+=i%17001==0?4000000:rng()%451;b+=int(rng()%9)-4;int a=b+int(rng()%21)+10;q.push_back({t,b,a});SourceQuoteView view(q);
   w.add(view,i);for(auto&x:ref)x.add(view,i);
   float x[84],y[84],*px=x,*py=y;w.feat(view,i,px);for(auto&v:ref)v.feat(view,i,py);
   if(memcmp(x,y,sizeof x)){std::cerr<<"mismatch "<<i<<"\n";return 1;}fields+=84;
  }
 }
 std::cout<<"PASS bit-identical independent window fields "<<fields<<" (ties, same-time quotes, gaps, both horizons)\n";
}
