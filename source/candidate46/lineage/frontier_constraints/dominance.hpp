#pragma once
#include "frontier_ring.hpp"
#include <array>
#include <algorithm>
#include <stdexcept>
// One dominance chain per executable direction. All suffixes share inserts
// and expiry; each authorized left boundary has its own monotone reader.
// Strict tie policy: newest equal observation replaces older, as inherited.
template<class I, bool Max, size_t W>
class ConstraintDominance {
 tl_frontier::Ring<I> q;
 size_t first=0;std::array<size_t,W> cursor{};
public:
 void clear(){q.clear();first=0;cursor.fill(0);}
 template<class Price> void append(I i,Price price){
  const auto now=price(i);
  while(!q.empty()&&(Max?price(q.back())<=now:price(q.back())>=now))q.pop_back();
  q.push_back(i);
 }
 void retire(I left){while(!q.empty()&&q.front()<left){q.pop_front();++first;}}
 I read(size_t k,I left){if(q.empty())throw std::logic_error("empty dominance");auto &c=cursor[k];c=std::clamp(c,first,first+q.size()-1);while(q[c-first]<left){if(++c==first+q.size())throw std::logic_error("dominance frontier");}return q[c-first];}
 size_t size()const{return q.size();}
};
