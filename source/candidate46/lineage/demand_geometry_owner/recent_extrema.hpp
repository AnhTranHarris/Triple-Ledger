#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <deque>
#include <limits>
#include <stdexcept>
#include <vector>
#include "resident_ring.hpp"
// A demand-only dominance chain, with two received-frontier undo deltas.
// A past query may refer only to one of the last three frontiers. Each node
// leaves the active chain at most once. We retain only those removed nodes
// needed to answer these immediately delayed queries, never a quote archive.
namespace tl_demand {
template<class I,bool Max>class RecentExtrema {
 struct Node{I ordinal;int price;};
 struct Delta{I frontier=-1;std::vector<Node> back,front;};
 ResidentRing<Node> live;
 std::array<Delta,3> changes;
 I now=-1;
 static bool dominates(int a,int b){return Max?a>=b:a<=b;}
public:
 uint64_t queries=0,current_queries=0,delayed_queries=0,retired_nodes=0,peak_delta=0;
 void append(I ordinal,int price,bool remember){
  if(ordinal!=now+1)throw std::logic_error("extrema received frontier");now=ordinal;auto&d=changes[ordinal%3];d.frontier=ordinal;d.back.clear();d.front.clear();
  while(!live.empty()&&dominates(price,live.back().price)){if(remember)d.back.push_back(live.back());live.pop_back();}
  live.push_back({ordinal,price});
 }
 void retire(I oldest,I ordinal,bool remember){
  auto&d=changes[ordinal%3];if(ordinal!=now||d.frontier!=ordinal)throw std::logic_error("extrema retirement frontier");
  while(!live.empty()&&live.front().ordinal<oldest){if(remember)d.front.push_back(live.front());live.pop_front();}
  // Counters are deliberately aggregated only in explicit diagnostic mode.
  static const bool audit=std::getenv("TL_DEMAND_GEOMETRY_AUDIT")!=nullptr;
  if(audit){retired_nodes+=d.back.size()+d.front.size();peak_delta=std::max<uint64_t>(peak_delta,d.back.size()+d.front.size());}
 }
 int read(I left,I frontier)const{
  if(left>frontier||frontier>now||now-frontier>2)throw std::logic_error("extrema query frontier");
  int best=Max?std::numeric_limits<int>::min():std::numeric_limits<int>::max();bool found=false;
  auto offer=[&](const Node&n){if(n.ordinal>=left&&n.ordinal<=frontier){best=Max?std::max(best,n.price):std::min(best,n.price);found=true;}};
  size_t lo=0,hi=live.size();while(lo<hi){size_t mid=(lo+hi)/2;if(live[mid].ordinal<left)lo=mid+1;else hi=mid;}if(lo<live.size())offer(live[lo]);
  for(I j=frontier+1;j<=now;++j){const auto&d=changes[j%3];if(d.frontier!=j)throw std::logic_error("extrema delayed delta retired");
   // Front removals are in ascending chronological order. Back removals
   // are descending; choose the earliest eligible ordinal in that suffix.
   auto f=std::lower_bound(d.front.begin(),d.front.end(),left,[](const Node&n,I l){return n.ordinal<l;});if(f!=d.front.end())offer(*f);
   auto b=std::upper_bound(d.back.begin(),d.back.end(),left,[](I l,const Node&n){return l>n.ordinal;});if(b!=d.back.begin())offer(*std::prev(b));
  }
  if(!found)throw std::logic_error("extrema empty interval");return best;
 }
 size_t resident()const{size_t n=live.size();for(auto&d:changes)n+=d.back.size()+d.front.size();return n;}
 size_t capacity()const{size_t n=live.size();for(auto&d:changes)n+=d.back.capacity()+d.front.capacity();return n;}
};
}
