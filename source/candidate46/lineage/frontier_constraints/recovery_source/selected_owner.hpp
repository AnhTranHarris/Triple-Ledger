#pragma once
#include <vector>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>
namespace tl_expiry {
// One identity owns all independent policy membership bits. Chronological
// pruning discards the whole identity only after the inherited TTL.
template<int Policies> class Selected {
 static_assert(Policies>0&&Policies<=64);
 using Row=std::pair<int,uint64_t>;
 std::vector<Row> rows;
 auto lower(int id){return std::lower_bound(rows.begin(),rows.end(),id,[](const Row&x,int k){return x.first<k;});}
 auto lower(int id)const{return std::lower_bound(rows.begin(),rows.end(),id,[](const Row&x,int k){return x.first<k;});}
public:
 Selected(){rows.reserve(128);}
 bool contains(int id,int p)const{auto i=lower(id);return i!=rows.end()&&i->first==id&&(i->second&(uint64_t(1)<<p));}
 void insert(int id,int p){auto i=lower(id);if(i==rows.end()||i->first!=id)i=rows.insert(i,{id,0});i->second|=uint64_t(1)<<p;}
 void clear(){rows.clear();}
 template<class Q>void expire(const Q*q,int64_t stable){auto i=rows.begin();while(i!=rows.end()&&stable-q[i->first].t>120000)++i;rows.erase(rows.begin(),i);}
 size_t memberships()const{size_t n=0;for(auto&r:rows)n+=__builtin_popcountll(r.second);return n;}
};
}
