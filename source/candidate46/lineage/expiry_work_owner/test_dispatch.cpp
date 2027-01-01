#include "chronological_agenda.hpp"
#include <array>
#include <cassert>
#include <random>
#include <iostream>
int main(){
 std::array<tl_chrono::Agenda,6> old,fast;tl_chrono::Dispatch d;
 for(int k=0;k<6;k++)fast[k].bind(d,k);
 std::mt19937 rng(129);int64_t t=0;uint64_t matched=0;
 auto modify=[&](int k,size_t id){auto v=rng()%8;auto when=v<2?tl_chrono::Agenda::never:t+(rng()%5000);bool n=rng()%7==0,m=rng()%9==0,g=rng()%8==0;if(v==7){old[k].erase(id);fast[k].erase(id);}else{old[k].schedule(id,when,n,m,g);fast[k].schedule(id,when,n,m,g);}};
 for(int j=0;j<250000;j++){
   int dt=rng()%25==0?5000:rng()%150;t+=dt;bool gap=dt>2000;
   if(rng()%4==0)modify(rng()%6,rng()%48);
   d.begin(t,gap);
   for(int k=0;k<6;k++){auto a=old[k].ready(t,gap);auto b=fast[k].deliver(t,gap);
    assert(a==b);++matched;
    if(rng()%5==0)modify(rng()%6,rng()%48);
    if(rng()%3000==0){int l=rng()%6;old[l].clear();fast[l].clear();}
   }
 }
 d.report();std::cout<<"PASS "<<matched<<" ordered phase readiness comparisons\n";
}
