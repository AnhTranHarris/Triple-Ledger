#pragma once
#include <algorithm>
#include <array>
#include <deque>
#include "../native_frontier_owner/ring.hpp"
#include <cstdint>
#include <stdexcept>
// One chronological monotone queue for every suffix minimum/maximum.
// Window cursors are independent, but all are indexed into the same dominance
// chain. New equal-valued observations replace older ones exactly as before.
namespace tl_structural {
template<class I,bool Max,size_t W> struct Extrema {
 struct Node {I ordinal;int price;};
 tl_frontier::Ring<Node> q;uint64_t begin=0;std::array<uint64_t,W> cursor{};
 void clear(){q.clear();begin=0;cursor.fill(0);}
 void append(I ordinal,int price){while(!q.empty()&&(Max?q.back().price<=price:q.back().price>=price))q.pop_back();q.push_back({ordinal,price});}
 void retire(I oldest){while(!q.empty()&&q.front().ordinal<oldest){q.pop_front();++begin;}}
 int read(size_t w,I left){if(q.empty())throw std::logic_error("empty extrema");auto& c=cursor[w];c=std::clamp(c,begin,begin+q.size()-1);while(q[c-begin].ordinal<left){if(++c==begin+q.size())throw std::logic_error("extrema beyond frontier");}return q[c-begin].price;}
};
}
