#include <iostream>
#include <random>
#include <cstring>
#include <cassert>
#include "source_month.hpp"
#define tl_continuity reference_continuity
#include "../continuity_owner/rolling_market.hpp"
#undef tl_continuity
#include "rolling_market.hpp"
int main(){
 std::mt19937_64 g(548);uint64_t comparisons=0;
 for(int i=0;i<300000;i++){
  int64_t ms=int64_t(g()%6000000000000ULL)-2000000000000LL;
  if(i%11==0)ms=(ms/86400000)*86400000+(i%3-1);
  time_t t=ms/1000;std::tm v{};assert(gmtime_r(&t,&v));assert(aovl_source_month(ms)==(v.tm_year+1900)*12+v.tm_mon);++comparisons;
 }
 hgsource::Catalog a{{1000,3},{2000,4}},b{{2500,7}};
 {hgsource::Scope x(a);assert(aovl_source_month(1000)==2&&aovl_source_month(2000)==3);{hgsource::Scope y(b);assert(aovl_source_month(2500)==6);bool rejected=false;try{aovl_source_month(2499);}catch(const std::runtime_error&){rejected=true;}assert(rejected);}assert(aovl_source_month(1000)==2);}
 reference_continuity::Posterior old;tl_continuity::Posterior now;
 int64_t t=1780000000000LL;
 for(int i=0;i<1000000;++i){
  t+=i%140021==0?4000000:g()%401;std::array<double,4>x{};for(auto&v:x)v=.05+double(g()%80)*.01;
  old.add(t,x);now.add(t,x);
  assert(!std::memcmp(old.current.data(),now.current.data(),16*sizeof(double)));
  assert(!std::memcmp(old.p.data(),now.p.data(),4*sizeof(double)));comparisons+=20;
 }
 std::cout<<"CLOCK_ORACLE exact="<<comparisons<<" calendar/filter values; expiry, gaps, nested catalogue and future rejection\n";
}
