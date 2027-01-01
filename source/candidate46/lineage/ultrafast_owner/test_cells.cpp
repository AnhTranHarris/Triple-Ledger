// Compare the exact reversible aggregate against the checkpointed full copy
// at both speculative and committed frontiers, across long gaps/expiry.
#include "../finite_policy_owner/time_cells.hpp"
#define tl_finite_policy tl_finite_reference
#include "time_cells.hpp"
#undef tl_finite_policy
#include <random>
#include <cstring>
#include <iostream>
#include <cassert>
using New=tl_finite_policy::TimeCell<10>;
using Old=tl_finite_reference::TimeCell<10>;
static void eq(const New&a,const Old&b){
 assert(a.last==b.last&&a.resident()==b.resident()&&!memcmp(a.v.data(),b.v.data(),sizeof(a.v)));
 for(size_t i=0;i<a.resident();i++){auto&x=a.bins[a.first+i];auto&y=b.bins[b.first+i];assert(x.key==y.key&&x.at==y.at&&!memcmp(x.v.data(),y.v.data(),sizeof(x.v)));}
}
int main(){
 New a;Old b;std::mt19937_64 rng(22817);int64_t t=1000000000;uint64_t cells=0,avoided=0;
 for(int i=0;i<20000;i++){
  t+=1+rng()%3000;if(i%1700==0)t+=3700000;
  std::array<double,10> x;for(auto&v:x)v=double(int(rng()%300)-150)/100.;
  double tau=1800000./std::log(2.);
  if(i%3){a.add(t,t,tau,x);b.add(t,t,tau,x);}else{a.age(t,tau);b.age(t,tau);}eq(a,b);
  auto s=a.checkpoint();Old c=b;avoided+=b.bins.size()*sizeof(Old::Bucket);++cells;
  int64_t ahead=t+(i%113==0?3800000:1+rng()%500000);
  a.age(ahead,tau);c.age(ahead,tau);eq(a,c);
  auto z=a.checkpoint();Old d=c;avoided+=c.bins.size()*sizeof(Old::Bucket);++cells;
  ahead+=rng()%8000;a.add(ahead,ahead,tau,x);d.add(ahead,ahead,tau,x);eq(a,d);
  a.rollback(z);eq(a,c);a.rollback(s);eq(a,b);
 }
 std::cout<<"CELL_PREVIEW_ORACLE exact=true transactions="<<cells<<" reference_bin_bytes_not_copied="<<avoided<<" snapshots="<<sizeof(New::Snap)<<"\n";
}
