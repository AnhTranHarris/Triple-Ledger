#include "selected_owner.hpp"
#include <array>
#include <set>
#include <random>
#include <iostream>
#include <cassert>
struct Quote {int64_t t;};
int main(){std::mt19937 rng(550);tl_expiry::Selected<48> a;std::array<std::set<int>,48> b;std::vector<Quote> q;int64_t t=0;uint64_t checks=0;
for(int i=0;i<220000;i++){t+=rng()%100==0?50000:rng()%401;q.push_back({t});if(i%7==0){int p=rng()%48,id=std::max(0,i-int(rng()%300));bool ref=b[p].count(id);assert(a.contains(id,p)==ref);if(!ref){a.insert(id,p);b[p].insert(id);}++checks;}if(i%11==0){a.expire(q.data(),t);for(auto&s:b)while(!s.empty()&&t-q[*s.begin()].t>120000)s.erase(s.begin());size_t n=0;for(auto&s:b)n+=s.size();assert(a.memberships()==n);++checks;}}
std::cout<<"PASS "<<checks<<" membership/expiry comparisons on 220000 chronological quote events\n";}
