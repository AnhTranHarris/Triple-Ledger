#include "dominance.hpp"
#include <deque>
#include <vector>
#include <random>
#include <iostream>
#include <cstdint>
#include <chrono>
int main(){std::mt19937 rng(109);constexpr int N=900000;std::vector<int> bid(N),ask(N);std::vector<int64_t> time(N);int b=200000;for(int i=0;i<N;i++){if(i)b+=int(rng()%13)-6;bid[i]=b;ask[i]=b+int(rng()%23)+17;time[i]=i?time[i-1]+(i%5003==0?250000:i%71<12?0:rng()%500):0;}uint64_t checks=0;
for(int mode=0;mode<2;mode++){
 ConstraintDominance<int,false,4> lo;ConstraintDominance<int,true,4> hi;std::array<std::deque<int>,4> lows,highs;std::array<int,4> left{};
 for(int i=0;i<N;++i){
 if(i%39137==0){lo.clear();hi.clear();for(int k=0;k<4;k++){lows[k].clear();highs[k].clear();left[k]=i;}}
 lo.append(i,[&](int j){return ask[j];});hi.append(i,[&](int j){return bid[j];});
 for(int w=0;w<4;w++){while(left[w]<i&&(mode==0?left[w]<i-(8<<(2*w)):time[left[w]]<time[i]-std::array<int,4>{2000,10000,30000,120000}[w]))++left[w];
 auto&l=lows[w];auto&h=highs[w];while(!l.empty()&&ask[l.back()]>=ask[i])l.pop_back();while(!h.empty()&&bid[h.back()]<=bid[i])h.pop_back();l.push_back(i);h.push_back(i);while(l.front()<left[w])l.pop_front();while(h.front()<left[w])h.pop_front();}
 lo.retire(left[3]);hi.retire(left[3]);for(int w=0;w<4;w++){if(lo.read(w,left[w])!=lows[w].front()||hi.read(w,left[w])!=highs[w].front()){std::cerr<<"mismatch "<<mode<<" "<<i<<" "<<w<<"\n";return 1;}checks+=2;}
 }
}std::cout<<"exact_dominance_coordinates="<<checks<<"\n";}
