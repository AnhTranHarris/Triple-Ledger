// External research fixture. No executable trading owner or tape export.
#define TL_PRODUCTION_OWNER
#include "../reciprocal/directional.cpp"
#include "../native_cooperation/range_books.hpp"
#include "virtual.hpp"
#include <cassert>
#include <random>
#include <cstring>
static uint64_t tested=0,decisions=0,matured=0,censored=0,forced=0;
static void test(const Q*q,size_t n){
 FastVirtual ref(q);ProductionVirtual serving(q);SharedDirection a,b;Recip research;
 std::mt19937 gen(7913);
 for(size_t i=0;i<n;i++){
  research.expire(q[i].t);ref.advance(i,research,&a);serving.advance(i,b);
  assert(ref.market.front==serving.market.front&&ref.market.next==serving.market.next);
  assert(ref.pending.size()==serving.pending.size()&&ref.censored==serving.censored&&ref.capacity_censored==serving.capacity_censored);
  assert(a.state.published==b.state.published&&a.state.mature.size()==b.state.mature.size());
  assert(!memcmp(a.state.er,b.state.er,sizeof(a.state.er))&&!memcmp(a.state.ad,b.state.ad,sizeof(a.state.ad))&&!memcmp(a.state.n,b.state.n,sizeof(a.state.n)));
  for(int s=0;s<2;s++)for(int g=0;g<6;g++)assert(a.profit(g,s)==b.profit(g,s));
  if(gen()%7==0){
   int g=1+gen()%5;double x=(int(gen()%100)-50)*.13,y=(int(gen()%100)-50)*.11;Pub p{};
   p.ok[0][0][1]=p.ok[0][1][1]=p.ok[1][0][1]=p.ok[1][1][1]=p.ok[2][0][1]=p.ok[2][1][1]=true;
   ref.add(i,q[i].t,1,p,g,x,y);serving.add(i,g,x,y);++decisions;
  }
  if(i%17==0){
   size_t l=serving.market.front+gen()%(i-serving.market.front+1),r=l+1+gen()%(i-l+1);
   Extreme oracle{};for(size_t z=l;z<r;z++)oracle=merge(oracle,Extreme::value(q[z]));auto x=serving.market.range(l,r);
   assert(!memcmp(&x,&oracle,sizeof(x)));
  }
 }
 tested+=n;matured+=a.state.published;censored+=ref.censored;forced+=ref.capacity_censored;
}
int main(int argc,char**argv){
 assert(argc==2);Tape t(argv[1]);assert(t.n>=5465135);test(t.q+5015135,450000);
 std::vector<Q> q(100000);std::mt19937 rng(771);I time=0;int base=200000;
 for(size_t i=0;i<q.size();i++){time+=i%10000==0?130001:i<50000?rng()%3:100+rng()%400;base+=int(rng()%21)-10;q[i]={time,base,base+int(2+rng()%8)};}
 test(q.data(),q.size());assert(forced>0);
 std::cout<<"PASS quotes="<<tested<<" decisions="<<decisions<<" parent_maturities="<<matured<<" censored="<<censored<<" hard_cap_censored="<<forced<<" exact_parent_profit_and_loss_state=true exact_range_oracle=true\n";
}
