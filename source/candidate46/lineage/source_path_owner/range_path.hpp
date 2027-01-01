#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <climits>
#include <stdexcept>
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
    // Bounded prefix/suffix extrema, not quote or trade records. A full
    // received block is built once in forward chronological order. A current
    // partial block extends only to the requested received frontier.
    struct Slot {int block=-1,done=0;bool sealed=false;
        std::array<Summary,span> prefix{},suffix{},leaf{};
    };
    std::array<Slot,slots> directory{};
    uint64_t raw_visits=0,equivalent_visits=0,block_builds=0,block_hits=0,requests=0,edge_hits=0;
    template<class Q> Summary one(const Q*q,int i){++raw_visits;return {q[i].b,q[i].a,q[i].t-q[i-1].t};}
    template<class Q> Slot& block(const Q*q,int id,int frontier,int want){
        auto&z=directory[id%slots];const int first=std::max(1,id*span),end=(id+1)*span;
        if(z.block!=id){z.block=id;z.done=0;z.sealed=false;++block_builds;}else ++block_hits;
        const int limit=end<=frontier?end:want;
        if(!z.sealed){
            for(int k=std::max(first,id*span+z.done);k<limit;++k){
                int a=k-id*span;z.leaf[a]=one(q,k);z.prefix[a]=z.leaf[a];
                if(k>first)z.prefix[a].merge(z.prefix[a-1]);
            }
            z.done=std::max(z.done,limit-id*span);
            if(limit==end){
                for(int k=end-1;k>=first;--k){int a=k-id*span;z.suffix[a]=z.leaf[a];if(k+1<end)z.suffix[a].merge(z.suffix[a+1]);}
                z.sealed=true;
            }
        }
        return z;
    }
    template<class Q> Summary range(const Q*q,int l,int r,int frontier){
        Summary out;if(l>=r)return out;
        if(l<1||r>frontier)throw std::logic_error("range prefix frontier");
        const int left=l/span,right=(r-1)/span;
        if(left==right){
            if(l==std::max(1,left*span)){auto&z=block(q,left,frontier,r);++edge_hits;return z.prefix[r-1-left*span];}
            if(r==(left+1)*span){auto&z=block(q,left,frontier,r);++edge_hits;return z.suffix[l-left*span];}
            auto&z=block(q,left,frontier,r);while(l<r)out.merge(z.leaf[l++-left*span]);return out;
        }
        if(l%span){auto&z=block(q,left,frontier,(left+1)*span);out.merge(z.suffix[l-left*span]);l=(left+1)*span;++edge_hits;}
        while(l+span<=r){auto&z=block(q,l/span,frontier,l+span);out.merge(z.prefix[span-1]);l+=span;}
        if(l<r){auto&z=block(q,l/span,frontier,r);out.merge(z.prefix[r-1-l]);++edge_hits;}
        return out;
    }
    template<class Q> std::array<int32_t,12> path(const Q*q,int j,int f){
        if(!q||f<0||f>j)throw std::logic_error("range path frontier");
        ++requests;const auto t=q[f].t;
        const auto le=[](int64_t ms,const Q&z){return ms<z.t;};
        const auto lt=[](const Q&z,int64_t ms){return z.t<ms;};
        int end=std::upper_bound(q+f+1,q+j+1,t+30000,le)-q;
        int lo15=std::lower_bound(q+f+1,q+end,t+15000,lt)-q;
        int hi15=std::upper_bound(q+lo15,q+end,t+15000,le)-q;
        auto early=range(q,f+1,lo15,j+1),equal=range(q,lo15,hi15,j+1),late=range(q,hi15,end,j+1);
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
