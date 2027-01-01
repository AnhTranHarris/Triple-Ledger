#include <iostream>
#include <random>
#include <vector>
#include <deque>
#include <cassert>
#include "extrema.hpp"
using namespace std;
int main(){mt19937 rng(12345);uint64_t checks=0;for(int mode=0;mode<6;mode++){
 tl_structural::Extrema<int,false,12> lo;tl_structural::Extrema<int,true,12>hi;vector<int>v;array<int,12> left{};array<deque<int>,12>lq,hq;
 for(int i=0;i<200000;i++){int p=mode==0?i:mode==1?-i:mode==2?i%7:mode==3?0:int(rng()%500);v.push_back(p);lo.append(i,p);hi.append(i,p);
  for(int k=0;k<12;k++){int span=1<<k;left[k]=max(left[k],max(0,i-span));if(mode==5&&i%551==0)left[k]=i;while(!lq[k].empty()&&v[lq[k].back()]>=p)lq[k].pop_back();while(!hq[k].empty()&&v[hq[k].back()]<=p)hq[k].pop_back();lq[k].push_back(i);hq[k].push_back(i);while(lq[k].front()<left[k])lq[k].pop_front();while(hq[k].front()<left[k])hq[k].pop_front();}
  // In mode 5 the inherited left cursor cannot move backward after a gap.
  if(mode==5){for(int k=0;k<12;k++)left[k]=max(left[k],i/551*551);}
  lo.retire(left[11]);hi.retire(left[11]);for(int k=0;k<12;k++){assert(lo.read(k,left[k])==v[lq[k].front()]);assert(hi.read(k,left[k])==v[hq[k].front()]);checks+=2;}
 }
}cout<<"EXTREMA exact="<<checks<<"\n";}
