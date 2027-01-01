#include "dual_ledger.hpp"
#include "max_loss_ledger.hpp"
#include <iostream>
#include <random>
#include <chrono>
#include <cassert>
using namespace std;
uint64_t hash0=1469598103934665603ULL,cases=0;
template<class T>void hash_value(T n){hash0=tl_rolling::receipt_hash(hash0,&n,sizeof(n));}
void virtual_hash(const hg41::Virtual&v){
 for(auto z:{v.id,v.fill,v.ms,v.units,v.bid,v.ask,v.mature,v.mature_ms,v.gap,v.covered,v.strict_covered,v.early_mature,v.early_covered})hash_value(z);
 for(auto a:{v.peak,v.exit,v.strict_peak,v.strict_exit,v.early_peak,v.early_exit,v.first_positive})for(auto z:a)hash_value(z);
 for(int a=0;a<2;a++)for(int b=0;b<2;b++){const auto&r=v.persistence[a][b];for(auto z:{r.start,r.floor,r.longest,r.runs})hash_value(z);for(int z:r.first)hash_value(z);for(int z:r.best)hash_value(z);const auto&e=v.executable[a][b];hash_value(e.request);hash_value(e.request_ms);for(auto z:e.settle)hash_value(z);for(auto z:e.cash)hash_value(z);}
 ++cases;
}
int main(int argc,char**argv){
 bool speed=argc>1;int N=speed?300000:20000;
 setenv("TL_OPERATIONAL_REPLAY","1",1);
 hg41::Ledger p,c;maxloss::Ledger lp,lc;hg41::PairVirtualDelivery pd,ld;
 p.init(2*N);c.init(2*N);lp.init(2*N);lc.init(2*N);
 p.bind_pair_transition(&pd,false);c.bind_pair_transition(&pd,true);lp.bind_pair_transition(&ld,false);lc.bind_pair_transition(&ld,true);
 mt19937 rng(1179);int64_t t=1700000000000,b=250000;vector<int> close_p,close_c;uint64_t before=0;auto st=chrono::steady_clock::now();
 for(int j=0;j<N;j++){
  t+=j%3000==0?3500:j%113==0?0:100;b+=int(rng()%31)-15;int64_t a=b+25+rng()%11;
  pd.begin(j);ld.begin(j);bool issue=j%9==0, prior_check=issue&&(!speed||j%1800==0);
  if(issue){
#ifdef NEW_SHARED
   c.detach_prior_paths();lc.detach_prior_paths();
#endif
  }
  if(prior_check){
   auto save=hash0;auto cnt=cases;hash0=1469598103934665603ULL;for(size_t i=c.first_index();i<c.size();i++)virtual_hash(c.perfect[i]);for(size_t i=lc.first_index();i<lc.size();i++)virtual_hash(lc.virtual_at(i));before=hash0;hash0=save;cases=cnt;
  }
  p.quote(j,t,b,a);lp.quote(j,t,b,a);
  if(prior_check){auto save=hash0;auto cnt=cases;hash0=1469598103934665603ULL;for(size_t i=c.first_index();i<c.size();i++)virtual_hash(c.perfect[i]);for(size_t i=lc.first_index();i<lc.size();i++)virtual_hash(lc.virtual_at(i)); assert(hash0==before); // public prior view must be identical
   hash0=save;cases=cnt;}
  c.quote(j,t,b,a);lc.quote(j,t,b,a);
  for(int id:close_p){p.settle(id,j,t,-10);lp.settle(id,j,t,-10);}close_p.clear();
  for(int id:close_c){c.settle(id,j,t,17);lc.settle(id,j,t,17);}close_c.clear();
  if(issue){if(j%81!=0){p.fill(j,j,t,b,a,j%2,1);lp.fill(j,j,t,b,a,j%2,1);close_p.push_back(j);}
   if(j%63!=0){int units=j%171==0?2:1;c.fill(j,j,t,b,a,(j+1)%2,units);lc.fill(j,j,t,b,a,(j+1)%2,units);close_c.push_back(j);}}
  if(speed?j%1000==0:(j%7==0||issue)){for(auto* v:{&p,&c})for(size_t i=v->first_index();i<v->size();i++){for(auto z:v->row_at(i))hash_value(z);virtual_hash(v->perfect[i]);}for(auto* v:{&lp,&lc})for(size_t i=v->first_index();i<v->size();i++){for(auto z:v->signed_row(i))hash_value(z);virtual_hash(v->virtual_at(i));}}
 }
 cout<<"digest="<<hash0<<" cases="<<cases<<" profit_reuses="<<pd.reused<<" loss_reuses="<<ld.reused<<" seconds="<<chrono::duration<double>(chrono::steady_clock::now()-st).count();
#ifdef NEW_SHARED
 cout<<" shared="<<pd.shared_steps+ld.shared_steps<<" joins="<<pd.joins+ld.joins<<" detach="<<pd.prior_detaches+ld.prior_detaches<<" bytes="<<sizeof(hg41::Virtual)<<" arena_peak="<<hg41::virtual_arena.peak<<" slabs="<<hg41::virtual_arena.allocations<<" pool_acquires="<<hg41::virtual_arena.recycles;
#endif
 cout<<"\n";
}
