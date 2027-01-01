#include <array>
#include <deque>
#include <random>
#include <iostream>
#include <cassert>
#include "ring.hpp"
int main(){tl_frontier::Ring<int> r;std::deque<int>d;std::mt19937 g(143);size_t checks=0,peak=0;
 for(int i=0;i<2000000;i++){unsigned o=g()%100;
 if(d.empty()||o<46||i%100000<1000){int x=g();r.push_back(x);d.push_back(x);}
 else if(o<73){r.pop_front();d.pop_front();}
 else if(o<99){r.pop_back();d.pop_back();}
 else{r.clear();d.clear();}
 assert(r.size()==d.size());if(!d.empty()){auto j=g()%d.size();assert(r[j]==d[j]&&r.front()==d.front()&&r.back()==d.back());checks+=3;}peak=std::max(peak,r.size());}
 std::cout<<"PASS "<<checks<<" random ring coordinates peak="<<peak<<" capacity="<<r.capacity()<<"\n";}
