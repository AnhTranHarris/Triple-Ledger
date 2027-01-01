#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

// Exact integer sufficient statistics for the authenticated 35-coordinate V5
// sequence. No quote/price archive, no predictive approximation. Blocks
// contain increments only, and are constructed on first authorized demand.
namespace tl_seq_aggregate {
using I=int64_t;
inline int sign(I x){return (x>0)-(x<0);}
struct Summary {
    // Bound the absolute variation before performing any translated moment.
    // With V <= 32768, all original moment terms and translations are integral
    // and strictly below 2^53, including the original double accumulation.
    static constexpr I safe_variation=32768;
    I variation=0,p=0,sp=0,rv=0,ab=0,area=0,third=0,lead=0,serial=0,mass=0,spreadmass=0;
    int n=0,hi=0,lo=0,ih=0,il=0,balance_b=0,balance_a=0,balance_sp=0,flat=0,turnup=0,turndn=0,maxup=0,maxdn=0;
    int firstb=0,firsta=0,lastb=0,lasta=0,firsts=0,lasts=0;
    int first_run=0,last_run=0,prefix=0,suffix=0,nonzero=0;
    std::array<int,9> trans{};
    bool safe()const{return variation<=safe_variation;}
    template<class Q> static Summary scan(const Q*q,int l,int r){
        Summary z;z.ih=z.il=l;z.n=r-l;
        int run=0,prev=0,pdb=0,pda=0;
        I lastm=0;
        for(int i=l+1;i<=r;i++){
            I db=I(q[i].b)-q[i-1].b,da=I(q[i].a)-q[i-1].a,m=db+da,ds=da-db;
            z.variation+=std::abs(m)+std::abs(ds);
            if(!z.safe()){z.variation=safe_variation+1;return z;}
            int s=sign(m);I dt=std::min<I>(2000,q[i].t-q[i-1].t);
            if(i==l+1){z.firstb=int(db);z.firsta=int(da);z.firsts=s;}
            z.area+=z.p*ds-z.sp*m;
            z.third+=z.p*z.p*ds-2*z.p*z.sp*m;
            z.lead+=I(pdb)*da-I(pda)*db;z.serial+=lastm*m;
            pdb=int(db);pda=int(da);lastm=m;
            z.p+=m;z.sp+=ds;z.rv+=m*m;z.ab+=std::abs(m);z.mass+=I(s)*dt;
            z.spreadmass+=ds*dt;z.balance_b+=sign(db);z.balance_a+=sign(da);z.balance_sp+=sign(ds);
            z.flat+=s==0;
            if(z.p>z.hi){z.hi=int(z.p);z.ih=i;}if(z.p<z.lo){z.lo=int(z.p);z.il=i;}
            if(s){
                z.turnup+=prev<0&&s>0;z.turndn+=prev>0&&s<0;
                if(!z.nonzero)z.first_run=s;
                if(z.nonzero==z.prefix&&z.first_run==s)++z.prefix;
                ++z.nonzero;run=sign(run)==s?run+s:s;
                z.maxup=std::max(z.maxup,run);z.maxdn=std::max(z.maxdn,-run);
                z.last_run=s;z.suffix=std::abs(run);
            }
            ++z.trans[(prev+1)*3+s+1];prev=s;
        }
        z.lastb=pdb;z.lasta=pda;z.lasts=prev;
        return z;
    }
    void append(const Summary& b){
        if(!b.n)return;
        if(!n){*this=b;return;}
        if(!safe()||!b.safe()||variation+b.variation>safe_variation){variation=safe_variation+1;n+=b.n;return;}
        // Translate B's local path moments to A's endpoint before adding.
        third+=b.third+2*p*b.area-sp*(b.p*b.p-b.rv)+p*p*b.sp-2*p*sp*b.p;
        area+=b.area+p*b.sp-sp*b.p;
        lead+=b.lead+I(lastb)*b.firsta-I(lasta)*b.firstb;
        serial+=b.serial+(I(lastb)+lasta)*(I(b.firstb)+b.firsta);
        if(p+b.hi>hi){hi=int(p+b.hi);ih=b.ih;}if(p+b.lo<lo){lo=int(p+b.lo);il=b.il;}
        turnup+=b.turnup+(lasts<0&&b.firsts>0);turndn+=b.turndn+(lasts>0&&b.firsts<0);
        for(int k=0;k<9;k++)trans[k]+=b.trans[k];
        --trans[3+b.firsts+1];++trans[(lasts+1)*3+b.firsts+1];
        maxup=std::max(maxup,b.maxup);maxdn=std::max(maxdn,b.maxdn);
        if(nonzero&&b.nonzero&&last_run==b.first_run){
            int run=suffix+b.prefix;
            if(last_run>0)maxup=std::max(maxup,run);else maxdn=std::max(maxdn,run);
        }
        if(!nonzero){first_run=b.first_run;prefix=b.prefix;}
        else if(nonzero==prefix&&first_run==b.first_run)prefix+=b.prefix;
        if(b.nonzero){
            suffix=(b.nonzero==b.suffix&&last_run==b.last_run)?suffix+b.suffix:b.suffix;
            last_run=b.last_run;
        }
        nonzero+=b.nonzero;
        lastb=b.lastb;lasta=b.lasta;lasts=b.lasts;n+=b.n;
        variation+=b.variation;p+=b.p;sp+=b.sp;rv+=b.rv;ab+=b.ab;mass+=b.mass;spreadmass+=b.spreadmass;
        balance_b+=b.balance_b;balance_a+=b.balance_a;balance_sp+=b.balance_sp;flat+=b.flat;
    }
    template<class Q> void emit(const Q*q,int l,int d,float*out)const{
        const double P=p,SP=sp,RV=rv,AB=ab;
        const double den=1+std::sqrt(RV)+q[d].a-q[d].b,span=std::max(1.,double(q[d].t-q[l].t));
        int len=std::max(1,d-l);double early=0;
        if(l<d){int mid=l+std::max(1,(d-l)/2);early=double(I(q[mid].b)+q[mid].a-q[l].b-q[l].a);}
        int j=0;auto add=[&](double x){out[j++]=float(std::isfinite(x)?x:0);};
        add(P/den);add(SP/den);add(P/(AB+1));add((P-lo)/(1+hi-lo));add((hi-P)/(1+hi-lo));
        add((q[d].t-q[il].t)/span);add((q[d].t-q[ih].t)/span);add((ih-il)/double(len));add((P-2*early)/den);
        add(double(area)/(den*den));add(double(third)/(den*den*den));add(double(lead)/(1+RV));add(double(serial)/(1+RV));
        add(std::log1p(RV));add(std::log1p(span));add(std::log1p(len));add(double(mass)/span);add(double(spreadmass)/(span*den));
        add(balance_b/double(len));add(balance_a/double(len));add(balance_sp/double(len));add(flat/double(len));
        add(maxup/double(len));add(maxdn/double(len));add(turnup/double(len));add(turndn/double(len));
        for(int k=0;k<3;k++)for(int v=0;v<3;v++)add(double(trans[k*3+v])/(1+trans[k*3]+trans[k*3+1]+trans[k*3+2]));
    }
};
class Owner {
    // Aligned blocks of 8..512 increments. 1200-quote nominal resident
    // horizon; cache misses outside this window are still evaluated exactly,
    // never retaining more aggregate slots or deleting an opportunity.
    static constexpr int base=8,levels=7;
    static constexpr int count(int level){return (160>>level)+2;}
    static constexpr int offset(int level){int k=0;for(int i=0;i<level;i++)k+=count(i);return k;}
    struct Slot{int id=-1;Summary s{};};
    std::array<Slot,331> directory{};
    struct Edge{int block=-1,at=-1;Summary s{};};
    std::array<Edge,162> tails{};Edge head{};uint64_t edge_reuses=0;
 // Fixed 8..512 increment directory; no replay-length allocation.
    // Cache only a few exact composed interiors for the *current aligned*
    // right frontier. Raw edge handling is unchanged. Reuse a suffix interior
    // across count/time horizons and successive received decisions without
    // changing numerical authorization or the original short-window route.
    struct Core{int start=-1;Summary value{};};
    std::array<Core,8> core{};int core_end=-1,core_used=0,core_next=0;
    uint64_t core_hits=0,core_reused=0;
    Slot& slot(int i){return directory[i];}
    template<class Q> Summary raw(const Q*q,int l,int r){raw_visits+=r-l;return Summary::scan(q,l,r);}
    template<class Q> Summary prefix(const Q*q,int l,int r){
        int id=l/base;
        if(head.block==id&&head.at<=r){
            ++edge_reuses;
            if(head.at<r){head.s.append(raw(q,head.at,r));head.at=r;}
            return head.s;
        }
        auto z=raw(q,l,r);
        // A one-quote backwards request never rewinds the shared frontier.
        if(head.block!=id||r>head.at)head={id,r,z};
        return z;
    }
    template<class Q> Summary suffix(const Q*q,int l,int r){
        int id=l/base;auto&e=tails[id%tails.size()];
        if(e.block==id&&l<=e.at){
            ++edge_reuses;
            if(l<e.at){auto z=raw(q,l,e.at);z.append(e.s);e.s=z;e.at=l;}
            return e.s;
        }
        auto z=raw(q,l,r);e={id,l,z};return z;
    }
    template<class Q> const Summary& get(const Q*q,int level,int id){
        auto&z=slot(offset(level)+id%count(level));
        if(z.id==id){++block_hits;return z.s;}
        ++block_builds;
        if(!level)z.s=prefix(q,id*base,(id+1)*base);
        else{z.s=get(q,level-1,2*id);z.s.append(get(q,level-1,2*id+1));}
        z.id=id;return z.s;
    }
public:
    uint64_t raw_visits=0,equivalent_visits=0,block_builds=0,block_hits=0,queries=0,direct=0,fallbacks=0;
    template<class Q,class Ref> void feature(const Q*q,int d,int l,float*out,Ref ref){
        ++queries;equivalent_visits+=d-l;
        // Use exact integral sufficient statistics for short paths; retain the
        // original scalar reduction only on numerical overflow risk.
        if(d-l<16){++direct;auto v=raw(q,l,d);if(v.safe())v.emit(q,l,d,out);else{++fallbacks;raw_visits+=d-l;ref(q,d,l,out);}return;}
        Summary z;int a=l,end=std::min(d,((a+base-1)/base)*base);
        if(a<end){z=end%base==0?suffix(q,a,end):raw(q,a,end);a=end;}
        int aligned=d/base*base;
        if(a<aligned&&z.safe()){
            if(aligned!=core_end){core_end=aligned;core_used=core_next=0;}
            int start=a,cut=aligned,found=-1;
            for(int i=0;i<core_used;++i)if(core[i].start>=a&&core[i].start<cut){cut=core[i].start;found=i;if(cut==a)break;}
            Summary body;
            while(a<cut&&body.safe()){
                int level=0;while(level+1<levels&&a%(base<<(level+1))==0&&a+(base<<(level+1))<=cut)++level;
                body.append(get(q,level,a/(base<<level)));a+=base<<level;
            }
            if(found>=0&&body.safe()){body.append(core[found].value);++core_hits;core_reused+=aligned-cut;a=aligned;}
            if(body.safe()&&a==aligned&&cut!=start){int i;if(core_used<int(core.size()))i=core_used++;else{i=core_next;core_next=(core_next+1)%core.size();}core[i]={start,body};}
            z.append(body);
        }
        if(a<d&&z.safe())z.append(prefix(q,a,d));
        if(!z.safe()){
            ++fallbacks;raw_visits+=d-l;ref(q,d,l,out);return;
        }
        z.emit(q,l,d,out);
    }
    void report()const{std::fprintf(stderr,"SOURCE_SEQUENCE_CORE hits=%llu reused_increments=%llu\n",(unsigned long long)core_hits,(unsigned long long)core_reused);std::fprintf(stderr,"SOURCE_SEQUENCE_AGGREGATE queries=%llu direct=%llu raw_visits=%llu equivalent_visits=%llu block_builds=%llu block_hits=%llu numeric_fallbacks=%llu edge_reuses=%llu fixed_bytes=%zu\n",(unsigned long long)queries,(unsigned long long)direct,(unsigned long long)raw_visits,(unsigned long long)equivalent_visits,(unsigned long long)block_builds,(unsigned long long)block_hits,(unsigned long long)fallbacks,(unsigned long long)edge_reuses,sizeof(*this));}
};
}
