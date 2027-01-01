#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <stdexcept>
#include "maturity_packet.hpp"
#include "range_path.hpp"
namespace tl_sequence {
using namespace std;
inline int sgn(int a){return (a>0)-(a<0);}
// The exact authenticated original feature implementation is inserted by the
// isolated build. The only change is access through the received quote pointer.
// PINNED_FEATURE_BODY
class Owner {
    // Cache only the current and previous decision frontiers. A bounded cache
    // miss computes the exact original formula; no opportunity is dropped.
    struct Geometry{int left=-1;array<float,35>x{};};
    struct Clock{int at=-1,used=0;array<Geometry,32> rows{};};
    array<Clock,2> clocks{};
    struct Path{int fill=-1;array<int32_t,12>x{};};
    tl_range_path::Owner ranges;array<Path,32> paths{};int path_clock=-1,path_used=0;
    struct Score{int decision=-1,kind=-1;array<double,29> parent{};array<float,105> geometry{};array<double,163> output{};};
    array<Score,16> scores{};int score_clock=-1,score_used=0;
    uint64_t feature_calls=0,feature_hits=0,feature_visits=0,avoided_visits=0,sequence_calls=0,transition_calls=0,transition_triggers=0,copy_bytes_avoided=0,path_calls=0,path_hits=0,path_scans=0,path_reuses_from_full=0,score_calls=0,score_hits=0;
    template<class Q> void feature(const Q*q,int j,int l,float*out){
        if(l<0||j<l)throw logic_error("source sequence range");
        auto&c=clocks[j%2];if(c.at!=j){c.at=j;c.used=0;}
        ++feature_calls;
        for(int k=0;k<c.used;k++)if(c.rows[k].left==l){copy(c.rows[k].x.begin(),c.rows[k].x.end(),out);++feature_hits;avoided_visits+=j-l;return;}
        feat(q,j,l,out);feature_visits+=j-l;
        if(c.used<int(c.rows.size())){auto&r=c.rows[c.used++];r.left=l;copy_n(out,35,r.x.begin());}
    }
    void begin_path(int j){if(path_clock!=j){path_clock=j;path_used=0;}}
public:
    template<class Q> int sequence(const Q*q,int d,float*out){
        ++sequence_calls;copy_bytes_avoided+=uint64_t(d-max(0,d-512)+1)*sizeof(Q);
        for(int k=0;k<4;k++)feature(q,d,max(0,d-(8<<(2*k))),out+35*k);
        for(int k=4;k<6;k++){
            int64_t ts=q[d].t-(k==4?5000:30000);
            int l=lower_bound(q+max(0,d-512),q+d+1,ts,[](const Q&a,int64_t b){return a.t<b;})-q;
            feature(q,d,l,out+35*k);
        }return 1;
    }
    template<class Q> int trigger(const Q*q,int d,int j,int kind,float*out){
        ++transition_calls;
        if(!q||!out||d<0||j<=d||kind<0||kind>2)return -2;
        int64_t t=q[d].t;int spread=q[d].a-q[d].b,lim=kind==0?1000:kind==1?3000:5000;auto dt=q[j].t-t;
        if(dt>lim+2000||q[j].t-q[j-1].t>2000)return -1;
        bool fire=kind<2?dt>=lim:dt<=lim&&(abs(q[j].b+q[j].a-q[d].b-q[d].a)>=max(10,spread)||4*(q[j].a-q[j].b)<=3*spread);
        if(fire){
            ++transition_triggers;copy_bytes_avoided+=uint64_t(j-min(d,max(0,j-128))+1)*sizeof(Q);
            feature(q,j,d,out);feature(q,j,max(0,j-32),out+35);feature(q,j,max(0,j-128),out+70);return 1;
        }return kind==2&&dt>lim?-1:0;
    }
    template<class Fn> int score(Fn fn,int d,int j,int64_t dt,int64_t tt,const double*r,const float*x,int kind,double*out){
        ++score_calls;if(score_clock!=j){score_clock=j;score_used=0;}
        for(int k=0;k<score_used;k++){
            auto&z=scores[k];
            if(z.decision==d&&z.kind==kind&&!memcmp(z.parent.data(),r,29*sizeof(double))&&!memcmp(z.geometry.data(),x,105*sizeof(float))){
                copy(z.output.begin(),z.output.end(),out);++score_hits;return 1;
            }
        }
        if(!fn(r,dt,tt,x,kind,out))return 0;
        if(score_used<int(scores.size())){auto&z=scores[score_used++];z.decision=d;z.kind=kind;copy_n(r,29,z.parent.begin());copy_n(x,105,z.geometry.begin());copy_n(out,163,z.output.begin());}
        return 1;
    }
    void publish_path(int j,int f,const array<int32_t,12>&x){
        begin_path(j);
        for(int k=0;k<path_used;k++)if(paths[k].fill==f){
            if(paths[k].x!=x)throw logic_error("cooperative full/partial path mismatch");return;
        }
        if(path_used<int(paths.size())){paths[path_used++]={f,x};++path_reuses_from_full;}
    }
    template<class Q> int path(const Q*q,int j,int f,int32_t*out){
        ++path_calls;begin_path(j);
        for(int k=0;k<path_used;k++)if(paths[k].fill==f){copy(paths[k].x.begin(),paths[k].x.end(),out);++path_hits;return 1;}
        auto x=ranges.path(q,j,f);++path_scans;
        if(path_used<int(paths.size()))paths[path_used++]={f,x};copy(x.begin(),x.end(),out);return 1;
    }
    void report()const{fprintf(stderr,"SOURCE_SEQUENCE_OWNER sequences=%llu transition_checks=%llu transition_triggers=%llu feature_calls=%llu feature_hits=%llu feature_visits=%llu avoided_visits=%llu avoided_quote_copy_bytes=%llu path_calls=%llu path_hits=%llu path_scans=%llu path_maturity_seeds=%llu score_calls=%llu score_hits=%llu fixed_bytes=%zu\n",(unsigned long long)sequence_calls,(unsigned long long)transition_calls,(unsigned long long)transition_triggers,(unsigned long long)feature_calls,(unsigned long long)feature_hits,(unsigned long long)feature_visits,(unsigned long long)avoided_visits,(unsigned long long)copy_bytes_avoided,(unsigned long long)path_calls,(unsigned long long)path_hits,(unsigned long long)path_scans,(unsigned long long)path_reuses_from_full,(unsigned long long)score_calls,(unsigned long long)score_hits,sizeof(*this));fprintf(stderr,"SOURCE_RANGE_OWNER requests=%llu raw_visits=%llu equivalent_visits=%llu blocks_built=%llu blocks_reused=%llu fixed_bytes=%zu\n",(unsigned long long)ranges.requests,(unsigned long long)ranges.raw_visits,(unsigned long long)ranges.equivalent_visits,(unsigned long long)ranges.block_builds,(unsigned long long)ranges.block_hits,sizeof(ranges));}
};
}
