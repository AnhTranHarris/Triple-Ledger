#include <cassert>
#include <random>
#include <iostream>
#include "../chronological_delivery/chronological_agenda.hpp"
#define tl_chrono original_chrono
#include "original_agenda.hpp"
#undef tl_chrono
int main(){
 tl_chrono::Agenda a;original_chrono::Agenda b;std::mt19937 r(34146);int64_t t=0;
 for(int j=0;j<250000;++j){
  t+=r()%19==0?5000:r()%12==0?0:r()%200;
  if(r()%458==0){a.clear();b.clear();}
  for(int n=0;n<3;++n){size_t id=r()%75;auto op=r()%8;
   if(op==0){a.erase(id);b.erase(id);}
   else if(op==1){a.expect(id);b.expect(id);}
   else if(op<4){int64_t d=r()%3? t+int(r()%20000)-1000:tl_chrono::Agenda::never;bool next=r()%3==0,m=r()%6==0,g=r()%5==0;a.schedule(id,d,next,m,g);b.schedule(id,d,next,m,g);}
  }
  bool gap=r()%17==0;auto x=a.ready(t,gap),y=b.ready(t,gap);assert(x==y&&a.size()==b.size());
  assert(a.peak==b.peak&&a.wakes==b.wakes&&a.quotes==b.quotes&&a.old_visits==b.old_visits&&a.gap_wakes==b.gap_wakes);
 }
 a.report("new");b.report("old");std::cout<<"PASS exact event identities and counters over 250000 adversarial ticks\n";
}
