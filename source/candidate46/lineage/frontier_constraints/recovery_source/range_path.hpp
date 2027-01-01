#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <climits>
#include <stdexcept>
#include "shared_evidence.hpp"
// Exact V4/transition payoff geometry. Each complete aligned block is
// summarized once; only edges are examined again. Blocks store three integer
// sufficient statistics, *never* a historical quote or trade. The directory
// is fixed and recycled by absolute ordinal; no full-prefix construction.
namespace tl_range_path {
struct Summary {
    int bid=INT_MIN,ask=INT_MAX;int64_t gap=0;
    void merge(const Summary&b){bid=std::max(bid,b.bid);ask=std::min(ask,b.ask);gap=std::max(gap,b.gap);}
};
struct Owner {
    static constexpr int span=16,slots=76;
    // The neutral maturity owner now owns all completed prefix/suffix
    // extrema. No second aligned block directory. A current incomplete edge
    // or an interior edge shorter than sixteen quotes is evaluated exactly.
    uint64_t raw_visits=0,equivalent_visits=0,block_builds=0,block_hits=0,requests=0,edge_hits=0,shared_blocks=0;
    template<class Q> Summary one(const Q*q,int i){++raw_visits;return {q[i].b,q[i].a,q[i].t-q[i-1].t};}
    template<class Q> Summary range(const Q*q,int l,int r,int frontier,tlevidence::MaturityBlocks*shared=nullptr){
        Summary out;if(l>=r)return out;
        if(l<1||r>frontier)throw std::logic_error("range prefix frontier");
        while(l<r){int id=l/span,beg=id*span,end=beg+span,stop=std::min(r,end),available=std::min(span,frontier-1-beg),ready=std::min(stop,beg+available);
            if(shared&&beg>0&&ready>l){const auto&z=shared->ensure(q,beg,beg,available);auto v=shared->geom(z,l-beg,ready-beg);
                out.merge({v.b,v.a,v.gap});++shared_blocks;++edge_hits;l=ready;
            }else out.merge(one(q,l++));
        }
        return out;
    }
    template<class Q> std::array<int32_t,12> path(const Q*q,int j,int f,tlevidence::MaturityBlocks*shared=nullptr){
        if(!q||f<0||f>j)throw std::logic_error("range path frontier");
        ++requests;const auto t=q[f].t;
        const auto le=[](int64_t ms,const Q&z){return ms<z.t;};
        const auto lt=[](const Q&z,int64_t ms){return z.t<ms;};
        int end=std::upper_bound(q+f+1,q+j+1,t+30000,le)-q;
        int lo15=std::lower_bound(q+f+1,q+end,t+15000,lt)-q;
        int hi15=std::upper_bound(q+lo15,q+end,t+15000,le)-q;
        auto early=range(q,f+1,lo15,j+1,shared),equal=range(q,lo15,hi15,j+1,shared),late=range(q,hi15,end,j+1,shared);
        Summary p15=early;p15.merge(equal);Summary pLate=equal;pLate.merge(late);Summary full=p15;full.merge(late);
        equivalent_visits+=end-f-1;
        std::array<int32_t,12> out;out.fill(-100000);out[10]=out[11]=0;
        auto peaks=[&](const Summary&a,int buy,int sell){
            if(a.bid!=INT_MIN)out[buy]=std::max(-100000,a.bid-q[f].a-2);
            if(a.ask!=INT_MAX)out[sell]=std::max(-100000,q[f].b-a.ask-2);
        };
        peaks(p15,0,5);peaks(full,1,6);peaks(pLate,2,7);
        auto mark=[&](int k,int a,int b){if(k>f){out[a]=q[k].b-q[f].a-2;out[b]=q[f].b-q[k].a-2;}};
        mark(hi15-1,3,8);mark(end-1,4,9);
        // Strict coverage includes the first received witness beyond each
        // horizon, even if a gap occurs exactly there. No future read.
        if(hi15<end)out[10]=hi15>f+1&&std::max(p15.gap,q[hi15].t-q[hi15-1].t)<=2000;
        else if(end<=j)out[10]=end>f+1&&std::max(full.gap,q[end].t-q[end-1].t)<=2000&&q[end].t>t+15000;
        if(end<=j)out[11]=end>f+1&&std::max(full.gap,q[end].t-q[end-1].t)<=2000;
        return out;
    }
};
}
