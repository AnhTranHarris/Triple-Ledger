#include <cstddef>
namespace tl_context {
// One pointer fits the small static TLS envelope. Direct C++ TLS access
// avoids hundreds of dynamic TLS resolver calls in the quote hot path.
#if defined(__ELF__) && defined(__GNUC__)
static thread_local __attribute__((tls_model("initial-exec"))) void* active=nullptr;
#else
static thread_local void* active=nullptr;
#endif
extern const std::size_t offsets[83];
template<std::size_t I,class T> inline T& get(T& ambient) noexcept {
 return active ? *reinterpret_cast<T*>(static_cast<char*>(active)+offsets[I]) : ambient;
}
}
// Single chronological quote stream. Frozen event scores are causal features only.
// No supplied exit ordinal, realized future value, coverage mask, or future exit timestamp.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <vector>
#include <limits>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "governor.hpp"
#include "dual_ledger.hpp"
#include "max_loss_ledger.hpp"
struct Q {int64_t t; int32_t b,a;};
static_assert(sizeof(Q)==16);
#include "sensing.hpp"
#include "topology.hpp"
#include "specialist.hpp"
#include "source_month.hpp"
#include "cooperative_learning.hpp"
#include "route_connection.hpp"
#include "advanced_sources.hpp"
#include "stage_runtime.hpp"
#include "passage_runtime.hpp"
#include "structural_runtime.hpp"
#include "early_runtime.hpp"
#include "received_runtime.hpp"
constexpr int CUT=26500, MAXAGE=30000, GAP=2000;
// Separate experimental protection authority; disabled reproduces R03.
static int watchdog_enabled=0; static int64_t watchdog_requests=0;
extern "C" void configure_watchdog(int m){tl_context::get<0>(watchdog_enabled)=m;tl_context::get<1>(watchdog_requests)=0;}
extern "C" int64_t watchdog_stat(){return tl_context::get<1>(watchdog_requests);}
// Broker mechanics only; original model weights and decisions are not refit.
static double leverage=50.;
extern "C" void configure_leverage(double v){tl_context::get<2>(leverage)=v;}
struct SessionWindow {int64_t start, entry_end, flatten, end;};
static const SessionWindow* windows=nullptr; static int window_count=0,cap_mode=0;
static int64_t session_denied=0,session_requests=0;
extern "C" void configure_governor(int cap,const SessionWindow*w,int count){tl_context::get<5>(cap_mode)=cap;tl_context::get<3>(windows)=w;tl_context::get<4>(window_count)=count;tl_context::get<6>(session_denied)=tl_context::get<7>(session_requests)=0;}
extern "C" int64_t governor_stat(int k){return k==0?tl_context::get<6>(session_denied):tl_context::get<7>(session_requests);}
static const SessionWindow* session_at(int64_t t){if(!tl_context::get<4>(window_count))return nullptr;auto it=std::upper_bound(tl_context::get<3>(windows),tl_context::get<3>(windows)+tl_context::get<4>(window_count),t,[](int64_t a,const SessionWindow&b){return a<b.start;});if(it==tl_context::get<3>(windows))return nullptr;--it;return t<it->end?it:nullptr;}
constexpr int H7[]={250,500,1000,2000,5000,10000,30000};
constexpr int T7[]={0,100,200,300,500};
constexpr int H9[]={500,2000,5000,10000}; // verified against original peak.cpp below
constexpr int T9[]={0,0,0,0,0,300,300,500,500,700,700,1000,1000};
constexpr int W[]={7000,14000,45000,120000}; constexpr double WT[]={.4,.3,.2,.1};
int cash(const Q*q,int f,int j,int s){return s?q[f].b-q[j].a-2:q[j].b-q[f].a-2;}
#include "e07_received.hpp"
#include "indicator_received.hpp"
#include "range05_received.hpp"
struct Rec {int64_t t; int act,mark,age; double value;};
struct Order {int ord=-1;int64_t t=-1;};

#include "cooperative_trail.hpp"
#include "opportunity.hpp"
struct Position {hgtrail::Track trailing;int coop_bin=-1,coop_phase=-1,coop_h7=-1,coop_h9=-1,coop_pe=-1,coop_h7ord=-1; float coop_h7score=0,coop_h7prob=0,coop_h7adj=0,coop_h7bonus=0,coop_h9score=0,coop_e_gain=0,coop_e_benefit=0,coop_e_util=0,coop_e_adv=0,coop_e_rho=0,coop_e_seq=0,coop_cu=0,coop_cb=0,coop_cg=0; int coop_eord=-1,coop_cord=-1,coop_kind=-1;int i,f,s,units=1,phase=0,act7=0,act9=0,row7=0,rowE=0,anchor=-1,mark9=0,age9=0,sh=-1;int target=0,floor=std::numeric_limits<int>::min();int64_t due=0, profit_deadline=0, session_flatten=INT64_MAX;Order order;bool gap=false,forced=false;double pred=0,margin=0,tail95=0;int tailmark=0;bool tailvalid=false; int protect=-1,protect_kind=-1,protect_mark=0,protect_age=0,protect_shadow=-1; double protect_close=0,protect_hold=0; int hi=INT32_MIN,lo=INT32_MAX,peak_j=-1,cliff_shadow=-1; unsigned seen=0; int prev_mark=0; int hold_anchor=-1,hold_act=0,hold_trend=0,hold_mark=0;bool hold_reached=false;bool prev_valid=false, override_seen=false; int64_t block_until=-1; int recovery_state=0,recovery_floor=INT_MIN;};
// Observer is downstream of inherited decisions. It can never veto a pending exit.
constexpr int CF=56;
struct CoopRow{int32_t i,j;float x[CF];};
// Original R08 opportunity-chain observation only. No policy or learner state changes.
struct R08FinancialRow{int32_t i,j,side,group,units,eligible;int64_t now;double balance,equity,margin;float x[84];};
static_assert(sizeof(CoopRow)==8+4*CF);
static FILE* coop_file=nullptr;static std::vector<CoopRow> coop_buf;
static int64_t coop_rows=0;
extern "C" int configure_coop_trace(const char*path){if(coop_file){fclose(coop_file);coop_file=nullptr;}tl_context::get<9>(coop_buf).clear();tl_context::get<8>(coop_rows)=0;if(path){coop_file=fopen(path,"wb");if(!coop_file)return 0;tl_context::get<9>(coop_buf).reserve(8192);}return 1;}
static void flush_coop(){if(coop_file&&!tl_context::get<9>(coop_buf).empty()){if(fwrite(tl_context::get<9>(coop_buf).data(),sizeof(CoopRow),tl_context::get<9>(coop_buf).size(),coop_file)!=tl_context::get<9>(coop_buf).size())std::abort();tl_context::get<9>(coop_buf).clear();}}
extern "C" int64_t finish_coop_trace(){flush_coop();if(coop_file){fclose(coop_file);coop_file=nullptr;}return tl_context::get<8>(coop_rows);}
template<class Fn>struct After{Fn fn;~After(){fn();}};template<class Fn>After(Fn)->After<Fn>;
struct Alt {int act=0,target=0,floor=std::numeric_limits<int>::min();Order order;bool done=false;int val=0;};
struct Shadow {int i,f,s,anchor,mark,age;int64_t due;bool gap=false,actual_done=false;int actual=0;std::array<Alt,6> alt;};
struct ProtectShadow {int s,f,kind,mark,age; int64_t due,deadline; bool gap=false,actual_done=false,alt_done=false; int actual=0,alt=0;};
struct State { // cents unless percent
 double bal,peak,min_eq,max_dd,max_dd_pct,min_bal,min_free,min_level,max_margin,max_open,quote_count;
};
constexpr int COLS=17; // accepted status, exit ord, request ord/ms, exit ms, net, gap, late, commits7, act9, forced, fill price, decision ord, max open at entry, known
void request(Position&p,int j,int64_t now){p.phase=3;p.order={j,now};}
void timer(Position&p,int64_t due){p.phase=3;p.order={-1,due};}
void wf_request(Position&p,int j,int64_t now,int line){if(getenv("TL_WF_TRACE"))fprintf(stderr,"WF_REQUEST %d %d %d %d %lld %d %d\n",p.i,p.f,p.s,j,(long long)now,line,p.phase);request(p,j,now);}
void wf_timer(Position&p,int64_t due,int j,int64_t now,int line){if(getenv("TL_WF_TRACE"))fprintf(stderr,"WF_TIMER %d %d %d %d %lld %lld %d %d\n",p.i,p.f,p.s,j,(long long)now,(long long)due,line,p.phase);timer(p,due);}
bool ready(const Order&o,int j,int64_t now,int latency){return o.t>=0 && (o.ord>=0?j>o.ord:now>o.t) && now>=o.t+latency;}
int t7(int a){return T7[(a-1)/14];}
void commit7(Position&p,int act,int64_t now,int64_t cap){p.phase=1;p.act7=act;p.target=t7(act)+(((act-1)/7)%2)*15;p.due=std::min(cap,now+H7[(act-1)%7]);}
void contract9(Position&p,int act,int mark,int spread,int64_t now,int64_t cap){p.phase=2;p.act9=act;p.target=act>=5?T9[act]+std::clamp(spread/2,5,30):std::numeric_limits<int>::max();p.floor=(act>=5&&(act-5)%2)?mark-std::max(45,mark/4):std::numeric_limits<int>::min();p.due=act<=4?std::min(cap,now+H9[act-1]):cap;}
static std::array<float,108> chain_reserve{};
extern "C" void configure_chain(const float* v){std::copy(v,v+108,tl_context::get<10>(chain_reserve).begin());}
static const float* entry_util=nullptr; static const float* exit_util=nullptr; static int policy=0;
extern "C" void configure_capital(const float*e,const float*x,int p){tl_context::get<11>(entry_util)=e;tl_context::get<12>(exit_util)=x;tl_context::get<13>(policy)=p;}
static double utility_at(const float*x,double r){constexpr double k[]={0,2,10,40};r=std::clamp(r,0.,40.);int j=1;while(j<3&&r>k[j])++j;double w=(r-k[j-1])/(k[j]-k[j-1]);return x[j-1]*(1-w)+x[j]*w;}

constexpr int F=28;
struct Node {double feature,threshold,left,right,value;};
static const Node* nodes=nullptr;static const int* roots=nullptr;static const int* ends=nullptr;static int cliff_mode=0;static bool collecting=false;
static std::vector<float> evidence;static int64_t new_count=0,cliff_actual_count=0,cliff_correct_count=0,episode_blocked=0;
extern "C" int64_t episode_blocks(){return tl_context::get<23>(episode_blocked);}

static void regime(const Q*q,int j,int s,double*out){
 const int w[]={7000,30000,120000};
 for(int k=0;k<3;k++){
  int l=j; double move=0,spread=q[j].a-q[j].b; int64_t gap=0;
  while(l>0 && q[l-1].t>=q[j].t-w[k]){move+=std::abs((int64_t(q[l].a)+q[l].b-q[l-1].a-q[l-1].b)*.005);gap=std::max(gap,q[l].t-q[l-1].t);--l;spread+=q[l].a-q[l].b;}
  double d=(int64_t(q[j].a)+q[j].b-q[l].a-q[l].b)*.005*(s?-1:1);
  out[5*k]=d;out[5*k+1]=move?d/move:0;out[5*k+2]=gap*.001;out[5*k+3]=(j-l)*1000.0/std::max<int64_t>(1,q[j].t-q[l].t);out[5*k+4]=spread/(100.*(j-l+1));
 }
}

constexpr int RF=60;
using ReleaseCallback=int(*)(const double*,int,int);
static ReleaseCallback release_cb=nullptr; static int ri=-1,rj=-1,ra=-1, rcollect=0, rmax=0, rchanged=0;
static std::vector<double> release_trace;
extern "C" void configure_release(int i,int j,int a,int collect,int max_changes,ReleaseCallback cb){tl_context::get<25>(ri)=i;tl_context::get<26>(rj)=j;tl_context::get<27>(ra)=a;tl_context::get<28>(rcollect)=collect;tl_context::get<29>(rmax)=max_changes;tl_context::get<24>(release_cb)=cb;tl_context::get<30>(rchanged)=0;tl_context::get<31>(release_trace).clear();}
extern "C" int release_rows(){return tl_context::get<31>(release_trace).size()/(RF+3);}
extern "C" const double* release_data(){return tl_context::get<31>(release_trace).data();}
extern "C" int release_changes(){return tl_context::get<30>(rchanged);}

extern "C" void configure_cliff(const Node*n,const int*r,const int*e,int mode,int collect){tl_context::get<14>(nodes)=n;tl_context::get<15>(roots)=r;tl_context::get<16>(ends)=e;tl_context::get<17>(cliff_mode)=mode;tl_context::get<18>(collecting)=collect;tl_context::get<19>(evidence).clear();tl_context::get<20>(new_count)=0;tl_context::get<21>(cliff_actual_count)=tl_context::get<22>(cliff_correct_count)=tl_context::get<23>(episode_blocked)=0;}
extern "C" int evidence_rows(){return tl_context::get<19>(evidence).size()/(F+2);}
extern "C" const float* evidence_data(){return tl_context::get<19>(evidence).data();}
extern "C" int64_t cliff_actions(){return tl_context::get<20>(new_count);}
extern "C" int64_t cliff_actual(){return tl_context::get<21>(cliff_actual_count);}
extern "C" int64_t cliff_correct(){return tl_context::get<22>(cliff_correct_count);}
struct CliffRecord{int64_t t;int side,role;double reserve,mark,age,value;};
struct CliffShadow{int f,s,role,anchor;double reserve,mark,age;int64_t due,deadline;bool gap=false,actual_done=false,alt_done=false;int actual=0,alt=0;};
static double util_cliff(double r){return r>=0?std::log1p(r):r;}

static double score(int head,const float*x){double v=0;for(int k=tl_context::get<16>(ends)[head];k<tl_context::get<16>(ends)[head+1];k++){int z=tl_context::get<15>(roots)[k];while(tl_context::get<14>(nodes)[z].feature>=0){auto &a=tl_context::get<14>(nodes)[z];z=int(x[int(a.feature)]<=a.threshold?a.left:a.right);}v+=tl_context::get<14>(nodes)[z].value;}return v;}
extern "C" double test_score(int head,const float*x){return score(head,x);}
static void feature(const Q*q,const Position&p,int j,double reserve,double buffer,int chaincode,int neg,float*x){
 int f=p.f,s=p.s,mark=cash(q,f,j,s);auto now=q[j].t; x[0]=s;x[1]=(now-q[f].t)*.001;x[2]=mark*.01;x[3]=p.hi*.01;x[4]=p.lo*.01;x[5]=(p.hi-mark)*.01;x[6]=(now-q[p.peak_j].t)*.001;x[7]=reserve;x[8]=reserve+mark*.01;x[9]=buffer;x[10]=p.phase;x[11]=(p.due-now)*.001;x[12]=(q[j].a-q[j].b)*.01;x[13]=(now-q[j-1].t)*.001;x[14]=p.gap;x[15]=chaincode;x[16]=neg*.01;x[17]=(q[j].a+q[j].b)*.005;
 const int w[]={250,1000,3000};for(int k=0;k<3;k++){int l=j;int64_t largest=0;double movement=0;while(l>0&&q[l-1].t>=now-w[k]){largest=std::max(largest,q[l].t-q[l-1].t);movement+=std::abs((q[l].a+q[l].b-q[l-1].a-q[l-1].b)*.005);--l;}double d=(q[j].a+q[j].b-q[l].a-q[l].b)*.005*(s?-1:1);x[18+3*k]=d;x[19+3*k]=largest*.001;x[20+3*k]=movement>0?d/movement:0;}
 x[27]=(now%86400000)/86400000.;
}
#include "holding_feedback.hpp"
#include "hft_received.hpp"
#include "plerci_received.hpp"
#include "watchdog_received.hpp"
#include "r03_received.hpp"
static const int*hold_off=nullptr;static const int8_t*hold_actions=nullptr,*hold_trends=nullptr;static const float*hold_pred=nullptr;static int hold_mode=0;static int64_t hold_stats[8]{};
extern "C" void configure_hold(const int*o,const int8_t*a,const int8_t*t,const float*p,int m){tl_context::get<32>(hold_off)=o;tl_context::get<33>(hold_actions)=a;tl_context::get<34>(hold_trends)=t;tl_context::get<35>(hold_pred)=p;tl_context::get<36>(hold_mode)=m;}
extern "C" int64_t holding_stat(int i){return i>=0&&i<8?tl_context::get<37>(hold_stats)[i]:-1;}
#include "runtime_replay.hpp"
#include <type_traits>
#include <stdexcept>
#include <mutex>
#include <memory>
#include <exception>
template<class T>void copy_slot(T& dst,const T& src){if constexpr(std::is_array_v<T>)std::copy(std::begin(src),std::end(src),std::begin(dst));else dst=src;}
struct GlobalBank {
 decltype(watchdog_enabled) v0{};
 decltype(watchdog_requests) v1{};
 decltype(leverage) v2{};
 decltype(windows) v3{};
 decltype(window_count) v4{};
 decltype(cap_mode) v5{};
 decltype(session_denied) v6{};
 decltype(session_requests) v7{};
 decltype(coop_rows) v8{};
 decltype(coop_buf) v9{};
 decltype(chain_reserve) v10{};
 decltype(entry_util) v11{};
 decltype(exit_util) v12{};
 decltype(policy) v13{};
 decltype(nodes) v14{};
 decltype(roots) v15{};
 decltype(ends) v16{};
 decltype(cliff_mode) v17{};
 decltype(collecting) v18{};
 decltype(evidence) v19{};
 decltype(new_count) v20{};
 decltype(cliff_actual_count) v21{};
 decltype(cliff_correct_count) v22{};
 decltype(episode_blocked) v23{};
 decltype(release_cb) v24{};
 decltype(ri) v25{};
 decltype(rj) v26{};
 decltype(ra) v27{};
 decltype(rcollect) v28{};
 decltype(rmax) v29{};
 decltype(rchanged) v30{};
 decltype(release_trace) v31{};
 decltype(hold_off) v32{};
 decltype(hold_actions) v33{};
 decltype(hold_trends) v34{};
 decltype(hold_pred) v35{};
 decltype(hold_mode) v36{};
 decltype(hold_stats) v37{};
 decltype(rt_feed) v38{};
 decltype(rt_n) v39{};
 decltype(rt_room) v40{};
 decltype(rt_written) v41{};
 decltype(rt_started) v42{};
 decltype(rt_completed) v43{};
 decltype(rt_error) v44{};
 decltype(rt_pending) v45{};
 decltype(hgtrail::variant) v46{};
 decltype(hgtrail::inherited_loss_weight) v47{};
 decltype(hgtrail::mode) v48{};
 decltype(hgtrail::entry) v49{};
 decltype(hgtrail::entry_n) v50{};
 decltype(hgtrail::shadow) v51{};
 decltype(hgtrail::shadow_n) v52{};
 decltype(hgtrail::stats) v53{};
 decltype(hgbranch::mode) v54{};
 decltype(hgbranch::target_i) v55{};
 decltype(hgbranch::target_j) v56{};
 decltype(hgbranch::nonoverlap) v57{};
 decltype(hgbranch::chain_allow) v58{};
 decltype(hgbranch::counts) v59{};
 decltype(hgbranch::snapshot) v60{};
 decltype(hgbranch::activated) v61{};
 decltype(hgbranch::seen) v62{};
 decltype(hgbranch::auto_side) v63{};
 decltype(hgbranch::auto_age) v64{};
 decltype(hgbranch::feature_snapshot) v65{};
 decltype(hggeo::mode) v66{};
 decltype(hggeo::source) v67{};
 decltype(hggeo::cache) v68{};
 decltype(hggeo::current) v69{};
 decltype(hggeo::current_side) v70{};
 decltype(hgwide::source) v71{};
 decltype(hgwide::cache) v72{};
 decltype(hgchain::records) v73{};
 decltype(hgchain::model_mode) v74{};
 decltype(hgchain::model_action) v75{};
 decltype(hgchain::model_risk) v76{};
 decltype(hgchain::granted) v77{};
 decltype(hgchain::stats) v78{};
 decltype(hgchain::traces) v79{};
 decltype(policy_lifecycle::pairs) v80{};
 decltype(policy_lifecycle::pair_n) v81{};
 decltype(policy_lifecycle::counters) v82{};
 GlobalBank(){
copy_slot(v0,watchdog_enabled);
copy_slot(v1,watchdog_requests);
copy_slot(v2,leverage);
copy_slot(v3,windows);
copy_slot(v4,window_count);
copy_slot(v5,cap_mode);
copy_slot(v6,session_denied);
copy_slot(v7,session_requests);
copy_slot(v8,coop_rows);
copy_slot(v9,coop_buf);
copy_slot(v10,chain_reserve);
copy_slot(v11,entry_util);
copy_slot(v12,exit_util);
copy_slot(v13,policy);
copy_slot(v14,nodes);
copy_slot(v15,roots);
copy_slot(v16,ends);
copy_slot(v17,cliff_mode);
copy_slot(v18,collecting);
copy_slot(v19,evidence);
copy_slot(v20,new_count);
copy_slot(v21,cliff_actual_count);
copy_slot(v22,cliff_correct_count);
copy_slot(v23,episode_blocked);
copy_slot(v24,release_cb);
copy_slot(v25,ri);
copy_slot(v26,rj);
copy_slot(v27,ra);
copy_slot(v28,rcollect);
copy_slot(v29,rmax);
copy_slot(v30,rchanged);
copy_slot(v31,release_trace);
copy_slot(v32,hold_off);
copy_slot(v33,hold_actions);
copy_slot(v34,hold_trends);
copy_slot(v35,hold_pred);
copy_slot(v36,hold_mode);
copy_slot(v37,hold_stats);
copy_slot(v38,rt_feed);
copy_slot(v39,rt_n);
copy_slot(v40,rt_room);
copy_slot(v41,rt_written);
copy_slot(v42,rt_started);
copy_slot(v43,rt_completed);
copy_slot(v44,rt_error);
copy_slot(v45,rt_pending);
copy_slot(v46,hgtrail::variant);
copy_slot(v47,hgtrail::inherited_loss_weight);
copy_slot(v48,hgtrail::mode);
copy_slot(v49,hgtrail::entry);
copy_slot(v50,hgtrail::entry_n);
copy_slot(v51,hgtrail::shadow);
copy_slot(v52,hgtrail::shadow_n);
copy_slot(v53,hgtrail::stats);
copy_slot(v54,hgbranch::mode);
copy_slot(v55,hgbranch::target_i);
copy_slot(v56,hgbranch::target_j);
copy_slot(v57,hgbranch::nonoverlap);
copy_slot(v58,hgbranch::chain_allow);
copy_slot(v59,hgbranch::counts);
copy_slot(v60,hgbranch::snapshot);
copy_slot(v61,hgbranch::activated);
copy_slot(v62,hgbranch::seen);
copy_slot(v63,hgbranch::auto_side);
copy_slot(v64,hgbranch::auto_age);
copy_slot(v65,hgbranch::feature_snapshot);
copy_slot(v66,hggeo::mode);
copy_slot(v67,hggeo::source);
copy_slot(v68,hggeo::cache);
copy_slot(v69,hggeo::current);
copy_slot(v70,hggeo::current_side);
copy_slot(v71,hgwide::source);
copy_slot(v72,hgwide::cache);
copy_slot(v73,hgchain::records);
copy_slot(v74,hgchain::model_mode);
copy_slot(v75,hgchain::model_action);
copy_slot(v76,hgchain::model_risk);
copy_slot(v77,hgchain::granted);
copy_slot(v78,hgchain::stats);
copy_slot(v79,hgchain::traces);
copy_slot(v80,policy_lifecycle::pairs);
copy_slot(v81,policy_lifecycle::pair_n);
copy_slot(v82,policy_lifecycle::counters);
}
};
static_assert(std::is_standard_layout_v<GlobalBank>,"context offsets require standard layout");
namespace tl_context {const std::size_t offsets[83]={offsetof(GlobalBank,v0),
offsetof(GlobalBank,v1),
offsetof(GlobalBank,v2),
offsetof(GlobalBank,v3),
offsetof(GlobalBank,v4),
offsetof(GlobalBank,v5),
offsetof(GlobalBank,v6),
offsetof(GlobalBank,v7),
offsetof(GlobalBank,v8),
offsetof(GlobalBank,v9),
offsetof(GlobalBank,v10),
offsetof(GlobalBank,v11),
offsetof(GlobalBank,v12),
offsetof(GlobalBank,v13),
offsetof(GlobalBank,v14),
offsetof(GlobalBank,v15),
offsetof(GlobalBank,v16),
offsetof(GlobalBank,v17),
offsetof(GlobalBank,v18),
offsetof(GlobalBank,v19),
offsetof(GlobalBank,v20),
offsetof(GlobalBank,v21),
offsetof(GlobalBank,v22),
offsetof(GlobalBank,v23),
offsetof(GlobalBank,v24),
offsetof(GlobalBank,v25),
offsetof(GlobalBank,v26),
offsetof(GlobalBank,v27),
offsetof(GlobalBank,v28),
offsetof(GlobalBank,v29),
offsetof(GlobalBank,v30),
offsetof(GlobalBank,v31),
offsetof(GlobalBank,v32),
offsetof(GlobalBank,v33),
offsetof(GlobalBank,v34),
offsetof(GlobalBank,v35),
offsetof(GlobalBank,v36),
offsetof(GlobalBank,v37),
offsetof(GlobalBank,v38),
offsetof(GlobalBank,v39),
offsetof(GlobalBank,v40),
offsetof(GlobalBank,v41),
offsetof(GlobalBank,v42),
offsetof(GlobalBank,v43),
offsetof(GlobalBank,v44),
offsetof(GlobalBank,v45),
offsetof(GlobalBank,v46),
offsetof(GlobalBank,v47),
offsetof(GlobalBank,v48),
offsetof(GlobalBank,v49),
offsetof(GlobalBank,v50),
offsetof(GlobalBank,v51),
offsetof(GlobalBank,v52),
offsetof(GlobalBank,v53),
offsetof(GlobalBank,v54),
offsetof(GlobalBank,v55),
offsetof(GlobalBank,v56),
offsetof(GlobalBank,v57),
offsetof(GlobalBank,v58),
offsetof(GlobalBank,v59),
offsetof(GlobalBank,v60),
offsetof(GlobalBank,v61),
offsetof(GlobalBank,v62),
offsetof(GlobalBank,v63),
offsetof(GlobalBank,v64),
offsetof(GlobalBank,v65),
offsetof(GlobalBank,v66),
offsetof(GlobalBank,v67),
offsetof(GlobalBank,v68),
offsetof(GlobalBank,v69),
offsetof(GlobalBank,v70),
offsetof(GlobalBank,v71),
offsetof(GlobalBank,v72),
offsetof(GlobalBank,v73),
offsetof(GlobalBank,v74),
offsetof(GlobalBank,v75),
offsetof(GlobalBank,v76),
offsetof(GlobalBank,v77),
offsetof(GlobalBank,v78),
offsetof(GlobalBank,v79),
offsetof(GlobalBank,v80),
offsetof(GlobalBank,v81),
offsetof(GlobalBank,v82)};}

static std::mutex event_mutex;
#include "owner_abi.hpp"
using H06R4WMature = int(*)(int,int,int,int,int,int,const int64_t*);
using H06R4UObserve = int(*)(int,int,int,int,int,int,int*);
using H06R4UResolved = int(*)(int,int,int,int,int,const int*);
struct H06R4UActive {int id,fill,actual_side,side,observed=-1;std::array<int,26> bar{};std::array<int,13> req{};std::array<bool,13> done{};};
using H06R4TFill = int(*)(int,int,int);
using H06R4BObserve=int(*)(int,int,int,int,int,int,int,int,int);
using H06R4BResolved=int(*)(int,int,int,int,int,int,int,int,int);
struct H06R4BContract {int event,action,up,down,trigger=-1,type=3;int64_t until;};
struct H06R4BClock {int lastj,lastband,laststate,count;};
using H06R4EObserve=int(*)(int,int,int,int,int,int,int,int,int,int,int,int,int,int,int);
struct H06R4EPair {int event,age,horizon,latency,immediate=-1,trigger=-1,later=-1;int64_t target;};
struct H06R4ERow {int32_t id,side,event,age,horizon,latency,immediate,trigger,later,now_cash,later_cash;};
namespace h06r4f_original { using ::Q; using namespace std;
int lower(const Q*q,int n,int64_t t){return lower_bound(q,q+n,t,[](const Q&v,int64_t w){return v.t<w;})-q;}
int mark(const Q*q,int u,int j,int side){return side?q[u].b-q[j].a-2:q[j].b-q[u].a-2;}
void features(const Q*q,int n,int u,int j,int side,int hi,int lo,int peak,bool ever,float*z){
 int sg=side?-1:1, v=mark(q,u,j,side), cost=max(10,q[u].a-q[u].b+2);double range=max(1,hi-lo),mid=(q[j].a+q[j].b)*.5;
 z[0]=1;z[1]=(q[j].t-q[u].t)/30000.;z[2]=tanh(v/100.);z[3]=tanh(hi/100.);z[4]=tanh(lo/100.);z[5]=tanh((hi-v)/100.);z[6]=(v-lo)/range;z[7]=(hi-v)/range;z[8]=tanh((q[j].t-q[peak].t)/3000.);z[9]=tanh((q[j].a-q[j].b)/50.);z[10]=tanh((q[j].a-q[j].b-q[u].a+q[u].b)/50.);z[11]=ever;z[12]=tanh((q[j].t-q[j-1].t)/500.);
 int windows[]={250,1000,3000,5000};for(int w=0;w<4;w++){int k=max(0,lower(q,n,q[j].t-windows[w])-1); k=min(k,j);double p=(q[k].a+q[k].b)*.5, high=p,low=p,travel=0,sum=p,prev=p;for(int l=k+1;l<=j;l++){double a=(q[l].a+q[l].b)*.5;high=max(high,a);low=min(low,a);travel+=abs(a-prev);prev=a;sum+=a;}double atr=max(double(cost),high-low);int i=13+w*4;z[i]=tanh(sg*(mid-p)/atr);z[i+1]=sg*(mid-p)/(travel+1);z[i+2]=tanh(sg*(mid-sum/(j-k+1))/atr);z[i+3]=tanh(log1p(atr/cost)/3);}
}
}
struct H06R4FRow {int32_t id,fill,side,actual,event,slot,group,actual_open,actual_request;int32_t cash[3],settle[3];float x[29];};
struct H06R4FPath {int32_t id,fill,side,last,best=-1000000000,worst=1000000000,terminal=-1,terminal_fill[3]={-1,-1,-1};};
struct H06R4FPending {size_t row;unsigned mask=0;};
struct H06R4DRow {int32_t id,side,event,horizon,latency,trigger,settle,delta,minimum,maximum;};
struct H06R4DContract {int event,base,minimum,maximum,horizon,trigger=-1;int64_t target;bool nominal=false;};
struct H06R4BActive {int id,fill,actual,side,hi,lo,lastj,lastband=0,laststate=-1,count=0;bool ever=false;int strict_hi=INT32_MIN,strict_lo=INT32_MAX;std::vector<H06R4BContract> contracts;std::vector<H06R4BClock> branches;std::vector<H06R4DContract> surface;int atlas_age=0;std::vector<H06R4EPair> atlas;int seq_slot=0,seq_peak=-1,seq_path=-1;std::vector<H06R4FPending> seq_pending;};
using H06R4NObserve = int(*)(int,int,int,int,unsigned,int);
struct H06R4NActive {int id,fill,side,next_age=0;};
using H06R4RObserve = int(*)(int,int,int,int,unsigned,int);
struct H06R4RActive {int id,fill,side,next_age=0;};
// Native source-to-execution event interface, independent of model families.
struct NativeLifecycleEvent {
 int64_t id,fill,decision_quote,received_quote,time,side,units,unit_cash,kind;
};
using NativeLifecycleSink=int(*)(void*,const NativeLifecycleEvent*);
struct NativeHftMenu {
 int count,trend;int8_t fixed[4],action[70];float pred[210],score9[13],pred9[13];uint8_t mask9[13];float native_ref,native_immediate,native_continuation,native_anchor,native_stop,native_stop_ready;
};
using NativeHftSource=int(*)(void*,int,int,int,int,int,NativeHftMenu*);
using NativeProtectionSource=int(*)(void*,int,int,int,int,int*,float*);
using NativeCapitalSource=int(*)(void*,int,int,float*);
struct PairSense42{
 hg42::Sensing sensor;
 int64_t packet_at=-2;
 std::array<float,180> features{};
 std::array<int64_t,80> clocks{};
 uint64_t updates=0,packets=0,reuses=0;
 void receive(int j,Q q){sensor.receive(j,q);++updates;}
 void packet(float*f,int64_t*c){
  if(packet_at!=sensor.ordinal){sensor.fast.features(features.data());clocks=sensor.clocks.view();packet_at=sensor.ordinal;++packets;}
  else ++reuses;
  std::copy(features.begin(),features.end(),f);std::copy(clocks.begin(),clocks.end(),c);
 }
};
#include "order_receipt.hpp"
#include "active_shadow.hpp"
#include "winner_path.hpp"
#include "motif.hpp"
#include "profit_cooperation.hpp"
struct ReplayState;
static void mp_update(ReplayState&,const Position&,int);
static int mp_advice(ReplayState&,const Position&,int,int);
struct ReplayState {
 int ph_id=-1,ph_quote=-1;int64_t ph_time=-1;float ph_ref=0,ph_immediate=0,ph_cont=0,ph_stop=0,ph_stop_ready=0;bool mp_enabled=false;mpwinner::Path mp_path;int mp_identity=-1,mp_j=-1;
 float mp_context_values[16]{};int mp_context_id=-1;std::vector<peak10::Cell> mp_table;uint64_t mp_stats[3]{},mp_hard=0,mp_early=0;
 // Market-clock expiry scheduled by the oldest resident record. A producer
 // invalidates the deadline at delivery; no historical copy or periodic reset.
 int64_t hft_books_due=INT64_MIN,protection_books_due=INT64_MIN;
 bool flat_mark_valid=false;double flat_mark_balance=0.;
 template<class Books>static void retire_books(Books&books,int64_t now,int64_t&due){
  for(auto&b:books){
   while(!b.empty()&&now-b.front().t>120000)b.pop_front();
   if(!b.empty())due=std::min(due,b.front().t+120001);
  }
 }

 OrderReceiptOwner order_receipts;
 struct PairSchedule{int ordinal=-1,fill=INT_MAX,chosen=-1;};
 PairSchedule pair_owned_schedule;const PairSchedule* pair_schedule=nullptr;
 int fill_at(int id)const{return pair_schedule?(id>=0&&id/2==pair_schedule->ordinal?pair_schedule->fill:INT_MAX):f[id];}
 int side_at(int id)const{return pair_schedule?id%2:side[id];}
 int parent_at(int id)const{return pair_schedule?pair_schedule->chosen:cap31_old[id];}

 struct CanonicalBookView{int j=-2;int64_t t=-1;hg41::View dual{},loss{};uint64_t built=0,reused=0;};
 CanonicalBookView book_view;CanonicalBookView*equivalent_view=nullptr;
 bool book_equivalent=true;
 uint64_t book_splits=0,book_rejoins=0;
 std::array<NativeLifecycleEvent,12> pair_events{};size_t pair_event_n=0;
 const CanonicalBookView&view_for(int j,int64_t t){
  auto&v=equivalent_view?*equivalent_view:book_view;
  if(v.j==j&&v.t==t){++v.reused;return v;}
  if(dl41.last<0){if(j!=0)throw std::logic_error("book bootstrap frontier");v.dual={};v.loss={};}
  else{if(dl41.last!=j||loss_book.last!=j)throw std::logic_error("book view frontier");v.dual=dl41.view(j,t);v.loss=loss_book.view(j,t);}
  v.j=j;v.t=t;++v.built;return v;
 }

 const uint8_t* native_trail_valid=nullptr; int native_trail_rows=0;uint64_t native_drained=0,native_trail_digest=14695981039346656037ULL;
 using NativeTrailLookup=const float*(*)(void*,int);
 NativeTrailLookup native_trail_lookup=nullptr;void*native_trail_context=nullptr;
 bool qualified_trail(int i)const{return native_trail_lookup?native_trail_lookup(native_trail_context,i)!=nullptr:!native_trail_valid||(i>=0&&i<native_trail_rows&&native_trail_valid[i]);}
 const float* trail_source_frame(int i)const{
  if(native_trail_lookup)return native_trail_lookup(native_trail_context,i);
  return qualified_trail(i)&&tl_context::get<49>(hgtrail::entry)&&i<tl_context::get<50>(hgtrail::entry_n)?tl_context::get<49>(hgtrail::entry)+int64_t(i)*hgtrail::ENTRY_F:nullptr;
 }
 NativeProtectionSource protection_source=nullptr;NativeCapitalSource capital_source=nullptr;void*protection_context=nullptr;

 NativeHftSource hft_source=nullptr;void*hft_context=nullptr;
 int hft_off[2]{},hft_trend_placeholder=0;int8_t hft_actions[70]{},hft_trend[1]{};float hft_prediction[210]{};

 NativeLifecycleSink native_lifecycle_sink=nullptr;
 void* native_lifecycle_context=nullptr;
 void emit_lifecycle(int kind,int id,int fill,int now,int side,int units,int cash) {
  if(!native_lifecycle_sink)return;
  const NativeLifecycleEvent e{ id,fill,fill-1,now,q[now].t,side,units,cash,kind };
  if(order_receipts.enabled()){if(pair_event_n==pair_events.size())throw std::logic_error("pair lifecycle event overflow");pair_events[pair_event_n++]=e;}
  if(native_lifecycle_sink(native_lifecycle_context,&e)!=1)throw std::logic_error("native lifecycle consumer failed");
 }

 bool current_packet_only=false;
 hg41::PairVirtualDelivery joint_profit,joint_loss;
 int hft_delivery_mask=3;
 uint64_t h7_callbacks=0,h7_suppressed=0,h9_callbacks=0,h9_suppressed=0;

 size_t packet_slot(size_t k)const{return current_packet_only?0:k;}
 size_t packet_count()const{return current_packet_only?1:size_t(N/2);}

 OwnerStep owner_step=nullptr;OwnerViews owner_views=nullptr;void*owner_context=nullptr;OwnerSnapshot owner_snapshot{};int64_t owner_active_id=-1;int owner_local_id=-1;
 GlobalBank bank;
 const Q*q;
int n;
int real_n;
const int*f;
const int8_t*side;
int N;
const int*off7;
const int*j7;
const int8_t*ch7;
const int*off9;
const int*j9;
const float*score9;
const float*pred9;
const uint8_t*mask9;
int mode;
int lat;
int risk;
const int*offE;
const int*jE;
const int8_t*eventE;
const float*forecastE;
double prior_mean;
double loss_weight;
double buffer;
int earlyMode;
int guard;
int start_j;
 State st{}; std::vector<int64_t> receipt; std::array<int64_t,36> diagnostics{};
 std::vector<hgtrail::Episode> episodes;std::vector<int64_t> evidence_out;
 H06R4RObserve h06r4r_observe=nullptr;
 H06R4NObserve h06r4n_observe=nullptr;
 std::vector<H06R4NActive> h06r4n_active;
 int64_t h06r4n_deliveries=0;
 H06R4BObserve h06r4b_observe=nullptr; H06R4BResolved h06r4b_resolved=nullptr;
 std::vector<H06R4BActive> h06r4b_active;
 int64_t h06r4b_events=0,h06r4b_resolutions=0;
 bool h06r4d_enabled=false;std::vector<H06R4DRow> h06r4d_rows;
 H06R4EObserve h06r4e_observe=nullptr;int64_t h06r4e_events=0;std::vector<H06R4ERow> h06r4e_rows;
 bool h06r4f_enabled=false;std::vector<H06R4FRow> h06r4f_rows;std::vector<H06R4FPath> h06r4f_paths;
 H06R4TFill h06r4t_fill=nullptr;
 int64_t h06r4t_deliveries=0;
 H06R4UObserve h06r4u_observe=nullptr; H06R4UResolved h06r4u_resolved=nullptr;
 std::vector<H06R4UActive> h06r4u_active;
 int64_t h06r4u_observations=0,h06r4u_resolutions=0;
 H06R4WMature h06r4w_mature=nullptr;
 std::deque<size_t> h06r4w_pending;
 int64_t h06r4w_deliveries=0;

 std::vector<H06R4RActive> h06r4r_active;
 size_t h06r4r_seen=0;
 int64_t h06r4r_deliveries=0;

 // Original R08-H3 first-commit witness, observation only.
 std::vector<std::array<int,2>> r08_commit_records;
 int next=0,skip_i=-1,lane_mode=0,rebound_i=-1; bool finalized=false,failed=false; size_t source_cursor=0;
 bool seqRoute=false;
 int chaincode=0;std::array<int,3> lastclose{};int chainpos=0;
 std::vector<Position> open;ActiveShadowRows<Shadow> shadows;
 std::vector<int> active_shadows;std::array<std::deque<Rec>,2> actual,correct;std::vector<std::pair<int,Rec>> pend_actual,pend_correct;
 hgtrail::Learner trail;HoldBook hold;hghft::Journal hft_journal;hgplerci::Journal plerci_journal;hgwatch::Journal watchdog_journal;hgr03::Journal r03_journal;int cursor=0;double protection_floor=-1.,episode_debt=0.;bool episode_started=false;
 std::array<std::deque<CliffRecord>,2> ca,cc;std::vector<CliffRecord> pend_ca,pend_cc;double pending_debt=0.;ActiveShadowRows<CliffShadow> cs;std::vector<int> active_cs;
 std::array<std::deque<Rec>,2> prot_actual,prot_correct;std::vector<std::pair<int,Rec>> pa,pc;
 ActiveShadowRows<ProtectShadow> ps;std::vector<int> active_ps;std::deque<int64_t> attempts;
 RuntimeReplay rt;
 std::shared_ptr<PairSense42> sense42=std::make_shared<PairSense42>();bool pair_defer_sense=false;std::vector<float> sense42_features;std::vector<int64_t> sense42_clocks;
 hg43::Specialist sp43; std::vector<float> top43;
 hg41::Ledger dl41; std::vector<int64_t> dl41_views, dl41_authority; int dl41_mode=0;
 maxloss::Ledger loss_book; hg43::Specialist loss_specialist; std::vector<int64_t> loss_views;
 hg43::Specialist dual_on_loss,loss_on_dual;
 const uint8_t* loss_available=nullptr; const int64_t* loss_fit_end=nullptr;
 bool loss_masked=false,entry_peers=false;
 // Additive joint decision port. The original entry path remains the control.
 // A separately qualified cooperative consumer can return a direction, never a
 // destructive-path label or an independent admission veto. No default fusion.
 using JointEntryConsumer=int(*)(void*,int,int64_t,int64_t,int,int,int,int*);
 JointEntryConsumer joint_entry_consumer=nullptr;
 bool joint_entry_authority=false,joint_entry_live=false;
 bool joint_full_offer_research=false;
 bool native_forward_schedule=false;
 hgsource::Catalog source_catalog;
 std::vector<int> native_dynamic_fills;
 std::vector<int8_t> native_dynamic_sides;
 std::vector<int> native_empty_offsets;
 std::array<int64_t,5> joint_offer_coverage{}; // scheduled, native, matched, scheduled-only, native-only
 std::vector<std::array<int64_t,2>> joint_offer_gaps;
 int joint_entry_k=-1; int64_t joint_entry_d=-1;
 std::vector<std::array<int64_t,8>> joint_entry_journal;

 hg3::Framework reciprocal;
 hg3::Framework* shared_learning=nullptr;
 uint64_t learning_built=0,learning_delivered=0,learning_forks=0,learning_expiration_reused=0,learning_qc_fields=0;
 hg3::Framework& learning(){return shared_learning?*shared_learning:reciprocal;}
 const hg3::Framework& learning()const{return shared_learning?*shared_learning:reciprocal;}
 void split_learning(){if(shared_learning){reciprocal.fork_learning_from(*shared_learning);shared_learning=nullptr;++learning_forks;}}

 hgadvanced::Source advanced;
 hgrange05::Observer range05;
 hgrange05full::Clock range05full;
 hge07::Observer e07;
 hge07::Policy e07policy;
 hgstage19::Observer stage19;
 hgpass::Observer passage;
 hgstruct::Observer structural;
 hgearly::Observer early;
 hgreceived::Observer received_lifecycle;
 hgroute3::Connection routes; const hgroute3::Frame* route_frames=nullptr; hgroute3::SourceCallback route_source=nullptr;
 int cap31_mode=0,cap31_cond=0,cap31_override_i=-1,cap31_override_action=-2;
 const float*cap31_scores=nullptr;const int8_t*cap31_old=nullptr;const int8_t*cap31_oracle=nullptr;double cap31_th[2]={0,0};
 std::vector<int8_t> cap31_chosen;std::vector<int64_t> cap31_trace;
 bool r05_receive=false;std::vector<CoopRow> r05_records;
 bool r08_financial_receive=false;std::vector<R08FinancialRow> r08_financial_records;


 ReplayState(const Q*q_in, int n_in, int real_n_in, const int*f_in, const int8_t*side_in, int N_in, const int*off7_in, const int*j7_in, const int8_t*ch7_in, const int*off9_in, const int*j9_in, const float*score9_in, const float*pred9_in, const uint8_t*mask9_in, int mode_in, int lat_in, int risk_in, State*state_in, int64_t*out_in, int64_t*diag_in, const int*offE_in, const int*jE_in, const int8_t*eventE_in, const float*forecastE_in, double prior_mean_in, double loss_weight_in, double buffer_in, int earlyMode_in, int guard_in, int start_j_in):receipt(size_t(N_in)*COLS),evidence_out(size_t(tl_context::get<40>(rt_room))*12){
 q=q_in;n=n_in;real_n=real_n_in;f=f_in;side=side_in;N=N_in;off7=off7_in;j7=j7_in;ch7=ch7_in;off9=off9_in;j9=j9_in;score9=score9_in;pred9=pred9_in;mask9=mask9_in;mode=mode_in;lat=lat_in;risk=risk_in;offE=offE_in;jE=jE_in;eventE=eventE_in;forecastE=forecastE_in;prior_mean=prior_mean_in;loss_weight=loss_weight_in;buffer=buffer_in;earlyMode=earlyMode_in;guard=guard_in;start_j=start_j_in;
 if(!q||!f||!side||!state_in||!out_in||!diag_in||N<0||start_j<1||start_j>n||real_n>n||real_n<0)throw std::invalid_argument("bad inputs");
 if(coop_file||hgtrail::out||hgtrail::commits||tl_context::get<18>(collecting)||tl_context::get<28>(rcollect)||tl_context::get<66>(hggeo::mode)||tl_context::get<54>(hgbranch::mode)||tl_context::get<74>(hgchain::model_mode)||tl_context::get<46>(hgtrail::variant)>=11)throw std::invalid_argument("unsupported active configuration");
 st=*state_in;flat_mark_valid=false;hft_books_due=protection_books_due=INT64_MIN;std::copy(out_in,out_in+size_t(N)*COLS,receipt.begin());std::copy(diag_in,diag_in+36,diagnostics.begin());
 lane_mode=tl_context::get<48>(hgtrail::mode);next=start_j;seqRoute=earlyMode==13;if(seqRoute)earlyMode=12;
 open.reserve(6);shadows.reserve(128);active_shadows.reserve(100);trail.quotes=q;hold.off=tl_context::get<32>(hold_off);hold.act=tl_context::get<33>(hold_actions);hold.trend=tl_context::get<34>(hold_trends);hold.pred=tl_context::get<35>(hold_pred);hold.mode=tl_context::get<36>(hold_mode);
 }
 struct Activation{ReplayState& a;int64_t* oldrt;void* oldctx;decltype(hgtrail::incremental_sink) oldsink;hgsource::Scope source_scope;Activation(ReplayState& x):a(x),oldrt(rt_results),oldctx(tl_context::active),oldsink(hgtrail::incremental_sink),source_scope(x.source_catalog){tl_context::active=&a.bank;hgtrail::incremental_sink=tl_context::get<48>(hgtrail::mode)?&a.episodes:nullptr;rt_results=a.evidence_out.data();}~Activation(){hgtrail::incremental_sink=oldsink;rt_results=oldrt;tl_context::active=oldctx;}};
 bool check_rebind(int i,const int8_t*ss,const int*o7,const int*jj7,const int8_t*c7,const int*o9,const int*jj9,const float*sc9,const float*pr9,const uint8_t*mk9,const int*oe,const int*je,const int8_t*ke,const float*fe,const int*ho,const int8_t*ha,const int8_t*ht,const float*hp,const float*ep){
  if(finalized||failed||rebound_i>=0||skip_i>=0||!ss||!o7||!jj7||!c7||!o9||!jj9||!sc9||!pr9||!mk9||!oe||!je||!ke||!fe||!ho||!ha||!ht||!hp||!ep||i<0||i>=N||i!=cursor||f[i]!=next||(i>0&&f[i-1]>=next)||!seqRoute||off7[0]||off9[0]||offE[0]||o7[0]||o9[0]||oe[0])return false;
  Activation active(*this);if(tl_context::get<39>(rt_n)||!tl_context::get<11>(entry_util)||!hold.enabled()||ss[i]!=1-side[i])return false;
  auto eq=[](const auto*a,const auto*b,int64_t n){return n>=0&&std::memcmp(a,b,size_t(n)*sizeof(*a))==0;};
  for(int k=0;k<N;++k){if(k==i){if(k>0&&(o7[k]!=off7[k]||o9[k]!=off9[k]||oe[k]!=offE[k]))return false;continue;}if(ss[k]!=side[k])return false;
   int x=off7[k],y=o7[k],z=off7[k+1]-x;if(z!=o7[k+1]-y||!eq(j7+x,jj7+y,z)||!eq(ch7+4LL*x,c7+4LL*y,4LL*z)||!eq(hold.trend+x,ht+y,z))return false;
   for(int t=0;t<z;++t){int l=hold.off[x+t],r=ho[y+t],nn=hold.off[x+t+1]-l;if(nn!=ho[y+t+1]-r||!eq(hold.act+l,ha+r,nn)||!eq(hold.pred+3LL*l,hp+3LL*r,3LL*nn))return false;}
   x=off9[k];y=o9[k];z=off9[k+1]-x;if(z!=o9[k+1]-y||!eq(j9+x,jj9+y,z)||!eq(score9+13LL*x,sc9+13LL*y,13LL*z)||!eq(pred9+13LL*x,pr9+13LL*y,13LL*z)||!eq(mask9+13LL*x,mk9+13LL*y,13LL*z))return false;
   x=offE[k];y=oe[k];z=offE[k+1]-x;if(z!=oe[k+1]-y||!eq(jE+x,je+y,z)||!eq(eventE+x,ke+y,z)||!eq(forecastE+65LL*x,fe+65LL*y,65LL*z)||!eq(tl_context::get<11>(entry_util)+5LL*k,ep+5LL*k,5))return false;
  }
  return true;
 }
 void apply_rebind(int i,const int8_t*ss,const int*o7,const int*jj7,const int8_t*c7,const int*o9,const int*jj9,const float*sc9,const float*pr9,const uint8_t*mk9,const int*oe,const int*je,const int8_t*ke,const float*fe,const int*ho,const int8_t*ha,const int8_t*ht,const float*hp,const float*ep){
  Activation active(*this);side=ss;off7=o7;j7=jj7;ch7=c7;off9=o9;j9=jj9;score9=sc9;pred9=pr9;mask9=mk9;offE=oe;jE=je;eventE=ke;forecastE=fe;hold.off=tl_context::get<32>(hold_off)=ho;hold.act=tl_context::get<33>(hold_actions)=ha;hold.trend=tl_context::get<34>(hold_trends)=ht;hold.pred=tl_context::get<35>(hold_pred)=hp;tl_context::get<11>(entry_util)=ep;rebound_i=i;
 }
 void enable_online(){if(next!=start_j||lane_mode!=4||trail.online||finalized||failed)throw std::invalid_argument("online configuration");Activation active(*this);tl_context::get<51>(hgtrail::shadow)=nullptr;tl_context::get<52>(hgtrail::shadow_n)=0;trail.online=true;}
 int64_t equity()const{if(next<=start_j)throw std::invalid_argument("no processed quote");int64_t v=std::llround(st.bal);for(const auto&p:open)v+=int64_t(p.units)*cash(q,p.f,next-1,p.s);return v;}
 void advance(int limit){if((sense42.use_count()>1&&!pair_defer_sense)||finalized||failed||limit<next||limit>n)throw std::invalid_argument("invalid frontier");Activation active(*this);auto*out=receipt.data();auto*diag=diagnostics.data();
 
 // Stress schedule only; the decision models never receive the realized assigned delay.
 auto delay_for=[&](int f0,int s0){if(lat>=0)return lat;uint64_t x=uint64_t(q[f0].t)+uint64_t(f0)*0x9e3779b97f4a7c15ULL+uint64_t(s0);x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;x^=x>>31;constexpr int ds[]={0,250,1000,2000};return ds[x&3];};
 auto adapt_cliff=[&](std::deque<CliffRecord>&book,int role,double reserve,double mark,double age,int64_t now){while(!book.empty()&&now-book.front().t>120000)book.pop_front();double result=0;for(int w=0;w<4;w++){double sw=0,sv=0;for(auto it=book.rbegin();it!=book.rend();++it){if(now-it->t>W[w])break;if(it->role!=role)continue;double weight=std::exp(-std::abs(it->reserve-reserve)/2.-std::abs(it->mark-mark)-std::abs(it->age-age)/5.);sw+=weight;sv+=weight*it->value;}result+=WT[w]*sv/(sw+12.);}return result;};
 const double thresholds[]={-50,-20,-10,-5,-3,-2,-1,-.5,0,.5,1,2,3,5,10,20,50};
 auto cdf=[&](const float*arr,double x){if(x<thresholds[0])return 0.;if(x>thresholds[16])return 1.;auto hi=std::lower_bound(thresholds,thresholds+17,x)-thresholds;if(hi==0)return double(arr[0]);double w=(x-thresholds[hi-1])/(thresholds[hi]-thresholds[hi-1]);return (1-w)*arr[hi-1]+w*arr[hi];};
 auto adjust=[&](int side,int kind,int mark,int age,int64_t now,bool isclose){auto &book=prot_actual[side];while(!book.empty()&&now-book.front().t>120000)book.pop_front();double out=0;for(int w=0;w<4;w++){double sw=0,sv=0;for(auto it=book.rbegin();it!=book.rend();++it){if(now-it->t>W[w])break;if(it->act!=2*kind+isclose)continue;double a=std::exp(-std::abs(it->mark-mark)/100.-std::abs(it->age-age)/5000.);sw+=a;sv+=a*it->value;}out+=WT[w]*sv/(sw+12);}return out;};
 auto regret=[&](int side,int kind,int mark,int age,int64_t now){auto &book=prot_correct[side];while(!book.empty()&&now-book.front().t>120000)book.pop_front();double out=0;for(int w=0;w<4;w++){double sw=0,sv=0;for(auto it=book.rbegin();it!=book.rend();++it){if(now-it->t>W[w])break;if(it->act!=kind)continue;double a=std::exp(-std::abs(it->mark-mark)/100.-std::abs(it->age-age)/5000.);sw+=a;sv+=a*it->value;}out+=WT[w]*sv/(sw+12);}return out;};
 auto row=[&](int i){return order_receipts.enabled()?order_receipts.row(i):out+int64_t(i)*COLS;};
 if(order_receipts.enabled()&&(r08_financial_receive||tl_context::get<54>(hgbranch::mode)||tl_context::get<74>(hgchain::model_mode)||native_forward_schedule))throw std::logic_error("dense order research requires reference lane");
 auto rt_eq=[&](int j){int64_t v=std::llround(st.bal);for(auto&p:open)v+=int64_t(p.units)*cash(q,p.f,j,p.s);return v;};
 auto mark_equity=[&](int j){
  if(open.empty()&&flat_mark_valid&&flat_mark_balance==st.bal)return std::pair<double,double>(st.bal,0.);
  flat_mark_valid=open.empty();flat_mark_balance=st.bal;
  double eq=st.bal,margin=0;for(auto &p:open){eq+=p.units*cash(q,p.f,j,p.s);margin+=p.margin;} st.peak=std::max(st.peak,eq);st.min_eq=std::min(st.min_eq,eq);st.max_dd=std::max(st.max_dd,st.peak-eq);if(st.peak>0)st.max_dd_pct=std::max(st.max_dd_pct,100*(st.peak-eq)/st.peak);st.min_bal=std::min(st.min_bal,st.bal);st.max_margin=std::max(st.max_margin,margin);st.max_open=std::max(st.max_open,double(open.size()));st.min_free=std::min(st.min_free,eq-margin);if(margin>0)st.min_level=std::min(st.min_level,100*eq/margin);return std::pair<double,double>(eq,margin);};
 auto close=[&](Position&p,int j){auto*r=row(p.i);int net=cash(q,p.f,j,p.s);e07policy.settle(p.i,q[j].t,net);dl41.settle(p.i,j,q[j].t,net);loss_book.settle(p.i,j,q[j].t,net);emit_lifecycle(2,p.i,p.f,j,p.s,p.units,net);hold.close(p,net,q,j);{int tm=tl_context::get<48>(hgtrail::mode);if(tm==4&&!qualified_trail(p.i))tl_context::get<48>(hgtrail::mode)=1;
 trail.settle(p.trailing,p.i,p.f,p.s,j,q[j].t,p.units,net,p.gap||q[j].t-q[p.f].t>=MAXAGE,p.order.ord,p.order.t);tl_context::get<48>(hgtrail::mode)=tm;}
 if(!order_receipts.enabled())r08_commit_records.push_back({p.i,p.trailing.first_commit});
  if(tl_context::get<17>(cliff_mode)>=6){
   if(p.cliff_shadow>=0){episode_started=true;if(net<0)protection_floor=std::max(protection_floor,st.bal);}
   if(episode_started)episode_debt=std::max(0.,episode_debt-p.units*net);
  }
  const double before_settlement=st.bal;st.bal+=p.units*net;watchdog_journal.settle(p,q,j,net,before_settlement,st.bal);r03_journal.settle(p,q,j,net,before_settlement,st.bal);
  if(plerci_journal.enabled&&p.coop_eord>=p.f)plerci_journal.add(1,p.i,p.f,p.s,j,p.coop_kind,net,0,p.units,j+1,q[j].t,{double(net),double(p.units)*net,st.bal,double(row(p.i)[15])});
  if(tl_context::get<17>(cliff_mode)>=6&&protection_floor>=0&&st.bal>=protection_floor)protection_floor=-1.; if(seqRoute){chaincode=(chaincode*3+(net>0?2:net<0?1:0))%27;lastclose[chainpos++%3]=net;}r[1]=j;r[2]=p.order.ord;r[3]=p.order.t;r[4]=q[j].t;r[5]=p.units*net;r[6]=p.gap;r[7]=q[j].t-q[p.f].t>=MAXAGE;r[9]=p.act9;r[10]=p.forced;r[14]=1;diag[1]++;diag[2]+=r[7];diag[3]+=p.gap;diag[4]+=p.forced;
  if((earlyMode==4||earlyMode==8||earlyMode==11)&&p.protect_kind>=0){bool chosen=row(p.i)[15]==1;pa.push_back({p.s,{q[j].t,2*p.protect_kind+chosen,p.protect_mark,p.protect_age,std::clamp(net/100.-(chosen?p.protect_close:p.protect_hold),-5.,5.)}});diag[23]++;if(p.protect_shadow>=0){auto&z=ps[p.protect_shadow];z.actual_done=true;z.actual=net;ps.settle(p.protect_shadow);}}
  if(p.cliff_shadow>=0){auto&v=cs[p.cliff_shadow];v.actual_done=true;v.actual=net;double error=util_cliff(v.reserve+net/100.)-util_cliff(v.reserve+v.mark);pend_ca.push_back({q[j].t,v.s,v.role,v.reserve,v.mark,v.age,std::clamp(error,-5.,5.)});tl_context::get<21>(cliff_actual_count)++;plerci_journal.add(4,p.i,p.f,p.s,j,v.role,net,0,p.units,j+1,q[j].t,{v.reserve,v.mark,v.age,std::clamp(error,-5.,5.),double(v.anchor)});cs.settle(p.cliff_shadow);}
  if(p.act9){hft_journal.add(2,p.i,p.f,p.s,p.anchor,p.act9,p.mark9,p.age9,0,net,net,j+1,q[j].t,std::clamp(net/100.-p.pred,-5.,5.),0,0,0,p.pred,true);pend_actual.push_back({p.s,{q[j].t,p.act9,p.mark9,p.age9,std::clamp(net/100.-p.pred,-5.,5.)}});diag[5]++;if(p.sh>=0){shadows[p.sh].actual_done=true;shadows[p.sh].actual=net;shadows.settle(p.sh);}}
 };
 auto choose9=[&](Position&p,int j,int mark){int i=p.i;NativeHftMenu live{};int h=0;const float *s9=score9,*p9=pred9;const uint8_t*m9=mask9;
 if(hft_source){if(!(hft_delivery_mask&2)){++h9_suppressed;diag[8]++;return 0;}++h9_callbacks;int v=hft_source(hft_context,9,i,p.f,p.s,j,&live);if(v<0)throw std::logic_error("HFT09 source failure");if(!v){diag[8]++;return 0;}s9=live.score9;p9=live.pred9;m9=live.mask9;}
 else{auto lo=j9+off9[i],hi=j9+off9[i+1];auto it=std::lower_bound(lo,hi,j);if(it==hi||*it!=j){diag[8]++;return 0;}h=it-j9;}diag[9]++;double best=-1e30;int ac=0;int age=int(q[j].t-q[p.f].t);int64_t now=q[j].t;auto &ba=actual[p.s];auto &bc=correct[p.s];for(auto*b:{&ba,&bc})while(!b->empty()&&now-b->front().t>120000)b->pop_front();
  for(int a=1;a<13;a++){if(!m9[h*13+a])continue;double score=s9[h*13+a];for(int w=0;w<4;w++){double sw=0,sv=0,cw=0,cv=0;for(auto it=ba.rbegin();it!=ba.rend();++it){if(now-it->t>W[w])break;if(it->act!=a)continue;double wt=std::exp(-std::abs(it->mark-mark)/150.-std::abs(it->age-age)/8000.);sw+=wt;sv+=wt*it->value;}for(auto it=bc.rbegin();it!=bc.rend();++it){if(now-it->t>W[w])break;if(it->act!=a)continue;double wt=std::exp(-std::abs(it->mark-mark)/150.-std::abs(it->age-age)/8000.);cw+=wt;cv+=wt*it->value;}score+=WT[w]*sv/(sw+6)+.25*WT[w]*cv/(cw+6);}
   if(score>=.15&&score>best){best=score;ac=a;}}
  if(ac){p.coop_h9score=best;p.pred=p9[h*13+ac];p.mark9=mark;p.age9=age;p.anchor=j;Shadow sh;sh.i=i;sh.f=p.f;sh.s=p.s;sh.anchor=j;sh.mark=mark;sh.age=age;sh.due=q[p.f].t+CUT;int cushion=std::clamp((q[j].a-q[j].b)/2,5,30);for(int k=0;k<6;k++){int a=k+7;sh.alt[k].act=a;sh.alt[k].target=T9[a]+cushion;if((a-5)%2)sh.alt[k].floor=mark-std::max(45,mark/4);}if(p.sh>=0)shadows.settle(p.sh);p.sh=shadows.size();shadows.push_back(sh);active_shadows.push_back(p.sh);diag[10]++;hft_journal.add(5,p.i,p.f,p.s,j,ac,mark,age,0,0,0,j,now,p.pred,0,0,0,best);}
  return ac;
 };
 for(int j=next;j<limit;j++){
  if(hft_source&&q[j].t>=hft_books_due){
   const auto now=q[j].t;hft_books_due=INT64_MAX;
   retire_books(hold.actual,now,hft_books_due);retire_books(hold.correct,now,hft_books_due);
   retire_books(actual,now,hft_books_due);retire_books(correct,now,hft_books_due);
  }

  int route31_pick=-1; if(advanced.enabled())advanced.advance(q[j].t);
  int native_direction=-2;
  if(native_forward_schedule){
   learning().prefill_aovl(q,j);
   if(learning().aovl().native_r99_decision(j,native_direction)){
    if(cursor+1>=N)throw std::logic_error("native opportunity storage exhausted; no offer discarded");
    native_dynamic_fills[cursor]=native_dynamic_fills[cursor+1]=j;
   }
  }
  const bool scheduled_offer=cursor<N&&fill_at(cursor)==j;
  const int owner_ordinal=scheduled_offer?cursor/2:-1;
  if(cursor<N&&fill_at(cursor)==j){
   const int k=cursor/2; if(cursor%2||N!=2*(N/2)||fill_at(cursor+1)!=j||side_at(cursor)!=0||side_at(cursor+1)!=1||j<1)std::abort();
   const int64_t dt=q[j-1].t;
   if(sense42->sensor.enabled){if(sense42->sensor.ordinal!=j-1)throw std::logic_error("sensing frontier");sense42->packet(sense42_features.data()+180LL*packet_slot(k),sense42_clocks.data()+80LL*packet_slot(k));}
   if(owner_views){
     if(!owner_views(owner_context,j-1,dt,dl41_views.data()+packet_slot(k)*hg41::View{}.size(),loss_views.data()+packet_slot(k)*hg41::View{}.size()))throw std::logic_error("authoritative book view");
   }else{
     if(order_receipts.enabled()){
     const auto&v=view_for(j-1,dt);std::copy(v.dual.begin(),v.dual.end(),dl41_views.begin());std::copy(v.loss.begin(),v.loss.end(),loss_views.begin());
     }else{
     if(dl41.enabled&&dl41.last>=0){auto v=dl41.view(j-1,dt);std::copy(v.begin(),v.end(),dl41_views.begin()+packet_slot(k)*v.size());}
     if(loss_book.enabled&&loss_book.last>=0){auto v=loss_book.view(j-1,dt);std::copy(v.begin(),v.end(),loss_views.begin()+packet_slot(k)*v.size());}
     }
   }
   const auto tier=hg::governor::tier(int64_t(std::llround(st.bal)));
   const int free=std::max(0,tier.slots-int(owner_step?owner_snapshot.open:open.size()));int state=-1;
   int64_t remain=INT64_MAX;int pending=0;double eq=st.bal,margin=0;
   for(const auto&p:open){eq+=p.units*cash(q,p.f,j-1,p.s);margin+=p.margin;pending+=p.phase==3;
     const int64_t due=p.phase==3?p.order.t:std::min(p.due,p.session_flatten);remain=std::min(remain,std::max<int64_t>(0,due-dt));}
   if(owner_step){eq=owner_snapshot.eq;margin=owner_snapshot.margin;pending=owner_snapshot.pending;remain=owner_snapshot.remain;}
   if(free>0){int eqfree=cap31_mode==2?std::max(1,std::min(3,(3*free+tier.slots-1)/tier.slots)):std::min(3,free);
     state=eqfree==3?6:(eqfree-1)*3+(remain<5000?0:remain<15000?1:2);}
   int chosen=native_forward_schedule?native_direction:parent_at(k);if(cap31_mode){chosen=-1;double best=0;if(state>=0)for(int s=0;s<2;s++){double v=cap31_scores[(7*k+state)*2+s]-cap31_th[s];if(v>best){best=v;chosen=s;}}}
   // Experimental plumbing probe: same admission, only direction changes on unanimous two-book contrast.
   if(dl41.enabled){int original=chosen,advice=-1;auto*v=dl41_views.data()+packet_slot(k)*hg41::View{}.size()+10*20;
    // Compare per-unit actual signed cash, requiring observations for both sides. Virtual uses unique positive winners.
    if(v[0]>0&&v[1]>0){long double a=(long double)v[2]/v[0]-(long double)v[3]/v[1];int64_t b=v[11]-v[12];if(a>0&&b>0)advice=0;else if(a<0&&b<0)advice=1;}
    if(dl41_mode&&chosen>=0&&advice>=0&&!cap31_cond)chosen=advice;
    auto*d=dl41_authority.data()+3LL*packet_slot(k);d[0]=original;d[1]=advice;d[2]=chosen;
   }
   if(learning().enabled()&&shared_learning){
     if(learning().last_frontier()!=j-1||learning().decisions()!=k+1||learning().aovl().enabled()||routes.enabled()||advanced.enabled()||range05.enabled())throw std::logic_error("cooperative delivery identity");
     ++learning_delivered;
#ifdef TL_PAIR_LEARNING_QC
     std::array<float,84> peer_top{};hg43::feature(sense42->sensor.clocks.q,int(sense42->sensor.clocks.q.size())-1,peer_top.data());
     reciprocal.learn_reference(k,j-1,dt,sense42_features.data()+180LL*packet_slot(k),peer_top.data(),sense42->sensor.clocks.view(),dl41,loss_book);
     // Corrective already advanced this received quote; the actual's
     // prefill learner used the previous frontier. Align ONLY expiration
     // of the reference to the current received timestamp for comparison.
     reciprocal.expire_context(q[j].t);
     learning_qc_fields+=learning().check_learning(reciprocal);
#endif
   }else if(learning().enabled()){
     ++learning_built;std::array<float,84> peer_top{}; hg43::feature(sense42->sensor.clocks.q,int(sense42->sensor.clocks.q.size())-1,peer_top.data());
     range05.publish(q,k,j-1);
     learning().publish_aovl(k,j-1,q);
     learning().learn(k,j-1,dt,sense42_features.data()+180LL*packet_slot(k),peer_top.data(),sense42->sensor.clocks.view(),dl41,loss_book);
     if(advanced.enabled())advanced.publish(k,j-1,dt,dl41,loss_book);
     if(routes.enabled()){hgroute3::Frame frame;if(route_source){if(route_source(k,j,j-1,dt,state,&frame)!=1)throw std::logic_error("original route source unavailable");}else frame=route_frames[k];routes.learn(k,j-1,dt,sense42_features.data()+180LL*packet_slot(k),peer_top.data(),frame,dl41,loss_book);if(advanced.enabled())advanced.bind_learning(k,learning(),routes);}
   }
   const int entry_parent=chosen;
   hg3::EntryPacket native_entry{};
   auto capture_entry=[&](int lane,hg43::Specialist& specialist,int state0,int output,int64_t fit){
     auto& e=native_entry[lane];e.ordinal=j-1;e.time=dt;e.fit_end=fit;e.state=state0<0?6:state0;
     e.input=entry_parent;e.output=output;e.group=specialist.group[k];e.valid=true;
     e.advice=specialist.records[k].a;
     std::copy_n(specialist.trace.data()+12LL*k,12,e.trace.begin());
   };
   const bool dual_ready=sp43.advice&&(!native_forward_schedule||sp43.original_state[k]>=-1);
   if(dual_ready){auto*top=top43.data()+84LL*k;hg43::feature(sense42->sensor.clocks.q,int(sense42->sensor.clocks.q.size())-1,top);int s0=cap31_mode?state:sp43.original_state[k];chosen=sp43.decide(k,s0,entry_parent,j-1,dt,sense42_features.data()+180LL*packet_slot(k),top,dl41);capture_entry(0,sp43,s0,chosen,-1);}
   // Both independent specialists start from the SAME inherited direction.
   // Unavailable loss predictions are absent; never copy profit weights.
   const bool loss_ready=loss_specialist.advice&&(!loss_masked||
      (loss_available[k]&&loss_fit_end[k]<dt));
   std::array<float,84> loss_top{};
   if(loss_ready){
     if(dual_ready)std::copy_n(top43.data()+84LL*k,84,loss_top.data());else hg43::feature(sense42->sensor.clocks.q,int(sense42->sensor.clocks.q.size())-1,loss_top.data());
     int s0=cap31_mode?state:loss_specialist.original_state[k];
     int hazard=loss_specialist.decide(k,s0,entry_parent,j-1,dt,sense42_features.data()+180LL*packet_slot(k),loss_top.data(),loss_book.learning_book());
     capture_entry(1,loss_specialist,s0,hazard,loss_masked?loss_fit_end[k]:-1);
   }
   // Reciprocal projections run the unchanged original specialist against
   // the receiving book with independent retrospective state.
   if(entry_peers&&dual_on_loss.advice&&dual_ready){
     auto*top=top43.data()+84LL*k;int s0=cap31_mode?state:dual_on_loss.original_state[k];
     int d=dual_on_loss.decide(k,s0,entry_parent,j-1,dt,sense42_features.data()+180LL*packet_slot(k),top,loss_book.learning_book());
     capture_entry(2,dual_on_loss,s0,d,-1);
   }
   if(entry_peers&&loss_ready&&loss_on_dual.advice){
     int s0=cap31_mode?state:loss_on_dual.original_state[k];
     int d=loss_on_dual.decide(k,s0,entry_parent,j-1,dt,sense42_features.data()+180LL*packet_slot(k),loss_top.data(),dl41);
     capture_entry(3,loss_on_dual,s0,d,loss_fit_end[k]);
   }
   if(learning().enabled()){if(shared_learning){for(const auto&e:native_entry)if(e.valid)throw std::logic_error("independent adviser requires learning split");}else learning().publish_entry(k,native_entry);}
   if(joint_entry_consumer){
     if(!learning().enabled()||learning().last_frontier()!=j-1)throw std::logic_error("joint entry frontier");
     // Publish the exact current native proposal before the pre-fill consumer.
     // Only the original quote-only source clock advances here; book learning
     // remains on the preceding received frontier, with strict maturity masks.
     learning().prefill_aovl(q,j);
     int proposed=chosen; joint_entry_live=true;joint_entry_k=k;joint_entry_d=j-1;
     const int status=joint_entry_consumer(this,k,j-1,dt,state,entry_parent,chosen,&proposed);
     joint_entry_live=false;
     if(status!=1||proposed < -1||proposed>1)throw std::logic_error("joint entry consumer returned an invalid candidate");
     // A complete research proposal may change admission as well as direction.
     // Do not erase that evidence. The legacy scheduled execution authority
     // cannot yet admit newly generated native offers; it stays protected.
     if(joint_full_offer_research&&!learning().aovl().native_offer(j))throw std::logic_error("full-offer research: scheduled identity absent from current native union");
     if(joint_entry_authority&&!joint_full_offer_research&&((chosen<0)!=(proposed<0)))throw std::logic_error("joint admission authority requires full native offer research mode");
     const int applied=joint_entry_authority?proposed:chosen;
     joint_entry_journal[k]={k,j-1,dt,state,entry_parent,chosen,proposed,applied};
     chosen=applied;
   }

   // Existing economic authority remains unchanged until qualified joint
   // calibration exists. A destructive prediction is not an order or veto.
   if(k==cap31_override_i)chosen=cap31_override_action;
   cap31_chosen[packet_slot(k)]=chosen;
   // Oracle allowed only in explicitly retrospective conditional benchmark.
   int actual=chosen;if(chosen>=0&&cap31_cond&&cap31_oracle[k]>=0)actual=cap31_oracle[k];
   auto*tr=cap31_trace.data()+12LL*packet_slot(k);tr[0]=j-1;tr[1]=tier.slots;tr[2]=owner_step?owner_snapshot.open:open.size();tr[3]=pending;tr[4]=state;tr[5]=chosen;tr[6]=actual;tr[7]=std::llround(st.bal);tr[8]=std::llround(eq);tr[9]=std::llround(margin);tr[10]=remain;tr[11]=0;
   // Expiry only at received fill quote. Original legacy offers were already expiry-filtered.
   if(actual>=0){if(q[j].t-dt<=2000){route31_pick=cursor+actual;tr[11]=1;}else tr[11]=-1;}
   if(r03_journal.enabled)for(int s=0;s<2;s++)r03_journal.route(cursor+s,j,s,q,tr,tier.units,eq,margin,st.bal,cap31_mode,cap31_cond);
  }
  int64_t now=q[j].t;if(shared_learning){++learning_expiration_reused;
#ifdef TL_PAIR_LEARNING_QC
 reciprocal.expire_context(now);
#endif
 }else learning().expire_context(now);range05.receive(q,j);range05full.receive(q,j);if(range05full.enabled())learning().publish_range05(range05full.size(),range05full.matured());if(advanced.enabled())advanced.receive(j,now,q[j].b,q[j].a);if(sense42->sensor.enabled&&!pair_defer_sense)sense42->receive(j,q[j]);dl41.quote(j,now,q[j].b,q[j].a);loss_book.quote(j,now,q[j].b,q[j].a);rt.clock(j,now);if(tl_context::get<48>(hgtrail::mode))trail.mature(j);bool gap=j>0&&now-q[j-1].t>GAP;hft_journal.advance(j);if(hft_journal.enabled&&hold.enabled()&&j>0){
    auto h7id=[&](const H7Pending&a){if(a.id<0||a.id>=N||(!pair_schedule&&f[a.id]!=a.f)||side_at(a.id)!=a.s||(pair_schedule&&(!hold.paths.count(a.id)||hold.paths.at(a.id)->f!=a.f||hold.paths.at(a.id)->s!=a.s)))throw std::logic_error("H7 direct identity");return a.id;};
    for(auto&a:hold.pa)hft_journal.add(0,h7id(a),a.f,a.s,a.anchor,a.action,a.mark,int(q[a.anchor].t-q[a.f].t),a.trend,a.net,a.net,j,a.closed,double(a.action>0&&a.reached&&a.net>=t7(a.action)));
    if(hold.due(q[j-1].t))for(auto&a:hold.pc)if(q[j-1].t-q[a.f].t>=MAXAGE){int val=0,ac=hold.witness(q,j-1,a,val);if(ac)hft_journal.add(1,h7id(a),a.f,a.s,a.anchor,ac,a.mark,int(q[a.anchor].t-q[a.f].t),a.trend,a.net,val,j,q[j-1].t,1.);}
  }
  if(!hold.pa.empty()||(!hold.pc.empty()&&j>0&&hold.due(q[j-1].t)))hft_books_due=INT64_MIN;
  hold.observe(q,j); e07policy.tick(q,j,gap,delay_for); if(j<real_n){diag[0]++;st.quote_count++;}
  // Separate protective ledger: only matured prior-quote records are consumed.
  if(tl_context::get<17>(cliff_mode)>=7){episode_debt+=pending_debt;pending_debt=0.;}if(!pend_ca.empty()||!pend_cc.empty())protection_books_due=INT64_MIN;for(auto&r:pend_ca)ca[r.side].push_back(r);pend_ca.clear();for(auto&r:pend_cc)cc[r.side].push_back(r);pend_cc.clear();
  for(size_t k=0;k<active_cs.size();){auto&v=cs[active_cs[k]];v.gap|=gap;
    if(!v.alt_done&&!v.gap&&now>v.due&&now>=v.due+delay_for(v.f,v.s)&&now<v.deadline&&j>v.anchor){v.alt=cash(q,v.f,j,v.s);v.alt_done=true;}
    if(v.gap||now>=v.deadline||(v.alt_done&&v.actual_done)){
      if(!v.gap&&v.alt_done&&v.actual_done&&v.alt>std::max(0,v.actual)){double regret=util_cliff(v.reserve+v.alt/100.)-util_cliff(v.reserve+v.actual/100.);pend_cc.push_back({now,v.s,v.role,v.reserve,v.mark,v.age,std::clamp(regret,0.,5.)});tl_context::get<22>(cliff_correct_count)++;plerci_journal.add_corrective(v.f,v.s,j,v.role,v.actual,v.alt,v.reserve,v.mark,v.age,std::clamp(regret,0.,5.),q[j].t);if(tl_context::get<17>(cliff_mode)>=7)pending_debt+=v.alt-v.actual;}
      cs.mature(active_cs[k]);active_cs[k]=active_cs.back();active_cs.pop_back();
    }else ++k;
  }
  // Only information from earlier quote ordinals is eligible for adaptation.
  if(!pend_actual.empty()||!pend_correct.empty())hft_books_due=INT64_MIN;for(auto &r:pend_actual)actual[r.first].push_back(r.second);pend_actual.clear();for(auto&r:pend_correct)correct[r.first].push_back(r.second);pend_correct.clear();
  // Mature only after a later quote. Protective ledger independent of HFT09.
  if(!pa.empty()||!pc.empty())protection_books_due=INT64_MIN;for(auto &r:pa)prot_actual[r.first].push_back(r.second);pa.clear();for(auto&r:pc)prot_correct[r.first].push_back(r.second);pc.clear();
  if(protection_source&&now>=protection_books_due){
    protection_books_due=INT64_MAX;
    retire_books(ca,now,protection_books_due);retire_books(cc,now,protection_books_due);
    retire_books(prot_actual,now,protection_books_due);retire_books(prot_correct,now,protection_books_due);
  }
  for(size_t k=0;k<active_ps.size();){auto&sh=ps[active_ps[k]];sh.gap|=gap; if(!sh.alt_done&&!sh.gap&&now>sh.due&&now>=sh.due+delay_for(sh.f,sh.s)&&now<sh.deadline){sh.alt=cash(q,sh.f,j,sh.s);sh.alt_done=true;}if(sh.gap||now>=sh.deadline){if(!sh.gap&&sh.actual_done&&sh.alt_done&&sh.alt>std::max(0,sh.actual)){pc.push_back({sh.s,{now,sh.kind,sh.mark,sh.age,std::min(5.,(sh.alt-sh.actual)/100.)}});diag[24]++;}ps.mature(active_ps[k]);active_ps[k]=active_ps.back();active_ps.pop_back();}else ++k;}
  if(earlyMode>=3)while(!attempts.empty()&&now-attempts.front()>7000)attempts.pop_front();
  // Advance independent counterfactual contracts using this quote, even after actual exit.
  for(size_t k=0;k<active_shadows.size();){auto&sh=shadows[active_shadows[k]];sh.gap|=gap;int val=cash(q,sh.f,j,sh.s);int64_t age=now-q[sh.f].t;
   if(!sh.gap)for(auto &a:sh.alt){if(a.done)continue;if(a.order.t<0&&now>=sh.due)a.order={-1,sh.due};if(ready(a.order,j,now,delay_for(sh.f,sh.s))){a.done=age<MAXAGE;a.val=val;continue;}if(a.order.t<0&&j>sh.anchor&&now<sh.due&&(val>=a.target||val<=a.floor))a.order={j,now};}
   if(sh.gap||age>=MAXAGE){if(!sh.gap&&sh.actual_done){int best=std::max(0,sh.actual),a=0;for(auto&alt:sh.alt)if(alt.done&&alt.val>best){best=alt.val;a=alt.act;}if(a){hft_journal.add(3,sh.i,sh.f,sh.s,sh.anchor,a,sh.mark,sh.age,0,sh.actual,best,j+1,now,std::min(5.,(best-sh.actual)/100.),0,0,0,0,true);pend_correct.push_back({sh.s,{now,a,sh.mark,sh.age,std::min(5.,(best-sh.actual)/100.)}});diag[6]++;}}shadows.mature(active_shadows[k]);active_shadows[k]=active_shadows.back();active_shadows.pop_back();}else ++k;
  }
  // Timed orders may become due between ticks. On an observed tick, execute pending orders first.
  const bool occupied_at_quote_start = !open.empty();
  for(size_t k=0;k<open.size();){auto&p=open[k];p.gap|=gap;int64_t cap=q[p.f].t+MAXAGE;mp_update(*this,p,j);
   int64_t hard=p.profit_deadline-delay_for(p.f,p.s);if(p.phase!=3&&now>=hard){wf_timer(p,hard,j,now,897);++mp_hard;}
   // E06 stale-quote watchdog. Simulated independent timer at last observed quote + 2s.
   // Use only the previous observed mark. A resumed quote may witness a fill, never a fabricated quote.
   if(tl_context::get<0>(watchdog_enabled)&&gap&&p.phase!=3&&j>p.f){const int64_t stale=q[j-1].t+GAP;
     if(stale<p.due&&stale<p.session_flatten&&stale<cap){watchdog_journal.timer(p,q,j,stale,delay_for(p.f,p.s));wf_timer(p,stale,j,now,901);++tl_context::get<1>(watchdog_requests);}}
   if(earlyMode==12&&risk&&gap&&p.phase!=3&&j>p.f){int64_t stale=q[j-1].t+GAP;double need=(q[j-1].a/tl_context::get<2>(leverage)+q[j-1].a-q[j-1].b+2)/100.;double reserve=st.bal/(100.*p.units)-need;if(stale<p.due&&reserve<buffer&&cash(q,p.f,j-1,p.s)<0){plerci_journal.add(2,p.i,p.f,p.s,j,-1,cash(q,p.f,j-1,p.s),1,p.units,j,q[j].t,{reserve,buffer,double(stale),double(p.due)});wf_timer(p,stale,j,now,902);row(p.i)[15]=2;diag[22]++;}}
   if(p.phase!=3&&now>=p.session_flatten&&p.session_flatten<p.due){r03_journal.order(3,p,q,j,p.session_flatten,st.bal);wf_timer(p,p.session_flatten,j,now,903);++tl_context::get<7>(session_requests);}if(p.phase!=3&&now>=p.due){
    if(p.due<hard&&now<hard&&(now-q[p.f].t<10000||mp_advice(*this,p,j,1)==1)){p.due=hard;++mp_stats[1];}
    else{r03_journal.order(4,p,q,j,p.due,st.bal);wf_timer(p,p.due,j,now,905);}
   }if(guard&&p.phase==3&&now-q[p.f].t>=MAXAGE&&!ready(p.order,j,now,delay_for(p.f,p.s)))diag[21]++;if(ready(p.order,j,now,delay_for(p.f,p.s))){close(p,j);if(ph_id==p.i){ph_id=ph_quote=-1;ph_time=-1;ph_ref=ph_immediate=ph_cont=ph_stop=ph_stop_ready=0;}if(mp_enabled&&mp_identity==p.i){mp_path=mpwinner::Path{};mp_identity=mp_j=mp_context_id=-1;std::fill_n(mp_context_values,16,0.f);}open.erase(open.begin()+k);continue;}++k;}
  // Account metrics and existing archived 1:50 / 50% stress rules (separate risk scenarios).
  auto eqm=mark_equity(j);
  if(risk&&eqm.second>0&&eqm.first<=.5*eqm.second){auto it=std::min_element(open.begin(),open.end(),[&](auto&a,auto&b){return a.units*cash(q,a.f,j,a.s)<b.units*cash(q,b.f,j,b.s);});if(it!=open.end()&&it->phase!=3){r03_journal.order(5,*it,q,j,now,st.bal,eqm.first,eqm.second);it->forced=true;wf_request(*it,j,now,909);diag[11]++;}}
  if(e07.enabled())e07.receive(q,j,dl41,open);
  // Protective proposal at a causal structural event. Never change inherited model coefficients.
  for(auto&p:open){if(p.phase==3)continue;int i=p.i,mark=cash(q,p.f,j,p.s);int64_t cap=q[p.f].t+MAXAGE;if(j<=p.f)continue;
   
#ifdef HGAOVL_RESEARCH_SOURCE_REPLAY
   if(e07policy.enabled()&&e07.enabled()) {const auto&ix=e07.indices(p.i,p.s);if(!ix.empty()){const auto*fr=e07.frame(ix.back(),j);if(fr&&fr->ordinal==j&&e07policy.propose(*fr,q,eqm.first,p.margin,risk)){wf_request(p,j,now,915);row(p.i)[15]=1;diag[19]++;continue;}}}
#endif
   // Observe the entire position prefix; candidate authority is restricted to one fragile position.
   if(p.peak_j<0){p.hi=p.lo=cash(q,p.f,p.f,p.s);p.peak_j=p.f;}
   if(mark>p.hi){p.hi=mark;p.peak_j=j;}p.lo=std::min(p.lo,mark);
   auto capture=[&](){if((!coop_file&&!r05_receive)||p.phase==3)return;int age=int(now-q[p.f].t),bin=age/1500;if(age<250||age>=CUT)return;
    bool fresh=bin!=p.coop_bin||p.phase!=p.coop_phase||p.act7!=p.coop_h7||p.act9!=p.coop_h9||p.coop_eord!=p.coop_pe;
    if(!fresh)return;p.coop_bin=bin;p.coop_phase=p.phase;p.coop_h7=p.act7;p.coop_h9=p.act9;p.coop_pe=p.coop_eord;
    CoopRow rr{};rr.i=i;rr.j=j;float*x=rr.x;
    x[0]=p.s;x[1]=age*.001;x[2]=mark*.01;x[3]=p.hi*.01;x[4]=p.lo*.01;x[5]=(p.hi-mark)*.01;x[6]=(now-q[p.peak_j].t)*.001;x[7]=(q[j].a-q[j].b)*.01;x[8]=(now-q[j-1].t)*.001;x[9]=p.gap;x[10]=(now%86400000)/86400000.;
    const int ws[]={250,1000,3000,7000,14000,30000};for(int k=0;k<6;k++){int l=int(std::lower_bound(q,q+j+1,now-ws[k],[](const Q&a,int64_t t){return a.t<t;})-q);x[11+2*k]=(p.s?-1:1)*(q[j].a+q[j].b-q[l].a-q[l].b)*.005;x[12+2*k]=(j-l)*1000./ws[k];}
    x[23]=p.phase;x[24]=p.act7;x[25]=p.act9;x[26]=p.phase?std::min(100.,(double(p.target)-mark)*.01):0;x[27]=p.floor==INT32_MIN?0:(mark-p.floor)*.01;x[28]=(p.due-now)*.001;x[29]=p.hold_reached;
    x[30]=p.coop_h7ord<0?-1:(now-q[p.coop_h7ord].t)*.001;x[31]=p.coop_h7score;x[32]=p.coop_h7prob;x[33]=p.coop_h7adj;x[34]=p.coop_h7bonus;x[35]=p.coop_h9score;x[36]=p.pred;
    x[37]=p.coop_kind;x[38]=p.coop_eord<0?-1:(now-q[p.coop_eord].t)*.001;x[39]=p.coop_e_gain;x[40]=p.coop_e_benefit;x[41]=p.coop_e_util;x[42]=p.coop_e_adv;x[43]=p.coop_e_rho;x[44]=p.coop_e_seq;
    x[45]=p.coop_cord<0?-1:(now-q[p.coop_cord].t)*.001;x[46]=p.coop_cu;x[47]=p.coop_cb;x[48]=p.coop_cg;x[49]=protection_floor>=0&&st.bal<protection_floor;
    x[50]=std::log1p(std::max(0.,st.bal/100.));x[51]=std::log1p(std::max(0.,(eqm.first-eqm.second)/100.));x[52]=p.units;x[53]=open.size();x[54]=chaincode;x[55]=(lastclose[0]+lastclose[1]+lastclose[2])*.01;
    if(r05_receive)r05_records.push_back(rr);
    if(coop_file){tl_context::get<9>(coop_buf).push_back(rr);++tl_context::get<8>(coop_rows);if(tl_context::get<9>(coop_buf).size()>=8192)flush_coop();}};
   auto integrated_trailing=[&](){
    if(!tl_context::get<48>(hgtrail::mode)||p.phase==3)return;
    struct RestoreTrailMode{int old;~RestoreTrailMode(){tl_context::get<48>(hgtrail::mode)=old;}} restore_trail{tl_context::get<48>(hgtrail::mode)};
    if(tl_context::get<48>(hgtrail::mode)==4&&!qualified_trail(p.i))tl_context::get<48>(hgtrail::mode)=1;
    hgtrail::Context c;c.side=p.s;c.group=hgtrail::state_group(p.phase,mark,int(now-q[p.f].t));
    if(protection_source&&tl_context::get<48>(hgtrail::mode)==1&&p.trailing.visits[c.group].used){
      for(auto&u:p.trailing.visits)if(u.used){u.e.peak=std::max(u.e.peak,mark);u.e.minmark=std::min(u.e.minmark,mark);u.e.giveback=std::max(u.e.giveback,u.e.peak-mark);}
      return;
    }
    auto &x=c.x;auto squash=[](double v){return float(std::tanh(v));};
    // Direct live inherited decisions, age/staleness and current protective contract.
    x[0]=p.phase*.5f;x[1]=p.act7/70.f;x[2]=p.act9/12.f;x[3]=p.coop_h7prob;
    x[4]=squash(p.coop_h7score);x[5]=squash(p.coop_h7adj);x[6]=squash(p.coop_h7bonus);
    x[7]=squash(p.coop_h9score);x[8]=squash(p.pred);x[9]=squash(p.coop_e_gain);
    x[10]=squash(p.coop_e_benefit);x[11]=squash(p.coop_e_util);x[12]=squash(p.coop_e_adv);
    x[13]=squash(p.coop_cb);x[14]=squash(p.coop_cg);
    x[15]=p.coop_eord<0?-1.f:squash((now-q[p.coop_eord].t)*.001);
    x[16]=std::clamp(float(p.due-now)/30000.f,0.f,1.f);x[17]=squash(mark*.01);x[18]=squash((p.hi-mark)*.01);
    x[19]=squash((p.hi-p.lo)*.01);x[20]=squash((q[j].a-q[j].b)*.01);
    const double free=eqm.first-eqm.second; x[21]=squash(free/std::max(1.,st.bal));
    x[22]=squash(eqm.second/std::max(1.,eqm.first));x[23]=open.size()/6.f;
    // Original R99 causal score bundle (no oracle side or future outcome as feature).
    // Compress all seven BUY/SELL forecast pairs to two signed summaries, retaining
    // raw scores in the separate entry bridge for later fitted models.
    if(const float*e=trail_source_frame(p.i)){
     double chosen=0,disagree=0;for(int k=0;k<7;k++){double d=e[2*k+p.s]-e[2*k+1-p.s];chosen+=std::tanh(d);disagree+=d>0?1.:d<0?-1.:0.;}x[24]=chosen/7.;x[25]=disagree/7.;}
    else if(tl_context::get<48>(hgtrail::mode)>=2){++tl_context::get<53>(hgtrail::stats)[9];return;} // fail closed, never substitute oracle confidence
    const int64_t ww[]={60000,900000,3600000};for(int k=0;k<3;k++){auto l=std::lower_bound(q,q+j+1,now-ww[k],[](const Q&a,int64_t t){return a.t<t;});x[26+k]=squash((p.s?-1.:1.)*(q[j].a+q[j].b-l->a-l->b)*.005);}
    // Additional inherited contract state and marked exposure, not a new detached predictor.
    x[29]=p.target==INT32_MAX?1.f:squash((p.target-mark)*.01);
    x[30]=p.floor==INT32_MIN?-1.f:squash((mark-p.floor)*.01);
    x[31]=p.coop_h7ord<0?-1.f:squash((now-q[p.coop_h7ord].t)*.001);
    x[32]=squash(p.coop_e_rho);x[33]=p.coop_e_seq;
    x[34]=p.phase==2?squash((now-q[p.f].t)*.001-p.age9*.001):0;
    x[35]=squash(p.margin/std::max(1.,free));x[36]=p.units*.1f;
    {const float*e=trail_source_frame(p.i);x[37]=e?(e[15]==p.s?1.f:-1.f):0.f;}
    double exposure=0,tot=0;for(auto&o:open){exposure+=(o.s==p.s?1.:-1.)*o.units;tot+=o.units;}x[38]=float(exposure/std::max(1.,tot));x[39]=squash(std::log1p(std::max(0.,st.bal/100.))*.1);
    const bool latch=(protection_floor>=0&&st.bal<protection_floor)||(tl_context::get<17>(cliff_mode)>=7&&episode_debt>0.);
    hgbranch::Evidence a{};a.phase=p.phase;a.act7=p.act7;a.act9=p.act9;a.base_floor=p.floor;a.target=p.target;a.early_current=p.coop_eord==j;a.cliff_current=p.coop_cord==j;a.latch=latch;a.pending=p.phase==3;a.group=c.group;a.side=p.s;a.mark=mark;a.units=p.units;a.open_count=int(open.size());a.now=now;a.due=p.due;a.balance=st.bal;a.equity=eqm.first;a.margin=eqm.second;
    // Retain original H3R context and opportunity-chain inputs. Observer
    // never calls grant, gate, add, choose, or changes any decision.
    if(r08_financial_receive&&!p.trailing.visits[c.group].used){
      R08FinancialRow rr{};rr.i=p.i;rr.j=j;rr.side=p.s;rr.group=c.group;rr.units=p.units;rr.now=now;rr.balance=st.bal;rr.equity=eqm.first;rr.margin=eqm.second;
      rr.eligible=!p.gap&&!latch&&!a.pending&&p.due>now;
      std::copy(c.x.begin(),c.x.end(),rr.x);
      hgchain::features(q,f,side,out,cursor,j,p.i,p.s,st.bal,eqm.first,eqm.second,p.units,tl_context::get<10>(chain_reserve).data(),buffer,rr.x+40);
      r08_financial_records.push_back(rr);
    }
    if(tl_context::get<54>(hgbranch::mode)==4){
     bool already=tl_context::get<77>(hgchain::granted).size()==size_t(N)&&tl_context::get<77>(hgchain::granted)[p.i];
     bool fresh=!p.trailing.visits[c.group].used;
     tl_context::get<58>(hgbranch::chain_allow)=already;
     if(!already&&fresh&&!p.gap&&!latch&&p.due>now&&tl_context::get<74>(hgchain::model_mode)){
       hgchain::X z{};std::copy(c.x.begin(),c.x.end(),z.begin());
       hgchain::features(q,f,side,out,cursor,j,p.i,p.s,st.bal,eqm.first,eqm.second,p.units,tl_context::get<10>(chain_reserve).data(),buffer,z.data()+40);
       tl_context::get<58>(hgbranch::chain_allow)=hgchain::gate(p.i,N,p.s,c.group,now,z,true,j,p.units,st.bal,eqm.first,eqm.second);
     }
    }
    int action=trail.observe(p.trailing,c,p.i,p.f,j,now,mark,p.hi,p.units,q[j].a-q[j].b,int(p.due-now),p.gap,latch,a);
    if(action!=hgtrail::NONE&&now-q[p.f].t>=10000&&mp_advice(*this,p,j,1)!=1)wf_request(p,j,now,992);
   };
   // Destructors run in reverse order: the legacy observer captures the unmodified
   // inherited state first, then the experimental trailing decision is evaluated.
   auto mp_terminal=[&](){if(p.phase!=3&&mp_advice(*this,p,j,2)==2){wf_request(p,j,now,996);++mp_stats[2];}};
   After winner_exit{mp_terminal};After integrated{integrated_trailing};After observer{capture};
   if(plerci_journal.enabled&&risk&&seqRoute&&(tl_context::get<13>(policy)&1)&&open.size()==1){
    double need=((p.s?q[j].b:q[j].a)/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double reserve=st.bal/(100.*p.units)-need;
    if(reserve<buffer&&reserve<=40.){int neg=0;for(int c:lastclose)neg+=std::max(0,-c);float x[F];feature(q,p,j,reserve,buffer,chaincode,neg,x);
     hgplerci::Record row;row.m={9,i,p.f,p.s,j,int(p.hi>0),mark,0,p.units,j,now,F};std::copy_n(x,F,row.v.begin());plerci_journal.rows.push_back(row);}
   }
   if((tl_context::get<18>(collecting)||tl_context::get<17>(cliff_mode)||tl_context::get<28>(rcollect)||tl_context::get<24>(release_cb)||tl_context::get<25>(ri)>=0)&&risk&&seqRoute&&(tl_context::get<13>(policy)&1)&&open.size()==1){
    double need=((p.s?q[j].b:q[j].a)/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double reserve=st.bal/(100.*p.units)-need;
    if(reserve<buffer&&reserve<=40.){int neg=0;for(int c:lastclose)neg+=std::max(0,-c);float x[F];feature(q,p,j,reserve,buffer,chaincode,neg,x);
      if(tl_context::get<18>(collecting)){tl_context::get<19>(evidence).push_back(float(i));tl_context::get<19>(evidence).push_back(float(j));tl_context::get<19>(evidence).insert(tl_context::get<19>(evidence).end(),x,x+F);}
      bool take=false; int role=p.hi>0; double u=0,b=0,g=0; bool blocked_now=false;
      if(tl_context::get<17>(cliff_mode)){u=score(0,x);b=score(1,x);g=score(2,x);take=u>0&&(tl_context::get<17>(cliff_mode)==1?b>0:(b>0&&g>0));}
      if(tl_context::get<17>(cliff_mode)>=5){u+=adapt_cliff(ca[p.s],role,reserve,x[2],x[1],now)-adapt_cliff(cc[p.s],role,reserve,x[2],x[1],now);take=u>0&&b>0&&g>0;
       if(take&&tl_context::get<17>(cliff_mode)>=6){blocked_now=(protection_floor>=0&&st.bal<protection_floor)||(tl_context::get<17>(cliff_mode)>=7&&episode_debt>0.);if(blocked_now){take=false;++tl_context::get<23>(episode_blocked);}}
      }
      // Candidate menu: first age landmarks, first peak giveback crossings, first positive-to-negative transition.
      // These are observation events, never fixed stop commands. No future labels or stress delay are features.
      if(tl_context::get<28>(rcollect)||tl_context::get<24>(release_cb)||tl_context::get<25>(ri)>=0){
       unsigned mask=0;int age=int(now-q[p.f].t);const int ages[]={500,1000,3000,7000,14000,20000};for(int k=0;k<6;k++)if(age>=ages[k])mask|=1u<<k;
       const int dd[]={25,50,100};for(int k=0;k<3;k++)if(p.hi>0&&p.hi-mark>=dd[k])mask|=1u<<(6+k);
       if(role&&mark<0)mask|=1u<<9;if(mark<0)mask|=1u<<10;
       unsigned fresh=mask&~p.seen;p.seen|=mask;int ev=fresh?__builtin_ctz(fresh):-1;
       bool inherited=take;
       // Never release during the inherited recovery latch; protect the capital-recovery state.
       bool latch=(protection_floor>=0&&st.bal<protection_floor)||(tl_context::get<17>(cliff_mode)>=7&&episode_debt>0.);
       if(now<p.block_until)take=false;
       if((inherited||fresh)&&now>=p.block_until&&!p.override_seen&&!latch){
        double v[RF];for(int k=0;k<F;k++)v[k]=x[k];
        v[28]=u;v[29]=b;v[30]=g;v[31]=st.bal/(100.*p.units);v[32]=st.min_eq/(100.*p.units);v[33]=st.max_dd/(100.*p.units);v[34]=double(now-q[start_j].t)*.001;v[35]=tl_context::get<20>(new_count);v[36]=tl_context::get<21>(cliff_actual_count);v[37]=tl_context::get<22>(cliff_correct_count);v[38]=lastclose[(chainpos+2)%3]/100.;v[39]=lastclose[(chainpos+1)%3]/100.;v[40]=tl_context::get<23>(episode_blocked);
        v[41]=inherited;v[42]=ev;v[43]=tl_context::get<17>(cliff_mode)!=0;v[44]=tl_context::get<30>(rchanged);regime(q,j,p.s,v+45);
        if(tl_context::get<28>(rcollect)){tl_context::get<31>(release_trace).push_back(i);tl_context::get<31>(release_trace).push_back(j);tl_context::get<31>(release_trace).push_back(inherited);tl_context::get<31>(release_trace).insert(tl_context::get<31>(release_trace).end(),v,v+RF);}
        int act=-1;hgplerci::TransportCapture tc;if(tl_context::get<30>(rchanged)<tl_context::get<29>(rmax)){if(i==tl_context::get<25>(ri)&&j==tl_context::get<26>(rj))act=tl_context::get<27>(ra);else if(tl_context::get<24>(release_cb)){hgplerci::CaptureScope scope(plerci_journal.enabled?&tc:nullptr);act=tl_context::get<24>(release_cb)(v,RF,tl_context::get<30>(rchanged));}}
        plerci_journal.add_transport(i,p.f,p.s,j,ev,mark,act,p.units,now,tc);
        plerci_journal.add_release(i,p.f,p.s,j,ev,mark,act,p.units,j,now,v,RF);
        // 0 = baseline, 1 = release close, 2 = veto this discretionary exit for this position.
        if(act==1&&!inherited){take=true;p.override_seen=true;++tl_context::get<30>(rchanged);}
        if(act==2&&inherited){take=false;p.override_seen=true;p.block_until=std::numeric_limits<int64_t>::max();++tl_context::get<30>(rchanged);}
       }
      }
      p.coop_cord=j;p.coop_cu=u;p.coop_cb=b;p.coop_cg=g;
      plerci_journal.add(3,i,p.f,p.s,j,role,mark,take,p.units,j,now,{u,b,g,reserve,buffer,double(blocked_now),protection_floor,episode_debt});
      if(take&&tl_context::get<17>(cliff_mode)>=5){plerci_journal.remember(p.f,p.s,p.i,p.units);CliffShadow v{p.f,p.s,role,j,reserve,x[2],x[1],std::min(p.due,q[p.f].t+CUT),q[p.f].t+MAXAGE};if(p.cliff_shadow>=0)cs.settle(p.cliff_shadow);p.cliff_shadow=cs.size();cs.push_back(v);active_cs.push_back(p.cliff_shadow);}
      if(take){wf_request(p,j,now,1039);++tl_context::get<20>(new_count);continue;}
    }
   }
   float liveE[65];int kind=-1;bool pevent=false;
   if(earlyMode&&!p.gap&&protection_source){int v=protection_source(protection_context,i,p.f,p.s,j,&kind,liveE);if(v<0)throw std::logic_error("PLERCI source");pevent=v>0;}
   else{while(p.rowE<offE[i+1]&&jE[p.rowE]<j)++p.rowE;pevent=earlyMode&&!p.gap&&p.rowE<offE[i+1]&&jE[p.rowE]==j;if(pevent)kind=eventE[p.rowE];}
   if(pevent){
    int h=p.rowE,age=int(now-q[p.f].t);const float*z=protection_source?liveE:forecastE+(seqRoute?65:60)*int64_t(h);float local[60];
    if(seqRoute){
      int neg=0;for(int c:lastclose)neg+=std::max(0,-c);int bin=neg==0?0:neg<=50?1:neg<=200?2:3;
      double extra=tl_context::get<10>(chain_reserve)[chaincode*4+bin];
      double need=(q[j].a/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double equity=st.bal;for(const auto&o:open)equity+=o.units*cash(q,o.f,j,o.s);
      double reserve=std::min(st.bal,equity)/(100.*p.units)-need;
      // Sequence controller earns authority only when realized and floating reserve cover the inherited gap buffer plus prior conditional closure-chain ES.
      if(!risk||reserve>=buffer+extra){std::copy(z,z+60,local);local[0]=z[60];local[1]=z[61];for(int l=0;l<3;l++)local[51+l]=z[62+l];z=local;diag[7]++;}
    }
    p.coop_eord=j;p.coop_kind=kind;p.coop_e_gain=z[0];p.coop_e_benefit=z[1];p.coop_e_seq=(z==local);
    double gain=z[0],benefit=z[1];
    if((earlyMode==4||earlyMode==8||earlyMode==11)){gain+=adjust(p.s,kind,mark,age,now,true)-adjust(p.s,kind,mark,age,now,false)-regret(p.s,kind,mark,age,now);diag[25]++;}
    // Stress-inclusive action values; full signed capital-continuity utility near the affordability cliff.
    bool exit=benefit>0&&gain>0;
    if(earlyMode>=2&&earlyMode<=4)exit=benefit>0&&gain+loss_weight*benefit>0;
    if((earlyMode==3||(earlyMode==4||earlyMode==8||earlyMode==11))&&risk){
      double need=(q[j].a/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double spare=st.bal/(100.*p.units)-need;double rho=std::clamp(spare/std::max(.01,buffer),0.,1.);double util=gain+rho*loss_weight*benefit;double advantage=0;
      if(open.size()==1&&rho<1.){double thr=need-st.bal/(100.*p.units)-mark/100.;double pH=cdf(z+9,thr),pC=cdf(z+26,thr);advantage=pH-pC;double reserveAdv=cdf(z+9,thr+buffer)-cdf(z+26,thr+buffer);double opp=std::max(0.,double(z[46]));util+=opp*advantage+(1-rho)*buffer*reserveAdv;}
      bool adjusted=util>0&&(benefit>0||advantage>0);if(adjusted&&!exit)diag[26]++;if(!adjusted&&exit)diag[35]++;exit=adjusted;
    }
    if(earlyMode>=5){
      double expected=0,robust=1e30,ben=0;
      for(int l=0;l<3;l++){double b=(z[48+l]-z[57+l])/std::max(1e-6,loss_weight);ben+=b/3.;double val=z[48+l]-z[51+l];expected+=val/3.;robust=std::min(robust,val);}
      // Same decision under unknown realized latency; 5 expected, 6 robust.
      exit=ben>0&&(earlyMode==5?expected:robust)>0;
      if(earlyMode>=7&&risk){
        double need=(q[j].a/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double reserve=st.bal/(100.*p.units)-need;
        double rho=std::clamp(reserve/std::max(.01,buffer),0.,1.);double util=1e30;
        for(int l=0;l<3;l++){double u=z[57+l]+rho*(z[48+l]-z[57+l])-z[51+l];u+=(1-rho)*z[54+l];util=std::min(util,u);}
        double threshold=need-st.bal/(100.*p.units)-mark/100.;double adv=cdf(z+9,threshold)-cdf(z+26,threshold);double reserveAdv=cdf(z+9,threshold+buffer)-cdf(z+26,threshold+buffer);
        if(open.size()==1&&rho<1)util+=(1-rho)*buffer*reserveAdv;
        if(earlyMode==8)util+=adjust(p.s,kind,mark,age,now,true)-adjust(p.s,kind,mark,age,now,false)-regret(p.s,kind,mark,age,now);
        bool e=ben>0&&util>0&&(rho>=1.||adv>=0.);if(e&&!exit)diag[26]++;if(!e&&exit)diag[35]++;exit=e;
      }
      if(earlyMode==8&&!risk)exit=ben>0&&robust+adjust(p.s,kind,mark,age,now,true)-adjust(p.s,kind,mark,age,now,false)-regret(p.s,kind,mark,age,now)>0;
    }
    if(earlyMode>=9){
      // Preserve direct parent discrimination; apply only centered latency corrections and high-value regret.
      double avgU=(z[48]+z[49]+z[50])/3.,avgG=(z[57]+z[58]+z[59])/3.;
      double need=(q[j].a/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double reserve=st.bal/(100.*p.units)-need;
      double rho=(risk&&earlyMode>=10)?std::clamp(reserve/std::max(.01,buffer),0.,1.):1.;
      double util=1e30;
      for(int l=0;l<3;l++){double devG=z[57+l]-avgG;double devLoss=z[48+l]-avgU-devG;double u=z[0]+devG+rho*(loss_weight*z[1]+devLoss)-z[51+l];if(risk&&earlyMode>=10)u+=(1-rho)*z[54+l];util=std::min(util,u);}
      double adv=0;
      if(risk&&earlyMode>=10&&rho<1.&&open.size()==1){double thr=need-st.bal/(100.*p.units)-mark/100.;adv=cdf(z+9,thr)-cdf(z+26,thr);double resAdv=cdf(z+9,thr+buffer)-cdf(z+26,thr+buffer);util+=(1-rho)*buffer*resAdv;}
      if(earlyMode==11)util+=adjust(p.s,kind,mark,age,now,true)-adjust(p.s,kind,mark,age,now,false)-regret(p.s,kind,mark,age,now);
      p.coop_e_util=util;p.coop_e_adv=adv;p.coop_e_rho=rho;
      exit=z[1]>0&&util>0&&adv>=0;
    }
    if((earlyMode==4||earlyMode==8||earlyMode==11)){p.protect_kind=kind;p.protect_mark=mark;p.protect_age=age;p.protect_hold=z[7];p.protect_close=z[8];}
    // New action authority only for a thin-reserve single-position account, not the frozen hold/profit engines.
    if((tl_context::get<13>(policy)&2)&&risk&&seqRoute&&open.size()==1){double need=((p.s?q[j].b:q[j].a)/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;double reserve=st.bal/(100.*p.units)-need;
      if(reserve<buffer&&reserve<=40.){bool e=utility_at(tl_context::get<12>(exit_util)+5LL*h,reserve)>0;if(e&&!exit)diag[23]++;if(!e&&exit)diag[24]++;exit=e;}}
    // A discretionary profitable close is a profit-extraction proposal, not
    // a capital emergency. Preserve the inherited early-exit forecast, but
    // defer ordinary profitable proposals to the trained native stopping owner.
    // If native authority is unavailable, or capital reserve is thin, the
    // original protection rule retains its authority.
    if(exit&&mark>0&&age>=10000&&open.size()==1){
      const double need=((p.s?q[j].b:q[j].a)/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;
      const double reserve=std::min(st.bal,eqm.first)/(100.*p.units)-need;
      const bool capital_clear=!risk||reserve>=buffer;
      if(capital_clear&&mp_advice(*this,p,j,1)==1){exit=false;++mp_stats[1];}
    }
    // SELL-only recoverable adverse pullback: a loss-avoidance proposal
    // is not itself proof of a broken trend. Require independent fresh
    // native HFT07/HFT09 continuation AND favorable signed ten-second
    // geometry at the first proposal. An admitted recovery cannot outlive
    // its original observed adverse envelope plus one contemporaneous spread.
    // No re-admission after a structural break or loss of native support.
    if(exit&&p.s==1&&mark<=0&&age>=10000&&open.size()==1){
      const double need=((p.s?q[j].b:q[j].a)/tl_context::get<2>(leverage)+q[j].a-q[j].b+2)/100.;
      const double reserve=std::min(st.bal,eqm.first)/(100.*p.units)-need;
      const bool capital_clear=!risk||reserve>=buffer;
      const bool was_active=p.recovery_state==1;
      bool native_hold=false;int displacement=0;
      if(capital_clear&&p.recovery_state!=2){
        // mp_advice refreshes and reuses the existing native quote packet.
        const int verdict=mp_advice(*this,p,j,1);
        native_hold=verdict==1&&ph_id==p.i&&ph_quote==j&&ph_stop_ready>0&&
          std::isfinite(ph_stop)&&ph_stop<0&&std::isfinite(ph_cont)&&ph_cont>0&&
          std::isfinite(ph_ref)&&ph_ref>0;
        if(was_active){
          if(!native_hold||p.lo<p.recovery_floor)p.recovery_state=2;
        }else if(native_hold&&p.hi>0){
          const Q* past=std::upper_bound(q+p.f,q+j+1,now-10000,[](int64_t t,const Q&v){return t<v.t;});
          if(past!=q+p.f){--past;const int old=int(past-q);
            displacement=mark-cash(q,p.f,old,p.s);
            if(displacement>0){p.recovery_state=1;p.recovery_floor=p.lo-(q[j].a-q[j].b);}
          }
        }
      }else if(was_active)p.recovery_state=2;
      if(p.recovery_state==1&&capital_clear&&native_hold){exit=false;++mp_stats[1];}
      if(std::getenv("TL_RECOVERY_AUDIT"))std::fprintf(stderr,"RECOVERY_PROPOSAL %d %d %d %d %d %d %d %d %d %d %.9g %.9g %.9g %d\n",p.f,p.s,j,age,mark,p.hi,p.lo,displacement,p.recovery_state,p.recovery_floor,ph_cont,ph_ref,ph_stop,int(exit));
    }
    plerci_journal.add(0,i,p.f,p.s,j,kind,mark,exit,p.units,j,now,{p.coop_e_gain,p.coop_e_benefit,p.coop_e_util,p.coop_e_adv,p.coop_e_rho,double(p.coop_e_seq),double(h),st.bal});
    if(exit&&(now-q[p.f].t>=10000)){wf_request(p,j,now,1142);row(i)[15]=1;diag[19]++;diag[27+kind]++;if((earlyMode==4||earlyMode==8||earlyMode==11)){ProtectShadow sh{p.s,p.f,kind,mark,age,q[p.f].t+CUT,q[p.f].t+MAXAGE};if(p.protect_shadow>=0)ps.settle(p.protect_shadow);p.protect_shadow=ps.size();ps.push_back(sh);active_ps.push_back(p.protect_shadow);}continue;}
   }
   if(p.phase==2){
    if(mark<=p.floor){if(now-q[p.f].t>=10000&&mp_advice(*this,p,j,1)!=1)wf_request(p,j,now,1145);else ++mp_stats[1];}
    else if(mark>=p.target){if(now-q[p.f].t<10000||mp_advice(*this,p,j,1)==1)++mp_stats[1];else wf_request(p,j,now,1146);}
    continue;}
   bool anchor=false;int hrow=p.row7;const int8_t*fixed7=ch7;
   NativeHftMenu menu{};
   if(hft_source){if(!(hft_delivery_mask&1)){++h7_suppressed;}else{++h7_callbacks;int v=hft_source(hft_context,7,i,p.f,p.s,j,&menu);if(v<0)throw std::logic_error("HFT07 source failure");anchor=v>0;if(anchor){if(menu.count<0||menu.count>70)throw std::logic_error("HFT07 count");hft_off[0]=0;hft_off[1]=menu.count;hft_trend[0]=menu.trend;std::copy_n(menu.action,menu.count,hft_actions);std::copy_n(menu.pred,menu.count*3,hft_prediction);hrow=0;fixed7=menu.fixed;}}}
   else{while(p.row7<off7[i+1]&&j7[p.row7]<j)++p.row7;anchor=p.row7<off7[i+1]&&j7[p.row7]==j;hrow=p.row7;}
   if(p.phase==1){if(mark<p.target)continue;p.hold_reached=true;int old=t7(p.act7),idx=old==200?1:old==300?2:3;int a=anchor&&!p.gap?(hold.enabled()?hold.choose(p,hrow,j,q,old,fixed7[hrow*4+idx]):fixed7[hrow*4+idx]):0;if(a){hft_journal.add(4,p.i,p.f,p.s,j,a,mark,int(now-q[p.f].t),p.hold_trend,0,0,j,now,0,p.coop_h7prob,p.coop_h7adj,p.coop_h7bonus,p.coop_h7score);commit7(p,a,now,cap);row(i)[8]++;continue;}
    int ac=(mode==2&&!p.gap&&mark>=100)?choose9(p,j,mark):0;if(ac)contract9(p,ac,mark,q[j].a-q[j].b,now,cap);else {
      hft_journal.add(6,p.i,p.f,p.s,j,p.act7,mark,int(now-q[p.f].t),p.hold_trend,0,0,j,now,0,p.coop_h7prob,p.coop_h7adj,p.coop_h7bonus,p.coop_h7score);
      if(now-q[p.f].t<10000||mp_advice(*this,p,j,1)==1)++mp_stats[1];else wf_request(p,j,now,1155);
    }continue;}
   if(mode>0&&anchor&&!p.gap){int a=hold.enabled()?hold.choose(p,hrow,j,q,0,fixed7[hrow*4]):fixed7[hrow*4];if(a){hft_journal.add(4,p.i,p.f,p.s,j,a,mark,int(now-q[p.f].t),p.hold_trend,0,0,j,now,0,p.coop_h7prob,p.coop_h7adj,p.coop_h7bonus,p.coop_h7score);commit7(p,a,now,cap);row(i)[8]++;}}
  }
  // In the owner-bound producer, all proposals are still emitted. No local
  // execution or economic balance is independently simulated.
  if(owner_step)route31_pick=-1;
  // Frozen approved entry requests were issued on previous quote. Execute only here, never prefilter by coverage.
  while(cursor<N&&fill_at(cursor)==j){int i=cursor++;if(i!=route31_pick){row(i)[0]=6;continue;}if(rt.start_needed(i))rt.begin(i,side_at(i),now,rt_eq(j));if(earlyMode>=3)attempts.push_back(now);auto*r=row(i);r[12]=j-1;r[11]=side_at(i)?q[j].b:q[j].a;diag[12]++;auto r03_receipt=r03_journal.admission(i,j,side_at(i),q,st,open,guard,risk);auto r03_finish=[&](){r03_journal.finish(r03_receipt,r,st,open);};if(i==skip_i){r[0]=6;r03_finish();continue;}// Decision belongs to the prior quote/settlement generation.
    if(occupied_at_quote_start&&open.empty()){r[0]=2;diag[13]++;r03_finish();continue;}const SessionWindow* sw=nullptr;if(tl_context::get<4>(window_count)){sw=session_at(now);const auto* dw=session_at(q[j-1].t);if(!sw||sw!=dw||now>=sw->entry_end){r[0]=5;++tl_context::get<6>(session_denied);r03_finish();continue;}}if(guard&&std::any_of(open.begin(),open.end(),[&](const Position&p){return now-q[p.f].t>=MAXAGE;})){r[0]=2;diag[20]++;diag[13]++;r03_finish();continue;}const auto tier=tl_context::get<5>(cap_mode)==2?hg::governor::tier(int64_t(std::llround(st.bal))):hg::governor::Tier{1,(tl_context::get<5>(cap_mode)==3||(tl_context::get<5>(cap_mode)==1&&st.bal<10000000.))?1:3};if(tier.slots<=0||open.size()>=size_t(tier.slots)){r[0]=2;diag[13]++;r03_finish();continue;}double margin=r[11]*tier.units/tl_context::get<2>(leverage);eqm=mark_equity(j);int mark0=tier.units*cash(q,j,j,side_at(i));if(risk&&(st.bal<=0||eqm.first+mark0<eqm.second+margin)){r[0]=3;diag[14]++;r03_finish();continue;}// Separate account admission authority, no change to the scheduled signal or side.
    if((tl_context::get<13>(policy)&1)&&risk&&seqRoute&&open.empty()){double reserve=(eqm.first+mark0-margin)/(100.*tier.units);if(reserve<buffer&&reserve<=40.){float live_cap[5];const float*e;
    if(capital_source){if(!capital_source(protection_context,j-1,side_at(i),live_cap))throw std::logic_error("capital source");e=live_cap;}else e=tl_context::get<11>(entry_util)+5LL*i;double u=utility_at(e,reserve);plerci_journal.add(8,i,j,side_at(i),j,0,mark0,u<0,tier.units,j,now,{reserve,buffer,u,e[0],e[1],e[2],e[3],e[4]});if(u<0){r[0]=4;diag[25]++;r03_finish();continue;}}}
    Position p;p.i=i;p.f=j;p.s=side_at(i);p.row7=pair_schedule?0:off7[i];p.rowE=pair_schedule?0:offE[i];p.due=now+MAXAGE;p.profit_deadline=tl_profit::deadline(q,j);if(sw)p.session_flatten=sw->flatten;p.margin=margin;p.units=tier.units;r[16]=tier.units;r[0]=1;r[13]=open.size()+1;open.push_back(p);dl41.fill(i,j,now,q[j].b,q[j].a,p.s,p.units);loss_book.fill(i,j,now,q[j].b,q[j].a,p.s,p.units);emit_lifecycle(1,i,j,j,p.s,p.units,0);diag[15]++;mark_equity(j);r03_finish();}
  if(rt.finish_needed(now))rt.finish(j,now,rt_eq(j),row);
  if(owner_step){
   OwnerEvent events[2]{};int count=owner_step(owner_context,j,owner_ordinal,events,&owner_snapshot);
   if(count<0||count>2)throw std::logic_error("authoritative quote failed");
   st.bal=owner_snapshot.bal;
   for(int e=0;e<count;e++){
    const auto&x=events[e];
    if(x.received_quote!=j||x.time!=now||x.side<0||x.side>1)throw std::logic_error("owner frontier");
    if(x.kind==2){
     if(owner_active_id!=x.id)throw std::logic_error("owner settlement identity");
     if(owner_local_id>=0){
      dl41.settle(owner_local_id,j,now,x.unit_cash);loss_book.settle(owner_local_id,j,now,x.unit_cash);
      auto*z=row(owner_local_id);z[1]=j;z[4]=now;z[5]=x.unit_cash;diag[1]++;
     }
     owner_active_id=-1;owner_local_id=-1;
    }else if(x.kind==1){
     if(owner_active_id>=0||x.fill!=j||x.decision_quote!=j-1)throw std::logic_error("owner fill identity");
     owner_active_id=x.id;
     // Broad-only trades remain in the common actual book. Only a genuine
     // source offer has an R99 coordinate frame, so project those exact IDs.
     if(owner_ordinal>=0){
      owner_local_id=2*owner_ordinal+x.side;
      auto*z=row(owner_local_id);z[0]=1;z[11]=x.side?q[j].b:q[j].a;z[12]=j-1;z[13]=1;z[16]=x.units;
      dl41.fill(owner_local_id,j,now,q[j].b,q[j].a,x.side,x.units);
      loss_book.fill(owner_local_id,j,now,q[j].b,q[j].a,x.side,x.units);diag[15]++;
     }
    }else throw std::logic_error("owner event kind");
   }
  }
  if(learning().aovl().enabled())learning().observe_aovl(q,j,dl41,loss_book);
  if(joint_entry_consumer&&learning().aovl().native_offer_enabled()){
   const bool native_offer=learning().aovl().native_offer(j);
   joint_offer_coverage[0]+=scheduled_offer; joint_offer_coverage[1]+=native_offer;
   joint_offer_coverage[2]+=scheduled_offer&&native_offer;
   joint_offer_coverage[3]+=scheduled_offer&&!native_offer;
   joint_offer_coverage[4]+=native_offer&&!scheduled_offer;
   if(scheduled_offer!=native_offer){joint_offer_gaps.push_back({j,scheduled_offer?1:2});
    if(joint_full_offer_research)throw std::logic_error("full-offer research: native union and paired execution rows disagree");}
  }
  if(received_lifecycle.enabled())received_lifecycle.receive(q,j,dl41);
  if(early.enabled())early.receive(j,now,q[j].b,q[j].a);
  if(structural.enabled())structural.receive(j,now,q[j].b,q[j].a);
  if(passage.enabled())passage.receive(j,now,q[j].b,q[j].a);
  if(stage19.enabled())stage19.receive(j,now,q[j].b,q[j].a);
  // At the end of each real quote event, dispatch observed evidence only.
  // Virtual observations remain live after Actual settles. Their eventual
  // extrema and label eligibility are not read here.
  if(h06r4r_observe){
    constexpr int ages[]={1000,3000,5000,10000,15000,20000,25000};
    while(h06r4r_seen<dl41.actual.size()){
      const auto&a=dl41.actual[h06r4r_seen++];
      if(a.fill!=j)throw std::logic_error("4R missed native fill");
      if(h06r4t_fill){
        if(!h06r4t_fill(int(a.id),int(a.fill),int(a.side)))throw std::runtime_error("4T fill observer rejected event");
        ++h06r4t_deliveries;
      }
      if(h06r4w_mature)h06r4w_pending.push_back(h06r4r_seen-1);
      if(h06r4u_observe)for(int side=0;side<2;side++){
        H06R4UActive u{int(a.id),int(a.fill),int(a.side),side};u.req.fill(-1);h06r4u_active.push_back(u);
      }
      if(h06r4b_observe)for(int side=0;side<2;side++){
        int f=int(a.fill),v=q[f].b-q[f].a-2;
        h06r4b_active.push_back({int(a.id),f,int(a.side),side,v,v,f});
      }
      if(h06r4n_observe)h06r4n_active.push_back({int(a.id),int(a.fill),int(a.side),0});
      h06r4r_active.push_back({int(a.id),int(a.fill),int(a.side),0});
    }
    for(auto it=h06r4r_active.begin();it!=h06r4r_active.end();){
      auto &a=*it;
      if(a.fill==j){++it;continue;}
      const int64_t age=now-q[a.fill].t;
      if(gap||age>30000||a.next_age==7){it=h06r4r_active.erase(it);continue;}
      unsigned mask=0;
      while(a.next_age<7&&age>=ages[a.next_age])mask|=1u<<a.next_age++;
      if(mask){
        const auto p=std::find_if(open.begin(),open.end(),[&](const Position&p){return p.i==a.id;});
        const bool actual_open=p!=open.end()&&p->phase!=3;
        if(!h06r4r_observe(a.id,a.fill,a.side,j,mask,int(actual_open)))throw std::runtime_error("4R read-only consumer rejected event");
        ++h06r4r_deliveries;
      }
      ++it;
    }
  }
  // 4N source-exact landmark notification. No future extrema or settled labels.
  if(h06r4n_observe){
    constexpr int ages[]={500,1000,2000,3000,5000,8000,12000,18000,24000,27000};
    for(auto it=h06r4n_active.begin();it!=h06r4n_active.end();){
      auto&a=*it;
      if(a.fill==j){++it;continue;}
      int64_t age=now-q[a.fill].t;
      if(gap||age>30000||a.next_age==10){it=h06r4n_active.erase(it);continue;}
      unsigned mask=0;
      while(a.next_age<10&&age>=ages[a.next_age]){if(age<=ages[a.next_age]+1000)mask|=1u<<a.next_age;++a.next_age;}
      if(mask){
        const auto p=std::find_if(open.begin(),open.end(),[&](const Position&p){return p.i==a.id;});
        bool actual_open=p!=open.end()&&p->phase!=3;
        if(!h06r4n_observe(a.id,a.fill,a.side,j,mask,int(actual_open)))throw std::runtime_error("4N observation rejected");
        ++h06r4n_deliveries;
      }
      ++it;
    }
  }
  // Natural adaptive grid and original 4B six-contract resolver.
  // Endpoint probes are separate terminal branches, never clock mutations.
  if(h06r4b_observe){
    for(auto it=h06r4b_active.begin();it!=h06r4b_active.end();){
      auto &a=*it;const int f=a.fill,side=a.side;
      if(j==f){++it;continue;}
      const int64_t age=now-q[f].t;
      if(gap||age>30000){it=h06r4b_active.erase(it);continue;}
      const int cost=std::max(10,q[f].a-q[f].b+2);
      const int v=side?q[f].b-q[j].a-2:q[j].b-q[f].a-2;
      // 4E same-latency paired immediate/future execution. A request is not a fill.
      if(h06r4e_observe)for(auto k=a.atlas.begin();k!=a.atlas.end();){
        if(k->immediate<0&&j>k->event&&now>=q[k->event].t+k->latency)k->immediate=j;
        if(k->trigger<0&&now>=k->target){if(age>29000){k=a.atlas.erase(k);continue;}k->trigger=j;}
        if(k->trigger>=0&&j>k->trigger&&now>=q[k->trigger].t+k->latency)k->later=j;
        if(k->immediate>=0&&k->later>=0){
          const int c0=side?q[f].b-q[k->immediate].a-2:q[k->immediate].b-q[f].a-2;
          const int c1=side?q[f].b-q[k->later].a-2:q[k->later].b-q[f].a-2;
          h06r4e_rows.push_back({a.id,side,k->event,k->age,k->horizon,k->latency,k->immediate,k->trigger,k->later,c0,c1});k=a.atlas.erase(k);continue;
        }++k;
      }
      // Original 4D horizon labels; ordered quote resolution and running minimum.
      if(h06r4d_enabled)for(auto k=a.surface.begin();k!=a.surface.end();){
        k->minimum=std::min(k->minimum,v);k->maximum=std::max(k->maximum,v);
        if(k->trigger<0&&now>=k->target)k->trigger=j;
        if(k->trigger>=0&&j>k->trigger){
          if(!k->nominal){h06r4d_rows.push_back({a.id,side,k->event,k->horizon,0,k->trigger,j,v-k->base,k->minimum-k->base,k->maximum-k->base});k->nominal=true;}
          if(now>=q[k->trigger].t+1000){h06r4d_rows.push_back({a.id,side,k->event,k->horizon,1,k->trigger,j,v-k->base,k->minimum-k->base,k->maximum-k->base});k=a.surface.erase(k);continue;}
        }++k;
      }
      for(auto k=a.contracts.begin();k!=a.contracts.end();){
        if(k->trigger>=0){
          if(!h06r4b_resolved(a.id,f,side,k->event,k->action,k->trigger,j,k->type,v))throw std::runtime_error("4B contract settlement rejected");
          ++h06r4b_resolutions;k=a.contracts.erase(k);continue;
        }
        int c=v>=k->up?1:v<=k->down?0:now>=k->until?2:3;
        if(c!=3){k->trigger=j;k->type=c;}++k;
      }
      // The protected virtual books also begin strict extrema at f+2.
      // Capture those endpoint candidates even if f+1 exceeded them.
      if(h06r4f_enabled){
        if(a.seq_path<0){a.seq_path=int(h06r4f_paths.size());a.seq_peak=f;h06r4f_paths.push_back({a.id,f,side,f});}
        auto &sp=h06r4f_paths[a.seq_path];sp.last=j;
        if(j>=f+2){sp.best=std::max(sp.best,v);sp.worst=std::min(sp.worst,v);}
        if(v>a.hi)a.seq_peak=j;
        constexpr int latencies[3]={0,250,1000};
        if(sp.terminal<0&&age>=28000&&age<=29000)sp.terminal=j;
        if(sp.terminal>=0&&j>sp.terminal)for(int l=0;l<3;l++)if(sp.terminal_fill[l]<0&&now>=q[sp.terminal].t+latencies[l])sp.terminal_fill[l]=j;
        for(auto k=a.seq_pending.begin();k!=a.seq_pending.end();){
          auto &r=h06r4f_rows[k->row];
          for(int l=0;l<3;l++)if(!(k->mask&(1u<<l))&&j>r.event&&now>=q[r.event].t+latencies[l]){r.cash[l]=v;r.settle[l]=j;k->mask|=1u<<l;}
          if(k->mask==7)k=a.seq_pending.erase(k);else ++k;
        }
      }
      const bool extreme=v>a.hi||v<a.lo||(j>=f+2&&(v>a.strict_hi||v<a.strict_lo));
      if(j>=f+2){a.strict_hi=std::max(a.strict_hi,v);a.strict_lo=std::min(a.strict_lo,v);}
      a.hi=std::max(a.hi,v);a.lo=std::min(a.lo,v);a.ever|=v>0;
      const int st=v>0?2:a.ever?1:0,band=int(std::floor(v/double(cost)));
      const bool natural=age>=250&&((now-q[a.lastj].t>=1500)||(now-q[a.lastj].t>=500&&(band!=a.lastband||st!=a.laststate)));
      const auto pos=std::find_if(open.begin(),open.end(),[&](const Position&p){return p.i==a.id;});
      const bool actual_open=pos!=open.end()&&pos->phase!=3;
      const bool actual_request=a.actual==side&&((pos!=open.end()&&pos->phase==3&&pos->order.ord==j)||row(a.id)[2]==j);
      if(h06r4f_enabled){
        while(a.seq_slot<28&&age>(a.seq_slot+1)*1000+500)++a.seq_slot;
        if(a.seq_slot<28&&age>=(a.seq_slot+1)*1000){
          H06R4FRow r{};r.id=a.id;r.fill=f;r.side=side;r.actual=a.actual;r.event=j;r.slot=a.seq_slot++;r.group=side*3+st;r.actual_open=int(actual_open);r.actual_request=int(actual_request);
          std::fill(r.cash,r.cash+3,-1000000000);std::fill(r.settle,r.settle+3,-1);
          h06r4f_original::features(q,j+1,f,j,side,a.hi,a.lo,a.seq_peak,a.ever,r.x);
          a.seq_pending.push_back({h06r4f_rows.size(),0});h06r4f_rows.push_back(r);
        }
      }
      // Original 4E common-clock observations: use only the current prefix.
      if(h06r4e_observe){
        constexpr int ages[6]={1000,3000,5000,10000,15000,20000},hs[4]={1000,3000,5000,8000},ls[2]={0,1000};
        while(a.atlas_age<6&&age>=ages[a.atlas_age]){
          int ai=a.atlas_age++;if(age>ages[ai]+500)continue;
          auto prior=[&](int64_t t){return std::max(f,int(std::lower_bound(q+f,q+j+1,t,[](const Q&v,int64_t x){return v.t<x;})-q)-1);};
          int j1=prior(now-1000),j3=prior(now-3000),sg=side?-1:1;
          int d1=sg*((q[j].a+q[j].b)-(q[j1].a+q[j1].b)),d3=sg*((q[j].a+q[j].b)-(q[j3].a+q[j3].b));
          int ren=(d1>0&&d3>0)?2:(d1<0&&d3<0)?0:1;
          int ad=a.lo<=-100,range=std::max(1,a.hi-a.lo);
          int fib=st==2?1000LL*(a.hi-v)>=382LL*range:1000LL*(v-a.lo)>=618LL*range;
          int sp=q[j].a-q[j].b>q[f].a-q[f].b;
          if(!h06r4e_observe(a.id,f,side,j,a.actual,int(actual_open||actual_request),ai,st,ad,ren,fib,sp,v,a.hi,a.lo))throw std::runtime_error("4E observed common clock rejected");
          ++h06r4e_events;
          for(int hz:hs)if(now+hz<=q[f].t+29000)for(int lat:ls)a.atlas.push_back({j,ai,hz,lat,-1,-1,-1,now+hz});
        }
      }
      // Retain every causal adaptive clock induced by a potential endpoint.
      // Subsequent observations on such a branch remain hypothetical, never orders.
      bool branch_event=false;
      for(auto &c:a.branches){
        bool ev=c.count<64&&age>=250&&((now-q[c.lastj].t>=1500)||(now-q[c.lastj].t>=500&&(band!=c.lastband||st!=c.laststate)));
        if(ev){branch_event=true;c.lastj=j;c.lastband=band;c.laststate=st;++c.count;}
      }
      if(a.count<64&&(extreme||actual_request)&&!natural)a.branches.push_back({j,band,st,a.count+1});
      std::sort(a.branches.begin(),a.branches.end(),[](auto &x,auto &y){return std::tie(x.lastj,x.lastband,x.laststate,x.count)<std::tie(y.lastj,y.lastband,y.laststate,y.count);});
      a.branches.erase(std::unique(a.branches.begin(),a.branches.end(),[](auto &x,auto &y){return std::tie(x.lastj,x.lastband,x.laststate,x.count)==std::tie(y.lastj,y.lastband,y.laststate,y.count);}),a.branches.end());
      if((a.count<64&&(natural||extreme||actual_request))||branch_event){
        const int flags=int(natural)|(int(extreme)<<1)|(int(actual_request)<<2)|(int(branch_event)<<3);
        if(!h06r4b_observe(a.id,f,side,j,a.actual,int(actual_open),flags,a.hi,a.lo))throw std::runtime_error("4B observed grid rejected");
        ++h06r4b_events;
        if(h06r4d_enabled){
          constexpr int horizons[7]={0,250,1000,3000,5000,8000,12000};
          for(int b=0;b<7;b++){
            int64_t target=now+horizons[b];if(target>q[f].t+29000)continue;
            a.surface.push_back({j,v,v,v,b,b==0?j:-1,target,false});
          }
        }

        if(natural){a.lastj=j;a.lastband=band;a.laststate=st;++a.count;}
        // Original 4A immediate action; next executable quote, separate
        // from the six original 4B competing-event contracts.
        a.contracts.push_back({j,6,0,0,j,2,now});
        const int width=std::max(cost,a.hi-a.lo);
        for(int b=0;b<6;b++){
          int h=b%3;int64_t until=now+(h==0?1000:h==1?3000:5000);
          if(until>q[f].t+29000)continue;
          int up=v+cost,down=v-cost;
          if(b>=3){int z=std::max(cost,int(std::round(.382*width)));up=v>0?std::max(v+cost,a.hi+z):std::max(cost,v+z);down=v>0?std::max(0,v-z):std::min(v-cost,a.lo-z);}
          a.contracts.push_back({j,b,up,down,-1,3,until});
        }
      }
      ++it;
    }
  }
  // Deliver only evidence strictly earlier than the current quote.
  // Source 4W maturity uses fill time + 32000, never eventual settlement.
  if(h06r4w_mature){
    while(!h06r4w_pending.empty()){
      size_t i=h06r4w_pending.front();if(i<dl41.first_index()){h06r4w_pending.pop_front();continue;}const auto&a=dl41.actual.at(i);
      if(now<=a.ms+32000)break;
      for(int b=0;b<3;b++)for(int s=0;s<2;s++){
        if(b==0&&s!=a.side)continue;
        auto e=hgtrain::get(dl41,loss_book,i,b,s,b==0?0:2,j);
        int request=b==0?int(row(a.id)[2]):int(e[10]);
        if(!h06r4w_mature(int(a.id),int(a.fill),b,s,j,request,e.data()))throw std::runtime_error("4W maturity rejected");
        ++h06r4w_deliveries;
      }
      h06r4w_pending.pop_front();
    }
  }
  // 4U: first actual quote at/after 5 seconds, no later than 6.5 s.
  // Virtual paths are observed without knowing their eventual extrema.
  // Independently resolve every original candidate contract at its first
  // observed trigger or timer; no replan or actual order execution.
  if(h06r4u_observe){
    constexpr int horizon[]={2000,5000,8000,8000,5000,10000};
    for(auto it=h06r4u_active.begin();it!=h06r4u_active.end();){
      auto &a=*it;const int f=a.fill,side=a.side;int64_t age=now-q[f].t;
      if(j==f){++it;continue;}
      if(a.observed<0){
        if(gap||age>6500){it=h06r4u_active.erase(it);continue;}
        if(age<5000){++it;continue;}
        const auto p=std::find_if(open.begin(),open.end(),[&](const Position&p){return p.i==a.id;});
        bool actual_open=p!=open.end()&&p->phase!=3;
        if(!h06r4u_observe(a.id,f,side,j,a.actual_side,int(actual_open),a.bar.data()))throw std::runtime_error("4U observation rejected");
        a.observed=j;a.req[0]=j-f;a.done[0]=true;++h06r4u_observations;++it;continue;
      }
      const int w=side?q[f].b-q[j].a-2:q[j].b-q[f].a-2;
      bool all=true;
      for(int action=1;action<13;action++){
        if(!a.done[action]){
          const int target=a.bar[action*2],floor=a.bar[action*2+1];
          const int64_t deadline=std::min(q[a.observed].t+horizon[(action-1)%6],q[f].t+28000);
          if(gap||age>30000){a.done[action]=true;}
          else if(w>=target||w<=floor||now>=deadline){a.req[action]=j-f;a.done[action]=true;}
        }
        all=all&&a.done[action];
      }
      if(all){if(!h06r4u_resolved(a.id,f,side,a.observed,j,a.req.data()))throw std::runtime_error("4U contract resolution rejected");++h06r4u_resolutions;it=h06r4u_active.erase(it);}
      else ++it;
    }
  }
  if(order_receipts.enabled()){int stop=cursor;for(const auto&p:open)stop=std::min(stop,p.i);order_receipts.seal(stop);}
 }
 next=limit;
 }
 void finish(){if(finalized||failed||next!=n)throw std::invalid_argument("premature finish");Activation active(*this);auto*out=receipt.data();auto*diag=diagnostics.data();auto row=[&](int i){return order_receipts.enabled()?order_receipts.row(i):out+int64_t(i)*COLS;};
  for(auto&p:open){row(p.i)[6]=p.gap;row(p.i)[2]=p.order.ord;row(p.i)[3]=p.order.t;diag[16]++;}std::copy(hold.stats,hold.stats+8,tl_context::get<37>(hold_stats));diag[17]=cursor;diag[18]=open.size();

 rt.finish_state();if(order_receipts.enabled())order_receipts.seal(cursor);finalized=true;
 }
 void expose(State* s,int64_t* o,int64_t* d)const{*s=st;std::copy(receipt.begin(),receipt.end(),o);std::copy(diagnostics.begin(),diagnostics.end(),d);}
};
extern "C" void* hg_event_begin(const Q*q,int n,int real_n,const int*f,const int8_t*side,int N,const int*off7,const int*j7,const int8_t*ch7,const int*off9,const int*j9,const float*score9,const float*pred9,const uint8_t*mask9,int mode,int lat,int risk,State*state,int64_t*out,int64_t*diag,const int*offE,const int*jE,const int8_t*eventE,const float*forecastE,double prior_mean,double loss_weight,double buffer,int earlyMode,int guard,int start_j){std::lock_guard<std::mutex> lk(event_mutex);try{return new ReplayState(q,n,real_n,f,side,N,off7,j7,ch7,off9,j9,score9,pred9,mask9,mode,lat,risk,state,out,diag,offE,jE,eventE,forecastE,prior_mean,loss_weight,buffer,earlyMode,guard,start_j);}catch(const std::exception& e){fprintf(stderr,"begin: %s\n",e.what());return nullptr;}}
extern "C" int hg_native_hft_bind(void*p,NativeHftSource source,void*context){
 if(!p||!source)return 0;std::lock_guard<std::mutex>lk(event_mutex);auto&v=*static_cast<ReplayState*>(p);
 if(v.next!=v.start_j||v.finalized||v.failed||v.hft_source)return 0;
 v.hft_source=source;v.hft_context=context;v.mode=2;v.hold.mode=3;v.hold.off=v.hft_off;v.hold.act=v.hft_actions;v.hold.trend=v.hft_trend;v.hold.pred=v.hft_prediction;v.hold.forward_delivery=true;return 1;
}
extern "C" int hg_native_trail_bind(void*p,int m,const float*frame,const uint8_t*valid,int n){
 if(!p||!frame||!valid||n<=0||(m!=1&&m!=4))return 0;
 std::lock_guard<std::mutex> lk(event_mutex);auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||a.trail.online||n!=a.N)return 0;
 ReplayState::Activation active(a);a.native_trail_valid=valid;a.native_trail_rows=n;
 tl_context::get<48>(hgtrail::mode)=m;a.lane_mode=m;tl_context::get<49>(hgtrail::entry)=frame;tl_context::get<50>(hgtrail::entry_n)=n;
 tl_context::get<51>(hgtrail::shadow)=nullptr;tl_context::get<52>(hgtrail::shadow_n)=0;a.trail.online=m==4;a.trail.rolling=true;a.trail.reliability.rolling=true;return 1;
}
extern "C" int hg_native_protection_bind(void*p,NativeProtectionSource src,NativeCapitalSource cap,void*ctx,double weight,double buffer0){
 if(!p||!src||!cap||!ctx||!std::isfinite(weight)||!std::isfinite(buffer0)||buffer0<=0)return 0;
 std::lock_guard<std::mutex>lk(event_mutex);auto&v=*static_cast<ReplayState*>(p);
 if(v.next!=v.start_j||v.finalized||v.failed||v.protection_source)return 0;
 v.protection_source=src;v.capital_source=cap;v.protection_context=ctx;v.earlyMode=12;v.seqRoute=true;v.loss_weight=weight;v.buffer=buffer0;return 1;
}
extern "C" int hg_native_lifecycle_bind(void*p,NativeLifecycleSink sink,void*context){
 if(!p||!sink)return 0;
 std::lock_guard<std::mutex> lk(event_mutex);
 auto&v=*static_cast<ReplayState*>(p);
 if(v.next!=v.start_j||v.finalized||v.failed||v.native_lifecycle_sink)return 0;
 v.native_lifecycle_sink=sink;v.native_lifecycle_context=context;return 1;
}
extern "C" void* hg_event_clone(void* p){std::lock_guard<std::mutex> lk(event_mutex);try{if(!p||static_cast<ReplayState*>(p)->finalized||static_cast<ReplayState*>(p)->failed||static_cast<ReplayState*>(p)->h06r4r_observe||static_cast<ReplayState*>(p)->native_forward_schedule||static_cast<ReplayState*>(p)->native_lifecycle_sink||static_cast<ReplayState*>(p)->hft_source||static_cast<ReplayState*>(p)->protection_source)return nullptr;return new ReplayState(*static_cast<ReplayState*>(p));}catch(...){return nullptr;}}
extern "C" int hg_event_advance(void* p,int limit){std::lock_guard<std::mutex> lk(event_mutex);if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.trail.online||a.failed||a.finalized||limit<a.next||limit>a.n)return 0;try{a.advance(limit);return 1;}catch(const std::exception&e){a.failed=true;fprintf(stderr,"advance: %s\n",e.what());return 0;}}
extern "C" int hg_event_skip(void* p,int i){std::lock_guard<std::mutex> lk(event_mutex);if(!p)return 0;auto& a=*static_cast<ReplayState*>(p);if(a.finalized||a.skip_i>=0||i<a.cursor||i>=a.N||a.f[i]<a.next)return 0;a.skip_i=i;return 1;}
extern "C" int hg_event_finish(void* p){std::lock_guard<std::mutex> lk(event_mutex);try{if(!p)return 0;static_cast<ReplayState*>(p)->finish();return 1;}catch(const std::exception& e){fprintf(stderr,"finish: %s\n",e.what());return 0;}}
extern "C" int hg_event_read(void* p,State* s,int64_t* o,int64_t* d){std::lock_guard<std::mutex> lk(event_mutex);if(!p||!s||!o||!d)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.order_receipts.enabled())return 0;r.expose(s,o,d);return 1;}
extern "C" int hg_event_frontier(void* p){return p?static_cast<ReplayState*>(p)->next:-1;}
extern "C" int hg_event_episode_count(void* p){return p?static_cast<ReplayState*>(p)->episodes.size():-1;}
extern "C" int hg_r08_commit_count(void*p){return p?int(static_cast<ReplayState*>(p)->r08_commit_records.size()):-1;}
extern "C" int hg_r08_commit_copy(void*p,int n,void*out){if(!p||n<0||(!out&&n))return 0;auto&a=*static_cast<ReplayState*>(p);if(!a.finalized||size_t(n)!=a.r08_commit_records.size())return 0;if(n)std::memcpy(out,a.r08_commit_records.data(),size_t(n)*sizeof(std::array<int,2>));return 1;}
extern "C" int hg_event_episodes(void* p,void* dest,int n){if(!p||n<0||!dest)return 0;auto& a=*static_cast<ReplayState*>(p);if(size_t(n)!=a.episodes.size())return 0;std::copy(a.episodes.begin(),a.episodes.end(),static_cast<hgtrail::Episode*>(dest));return 1;}
extern "C" int hg_event_evidence(void* p,int64_t* dest,int n){if(!p||n<0||!dest)return 0;auto& a=*static_cast<ReplayState*>(p);if(size_t(n)*12!=a.evidence_out.size())return 0;std::copy(a.evidence_out.begin(),a.evidence_out.end(),dest);return 1;}
extern "C" void hg_event_free(void* p){std::lock_guard<std::mutex> lk(event_mutex);delete static_cast<ReplayState*>(p);}
extern "C" int64_t hg_event_stat(void*p,int type,int k){std::lock_guard<std::mutex> lk(event_mutex);if(!p)return -1;ReplayState::Activation active(*static_cast<ReplayState*>(p));switch(type){case 0:return hgtrail::hg_trail_stat(k);case 1:return holding_stat(k);case 2:return governor_stat(k);case 3:return watchdog_stat();case 4:return hg_rt_stat(k);case 5:return hgbranch::hg_branch_stat(k);default:return -1;}}

extern "C" int hg_event_online(void*p){std::lock_guard<std::mutex> lk(event_mutex);try{if(!p)return 0;static_cast<ReplayState*>(p)->enable_online();return 1;}catch(const std::exception&e){fprintf(stderr,"online: %s\n",e.what());return 0;}}
static void deliver(ReplayState&a,const ReplayState&o,int j){
 size_t lo=a.source_cursor,hi=lo;while(hi<o.episodes.size()&&o.episodes[hi].end==j)++hi;
 if(hi==lo)return;std::vector<hgtrail::Episode> v(o.episodes.begin()+lo,o.episodes.begin()+hi);
 std::sort(v.begin(),v.end(),[](const auto&a,const auto&b){return hgtrail::Learner::episode_key(a.i,a.group)<hgtrail::Learner::episode_key(b.i,b.group);});
 for(const auto&e:v)if(a.qualified_trail(e.i))a.trail.ingest(e,j);a.source_cursor=hi;
}
extern "C" int hg_native_trail_drain(void*obs,void*act,FILE*of,FILE*af){
 std::lock_guard<std::mutex>lk(event_mutex);if(!obs||!act||obs==act||((!of||!af)&&(!tl_rolling::operational()||of||af)))return 0;
 auto&o=*static_cast<ReplayState*>(obs);auto&a=*static_cast<ReplayState*>(act);
 if(o.failed||a.failed||o.next!=a.next||!a.trail.online||a.source_cursor!=o.episodes.size())return 0;
 if(of){if((!o.episodes.empty()&&fwrite(o.episodes.data(),sizeof(hgtrail::Episode),o.episodes.size(),of)!=o.episodes.size())||(!a.episodes.empty()&&fwrite(a.episodes.data(),sizeof(hgtrail::Episode),a.episodes.size(),af)!=a.episodes.size()))return 0;}
 else if(tl_rolling::witness()){for(auto*r:{&o,&a})r->native_trail_digest=tl_rolling::receipt_hash(r->native_trail_digest,r->episodes.data(),r->episodes.size()*sizeof(hgtrail::Episode));}

 o.native_drained+=o.episodes.size();a.native_drained+=a.episodes.size();
 o.episodes.clear();a.episodes.clear();a.source_cursor=0;return 1;
}
extern "C" uint64_t hg_native_trail_drained(void*p){return p?static_cast<ReplayState*>(p)->native_drained:0;}
extern "C" int hg_native_pair_step_deliver(void*obs,void*act,int limit,void(*lane)(void*,int),void*ctx,int omask,int amask){
 std::lock_guard<std::mutex>lk(event_mutex);if(!obs||!act||obs==act||!lane||!ctx)return 0;
 auto&o=*static_cast<ReplayState*>(obs);auto&a=*static_cast<ReplayState*>(act);
 if(o.finalized||a.finalized||o.failed||a.failed||o.lane_mode!=1||a.lane_mode!=4||!a.trail.online||o.q!=a.q||o.f!=a.f||o.side!=a.side||o.n!=a.n||o.next!=a.next||a.source_cursor!=o.episodes.size()||limit!=a.next+1||limit>a.n||o.skip_i!=a.skip_i||o.rebound_i!=a.rebound_i)return 0;
 try{
  int j=a.next;
  if((omask|amask)&~3)throw std::logic_error("HFT readiness flags");
  o.hft_delivery_mask=omask;a.hft_delivery_mask=amask;
  if(!a.order_receipts.enabled()||!o.order_receipts.enabled()||!a.native_lifecycle_sink||!o.native_lifecycle_sink)throw std::logic_error("pair view ownership requires complete lifecycle delivery");
  a.pair_event_n=o.pair_event_n=0;
  // Rejoin only when no unequal evidence can survive: both books and real
  // open positions are empty. Historical receipts cannot enter a view.
  if(!a.book_equivalent&&a.dl41.resident()==0&&o.dl41.resident()==0&&a.loss_book.resident()==0&&o.loss_book.resident()==0&&a.open.empty()&&o.open.empty()){a.book_equivalent=true;++a.book_rejoins;}
  o.equivalent_view=a.book_equivalent?&a.book_view:nullptr;
  a.joint_profit.begin(j);a.joint_loss.begin(j);
  if(o.pair_schedule!=&a.pair_owned_schedule||a.pair_schedule!=&a.pair_owned_schedule){o.dl41.bind_pair_transition(&a.joint_profit,false);a.dl41.bind_pair_transition(&a.joint_profit,true);
  o.loss_book.bind_pair_transition(&a.joint_loss,false);a.loss_book.bind_pair_transition(&a.joint_loss,true);}
  const bool common=o.sense42->sensor.enabled&&a.sense42->sensor.enabled;
  if(common){
   if(o.sense42->sensor.ordinal!=j-1||a.sense42->sensor.ordinal!=j-1)throw std::logic_error("paired sensing frontier");
   if(o.sense42!=a.sense42){
    if(j!=a.start_j||j!=o.start_j)throw std::logic_error("late paired sensing attachment");
    o.sense42=a.sense42;
   }
   // Both policy paths must see the same prior quote, not the observer's new quote.
   o.pair_defer_sense=a.pair_defer_sense=true;
  }
  if(a.cursor<a.N&&a.fill_at(a.cursor)==j){a.dl41.detach_prior_paths();a.loss_book.detach_prior_paths();}
  lane(ctx,0);o.advance(limit);lane(ctx,1);a.advance(limit);
  if(limit==a.n)fprintf(stderr,"VIRTUAL_SLOT_OWNER arena_peak=%zu arena_slabs=%llu arena_recycles=%llu\n",hg41::virtual_arena.peak,(unsigned long long)hg41::virtual_arena.allocations,(unsigned long long)hg41::virtual_arena.recycles);
  if(limit==a.n)fprintf(stderr,"VIRTUAL_SHARED_OWNER profit_shared=%llu profit_joins=%llu profit_detaches=%llu loss_shared=%llu loss_joins=%llu loss_detaches=%llu virtual_bytes=%zu\n",
   (unsigned long long)a.joint_profit.shared_steps,(unsigned long long)a.joint_profit.joins,(unsigned long long)a.joint_profit.prior_detaches,
   (unsigned long long)a.joint_loss.shared_steps,(unsigned long long)a.joint_loss.joins,(unsigned long long)a.joint_loss.prior_detaches,sizeof(hg41::Virtual));
  if(a.book_equivalent&&(a.pair_event_n!=o.pair_event_n||std::memcmp(a.pair_events.data(),o.pair_events.data(),a.pair_event_n*sizeof(NativeLifecycleEvent)))){a.book_equivalent=false;++a.book_splits;a.split_learning();}
  o.equivalent_view=nullptr;
  // Diagnostic forced fork exercises exactly the same copy-on-divergence path.
  #ifdef TL_PAIR_LEARNING_QC
  static const int forced=[](){auto*x=getenv("TL_PAIR_FORCE_FORK");return x?atoi(x):-1;}();
  if(j==forced)a.split_learning();
  #endif
  if(common){a.sense42->receive(j,a.q[j]);o.pair_defer_sense=a.pair_defer_sense=false;}
  deliver(a,o,j);
  if(common&&limit==a.n)fprintf(stderr,"PAIRED_SENSING updates=%llu packets=%llu reuses=%llu\n",(unsigned long long)a.sense42->updates,(unsigned long long)a.sense42->packets,(unsigned long long)a.sense42->reuses);
  return 1;
 }catch(const std::exception&e){o.pair_defer_sense=a.pair_defer_sense=false;a.failed=o.failed=true;fprintf(stderr,"paired native: %s\n",e.what());return 0;}
}
extern "C" int hg_native_pair_step(void*obs,void*act,int limit,void(*lane)(void*,int),void*ctx){return hg_native_pair_step_deliver(obs,act,limit,lane,ctx,3,3);}
extern "C" int64_t hg_pair_delivery_stat(void*p,int k){
 if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);
 switch(k){
 case 0:return r.joint_profit.evaluated;case 1:return r.joint_profit.reused;case 2:return r.joint_profit.branches;
 case 3:return r.joint_loss.evaluated;case 4:return r.joint_loss.reused;case 5:return r.joint_loss.branches;
 case 6:return r.joint_profit.peak+r.joint_loss.peak;case 7:return r.h7_callbacks;case 8:return r.h7_suppressed;
 case 9:return r.h9_callbacks;case 10:return r.h9_suppressed;case 11:return r.hold.paths.size();
 case 12:return r.hold.peak_paths;case 13:return r.hold.path_resets;case 14:return r.hold.path_steps;
 case 15:return r.hold.mature_deliveries;case 16:return r.hold.legacy_reconstructions;
 case 17:return r.order_receipts.active.size();case 18:return r.order_receipts.peak;case 19:return r.order_receipts.first;
 case 20:return r.book_view.built;case 21:return r.book_view.reused;case 22:return r.book_splits;case 23:return r.book_rejoins;
 case 24:return r.learning_built;case 25:return r.learning_delivered;case 26:return r.learning_forks;case 27:return r.learning_expiration_reused;
 case 28:return r.hold.market_builds;case 29:return r.hold.shared_anchors;case 30:return r.hold.shared_receives;case 31:return r.r08_commit_records.size();case 32:return r.learning_qc_fields;
 default:return -1;}
}
extern "C" int hg_event_pair_advance(void* obs,void* act,int limit,int sparse){
 std::lock_guard<std::mutex> lk(event_mutex);if(!obs||!act||obs==act||(sparse!=0&&sparse!=1))return 0;
 auto&o=*static_cast<ReplayState*>(obs);auto&a=*static_cast<ReplayState*>(act);
 if(o.finalized||a.finalized||o.failed||a.failed||o.lane_mode!=1||a.lane_mode!=4||!a.trail.online||o.q!=a.q||o.f!=a.f||o.side!=a.side||o.n!=a.n||o.next!=a.next||a.source_cursor!=o.episodes.size()||limit<a.next||limit>a.n||o.skip_i!=a.skip_i||o.rebound_i!=a.rebound_i)return 0;
 try{
  if(!sparse){for(int j=a.next;j<limit;++j){o.advance(j+1);a.advance(j+1);deliver(a,o,j);}}
  else{o.advance(limit);while(a.source_cursor<o.episodes.size()){int j=o.episodes[a.source_cursor].end;if(j<a.next||j>=limit)throw std::runtime_error("bad observer frontier");a.advance(j+1);deliver(a,o,j);}a.advance(limit);}
  return 1;
 }catch(const std::exception&e){a.failed=o.failed=true;fprintf(stderr,"pair: %s\n",e.what());return 0;}
}
extern "C" int64_t hg_event_online_stat(void*p,int k){if(!p)return -1;auto&a=*static_cast<ReplayState*>(p);switch(k){case 0:return a.trail.ingested;case 1:return a.trail.published;case 2:return a.trail.incoming.size();case 3:return a.trail.observed.size();case 4:return a.trail.waiting.size();case 5:return a.source_cursor;default:return -1;}}
extern "C" int64_t hg_event_equity(void*p){try{if(!p)return INT64_MIN;return static_cast<ReplayState*>(p)->equity();}catch(...){return INT64_MIN;}}

extern "C" int hg_event_rebind_pair(void* obs,void* act,int i,const int8_t*ss,const int*o7,const int*jj7,const int8_t*c7,const int*o9,const int*jj9,const float*sc9,const float*pr9,const uint8_t*mk9,const int*oe,const int*je,const int8_t*ke,const float*fe,const int*ho,const int8_t*ha,const int8_t*ht,const float*hp,const float*ep){
 std::lock_guard<std::mutex> lk(event_mutex);if(!obs||!act||obs==act)return 0;auto&o=*static_cast<ReplayState*>(obs);auto&a=*static_cast<ReplayState*>(act);
 if(o.lane_mode!=1||a.lane_mode!=4||!a.trail.online||o.q!=a.q||o.f!=a.f||o.side!=a.side||o.next!=a.next||a.source_cursor!=o.episodes.size())return 0;
 if(!o.check_rebind(i,ss,o7,jj7,c7,o9,jj9,sc9,pr9,mk9,oe,je,ke,fe,ho,ha,ht,hp,ep)||!a.check_rebind(i,ss,o7,jj7,c7,o9,jj9,sc9,pr9,mk9,oe,je,ke,fe,ho,ha,ht,hp,ep))return 0;
 o.apply_rebind(i,ss,o7,jj7,c7,o9,jj9,sc9,pr9,mk9,oe,je,ke,fe,ho,ha,ht,hp,ep);a.apply_rebind(i,ss,o7,jj7,c7,o9,jj9,sc9,pr9,mk9,oe,je,ke,fe,ho,ha,ht,hp,ep);return 1;
}

extern "C" int cap31_init(void* ptr,int mode,int conditional,const float*scores,const int8_t*old,const int8_t*oracle,const double*th){
 std::lock_guard<std::mutex> lk(event_mutex);if(!ptr||mode<0||mode>2||!scores||!old||!th||(conditional&&!oracle))return 0;
 auto&a=*static_cast<ReplayState*>(ptr);if(a.next!=a.start_j||a.N%2||a.finalized)return 0;
 a.cap31_mode=mode;a.cap31_cond=conditional;a.cap31_scores=scores;a.cap31_old=old;a.cap31_oracle=oracle;a.cap31_th[0]=th[0];a.cap31_th[1]=th[1];a.cap31_chosen.assign(a.packet_count(),-1);a.cap31_trace.assign(12LL*a.packet_count(),0);return 1;}
extern "C" int cap31_arm(void* ptr,int idx,int action){
 std::lock_guard<std::mutex> lk(event_mutex);if(!ptr||action<-1||action>1)return 0;auto&a=*static_cast<ReplayState*>(ptr);
 if(a.finalized||a.failed||a.cap31_cond||a.cap31_override_i>=0||idx<0||idx>=a.N/2||a.cursor!=2*idx||a.next!=a.f[2*idx])return 0;
 a.cap31_override_i=idx;a.cap31_override_action=action;return 1;}
extern "C" int cap31_trace_read(void* ptr,int64_t*out,int n){if(!ptr||!out)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.current_packet_only)return 0;if(n!=a.N/2)return 0;std::copy(a.cap31_trace.begin(),a.cap31_trace.end(),out);return 1;}
// Probe pre-fill state, no unreceived price or outcome is read.
extern "C" int cap31_probe(void* ptr,int idx,int64_t*out){if(!ptr||!out)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(idx<0||idx>=a.N/2||a.cursor!=2*idx||a.next!=a.f[2*idx]||a.next<1)return 0;
 auto*q=a.q;int j=a.next-1;const int64_t dt=q[j].t;auto tier=hg::governor::tier(int64_t(std::llround(a.st.bal)));int free=std::max(0,tier.slots-int(a.open.size()));if(!free)return 0;ReplayState::Activation act(a);auto*sw=session_at(dt);if(!sw||dt>=sw->entry_end)return 0;int64_t remain=INT64_MAX;int pend=0;double eq=a.st.bal,margin=0;for(auto&p:a.open){eq+=p.units*cash(q,p.f,j,p.s);margin+=p.margin;pend+=p.phase==3;remain=std::min(remain,std::max<int64_t>(0,(p.phase==3?p.order.t:std::min(p.due,p.session_flatten))-dt));}if(eq-margin<std::max(q[j].a,q[j].b)*tier.units/tl_context::get<2>(leverage)+(q[j].a-q[j].b+2)*tier.units)return 0;
 int ef=a.cap31_mode==2?std::max(1,std::min(3,(3*free+tier.slots-1)/tier.slots)):std::min(3,free);int state=ef==3?6:(ef-1)*3+(remain<5000?0:remain<15000?1:2);out[0]=j;out[1]=tier.slots;out[2]=a.open.size();out[3]=pend;out[4]=state;out[5]=std::llround(a.st.bal);out[6]=std::llround(eq);out[7]=std::llround(margin);out[8]=tier.units;out[9]=remain;return 1;}

extern "C" int dl41_enable(void*ptr){if(!ptr)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.next!=a.start_j||a.dl41.enabled)return 0;a.dl41.init(a.N);a.loss_book.init(a.N);a.loss_views.assign(a.packet_count()*hg41::View{}.size(),0);a.dl41_views.assign(a.packet_count()*hg41::View{}.size(),0);a.dl41_authority.assign(3LL*a.packet_count(),-1);return 1;}
extern "C" int dl41_mode(void*ptr,int mode){if(!ptr||mode!=0)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.next!=a.start_j||!a.dl41.enabled)return 0;a.dl41_mode=mode;return 1;}
extern "C" int dl41_authority(void*ptr,int64_t*out,int n){if(!ptr||!out)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.current_packet_only)return 0;if(size_t(n)!=a.dl41_authority.size())return 0;std::copy(a.dl41_authority.begin(),a.dl41_authority.end(),out);return 1;}
extern "C" int dl41_count(void*ptr){return ptr?static_cast<ReplayState*>(ptr)->dl41.size():-1;}
extern "C" int dl41_read(void*ptr,int64_t*out,int n){if(!ptr||!out)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(!a.finalized||size_t(n)!=a.dl41.size())return 0;for(size_t i=0;i<a.dl41.size();++i){auto r=a.dl41.audit_row_at(i);std::copy(r.begin(),r.end(),out);out+=r.size();}return 1;}
extern "C" int dl41_views(void*ptr,int64_t*out,int n){if(!ptr||!out)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.current_packet_only)return 0;if(size_t(n)!=a.dl41_views.size())return 0;std::copy(a.dl41_views.begin(),a.dl41_views.end(),out);return 1;}
extern "C" int64_t dl41_stat(void*ptr,int k){if(!ptr)return -1;auto&a=static_cast<ReplayState*>(ptr)->dl41;return k==0?a.quote_count:k==1?a.max_pending:a.pending.size();}

extern "C" int hg42_enable(void*ptr){if(!ptr)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.next!=a.start_j||!a.dl41.enabled||a.sense42->sensor.enabled||a.N%2)return 0;a.sense42->sensor.warm(a.q,a.start_j);a.sense42_features.assign(180LL*a.packet_count(),0);a.sense42_clocks.assign(80LL*a.packet_count(),0);return 1;}
extern "C" int hg42_read(void*ptr,float*f,int64_t*c,int n){if(!ptr||!f||!c)return 0;auto&a=*static_cast<ReplayState*>(ptr);if(a.current_packet_only)return 0;if(!a.sense42->sensor.enabled||n!=a.N/2)return 0;std::copy(a.sense42_features.begin(),a.sense42_features.end(),f);std::copy(a.sense42_clocks.begin(),a.sense42_clocks.end(),c);return 1;}

extern "C" int sp43_init(void*p,int m,const float*a,const int8_t*st,const int8_t*g,const int8_t*l){if(!p||m<0||m>16||!a||!st||!g||!l)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.sense42->sensor.enabled||r.sp43.advice)return 0;r.sp43.init(r.N/2,m,a,st,g,l);r.top43.assign(84LL*(r.N/2),0);return 1;}
extern "C" int sp43_read(void*p,double*t,float*g,int n){if(!p||!t||!g)return 0;auto&r=*static_cast<ReplayState*>(p);if(n!=r.N/2||!r.sp43.advice)return 0;std::copy(r.sp43.trace.begin(),r.sp43.trace.end(),t);std::copy(r.top43.begin(),r.top43.end(),g);return 1;}

extern "C" int sp46_read_early(void*p,int64_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.dl41.perfect.size()))return 0;for(int i=0;i<n;i++){const auto&v=r.dl41.audit_virtual_at(i);auto*z=out+8LL*i;z[0]=v.early_mature;z[1]=v.early_covered;z[2]=v.early_peak[0];z[3]=v.early_peak[1];z[4]=v.early_exit[0];z[5]=v.early_exit[1];z[6]=v.first_positive[0];z[7]=v.first_positive[1];}return 1;}

extern "C" int sp49_read_persistence(void*p,int32_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.dl41.perfect.size()))return 0;for(int i=0;i<n;i++){const auto&v=r.dl41.audit_virtual_at(i);for(int h=0;h<2;h++)for(int sd=0;sd<2;sd++){auto z=v.persistence[h][sd].receipt();std::copy(z.begin(),z.end(),out+32LL*i+16*h+8*sd);}}return 1;}

extern "C" int sp49_read_executable(void*p,int64_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.dl41.perfect.size()))return 0;for(int i=0;i<n;i++)for(int h=0;h<2;h++)for(int sd=0;sd<2;sd++){const auto&e=r.dl41.audit_virtual_at(i).executable[h][sd];auto*z=out+40LL*i+20*h+10*sd;z[0]=e.request;z[1]=e.request_ms;for(int l=0;l<4;l++){z[2+l]=e.settle[l];z[6+l]=e.cash[l];}}return 1;}

// Third ledger native readouts. No write or switch of original selected direction.
extern "C" int ml_count(void*p){return p?static_cast<ReplayState*>(p)->loss_book.size():-1;}
extern "C" int ml_read(void*p,int64_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.loss_book.size()))return 0;for(int i=0;i<n;i++){auto v=r.loss_book.audit_signed_row(i);std::copy(v.begin(),v.end(),out+23LL*i);}return 1;}
// R99 chronological receiver: consume only new rows with a strictly received
// 32-second maturity witness. The original full read APIs remain unchanged.
extern "C" int r99_read_matured(void*p,int first,int d,int64_t*dual,int64_t*loss,int capacity){
 if(!p||!dual||!loss||first<0||capacity<=0||d<0)return -1;
 auto&r=*static_cast<ReplayState*>(p);
 if(d>=r.n||d>r.dl41.last||d>r.loss_book.last||r.dl41.size()!=r.loss_book.size()||size_t(first)>r.dl41.size())return -1;
 if(d==0)return 0;
 const int64_t now=r.q[d].t;
 const auto* prior=std::lower_bound(r.q,r.q+d,now,[](const auto&q,int64_t t){return q.t<t;});
 if(prior==r.q)return 0;
 const int64_t cutoff=(prior-1)->t;
 int out=0;
 for(size_t i=std::max(size_t(first),r.dl41.first_index());i<r.dl41.size()&&out<capacity;++i){
  const auto&a=r.dl41.actual[i];
  if(tl_rolling::expired(now,a.ms,d,a.fill))continue;
  if(a.fill>=d||cutoff<=a.ms+32000)break;
  auto x=r.dl41.row_at(i);auto y=r.loss_book.signed_row(i);
  std::copy(x.begin(),x.end(),dual+23LL*out);std::copy(y.begin(),y.end(),loss+23LL*out);++out;
 }
 return out;
}
extern "C" int ml_views(void*p,int64_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.current_packet_only)return 0;if(n!=int(r.loss_views.size()))return 0;std::copy(r.loss_views.begin(),r.loss_views.end(),out);return 1;}
extern "C" int ml_early(void*p,int64_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.loss_book.size()))return 0;for(int i=0;i<n;i++){const auto&v=r.loss_book.audit_virtual_at(i);auto*z=out+8LL*i;z[0]=v.early_mature;z[1]=v.early_covered;z[2]=v.early_exit[0]>=0?-v.early_peak[0]:hg41::none;z[3]=v.early_exit[1]>=0?-v.early_peak[1]:hg41::none;z[4]=v.early_exit[0];z[5]=v.early_exit[1];z[6]=v.first_positive[0];z[7]=v.first_positive[1];}return 1;}
extern "C" int ml_persistence(void*p,int32_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.loss_book.size()))return 0;for(int i=0;i<n;i++){const auto&v=r.loss_book.audit_virtual_at(i);for(int h=0;h<2;h++)for(int sd=0;sd<2;sd++){auto z=v.persistence[h][sd].receipt();std::copy(z.begin(),z.end(),out+32LL*i+16*h+8*sd);}}return 1;}
extern "C" int ml_executable(void*p,int64_t*out,int n){if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||n!=int(r.loss_book.size()))return 0;for(int i=0;i<n;i++)for(int h=0;h<2;h++)for(int sd=0;sd<2;sd++){const auto&e=r.loss_book.audit_virtual_at(i).executable[h][sd];auto*z=out+40LL*i+20*h+10*sd;z[0]=e.request;z[1]=e.request_ms;for(int l=0;l<4;l++){z[2+l]=e.settle[l];z[6+l]=-e.cash[l];}}return 1;}
extern "C" int ml_specialist_init(void*p,int m,const float*a,const int8_t*st,const int8_t*g,const int8_t*l){if(!p||m<0||m>16||!a||!st||!g||!l)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.sense42->sensor.enabled||!r.loss_book.enabled||r.loss_specialist.advice)return 0;r.loss_specialist.init(r.N/2,m,a,st,g,l);return 1;}
extern "C" int hg3_entry_peer_enable(void*p){
 if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||!r.learning().enabled()||r.entry_peers)return 0;
 if(r.sp43.advice)r.dual_on_loss.init(r.N/2,r.sp43.mode,r.sp43.advice,r.sp43.original_state,r.sp43.group,r.sp43.legacy);
 r.entry_peers=true;return 1;
}
extern "C" int ml_specialist_init_masked(void*p,int m,const float*a,const int8_t*st,const int8_t*g,const int8_t*l,const uint8_t*valid,const int64_t*fit){
 if(!p||!a||!st||!g||!l||!valid||!fit||m<0||m>16)return 0;
 auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.sense42->sensor.enabled||!r.loss_book.enabled||!r.learning().enabled()||!r.entry_peers||r.loss_specialist.advice)return 0;
 for(int k=0;k<r.N/2;++k){if(valid[k]>1)return 0;if(!valid[k])continue;
  if(fit[k]<0||st[k]<-1||st[k]>6||g[k]<-1||g[k]>3||l[2*k]<0||l[2*k]>1||l[2*k+1]<0||l[2*k+1]>1)return 0;
  for(int j=0;j<7;++j)for(int e=0;e<5;++e)if(!std::isfinite(a[(7LL*k+j)*9+e]))return 0;
 }
 r.loss_specialist.init(r.N/2,m,a,st,g,l);r.loss_on_dual.init(r.N/2,m,a,st,g,l);
 r.loss_available=valid;r.loss_fit_end=fit;r.loss_masked=true;return 1;
}
extern "C" int hg3_entry_read(void*p,int k,int recipient,int side,int source,int64_t cutoff,int64_t*meta,float*a,double*t){
 if(!p||!meta||!a||!t)return 0;auto&r=*static_cast<ReplayState*>(p);
 const auto*e=r.learning().entry(k,recipient,side,source,cutoff);if(!e)return 0;
 const int64_t v[]={e->ordinal,e->time,e->fit_end,e->state,e->input,e->output,e->group};
 std::copy_n(v,7,meta);std::copy(e->advice.begin(),e->advice.end(),a);std::copy(e->trace.begin(),e->trace.end(),t);return 1;
}
// Explicit research forward scheduler: original native generator supplies new identities.
extern "C" int hg3_native_forward_enable(void*p){
 if(!p)return 0;try{auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||r.start_j!=1||r.native_forward_schedule||r.cap31_cond||r.cap31_mode||!r.cap31_old||!r.learning().enabled()||!r.learning().aovl().native_offer_enabled()||r.N<2||r.N%2)return 0;
 for(int i=0;i<r.N;i+=2)if(r.f[i]!=r.n||r.f[i+1]!=r.n||r.side[i]!=0||r.side[i+1]!=1)return 0;
 r.learning().aovl().enable_native_forward_state();r.native_dynamic_fills.assign(r.N,r.n);r.f=r.native_dynamic_fills.data();r.native_forward_schedule=true;return 1;
 }catch(const std::exception&e){fprintf(stderr,"native forward enable: %s\n",e.what());return 0;}}
// Deployment source selection is per engine, immutable after received execution begins.
extern "C" int hg3_native_source_catalog_bind(void*p,int count,const int64_t*available,const int32_t*ids){
 std::lock_guard<std::mutex> lk(event_mutex);
 if(!p||!available||!ids||count<1||count>9)return 0;
 auto&r=*static_cast<ReplayState*>(p);
 if(!r.native_forward_schedule||r.next!=r.start_j||r.failed||r.finalized||!r.source_catalog.empty())return 0;
 try{
  hgsource::Catalog c; c.reserve(count);
  for(int i=0;i<count;i++){
   if(ids[i]<1||ids[i]>9||(i&&(available[i]<=available[i-1]||ids[i]<=ids[i-1])))return 0;
   c.push_back({available[i],ids[i]});
  }
  if(c.front().available_ms>r.q[0].t)return 0;
  r.source_catalog=std::move(c);return 1;
 }catch(...){return 0;}
}
extern "C" int hg3_native_source_catalog_select(void*p,int64_t ms){
 if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);if(r.source_catalog.empty())return -1;
 try{return hgsource::select(r.source_catalog,ms);}catch(...){return -1;}
}
// Grow the original live book/specialist/source containers without resetting their state.
// Quote buffer is caller-owned and must contain the complete received prefix unchanged.
// Forward entry mode has no historical exit menus or preloaded experimental origins.
extern "C" int hg3_native_forward_grow(void*p,const Q*quotes,int quote_capacity,int offer_capacity,
 const float*advice,const int8_t*states,const int8_t*groups,const int8_t*legacy,
 const float*loss_advice,const int8_t*loss_states,const int8_t*loss_groups,const int8_t*loss_legacy,const uint8_t*loss_valid,const int64_t*loss_fit){
 std::lock_guard<std::mutex> lk(event_mutex);if(!p||!quotes||offer_capacity<1||offer_capacity>INT_MAX/2)return 0;
 auto&r=*static_cast<ReplayState*>(p);const int Nnew=offer_capacity*2;
 if(!r.native_forward_schedule||r.failed||r.finalized||quote_capacity<r.n||Nnew<r.N||r.joint_entry_live||r.advanced.enabled()||r.range05.enabled()||r.range05full.enabled()||r.e07.enabled()||r.e07policy.enabled()||r.rt.p)return 0;
 if(r.off7[r.N]||r.off9[r.N]||r.offE[r.N]||r.cap31_cond||r.cap31_mode)return 0;
 if(quotes!=r.q&&std::memcmp(quotes,r.q,size_t(r.next)*sizeof(Q)))return 0;
 if(r.sp43.advice&&(!advice||!states||!groups||!legacy))return 0;
 if(r.loss_specialist.advice&&(!loss_advice||!loss_states||!loss_groups||!loss_legacy||(r.loss_masked&&(!loss_valid||!loss_fit))))return 0;
 try{
  const int oldN=r.N;const size_t k=offer_capacity;
  auto grow_sp=[&](hg43::Specialist&s,const float*a,const int8_t*st,const int8_t*g,const int8_t*l){if(!s.advice)return;s.records.resize(k);s.trace.resize(k*12);s.advice=a;s.original_state=st;s.group=g;s.legacy=l;};
  if(Nnew>oldN){
   r.receipt.resize(size_t(Nnew)*COLS);for(int i=oldN;i<Nnew;++i)std::fill_n(r.receipt.data()+size_t(i)*COLS+1,4,-1);
   r.dl41.by_id.resize(Nnew,-1);r.loss_book.grow_forward(Nnew);r.dl41_views.resize(k*hg41::View{}.size());r.loss_views.resize(k*hg41::View{}.size());r.dl41_authority.resize(k*3,-1);
   r.sense42_features.resize(k*180);r.sense42_clocks.resize(k*80);if(r.sp43.advice)r.top43.resize(k*84);
   r.learning().grow_forward(k);if(r.routes.enabled())r.routes.grow_forward(k);
   r.cap31_chosen.resize(k,-1);r.cap31_trace.resize(k*12);if(r.joint_entry_consumer)r.joint_entry_journal.resize(k,{-1,-1,-1,-1,-1,-1,-1,-1});
   r.native_dynamic_fills.resize(Nnew,quote_capacity);r.native_dynamic_sides.resize(Nnew);for(int i=0;i<Nnew;i++)r.native_dynamic_sides[i]=i%2;r.native_empty_offsets.resize(size_t(Nnew)+1,0);
   r.side=r.native_dynamic_sides.data();r.off7=r.off9=r.offE=r.native_empty_offsets.data();r.N=Nnew;
  }
  grow_sp(r.sp43,advice,states,groups,legacy);grow_sp(r.dual_on_loss,advice,states,groups,legacy);
  grow_sp(r.loss_specialist,loss_advice,loss_states,loss_groups,loss_legacy);grow_sp(r.loss_on_dual,loss_advice,loss_states,loss_groups,loss_legacy);
  if(r.loss_masked){r.loss_available=loss_valid;r.loss_fit_end=loss_fit;}
  std::fill(r.native_dynamic_fills.begin()+r.cursor,r.native_dynamic_fills.end(),quote_capacity);r.f=r.native_dynamic_fills.data();r.q=quotes;r.trail.quotes=quotes;r.n=r.real_n=quote_capacity;return 1;
 }catch(const std::exception&e){r.failed=true;fprintf(stderr,"forward growth: %s\n",e.what());return 0;}
}
extern "C" int hg3_native_forward_seal(void*p){std::lock_guard<std::mutex> lk(event_mutex);if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.native_forward_schedule||r.failed||r.finalized||r.next<2)return 0;r.n=r.real_n=r.next;std::fill(r.native_dynamic_fills.begin()+r.cursor,r.native_dynamic_fills.end(),r.n);return 1;}
extern "C" int hg3_native_forward_count(void*p){if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);return r.native_forward_schedule?r.cursor/2:-1;}
extern "C" int hg3_native_forward_fill(void*p,int k){if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);return r.native_forward_schedule&&k>=0&&k<r.N/2&&r.f[2*k]<r.n?r.f[2*k]:-1;}
extern "C" int hg3_joint_entry_bind(void*p,ReplayState::JointEntryConsumer cb,int authority){
 if(!p||!cb||authority<0||authority>2)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||!r.learning().enabled()||!r.entry_peers||r.joint_entry_consumer)return 0;
 // Mode 2 is isolated historical research, never the ordinary driver.
 if(authority==2){
  if(r.cap31_cond||!r.cap31_old||!r.learning().aovl().native_offer_enabled()||r.N%2)return 0;
  if(!r.native_forward_schedule)for(int i=0;i<r.N;i+=2)if(r.f[i]<r.start_j||r.f[i]>=r.n||r.f[i]!=r.f[i+1]||r.side[i]!=0||r.side[i+1]!=1||(i&&r.f[i]<=r.f[i-2]))return 0;
 }
 r.joint_full_offer_research=authority==2;
 r.joint_entry_consumer=cb;r.joint_entry_authority=authority!=0;r.joint_entry_journal.assign(r.N/2,{-1,-1,-1,-1,-1,-1,-1,-1});return 1;
}
extern "C" int hg3_joint_entry_coverage(void*p,int64_t*out,int n){
 if(!p||!out||n!=5)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(!r.joint_entry_consumer||!r.learning().aovl().native_offer_enabled())return 0;
 std::copy(r.joint_offer_coverage.begin(),r.joint_offer_coverage.end(),out);return 1;
}
extern "C" int hg3_joint_entry_gap_count(void*p){return p?int(static_cast<ReplayState*>(p)->joint_offer_gaps.size()):-1;}
extern "C" int hg3_joint_entry_gap_read(void*p,int64_t*out,int n){
 if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(n!=int(r.joint_offer_gaps.size()))return 0;
 for(int i=0;i<n;++i)std::copy(r.joint_offer_gaps[i].begin(),r.joint_offer_gaps[i].end(),out+2LL*i);return 1;
}
extern "C" int hg3_joint_entry_context(void*p,int k,int64_t d,float*geo,int64_t*clock){
 if(!p||!geo||!clock)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(!r.joint_entry_live||r.joint_entry_k!=k||r.joint_entry_d!=d)return 0;
 const auto&c=r.learning().entry_context(k,d);std::copy(c.context.g.begin(),c.context.g.end(),geo);std::copy(c.clocks.begin(),c.clocks.end(),clock);return 1;
}
extern "C" int hg3_joint_entry_read(void*p,int64_t*out,int n){
 if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.joint_entry_consumer||n!=int(r.joint_entry_journal.size()))return 0;
 for(int k=0;k<n;k++)std::copy(r.joint_entry_journal[k].begin(),r.joint_entry_journal[k].end(),out+8LL*k);return 1;
}
extern "C" int ml_specialist_read(void*p,double*t,int n){if(!p||!t)return 0;auto&r=*static_cast<ReplayState*>(p);if(n!=r.N/2||!r.loss_specialist.advice)return 0;std::copy(r.loss_specialist.trace.begin(),r.loss_specialist.trace.end(),t);return 1;}

// Native per-recipient learned peer state. No selected-side rewrite, no new
// R99/R61 fit or authority. The new learning component is part of ReplayState.
extern "C" int hg3_enable(void*p){
 if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||!r.dl41.enabled||!r.loss_book.enabled||!r.sense42->sensor.enabled||r.learning().enabled())return 0;
 r.learning().init(r.N/2,r.current_packet_only);return 1;
}
extern "C" int64_t hg3_decisions(void*p){return p?static_cast<ReplayState*>(p)->learning().decisions():-1;}
extern "C" int hg3_read_pair(void*p,int edge,int ts,int rs,int th,int rh,double*out,int n){
 if(!p||!out||edge<0||edge>=6||ts<0||ts>1||rs<0||rs>1||th<0||th>2||rh<0||rh>2||n!=55)return 0;
 auto&f=static_cast<ReplayState*>(p)->learning();if(!f.enabled())return 0;
 const auto&m=f.pathway(edge).at(ts,rs,th,rh);int i=0;
 for(double v:{m.weight,m.teacher_sum,m.receiver_sum,m.teacher_sq,m.receiver_sq,m.cross,
 m.teacher_total,m.receiver_total,double(m.count),double(m.latest)})out[i++]=v;
 for(double v:m.signs)out[i++]=v;for(double v:m.unique)out[i++]=v;
 for(double v:m.latency_weight)out[i++]=v;for(double v:m.latency_teacher)out[i++]=v;
 for(double v:m.latency_receiver)out[i++]=v;for(double v:m.latency_cross)out[i++]=v;
 for(double v:m.persistence_teacher)out[i++]=v;for(double v:m.persistence_receiver)out[i++]=v;
 return i==n;
}
extern "C" int hg3_read_calibration(void*p,int edge,int origin,int ts,int rs,int th,int rh,double*out,int n){
 if(!p||!out||edge<0||edge>=6||origin<0||origin>=3||ts<0||ts>1||rs<0||rs>1||th<0||th>2||rh<0||rh>2||n!=9)return 0;
 auto&f=static_cast<ReplayState*>(p)->learning();if(!f.enabled())return 0;
 const auto&m=f.pathway(edge).transfer(origin,ts,rs,th,rh);
 const double a[]={m.weight,m.sum_forecast,m.sum_outcome,m.forecast_sq,m.outcome_sq,m.cross,m.squared_error,double(m.count),double(m.latest)};
 std::copy(a,a+9,out);return 1;
}
extern "C" int hg3_read_publication(void*p,int recipient,int origin,int side,int horizon,double*out,int n){
 if(!p||!out||recipient<0||recipient>=3||origin<0||origin>=3||side<0||side>1||horizon<0||horizon>2||n!=4)return 0;
 auto&f=static_cast<ReplayState*>(p)->learning();if(!f.enabled())return 0;
 const auto&a=f.learner(recipient).published[origin][side][horizon];
 out[0]=a.w;out[1]=a.sum;out[2]=a.square;out[3]=a.latest;return 1;
}
extern "C" int hg3_read_windows(void*p,int edge,int64_t*out,int n){
 if(!p||!out||edge<0||edge>=6||n!=68)return 0;
 auto&f=static_cast<ReplayState*>(p)->learning();if(!f.enabled())return 0;
 int i=0;for(const auto&w:f.pathway(edge).window_count)for(auto v:w)out[i++]=v;return i==n;
}

// Bind the source-exact, causal route publications at the same account frontier.
// The original score, capacity, specialist, protection and lifecycle authority is unchanged.
extern "C" int hg3_routes_enable(void*p,const hgroute3::Frame*frames,int n){
 if(!p||!frames||n<=0)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||!r.learning().enabled()||r.routes.enabled()||n!=r.N/2)return 0;
 for(int k=0;k<n;k++)if(frames[k].fill!=r.f[2*k])return 0;
 r.route_frames=frames;r.routes.init(n);return 1;
}
extern "C" int hg3_routes_bind(void*p,hgroute3::SourceCallback provider){
 if(!p||!provider)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||!r.learning().enabled()||r.routes.enabled())return 0;
 r.route_source=provider;r.routes.init(r.N/2);return 1;
}
extern "C" int hg3_routes_publication(void*p,int k,hgroute3::Frame*out){if(!p||!out)return 0;try{auto&r=static_cast<ReplayState*>(p)->routes;if(!r.enabled())return 0;*out=r.publication(k);return 1;}catch(...){return 0;}}
extern "C" int64_t hg3_routes_decisions(void*p){return p?static_cast<ReplayState*>(p)->routes.decisions():-1;}
extern "C" int hg3_routes_read(void*p,int edge,int ts,int rs,int h,int field,double*out,int n){
 if(!p||!out||n!=8||edge<0||edge>=6||ts<0||ts>=2||rs<0||rs>=2||h<0||h>=3||field<0||field>=hgroute3::F)return 0;
 auto&r=static_cast<ReplayState*>(p)->routes;if(!r.enabled())return 0;const auto&m=r.moment(edge,ts,rs,h,field);
 const double a[]={m.w,m.x,m.y,m.xx,m.yy,m.xy,double(m.n),double(m.latest)};std::copy(a,a+8,out);return 1;
}
extern "C" int hg3_routes_counts(void*p,int64_t*out,int n){if(!p||!out||n!=9)return 0;auto&r=static_cast<ReplayState*>(p)->routes;if(!r.enabled())return 0;std::copy(r.counts().begin(),r.counts().end(),out);std::copy(r.published().begin(),r.published().end(),out+6);return 1;}

extern "C" int hg3_advanced_enable(void*p,const char*root){if(!p||!root)return 0;try{auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.learning().enabled()||!r.routes.enabled()||r.advanced.enabled())return 0;r.advanced.init(r.N/2,root);for(int j=0;j<r.start_j;j++)r.advanced.receive(j,r.q[j].t,r.q[j].b,r.q[j].a);return 1;}catch(const std::exception&e){fprintf(stderr,"advanced enable: %s\n",e.what());return 0;}}
extern "C" int hg3_advanced_read(void*p,int k,hgadvanced::Frame*out){if(!p||!out)return 0;try{*out=static_cast<ReplayState*>(p)->advanced.at(k);return 1;}catch(...){return 0;}}
extern "C" int hg3_advanced_evidence(void*p,int k,int b,int s,int h,hgadvanced::Target*out){if(!p||!out)return 0;try{*out=static_cast<ReplayState*>(p)->advanced.target(k,b,s,h);return 1;}catch(...){return 0;}}

extern "C" int hg3_family_enable(void*p,const char*path){if(!p||!path)return 0;try{auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.advanced.enabled())return 0;r.advanced.attach_families_warmed(path);return 1;}catch(const std::exception&e){fprintf(stderr,"family enable: %s\n",e.what());return 0;}}
extern "C" int hg3_family_count(void*p){if(!p)return 0;return static_cast<ReplayState*>(p)->advanced.family_count();}
extern "C" int hg3_family_width(void*p,int f){if(!p||f<0)return 0;try{return static_cast<ReplayState*>(p)->advanced.family_width(f);}catch(...){return 0;}}
extern "C" int64_t hg3_family_ordinal(void*p,int k,int f){if(!p||k<0||f<0)return -1;try{return static_cast<ReplayState*>(p)->advanced.family_ordinal(k,f);}catch(...){return -1;}}
extern "C" int hg3_family_read(void*p,int k,int f,float*out,int n){if(!p||!out||k<0||f<0||n<0)return 0;try{return static_cast<ReplayState*>(p)->advanced.family_read(k,f,out,n);}catch(...){return 0;}}
extern "C" int hg3_family_pair(void*p,int k,int f,int edge,int ts,int rs,int th,int rh,float*out,int n,hgadvanced::Target*t,hgadvanced::Target*r){if(!p||k<0||f<0||n<0)return 0;try{return static_cast<ReplayState*>(p)->advanced.family_pair(k,f,edge,ts,rs,th,rh,out,n,t,r);}catch(...){return 0;}}

extern "C" int hg3_full_training_evidence(void*p,int trade,int b,int s,int h,int64_t cutoff,int64_t*out,int n){if(!p||!out||trade<0||n!=36)return 0;try{auto&r=*static_cast<ReplayState*>(p);auto z=r.advanced.full_evidence(r.dl41,r.loss_book,trade,b,s,h,cutoff);std::copy(z.begin(),z.end(),out);return 1;}catch(...){return 0;}}
extern "C" int hg3_full_training_pair(void*p,int trade,int f,int edge,int ts,int rs,int th,int rh,int64_t cutoff,float*out,int n,hgtrain::Evidence*t,hgtrain::Evidence*r,hgtrain::PairClock*c){if(!p||!out||trade<0||f<0||n<0)return 0;try{auto&a=*static_cast<ReplayState*>(p);return a.advanced.full_pair(a.dl41,a.loss_book,trade,f,edge,ts,rs,th,rh,cutoff,out,n,t,r,c);}catch(...){return 0;}}

extern "C" int hg_stage_bind(void*p,const hgstage19::Origin*o,int n,hgstage19::Predict cb,const float*prior){try{if(!p||!o||n<=0)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||r.stage19.enabled()||!r.dl41.enabled)return 0;r.stage19.init(o,n,cb,prior);for(int j=0;j<r.start_j;j++)r.stage19.receive(j,r.q[j].t,r.q[j].b,r.q[j].a);return 1;}catch(const std::exception&e){fprintf(stderr,"V19 bind: %s\n",e.what());return 0;}}
extern "C" int hg_stage_read(void*p,int r,int k,int64_t cutoff,hgstage19::Event*out){try{return p&&out&&static_cast<ReplayState*>(p)->stage19.read(r,k,cutoff,*out);}catch(...){return 0;}}
extern "C" int hg_stage_book(void*p,int trade,int k,int b,int side,int h,int64_t cutoff,hgstage19::Event*out,hgtrain::Evidence*e){try{if(!p||!out||!e||trade<0||b<0||b>2||side<0||side>1||(b==0?h!=0:(h<1||h>2)))return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.stage19.enabled()||!hgtrain::aligned(r.dl41,r.loss_book,trade)||cutoff>r.stage19.frontier())return 0;const auto&a=r.dl41.actual.at(trade);int i=r.stage19.find(a.fill-1);hgstage19::Event v{};if(i<0||!r.stage19.read(i,k,cutoff,v))return 0;auto z=hgtrain::get(r.dl41,r.loss_book,trade,b,side,h,cutoff);if(!z[7]||v.ordinal>=z[8]||v.ordinal>=z[10])return 0;*out=v;*e=z;return 1;}catch(...){return 0;}}
extern "C" int hg_stage_pair(void*p,int trade,int k,int edge,int ts,int rs,int th,int rh,int64_t cutoff,hgstage19::Event*out,hgtrain::Evidence*t,hgtrain::Evidence*r){if(!p||!out||!t||!r||edge<0||edge>=hg3::E)return 0;auto b=hg3::edges[edge];hgstage19::Event a{},other{};hgtrain::Evidence x{},y{};if(!hg_stage_book(p,trade,k,b[0],ts,th,cutoff,&a,&x)||!hg_stage_book(p,trade,k,b[1],rs,rh,cutoff,&other,&y)||a.ordinal!=other.ordinal)return 0;*out=a;*t=x;*r=y;return 1;}

extern "C" int hg_passage_bind(void*p,const int32_t*d,int n,hgpass::Predict cb){try{if(!p||!d||n<=0)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||r.passage.enabled()||!r.dl41.enabled)return 0;r.passage.init(d,n,cb);for(int j=0;j<r.start_j;j++)r.passage.receive(j,r.q[j].t,r.q[j].b,r.q[j].a);return 1;}catch(...){return 0;}}
extern "C" int hg_passage_read(void*p,int origin,int64_t cutoff,hgpass::Event*out){try{return p&&out&&static_cast<ReplayState*>(p)->passage.read(origin,cutoff,*out);}catch(...){return 0;}}
extern "C" int hg_passage_book(void*p,int trade,int b,int side,int h,int64_t cutoff,hgpass::Event*out,hgtrain::Evidence*e){try{if(!p||!out||!e||trade<0||b<0||b>2||side<0||side>1||(b==0?h!=0:(h<1||h>2)))return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.passage.enabled()||!hgtrain::aligned(r.dl41,r.loss_book,trade)||cutoff>r.passage.frontier())return 0;auto a=r.dl41.actual.at(trade);hgpass::Event v{};if(!r.passage.read(a.fill-1,cutoff,v))return 0;auto z=hgtrain::get(r.dl41,r.loss_book,trade,b,side,h,cutoff);if(!z[7]||v.ordinal>=z[8]||v.ordinal>=z[10])return 0;*out=v;*e=z;return 1;}catch(...){return 0;}}
extern "C" int hg_passage_pair(void*p,int trade,int edge,int ts,int rs,int th,int rh,int64_t cutoff,hgpass::Event*out,hgtrain::Evidence*t,hgtrain::Evidence*r){if(!p||!out||!t||!r||edge<0||edge>=hg3::E)return 0;auto b=hg3::edges[edge];hgpass::Event a{},o{};hgtrain::Evidence x{},y{};if(!hg_passage_book(p,trade,b[0],ts,th,cutoff,&a,&x)||!hg_passage_book(p,trade,b[1],rs,rh,cutoff,&o,&y)||a.ordinal!=o.ordinal)return 0;*out=a;*t=x;*r=y;return 1;}

extern "C" int hg_policy_bind(void*p,hgstage19::Action cb){try{if(!p||!cb)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j)return 0;r.stage19.bind_action(cb);return 1;}catch(...){return 0;}}
extern "C" int hg_policy_read(void*p,int row,int k,int64_t cutoff,hgstage19::PolicyEvent*out){try{return p&&out&&static_cast<ReplayState*>(p)->stage19.read_policy(row,k,cutoff,*out);}catch(...){return 0;}}
extern "C" int hg_policy_book(void*p,int trade,int k,int b,int side,int h,int64_t cutoff,hgstage19::PolicyEvent*out,hgtrain::Evidence*e){try{if(!p||!out||!e)return 0;auto&r=*static_cast<ReplayState*>(p);hgstage19::Event original{};hgtrain::Evidence z{};if(!hg_stage_book(p,trade,k,b,side,h,cutoff,&original,&z))return 0;int i=r.stage19.find(r.dl41.actual.at(trade).fill-1);hgstage19::PolicyEvent v{};if(!r.stage19.read_policy(i,k,cutoff,v)||v.ordinal!=original.ordinal)return 0;*out=v;*e=z;return 1;}catch(...){return 0;}}
extern "C" int hg_policy_pair(void*p,int trade,int k,int edge,int ts,int rs,int th,int rh,int64_t cutoff,hgstage19::PolicyEvent*out,hgtrain::Evidence*t,hgtrain::Evidence*r){if(!p||!out||!t||!r||edge<0||edge>=hg3::E)return 0;auto b=hg3::edges[edge];hgstage19::PolicyEvent a{},o{};hgtrain::Evidence x{},y{};if(!hg_policy_book(p,trade,k,b[0],ts,th,cutoff,&a,&x)||!hg_policy_book(p,trade,k,b[1],rs,rh,cutoff,&o,&y)||a.ordinal!=o.ordinal)return 0;*out=a;*t=x;*r=y;return 1;}

extern "C" int hg_struct_bind(void*p,const int32_t*d,int n,hgstruct::Predict cb){try{if(!p||!d||n<=0)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||r.structural.enabled()||!r.dl41.enabled)return 0;r.structural.init(d,n,cb);for(int j=0;j<r.start_j;j++)r.structural.receive(j,r.q[j].t,r.q[j].b,r.q[j].a);return 1;}catch(...){return 0;}}
extern "C" int hg_struct_read(void*p,int origin,int64_t cutoff,hgstruct::Frame*out){try{return p&&out&&static_cast<ReplayState*>(p)->structural.read(origin,cutoff,*out);}catch(...){return 0;}}
extern "C" int hg_struct_book(void*p,int trade,int b,int side,int h,int64_t cutoff,hgstruct::Frame*out,hgtrain::Evidence*e){try{if(!p||!out||!e||trade<0||b<0||b>2||side<0||side>1||(b==0?h!=0:(h<1||h>2)))return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.structural.enabled()||!hgtrain::aligned(r.dl41,r.loss_book,trade)||cutoff>r.structural.frontier())return 0;auto a=r.dl41.actual.at(trade);hgstruct::Frame v{};if(!r.structural.read(a.fill-1,cutoff,v))return 0;auto z=hgtrain::get(r.dl41,r.loss_book,trade,b,side,h,cutoff);if(!z[7]||v.ordinal>=z[8]||v.ordinal>=z[10])return 0;*out=v;*e=z;return 1;}catch(...){return 0;}}
extern "C" int hg_struct_pair(void*p,int trade,int edge,int ts,int rs,int th,int rh,int64_t cutoff,hgstruct::Frame*out,hgtrain::Evidence*t,hgtrain::Evidence*r){if(!p||!out||!t||!r||edge<0||edge>=hg3::E)return 0;auto b=hg3::edges[edge];hgstruct::Frame a{},o{};hgtrain::Evidence x{},y{};if(!hg_struct_book(p,trade,b[0],ts,th,cutoff,&a,&x)||!hg_struct_book(p,trade,b[1],rs,rh,cutoff,&o,&y)||a.ordinal!=o.ordinal)return 0;*out=a;*t=x;*r=y;return 1;}

extern "C" int hg_early_bind(void*p,const int32_t*d,int n){try{if(!p||!d||n<=0)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||r.early.enabled()||!r.dl41.enabled)return 0;r.early.init(d,n);for(int j=0;j<r.start_j;j++)r.early.receive(j,r.q[j].t,r.q[j].b,r.q[j].a);return 1;}catch(...){return 0;}}
extern "C" int hg_early_read(void*p,int origin,int64_t cutoff,hgearly::Frame*out){try{return p&&out&&static_cast<ReplayState*>(p)->early.read(origin,cutoff,*out);}catch(...){return 0;}}
extern "C" int hg_early_event_count(void*p,int64_t cutoff){try{return p?static_cast<ReplayState*>(p)->early.event_count(cutoff):0;}catch(...){return 0;}}
extern "C" int hg_early_event_read(void*p,int row,int64_t cutoff,hgearly::Event*out){try{return p&&out&&static_cast<ReplayState*>(p)->early.read_event(row,cutoff,*out);}catch(...){return 0;}}
extern "C" int hg_early_book(void*p,int trade,int b,int side,int h,int64_t cutoff,hgearly::Frame*out,hgtrain::Evidence*e){try{if(!p||!out||!e||trade<0||b<0||b>2||side<0||side>1||(b==0?h!=0:(h<1||h>2)))return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.early.enabled()||!hgtrain::aligned(r.dl41,r.loss_book,trade)||cutoff>r.early.frontier())return 0;auto a=r.dl41.actual.at(trade);hgearly::Frame v{};if(!r.early.read(a.fill-1,cutoff,v))return 0;auto z=hgtrain::get(r.dl41,r.loss_book,trade,b,side,h,cutoff);if(!z[7]||v.ordinal>=z[8]||v.ordinal>=z[10])return 0;*out=v;*e=z;return 1;}catch(...){return 0;}}
extern "C" int hg_early_pair(void*p,int trade,int edge,int ts,int rs,int th,int rh,int64_t cutoff,hgearly::Frame*out,hgtrain::Evidence*t,hgtrain::Evidence*r){if(!p||!out||!t||!r||edge<0||edge>=hg3::E)return 0;auto b=hg3::edges[edge];hgearly::Frame a{},o{};hgtrain::Evidence x{},y{};if(!hg_early_book(p,trade,b[0],ts,th,cutoff,&a,&x)||!hg_early_book(p,trade,b[1],rs,rh,cutoff,&o,&y)||a.ordinal!=o.ordinal)return 0;*out=a;*t=x;*r=y;return 1;}

extern "C" int hg_received_lifecycle_bind(void*p,hgreceived::Callback cb){try{if(!p||!cb)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.dl41.enabled||r.received_lifecycle.enabled())return 0;r.received_lifecycle.bind(cb);return 1;}catch(...){return 0;}}
extern "C" int hg_received_lifecycle_count(void*p){return p?static_cast<ReplayState*>(p)->received_lifecycle.size():-1;}
extern "C" int hg_received_lifecycle_read(void*p,int idx,int64_t cutoff,int64_t*out){try{if(!p||!out)return 0;return static_cast<ReplayState*>(p)->received_lifecycle.read(idx,cutoff,out);}catch(...){return 0;}}
extern "C" int hg_received_lifecycle_book(void*p,int idx,int b,int h,int64_t cutoff,int64_t*out){try{if(!p||!out||b<0||b>2||(b==0?h!=0:(h<1||h>2)))return 0;auto&r=*static_cast<ReplayState*>(p);int64_t e[5];if(!r.received_lifecycle.read(idx,cutoff,e)||!hgtrain::aligned(r.dl41,r.loss_book,e[0]))return 0;auto z=hgtrain::get(r.dl41,r.loss_book,e[0],b,e[2],h,cutoff);if(!z[7]||e[3]>=z[8]||e[3]>=z[10])return 0;std::copy(z.begin(),z.end(),out);return 1;}catch(...){return 0;}}
extern "C" int hg_received_lifecycle_pair(void*p,int idx,int edge,int rs,int th,int rh,int64_t cutoff,int64_t*t,int64_t*u){try{if(!p||!t||!u||edge<0||edge>=hg3::E||rs<0||rs>1)return 0;auto&r=*static_cast<ReplayState*>(p);auto b=hg3::edges[edge];int64_t e[5];if(!r.received_lifecycle.read(idx,cutoff,e)||!hgtrain::aligned(r.dl41,r.loss_book,e[0])||!hg_received_lifecycle_book(p,idx,b[0],th,cutoff,t)||(b[1]==0?rh!=0:(rh<1||rh>2)))return 0;auto z=hgtrain::get(r.dl41,r.loss_book,e[0],b[1],rs,rh,cutoff);if(!z[7]||e[3]>=z[8]||e[3]>=z[10])return 0;std::copy(z.begin(),z.end(),u);return 1;}catch(...){return 0;}}

extern "C" int hg_v5_parent_book(void*p,int trade,int book,int side,int horizon,int64_t cutoff,int64_t*out){try{if(!p||!out||trade<0)return 0;auto&r=*static_cast<ReplayState*>(p);auto z=hgtrain::get(r.dl41,r.loss_book,trade,book,side,horizon,cutoff);if(!z[7])return 0;std::copy(z.begin(),z.end(),out);return 1;}catch(...){return 0;}}

// Source-native AOVL inputs consumed by the existing reciprocal framework.
extern "C" int hg_aovl_bind(void*p,hgaovl::HistFn h,hgaovl::OracleFn o,hgaovl::GradeFn g,hgaovl::R1Fn r,hgaovl::R1LabelFn l){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||!a.learning().enabled())return 0;a.learning().aovl().bind(a.N/2,h,o,g,r,l);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_count(void*p){return p?static_cast<ReplayState*>(p)->learning().aovl().count():-1;}
extern "C" int hg_aovl_lane_count(void*p,int r,int rs,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_count(r,rs,t,ts):-1;}catch(...){return -1;}}
extern "C" int hg_aovl_lane_read(void*p,int r,int rs,int t,int ts,int i,int64_t cutoff,int64_t*out,double*h,double*path,float*r1){try{return p&&i>=0&&static_cast<ReplayState*>(p)->learning().aovl_read(r,rs,t,ts,i,cutoff,out,h,path,r1);}catch(...){return 0;}}
extern "C" int hg_aovl_record(void*p,int i,int64_t cutoff,int64_t*out,double*path,int64_t*meta,double*grade,float*label,int32_t*rmeta){try{if(!p||i<0||!out||!path||!meta||!grade||!label||!rmeta)return 0;auto&a=*static_cast<ReplayState*>(p);if(cutoff>=a.next)return 0;const auto z=a.finalized?a.learning().aovl().report_record(i):a.learning().aovl().record(i);if(z.grade_ready<0||z.grade_ready>=cutoff)return 0;int64_t v[]={z.id,z.fill,z.decision,z.actual_ready,z.path_ready,z.grade_ready,z.actual_side,z.units,z.actual_cash,z.raw_valid,z.r1_label_ready,z.r1_valid};std::copy(v,v+12,out);std::copy(z.path.begin(),z.path.end(),path);std::copy(z.meta.begin(),z.meta.end(),meta);std::copy(z.grade.begin(),z.grade.end(),grade);if(z.r1_label_ready>=0&&z.r1_label_ready<cutoff){std::copy(z.r1_label.begin(),z.r1_label.end(),label);std::copy(z.r1_meta.begin(),z.r1_meta.end(),rmeta);}return 1;}catch(...){return 0;}}

extern "C" int hg_aovl_decision_read(void*p,int r,int s,int i,int64_t cutoff,int64_t*out,double*h,float*r1){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_decision_read(r,s,i,cutoff,out,h,r1);}catch(...){return 0;}}

extern "C" int hg_aovl_r2_bind(void*p,hgaovl::R1Fn f){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j)return 0;auto&c=a.learning().aovl();c.bind_r2(f);for(int j=0;j<a.start_j;j++)c.observe_probes(a.q,j);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_r2_read(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().r2_read(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r2_probe_count(void*p){return p?static_cast<ReplayState*>(p)->learning().aovl().probe_count():-1;}
extern "C" int hg_aovl_r2_probe_read(void*p,int k,int64_t c,int64_t*m,float*x,float*y,int32_t*meta){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().probe_read(k,c,m,x,y,meta);}catch(...){return 0;}}

extern "C" int hg_aovl_r34_bind(void*p,hgaovl::R1Fn f,hgaovl::R3Fn r,hgaovl::ExecFn e,hgaovl::MemFn m){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j)return 0;auto&c=a.learning().aovl();c.bind_r2(f);c.bind_r3(r,e,m);for(int j=0;j<a.start_j;j++)c.observe_probes(a.q,j);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_r34_read(void*p,int k,int64_t c,float*x,float*y){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().extended_read(k,c,x,y);}catch(...){return 0;}}
extern "C" int hg_aovl_r3_exec(void*p,int k,int64_t c,float*x,int32_t*e){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().exec_read(k,c,x,e);}catch(...){return 0;}}
extern "C" int hg_aovl_r34_probe(void*p,int k,int64_t c,float*x,float*y,float*z,int32_t*e){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().probe_extended(k,c,x,y,z,e);}catch(...){return 0;}}

extern "C" int hg_aovl_r34_decision(void*p,int r,int s,int i,int64_t c,float*x,float*y,int32_t*a){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r34_decision(r,s,i,c,x,y,a);}catch(...){return 0;}}
extern "C" int hg_aovl_r34_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x,float*y,int32_t*a,float*z,int32_t*e){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r34_lane(r,s,t,ts,i,c,x,y,a,z,e);}catch(...){return 0;}}
extern "C" int hg_aovl_r34_probe_action(void*p,int k,int64_t c,int32_t*a){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().probe_action(k,c,a);}catch(...){return 0;}}

extern "C" int hg_aovl_r5_bind(void*p,hgaovl::R5Fn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_r5(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_r5_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r5_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r5_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().r5_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5b_bind(void*p,hgaovl::R5Fn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_r5b(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_r5b_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r5b_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5b_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r5b_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5b_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().r5b_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5cde_bind(void*p,hgaovl::R5CDEFn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_r5cde(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_r5cde_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r5cde_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5cde_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_r5cde_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_r5cde_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().r5cde_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v4_bind(void*p,hgaovl::V4Fn a,hgaovl::V4PathFn path){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v4(a,path);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v4_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v4_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v4_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v4_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v4_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v4_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v5_bind(void*p,hgaovl::V5Fn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v5(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v5_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v5_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v5_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v5_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v5_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v5_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v4_lane_path(void*p,int r,int s,int t,int ts,int i,int which,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v4_lane_path(r,s,t,ts,i,which,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v4_probe_path(void*p,int k,int which,int64_t c,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v4_probe_path(k,which,c,x);}catch(...){return 0;}}


extern "C" int hg_aovl_transition_bind(void*p,hgaovl::TransitionFn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_transition(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_transition_decision(void*p,int r,int s,int i,int k,int64_t c,int64_t*m,double*x,int32_t*y){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_transition_decision(r,s,i,k,c,m,x,y);}catch(...){return 0;}}
extern "C" int hg_aovl_transition_lane(void*p,int r,int s,int t,int ts,int i,int k,int64_t c,int64_t*m,double*x,int32_t*y){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_transition_lane(r,s,t,ts,i,k,c,m,x,y);}catch(...){return 0;}}
extern "C" int hg_aovl_transition_probe(void*p,int i,int k,int64_t c,int64_t*m,double*x,int32_t*y){try{return p&&i>=0&&static_cast<ReplayState*>(p)->learning().aovl().transition_probe(i,k,c,m,x,y);}catch(...){return 0;}}

extern "C" int hg_aovl_local_bind(void*p,hgaovl::LocalFn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_local(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_local_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_local_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_local_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_local_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_local_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().local_probe(k,c,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v6_bind(void*p,hgaovl::V6Fn a,double threshold){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v6(a,threshold);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v6_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v6_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v6_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v6_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v6_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v6_probe(k,c,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v6_final_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v6_final_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v6_final_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v6_final_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v6_final_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v6_final_probe(k,c,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v7_bind(void*p,hgaovl::V7Fn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v7(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v7_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v7_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v7_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v7_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v7_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v7_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v7_final_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v7_final_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v7_final_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v7_final_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v7_final_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v7_final_probe(k,c,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v8_bind(void*p,hgaovl::V8Fn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v8(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v8_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v8_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v8_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v8_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_final_decision(void*p,int r,int s,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v8_final_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_final_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,float*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v8_final_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_final_probe(void*p,int k,int64_t c,float*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v8_final_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_stress_decision(void*p,int r,int s,int i,int64_t c,int64_t*m,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v8_stress_decision(r,s,i,c,m,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_stress_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int64_t*m,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v8_stress_lane(r,s,t,ts,i,c,m,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v8_stress_probe(void*p,int k,int64_t c,int64_t*m,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v8_stress_probe(k,c,m,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v9_bind(void*p,hgaovl::V9StaticFn a,hgaovl::V9PolicyFn b){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v9(a,b);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v9_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v9_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v9_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v9_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_final_decision(void*p,int r,int s,int i,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v9_final_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_final_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v9_final_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_final_probe(void*p,int k,int64_t c,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v9_final_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_path_decision(void*p,int r,int s,int i,int64_t c,int64_t*ready,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v9_path_decision(r,s,i,c,ready,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_path_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int64_t*ready,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v9_path_lane(r,s,t,ts,i,c,ready,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v9_path_probe(void*p,int k,int64_t c,int64_t*ready,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v9_path_probe(k,c,ready,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_bind(void*p,hgaovl::V10StaticFn a,hgaovl::V10PolicyFn b){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v10(a,b);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v10_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v10_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v10_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v10_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_final_decision(void*p,int r,int s,int i,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v10_final_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_final_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v10_final_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_final_probe(void*p,int k,int64_t c,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v10_final_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_event_bind(void*p,hgaovl::V11EventFn a,hgaovl::V11UnionFn b){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v11_event(a,b);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v11_event_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_event_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v11_event_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*y,int32_t*o,int32_t*f){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_event_read(r,s,t,ts,k,c,m,x,y,o,f);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_event_native_probe(void*p,int k,int64_t c,int64_t*m,float*x,int32_t*o,int32_t*f){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().event_native_probe(k,c,m,x,o,f);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_bind(void*p,hgaovl::V11StaticFn a,hgaovl::V11PolicyFn b){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v11(a,b);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v11_event_frame_decision(void*p,int r,int s,int i,int64_t c,int64_t*m,float*x,int32_t*o,int32_t*f){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_event_frame_decision(r,s,i,c,m,x,o,f);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_event_frame_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int64_t*m,float*x,int32_t*o,int32_t*f){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_event_frame_lane(r,s,t,ts,i,c,m,x,o,f);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_decision(void*p,int r,int s,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v11_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v11_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_probe(void*p,int k,int64_t c,double*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v11_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_final_decision(void*p,int r,int s,int i,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v11_final_decision(r,s,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_final_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v11_final_lane(r,s,t,ts,i,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v11_final_probe(void*p,int k,int64_t c,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v11_final_probe(k,c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_path_decision(void*p,int r,int s,int i,int64_t c,int64_t*ready,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v10_path_decision(r,s,i,c,ready,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_path_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int64_t*ready,int32_t*x){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v10_path_lane(r,s,t,ts,i,c,ready,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v10_path_probe(void*p,int k,int64_t c,int64_t*ready,int32_t*x){try{return p&&k>=0&&static_cast<ReplayState*>(p)->learning().aovl().v10_path_probe(k,c,ready,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v12_bind(void*p,hgaovl12::StaticFn a,hgaovl12::PolicyFn b,hgaovl12::TeachFn c){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v12(a,b,c);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v12_event(void*p,int r,int s,int t,int ts,int i,int64_t c,int64_t*m,double*x,int32_t*f,int32_t*y){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[6];double z[131];int32_t b[2],o[14],l[14];if(!v.learning().aovl_event_read(r,s,t,ts,i,c,a,z,b,o,l))return 0;return v.learning().aovl().v12_read(int(a[0]),c,m,x,f,y);}catch(...){return 0;}}
extern "C" int hg_aovl_v12_probe(void*p,int i,int64_t c,int64_t*m,double*x,int32_t*f,int32_t*y){try{if(!p||i<0)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[3];float z[64];int32_t o[14],l[14];if(!v.learning().aovl().event_native_probe(i,c,a,z,o,l))return 0;return v.learning().aovl().v12_read(int(a[0]),c,m,x,f,y);}catch(...){return 0;}}
extern "C" int hg_aovl_v12_decision(void*p,int r,int s,int i,int64_t c,int64_t*m,double*x,int32_t*f,int32_t*y){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[3];float z[64];int32_t o[14],l[14];if(!v.learning().aovl_event_frame_decision(r,s,i,c,a,z,o,l)||!a[2])return 0;return v.learning().aovl().v12_read(int(a[0]),c,m,x,f,y);}catch(...){return 0;}}
extern "C" int hg_aovl_v12_lane(void*p,int r,int s,int t,int ts,int i,int64_t c,int64_t*m,double*x,int32_t*f,int32_t*y){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[3];float z[64];int32_t o[14],l[14];if(!v.learning().aovl_event_frame_lane(r,s,t,ts,i,c,a,z,o,l)||!a[2])return 0;return v.learning().aovl().v12_read(int(a[0]),c,m,x,f,y);}catch(...){return 0;}}

extern "C" int hg_aovl_v12_event_targets(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{int64_t m[5];double a[631];int32_t f[28],y[15];if(!hg_aovl_v12_event(p,r,s,t,ts,i,c,m,a,f,y))return 0;return static_cast<ReplayState*>(p)->learning().aovl().v12_targets(int(m[0]),c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v12_probe_targets(void*p,int i,int64_t c,double*x){try{int64_t m[5];double a[631];int32_t f[28],y[15];if(!hg_aovl_v12_probe(p,i,c,m,a,f,y))return 0;return static_cast<ReplayState*>(p)->learning().aovl().v12_targets(int(m[0]),c,x);}catch(...){return 0;}}
extern "C" int hg_aovl_v12_lane_targets(void*p,int r,int s,int t,int ts,int i,int64_t c,double*x){try{int64_t m[5];double a[631];int32_t f[28],y[15];if(!hg_aovl_v12_lane(p,r,s,t,ts,i,c,m,a,f,y))return 0;return static_cast<ReplayState*>(p)->learning().aovl().v12_targets(int(m[0]),c,x);}catch(...){return 0;}}

extern "C" int hg_aovl_v13_bind(void*p,hgaovl13::StaticFn a,hgaovl13::PolicyFn b,hgaovl13::TeachFn c){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v13(a,b,c);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v13_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v13_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v13_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,int32_t*y,int32_t*n,double*tg){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v13_read(r,s,t,ts,k,c,m,x,o,y,n,tg);}catch(...){return 0;}}
extern "C" int hg_aovl_v14_bind(void*p,hgaovl14::StaticFn a,hgaovl14::PolicyFn b,hgaovl14::TeachFn c){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v14(a,b,c);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v14_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v14_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v14_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,int32_t*y,int32_t*n,double*tg){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v14_read(r,s,t,ts,k,c,m,x,o,y,n,tg);}catch(...){return 0;}}
extern "C" int hg_aovl_v15_bind(void*p,hgaovl15::StaticFn a,hgaovl15::PolicyFn b,hgaovl15::TeachFn c){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v15(a,b,c);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v15_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v15_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v15_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,int32_t*y,int32_t*n,double*tg){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v15_read(r,s,t,ts,k,c,m,x,o,y,n,tg);}catch(...){return 0;}}
extern "C" int hg_aovl_v16_bind(void*p,hgaovl16::OfferFn a,hgaovl16::StaticFn b,hgaovl16::PolicyFn c,hgaovl16::TeachFn d){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v16(a,b,c,d);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v16_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v16_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v16_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,int32_t*y,int32_t*n,double*tg){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v16_read(r,s,t,ts,k,c,m,x,o,y,n,tg);}catch(...){return 0;}}
extern "C" int hg_aovl_v17_bind(void*p,hgaovl17::StaticFn a,hgaovl17::PolicyFn b,hgaovl17::TeachFn c){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v17(a,b,c);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v17_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v17_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v17_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,int32_t*y,int32_t*n,double*tg){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v17_read(r,s,t,ts,k,c,m,x,o,y,n,tg);}catch(...){return 0;}}
extern "C" int hg_aovl_v18_bind(void*p,hgaovl18::FrameFn a,hgaovl18::TeachFn b){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v18(a,b);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v18_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v18_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v18_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,float*y,int32_t*n,int32_t*tg){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v18_read(r,s,t,ts,k,c,m,x,o,y,n,tg);}catch(...){return 0;}}
extern "C" int hg_aovl_v19_bind(void*p,hgaovl19::FrameFn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v19(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v19_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v19_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v19_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,float*pr,int32_t*y,int32_t*n){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v19_read(r,s,t,ts,k,c,m,x,o,pr,y,n);}catch(...){return 0;}}
extern "C" int hg_aovl_v20_bind(void*p,hgaovl20::FrameFn a){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v20(a);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v20_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v20_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v20_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,float*pr,float*y,int32_t*n){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v20_read(r,s,t,ts,k,c,m,x,o,pr,y,n);}catch(...){return 0;}}
extern "C" int hg_aovl_v21_bind(void*p,hgaovl21::FrameFn a,hgaovl21::TargetFn b){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j)return 0;v.learning().aovl().bind_v21(a,b);return 1;}catch(...){return 0;}}
extern "C" int hg_aovl_v21_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_v21_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_v21_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,double*x,int32_t*o,float*pr,float*y,int32_t*n){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_v21_read(r,s,t,ts,k,c,m,x,o,pr,y,n);}catch(...){return 0;}}

#ifdef HGAOVL_RESEARCH_SOURCE_REPLAY
extern "C" int hg_aovl_v6_enable_source_state_replay(void*p){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);if(v.next!=v.start_j||v.mode!=0)return 0;v.learning().aovl().enable_v6_source_state_replay();return 1;}catch(...){return 0;}}
#endif

extern "C" int hg_aovl_observed_count(void*p,int r,int s,int t,int ts){try{return p?static_cast<ReplayState*>(p)->learning().aovl_observed_count(r,s,t,ts):0;}catch(...){return 0;}}
extern "C" int hg_aovl_observed_read(void*p,int r,int s,int t,int ts,int k,int64_t c,int64_t*m,float*x,float*raw,float*y,int32_t*cols){try{return p&&static_cast<ReplayState*>(p)->learning().aovl_observed_read(r,s,t,ts,k,c,m,x,raw,y,cols);}catch(...){return 0;}}

extern "C" int hg_aovl_r99_evidence(void*p,int r,int rs,int t,int ts,int k,int64_t c,int64_t*m,float*x,float*y,float*peer){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);return v.learning().aovl_r99_evidence(v.q,r,rs,t,ts,k,c,m,x,y,peer);}catch(...){return 0;}}
extern "C" int hg_aovl_r61_evidence(void*p,int r,int rs,int t,int ts,int k,int64_t c,int64_t*m,float*x,int32_t*worst){try{if(!p)return 0;auto&v=*static_cast<ReplayState*>(p);return v.learning().aovl_r61_evidence(v.q,r,rs,t,ts,k,c,m,x,worst);}catch(...){return 0;}}

// Additive LN evidence-only activation. The original route-gated advanced
// enable remains unchanged; this path has no route publication or authority.
extern "C" int hg3_ln_evidence_enable(void*p,const char*root){if(!p||!root)return 0;try{auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.learning().enabled()||r.advanced.enabled())return 0;r.advanced.init(r.N/2,root);for(int j=0;j<r.start_j;j++)r.advanced.receive(j,r.q[j].t,r.q[j].b,r.q[j].a);return 1;}catch(const std::exception&e){fprintf(stderr,"LN evidence enable: %s\n",e.what());return 0;}}
extern "C" int hg3_ln_source_frame(void*p,int k,int64_t c,int64_t*m,float*x,double*pred){try{if(!p||!m||!x||!pred||k<0)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.advanced.enabled()||c<0||c>r.advanced.received())return 0;const auto&f=r.advanced.at(k);if(f.ordinal<0||f.decision<0||f.decision>c||f.ordinal>f.decision||f.time>f.decision_time)return 0;m[0]=f.ordinal;m[1]=f.time;m[2]=f.decision;m[3]=f.decision_time;std::copy_n(f.ln15,320,x);std::copy_n(f.ln16,416,x+320);std::copy_n(f.ln04,360,x+736);std::copy_n(f.ln12,112,x+1096);std::copy_n(f.raw15,8,pred);std::copy_n(f.raw16,8,pred+8);std::copy_n(f.raw04,3,pred+16);std::copy_n(f.raw12,3,pred+19);std::copy_n(f.fusion,4,pred+22);return 1;}catch(...){return 0;}}
extern "C" int hg3_ln_recipient_evidence(void*p,int r,int rs,int t,int ts,int i,int64_t c,int64_t*m,float*x,double*pred){try{if(!p||!m||!x||!pred||i<0)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[14];double history[300],path[24];float r1[134];if(!v.learning().aovl_read(r,rs,t,ts,i,c,a,history,path,r1))return 0;if(!hg3_ln_source_frame(p,int(a[0]/2),c,m,x,pred))return 0;std::copy_n(a,14,m+4);return 1;}catch(...){return 0;}}

// Native E07 lifecycle frames and source-qualified book endpoints. This is a
// connection-only evidence interface, not an exit request or new fitted policy.
extern "C" int hg_e07_enable(void*p,hge07::Predict cb){try{if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.dl41.enabled||!r.learning().enabled())return 0;r.e07.bind(r.N,cb,r.start_j);return 1;}catch(...){return 0;}}
extern "C" int hg_e07_count(void*p){try{return p?static_cast<ReplayState*>(p)->e07.size():0;}catch(...){return 0;}}
static void e07_export(const hge07::Frame&f,int64_t*m,float*x,float*pr){m[0]=f.ordinal;m[1]=f.fill;m[2]=f.id;m[3]=f.side;m[4]=f.month;m[5]=f.available;m[6]=f.actual;std::copy(f.x.begin(),f.x.end(),x);std::copy(f.pred.begin(),f.pred.end(),pr);}
extern "C" int hg_e07_frame(void*p,int i,int64_t c,int64_t*m,float*x,float*pr){try{if(!p||!m||!x||!pr)return 0;auto&r=*static_cast<ReplayState*>(p);auto*f=r.e07.frame(i,c);if(!f)return 0;e07_export(*f,m,x,pr);return 1;}catch(...){return 0;}}
extern "C" int hg_e07_gate(const float*z,const double*r,double eq,double margin,int risk,double*out){if(!z||!r||!out)return 0;hge07::gate(z,r,eq,margin,risk,out);return 1;}
// Endpoint 0 is the recipient's own book/side; endpoint 1 the peer source.
// The original lane enforces strict maturation of both endpoints.
extern "C" int hg_e07_lane(void*p,int r,int rs,int t,int ts,int i,int endpoint,int event,int64_t c,int64_t*m,float*x,float*pr,float*y){try{
 if(!p||!m||!x||!pr||!y||event<0||endpoint<0||endpoint>1||(endpoint==1&&t<0))return 0;
 auto&v=*static_cast<ReplayState*>(p);if(!v.e07.enabled()||c>v.e07.received())return 0;
 int64_t a[14];double hist[300],path[24];float r1[134];if(!v.learning().aovl_read(r,rs,t,ts,i,c,a,hist,path,r1))return 0;
 int id=int(a[0]),b=endpoint?t:r,s=endpoint?ts:rs;
 if(id<0||size_t(id)>=v.dl41.by_id.size()||v.dl41.by_id[id]<0)return 0;const size_t idx=v.dl41.by_id[id];const auto&act=v.dl41.actual[idx];
 if(b==0&&s!=act.side)return 0;int64_t exit=act.settle,ready=act.settle,net=act.unit_cash;
 if(b!=0){const auto&z=b==1?v.dl41.perfect[idx]:v.loss_book.virtual_at(idx);if(!z.strict_covered)return 0;exit=z.strict_exit[s];ready=z.mature;net=(b==1?1:-1)*z.strict_peak[s];}
 if(exit<0||ready<0||ready>=c)return 0;
 int count=0;for(auto k:v.e07.indices(id,s)){const auto*f=v.e07.frame(k,c);if(!f||f->ordinal>=exit)continue;if(b==0&&!f->actual)continue;if(count++!=event)continue;
  e07_export(*f,m,x,pr);std::copy_n(a,14,m+7);m[21]=b;m[22]=s;m[23]=exit;m[24]=ready;m[25]=net;m[26]=0;
  std::fill(y,y+6,std::numeric_limits<float>::quiet_NaN());
  // Exact E01/E07 label contract only for a real settled continuation;
  // peak/worst virtual paths stay separately typed, not counterfeit E07 targets.
  if(b==0){const auto*rr=v.receipt.data()+int64_t(id)*COLS;int j=f->ordinal,ff=act.fill,e=exit;int8_t side8=s;
    if(rr[14]==1&&rr[6]==0&&rr[7]==0&&j+1<=e&&v.q[j].t<rr[3]&&v.q[j+1].t-v.q[j].t<=2000&&v.q[j+1].t-v.q[ff].t<30000){double now=cash(v.q,ff,j+1,s)/100.,end=net/100.;y[0]=now-end;y[1]=std::min(now,0.)-std::min(end,0.);y[2]=end>0;y[3]=end;int off[2]={0,1};e07_tail(v.q,e+1,&ff,&side8,&e,1,off,&j,y+4);m[26]=1;}}
  return 1;
 }return 0;
 }catch(...){return 0;}}

#ifdef HGAOVL_RESEARCH_SOURCE_REPLAY
extern "C" int hg_e07_enable_research_policy(void*p,int mode){try{if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.e07.enabled()||r.earlyMode!=0)return 0;r.e07policy.enable(mode,r.N);return 1;}catch(...){return 0;}}
#endif
extern "C" int hg_e07_policy_count(void*p){return p?static_cast<ReplayState*>(p)->e07policy.size():0;}
extern "C" int hg_e07_policy_read(void*p,int i,int64_t c,int64_t*m,double*x){try{if(!p||!m||!x)return 0;auto&r=*static_cast<ReplayState*>(p);if(c>r.e07.received())return 0;auto*v=r.e07policy.read(i,c);if(!v)return 0;m[0]=v->ordinal;m[1]=v->id;m[2]=v->side;m[3]=v->mode;m[4]=v->b;std::copy(v->correction.begin(),v->correction.end(),x);std::copy(v->gate.begin(),v->gate.end(),x+3);return 1;}catch(...){return 0;}}
extern "C" int hg_e07_policy_counts(void*p,int64_t*x){if(!p||!x)return 0;auto c=static_cast<ReplayState*>(p)->e07policy.counts();std::copy(c.begin(),c.end(),x);return 1;}

extern "C" int hg_indicator_count(){return hgindicator::variants().size();}
extern "C" int hg_indicator_descriptor(int i,int64_t*m){auto&v=hgindicator::variants();if(!m||i<0||size_t(i)>=v.size())return 0;auto&r=v[i];m[0]=r.bank;m[1]=r.kind;m[2]=r.offset;m[3]=r.width;m[4]=r.horizon;return 1;}
extern "C" int hg_indicator_read(void*p,int row,int variant,int64_t c,int64_t*m,float*x,int cap){try{if(!p||!m||!x||row<0||variant<0||size_t(variant)>=hgindicator::variants().size())return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.advanced.enabled()||c>r.advanced.received()||c<0)return 0;auto&f=r.advanced.at(row);auto&v=hgindicator::variants()[variant];if(f.ordinal<0||f.decision<0||f.decision>c||f.ordinal>f.decision||cap<v.width)return 0;m[0]=f.ordinal;m[1]=f.time;m[2]=f.decision;m[3]=f.decision_time;std::copy_n(hgindicator::bank(f,v.bank)+v.offset,v.width,x);return 1;}catch(...){return 0;}}
extern "C" int hg_indicator_recipient(void*p,int r,int rs,int t,int ts,int i,int variant,int64_t c,int64_t*m,float*x,int cap){try{if(!p||!m||!x||i<0)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[14];double hist[300],path[24];float r1[134];if(!v.learning().aovl_read(r,rs,t,ts,i,c,a,hist,path,r1)||!hg_indicator_read(p,int(a[0]/2),variant,c,m,x,cap))return 0;std::copy_n(a,14,m+4);return 1;}catch(...){return 0;}}
extern "C" int hg_range05_bind(void*p,const int32_t*f,int n){try{if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.learning().enabled())return 0;r.range05.bind(r.q,r.start_j,r.n,r.N/2,f,n);return 1;}catch(...){return 0;}}
extern "C" int hg_range05_read(void*p,int row,int64_t c,int64_t*m,float*x){try{if(!p||!m||!x)return 0;auto&r=*static_cast<ReplayState*>(p);auto*f=r.range05.read(row,c);if(!f)return 0;m[0]=f->ordinal;std::copy(f->path.begin(),f->path.end(),x);std::copy(f->bilateral.begin(),f->bilateral.end(),x+70);return 1;}catch(...){return 0;}}
extern "C" int hg_range05_recipient(void*p,int r,int rs,int t,int ts,int i,int64_t c,int64_t*m,float*x){try{if(!p||!m||!x||i<0)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[14];double hist[300],path[24];float r1[134];if(!v.learning().aovl_read(r,rs,t,ts,i,c,a,hist,path,r1)||!hg_range05_read(p,int(a[0]/2),c,m,x))return 0;std::copy_n(a,14,m+1);return 1;}catch(...){return 0;}}
// Batched exact variant projection; one shared verified lane, original variant order.
extern "C" int hg_indicator_recipient_all(void*p,int r,int rs,int t,int ts,int i,int64_t c,int64_t*m,float*x,int cap){try{if(!p||!m||!x||i<0||cap<1208)return 0;auto&v=*static_cast<ReplayState*>(p);int64_t a[14];double hist[300],path[24];float r1[134];if(!v.learning().aovl_read(r,rs,t,ts,i,c,a,hist,path,r1)||!v.advanced.enabled()||c>v.advanced.received()||c<0)return 0;auto&f=v.advanced.at(int(a[0]/2));if(f.ordinal<0||f.decision<0||f.decision>c||f.ordinal>f.decision)return 0;m[0]=f.ordinal;m[1]=f.time;m[2]=f.decision;m[3]=f.decision_time;std::copy_n(a,14,m+4);int off=0;for(auto&z:hgindicator::variants()){std::copy_n(hgindicator::bank(f,z.bank)+z.offset,z.width,x+off);off+=z.width;}return off==1208;}catch(...){return 0;}}

// Source-research activation is absent from the ordinary executable. No order authority.
#ifdef HGAOVL_RESEARCH_SOURCE_REPLAY
extern "C" int hg_range05_full_bind(void*p,int month,const int32_t*f,const int32_t*pop,const int32_t*s,int n,hgrange05full::FrameFn a,hgrange05full::TargetFn b){try{if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.learning().enabled())return 0;r.range05full.bind(r.q,r.n,r.start_j,month,f,pop,s,n,a,b);r.learning().publish_range05(r.range05full.size(),r.range05full.matured());return 1;}catch(const std::exception&e){fprintf(stderr,"RANGE05 bind: %s\n",e.what());return 0;}}
extern "C" int hg_range05_full_bind_with_reference(void*p,int month,const int32_t*f,const int32_t*pop,const int32_t*s,int n,hgrange05full::FrameFn a,hgrange05full::TargetFn b,hgrange05full::RefFn ref){try{if(!p||!ref)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.learning().enabled())return 0;r.range05full.bind(r.q,r.n,r.start_j,month,f,pop,s,n,a,b,ref);r.learning().publish_range05(r.range05full.size(),r.range05full.matured());return 1;}catch(const std::exception&e){fprintf(stderr,"RANGE05 reference bind: %s\n",e.what());return 0;}}
#endif
#ifdef HGAOVL_PRETRAINING_TEACHER
extern "C" int hg_range05_pretraining_reference_bind(void*p,int month,const int32_t*f,const int32_t*pop,const int32_t*s,int n,hgrange05full::FrameFn a,hgrange05full::TargetFn b,hgrange05full::RefFn ref){try{if(!p||!ref)return 0;auto&r=*static_cast<ReplayState*>(p);if(r.next!=r.start_j||!r.learning().enabled())return 0;r.range05full.bind(r.q,r.n,r.start_j,month,f,pop,s,n,a,b,ref);r.learning().publish_range05(r.range05full.size(),r.range05full.matured());return 1;}catch(const std::exception&e){fprintf(stderr,"RANGE05 reference bind: %s\n",e.what());return 0;}}
#endif
// Separate original R64 source domain, no Actual/Profit/Loss settlement identity forged.
extern "C" int hg_range05_source_count(void*p,int r,int s,int kind){return p?static_cast<ReplayState*>(p)->learning().range05_source_count(r,s,kind):0;}
extern "C" int hg_range05_source_read(void*p,int r,int s,int i,int64_t c,int64_t*m,float*x,double*v){try{if(!p||!m||!x||!v)return 0;auto&a=*static_cast<ReplayState*>(p);int idx=a.learning().range05_source_index(r,s,0,i);if(!a.range05full.read(idx,c,m,x,v))return 0;m[7]=64;m[8]=r;m[9]=s;m[10]=idx;return 1;}catch(...){return 0;}}
extern "C" int hg_range05_source_target(void*p,int r,int s,int i,int64_t c,int64_t*m,float*x,double*v,int32_t*y,uint8_t*k,int32_t*req,int32_t*ref,uint8_t*refk,int32_t*refrq){try{if(!p||!m||!x||!v||!y||!k||!req||!ref||!refk||!refrq)return 0;auto&a=*static_cast<ReplayState*>(p);int idx=a.learning().range05_source_index(r,s,1,i);if(!a.range05full.targets(idx,c,y,k,req)||!a.range05full.reference(idx,c,ref,refk,refrq)||!a.range05full.read(idx,c,m,x,v))return 0;m[7]=64;m[8]=r;m[9]=s;m[10]=idx;return 1;}catch(...){return 0;}}
extern "C" int hg_range05_full_count(void*p){return p?static_cast<ReplayState*>(p)->range05full.size():0;}
extern "C" int hg_range05_full_read(void*p,int i,int64_t c,int64_t*m,float*x,double*v){return p&&static_cast<ReplayState*>(p)->range05full.read(i,c,m,x,v);}
extern "C" int hg_range05_full_targets(void*p,int i,int64_t c,int32_t*y,uint8_t*k,int32_t*req){return p&&static_cast<ReplayState*>(p)->range05full.targets(i,c,y,k,req);}
extern "C" int hg_range05_full_recipient(void*p,int r,int rs,int t,int ts,int i,int64_t c,int64_t*m,float*x,double*v){try{if(!p||!m||!x||!v||i<0)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14];double hist[300],path[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,i,c,lm,hist,path,r1))return 0;if(lm[0]<0||lm[0]>=a.N)return 0;int d=a.f[lm[0]]-1,idx=a.range05full.find(d);if(!a.range05full.read(idx,c,m,x,v))return 0;std::copy_n(lm,14,m+7);return 1;}catch(...){return 0;}}

// Research evidence only: do not promote or change original decision authority.
#if defined(HGAOVL_RESEARCH_SOURCE_REPLAY) || defined(HGAOVL_PRETRAINING_LIFECYCLE)
extern "C" int hg_hft_lifecycle_enable(void*p){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||!a.learning().enabled()||!a.hold.enabled()||a.mode!=2)return 0;a.hft_journal.enabled=true;return 1;}catch(...){return 0;}}
#endif
extern "C" int hg_hft_lifecycle_count(void*p){return p?static_cast<ReplayState*>(p)->hft_journal.size():0;}
extern "C" int hg_hft_lifecycle_read(void*p,int i,int64_t c,int64_t*m,double*v){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);return a.hft_journal.read(i,c,a.next,m,v);}
extern "C" int hg_hft_lifecycle_recipient(void*p,int r,int rs,int t,int ts,int lane,int rec,int64_t c,int64_t*m,double*v){try{if(!p||!m||!v)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14],hm[13];double hist[300],path[24],z[5];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,hist,path,r1)||!a.hft_journal.read(rec,c,a.next,hm,z)||hm[1]!=lm[0]||hm[2]!=lm[1])return 0;std::copy_n(hm,13,m);std::copy_n(lm,14,m+13);std::copy_n(z,5,v);return 1;}catch(...){return 0;}}

// Original observed-anchor candidate menu. No future anchor, request, outcome or
// unexecuted-side Actual settlement is returned. Recipient side and peer labels
// retain their native identities. HFT07: eligible action, two scores, persistence;
// HFT09: original 13 actions, score, prediction, eligibility mask.
static bool hft_menu(const ReplayState&a,int id,int family,int i,int64_t c,int64_t*m,int32_t*actions,float*values){
 if(!a.hft_journal.enabled||id<0||id>=a.N||i<0||c>=a.next||c<0||!m||!actions||!values||(family!=7&&family!=9))return false;
 const int*off=family==7?a.off7:a.off9;const int*jj=family==7?a.j7:a.j9;
 if(!off||!jj||i>=off[id+1]-off[id])return false;int row=off[id]+i,j=jj[row];if(j<a.f[id]||j>=c)return false;
 std::fill_n(actions,71,-1);std::fill_n(values,213,0.f);
 m[0]=family;m[1]=id;m[2]=a.f[id];m[3]=a.side[id];m[4]=j;m[5]=row;m[7]=0;std::fill_n(m+8,4,-1);
 if(family==7){if(!a.hold.enabled())return false;int lo=a.hold.off[row],hi=a.hold.off[row+1];if(hi-lo<0||hi-lo>71)return false;m[6]=hi-lo;m[7]=a.hold.trend[row];for(int k=0;k<4;++k)m[8+k]=a.ch7[row*4+k];for(int k=lo;k<hi;++k){actions[k-lo]=a.hold.act[k];std::copy_n(a.hold.pred+3LL*k,3,values+3LL*(k-lo));}}
 else{m[6]=13;for(int k=0;k<13;++k){actions[k]=k;values[3*k]=a.score9[13LL*row+k];values[3*k+1]=a.pred9[13LL*row+k];values[3*k+2]=a.mask9[13LL*row+k];}}
 return true;
}
extern "C" int hg_hft_menu_read(void*p,int id,int family,int i,int64_t c,int64_t*m,int32_t*ac,float*v){try{return p&&hft_menu(*static_cast<ReplayState*>(p),id,family,i,c,m,ac,v);}catch(...){return 0;}}
extern "C" int hg_hft_menu_recipient(void*p,int r,int rs,int t,int ts,int lane,int family,int i,int64_t c,int64_t*m,int32_t*ac,float*v){try{if(!p||!m||rs<0||rs>1)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14];double h[300],z[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,h,z,r1)||lm[0]<0||lm[0]>=a.N)return 0;int id=int(lm[0]/2)*2+rs;if(id>=a.N||a.f[id]!=lm[1]||a.side[id]!=rs||(r==0&&id!=lm[0]))return 0;if(!hft_menu(a,id,family,i,c,m,ac,v))return 0;std::copy_n(lm,14,m+12);return 1;}catch(...){return 0;}}

#if defined(HGAOVL_RESEARCH_SOURCE_REPLAY) || defined(HGAOVL_PRETRAINING_LIFECYCLE)
extern "C" int hg_plerci_note_transport(const double* v,int n){if(!v||n!=23)return 0;auto* c=hgplerci::transport_capture;if(!c)return 0;std::copy_n(v,23,c->values.begin());c->present=true;return 1;}
extern "C" int hg_r03_received_enable(void*p){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||!a.learning().enabled()||!a.watchdog_journal.enabled)return 0;ReplayState::Activation active(a);if(tl_context::get<5>(cap_mode)!=2||!tl_context::get<4>(window_count)||tl_context::get<2>(leverage)<=0)return 0;a.r03_journal.enabled=true;return 1;}catch(...){return 0;}}
extern "C" int hg_r03_received_count(void*p){return p?int(static_cast<ReplayState*>(p)->r03_journal.rows.size()):0;}
extern "C" int hg_r03_received_read(void*p,int i,int64_t c,int64_t*m,double*v){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);return a.r03_journal.read(i,c,a.next,m,v);}
extern "C" int hg_r03_received_recipient(void*p,int r,int rs,int t,int ts,int lane,int rec,int64_t c,int64_t*m,double*v){try{if(!p||!m||!v)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14],pm[24];double h[300],z[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,h,z,r1)||!a.r03_journal.read(rec,c,a.next,pm,v)||pm[1]!=lm[0]||pm[2]!=lm[1])return 0;std::copy_n(pm,24,m);std::copy_n(lm,14,m+24);return 1;}catch(...){return 0;}}
extern "C" int hg_watchdog_received_enable(void*p){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||!a.learning().enabled()||!a.plerci_journal.enabled||!a.trail.journal.enabled)return 0;ReplayState::Activation active(a);if(!tl_context::get<0>(watchdog_enabled))return 0;a.watchdog_journal.enabled=true;return 1;}catch(...){return 0;}}
extern "C" int hg_watchdog_received_count(void*p){return p?int(static_cast<ReplayState*>(p)->watchdog_journal.rows.size()):0;}
extern "C" int hg_watchdog_received_read(void*p,int i,int64_t c,int64_t*m,double*v){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);return a.watchdog_journal.read(i,c,a.next,m,v);}
extern "C" int hg_watchdog_received_recipient(void*p,int r,int rs,int t,int ts,int lane,int rec,int64_t c,int64_t*m,double*v){try{if(!p||!m||!v)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14],pm[18];double h[300],z[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,h,z,r1)||!a.watchdog_journal.read(rec,c,a.next,pm,v)||pm[1]!=lm[0]||pm[2]!=lm[1])return 0;std::copy_n(pm,18,m);std::copy_n(lm,14,m+18);return 1;}catch(...){return 0;}}
extern "C" int hg_trail_received_enable(void*p){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||!a.learning().enabled()||!a.plerci_journal.enabled||a.lane_mode==0)return 0;a.trail.journal.enabled=true;return 1;}catch(...){return 0;}}
extern "C" int hg_trail_received_count(void*p){return p?int(static_cast<ReplayState*>(p)->trail.journal.rows.size()):0;}
extern "C" int hg_trail_received_read(void*p,int i,int64_t c,int64_t*m,double*v){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);return a.trail.journal.read(i,c,a.next,m,v);}
extern "C" int hg_trail_received_recipient(void*p,int r,int rs,int t,int ts,int lane,int rec,int64_t c,int64_t*m,double*v){try{if(!p||!m||!v)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14],pm[24];double h[300],z[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,h,z,r1)||!a.trail.journal.read(rec,c,a.next,pm,v)||pm[1]!=lm[0]||pm[2]!=lm[1])return 0;std::copy_n(pm,24,m);std::copy_n(lm,14,m+24);return 1;}catch(...){return 0;}}
extern "C" int hg_plerci_enable(void*p){try{if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||!a.learning().enabled()||!a.seqRoute||!a.hft_journal.enabled)return 0;a.plerci_journal.enabled=true;return 1;}catch(...){return 0;}}
#endif
extern "C" int hg_plerci_count(void*p){return p?int(static_cast<ReplayState*>(p)->plerci_journal.rows.size()):0;}
extern "C" int hg_plerci_read(void*p,int i,int64_t c,int64_t*m,double*v){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);return a.plerci_journal.read(i,c,a.next,m,v);}
extern "C" int hg_plerci_recipient(void*p,int r,int rs,int t,int ts,int lane,int rec,int64_t c,int64_t*m,double*v){try{if(!p||!m||!v)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14],pm[12];double h[300],z[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,h,z,r1)||!a.plerci_journal.read(rec,c,a.next,pm,v)||pm[1]!=lm[0]||pm[2]!=lm[1])return 0;std::copy_n(pm,12,m);std::copy_n(lm,14,m+12);return 1;}catch(...){return 0;}}
static bool plerci_menu(const ReplayState&a,int id,int k,int64_t c,int64_t*m,float*v){if(!a.plerci_journal.enabled||id<0||id>=a.N||k<0||c<0||c>=a.next||!m||!v||!a.seqRoute||!a.offE||!a.jE||!a.forecastE||k>=a.offE[id+1]-a.offE[id])return false;int h=a.offE[id]+k,j=a.jE[h];if(j<a.f[id]||j>=c)return false;m[0]=id;m[1]=a.f[id];m[2]=a.side[id];m[3]=j;m[4]=a.eventE[h];m[5]=h;std::copy_n(a.forecastE+65LL*h,65,v);return true;}
extern "C" int hg_plerci_menu_read(void*p,int id,int k,int64_t c,int64_t*m,float*v){try{return p&&plerci_menu(*static_cast<ReplayState*>(p),id,k,c,m,v);}catch(...){return 0;}}
extern "C" int hg_plerci_menu_recipient(void*p,int r,int rs,int t,int ts,int lane,int k,int64_t c,int64_t*m,float*v){try{if(!p||!m||rs<0||rs>1)return 0;auto&a=*static_cast<ReplayState*>(p);int64_t lm[14];double h[300],z[24];float r1[134];if(!a.learning().aovl_read(r,rs,t,ts,lane,c,lm,h,z,r1)||lm[0]<0||lm[0]>=a.N)return 0;int id=int(lm[0]/2)*2+rs;if(id>=a.N||a.f[id]!=lm[1]||a.side[id]!=rs||(r==0&&id!=lm[0])||!plerci_menu(a,id,k,c,m,v))return 0;std::copy_n(lm,14,m+6);return 1;}catch(...){return 0;}}

// R05 original 56-coordinate observation, per native handle. No authority.
extern "C" int hg_r05_receive_enable(void*p){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||a.r05_receive)return 0;a.r05_receive=true;return 1;}
extern "C" int64_t hg_r05_receive_count(void*p){return p?int64_t(static_cast<ReplayState*>(p)->r05_records.size()):-1;}
extern "C" int hg_r05_receive_copy(void*p,int64_t n,int cut,void*out){if(!p||n<0||(!out&&n))return 0;auto&a=*static_cast<ReplayState*>(p);if(!a.r05_receive||cut!=a.next-1||size_t(n)!=a.r05_records.size())return 0;if(n)std::memcpy(out,a.r05_records.data(),size_t(n)*sizeof(CoopRow));return 1;}

extern "C" int hg_r08_financial_enable(void*p){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||a.r08_financial_receive)return 0;a.r08_financial_receive=true;return 1;}
extern "C" int hg_r08_financial_size(){return sizeof(R08FinancialRow);}
extern "C" int64_t hg_r08_financial_count(void*p){return p?int64_t(static_cast<ReplayState*>(p)->r08_financial_records.size()):-1;}
extern "C" int hg_r08_financial_copy(void*p,int64_t n,int cut,void*out){if(!p||n<0||(!out&&n))return 0;auto&a=*static_cast<ReplayState*>(p);if(!a.r08_financial_receive||!a.finalized||cut!=a.next-1||size_t(n)!=a.r08_financial_records.size())return 0;if(n)std::memcpy(out,a.r08_financial_records.data(),size_t(n)*sizeof(R08FinancialRow));return 1;}

extern "C" int64_t dl41_first_active(void*p){return p?static_cast<ReplayState*>(p)->dl41.first_index():-1;}
extern "C" int64_t hg_rolling_book_stat(void*p,int k){if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);switch(k){case 0:return r.dl41.resident();case 1:return r.loss_book.resident();case 2:return r.dl41.evicted();case 3:return r.loss_book.evicted();case 4:return r.dl41.peak_resident;case 5:return r.loss_book.peak_resident;case 6:return r.dl41.by_id.resident();case 7:return r.learning().aovl().resident_records();default:return -1;}}

extern "C" int hg_owner_source_bind(void*p,OwnerStep step,OwnerViews views,void*ctx){
 if(!p||!step||!views||!ctx)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||!r.native_forward_schedule||r.owner_step||r.failed||r.finalized)return 0;
 r.owner_step=step;r.owner_views=views;r.owner_context=ctx;r.owner_snapshot={r.st.bal,r.st.bal,0,0,0,INT64_MAX};return 1;
}
extern "C" int hg_owner_book_views(void*p,int j,int64_t t,int64_t*dual,int64_t*loss){
 if(!p||!dual||!loss)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(j!=r.next-1||j<0||r.q[j].t!=t)return 0;
 // At bootstrap no actual trades exist. Otherwise use the identical
 // inherited per-window actual/profit and loss calculations, including
 // strict maturity and the shared 120-second authority.
 if(r.order_receipts.enabled()){const auto&v=r.view_for(j,t);std::copy(v.dual.begin(),v.dual.end(),dual);std::copy(v.loss.begin(),v.loss.end(),loss);return 1;}
 if(r.dl41.last<0){std::fill_n(dual,hg41::View{}.size(),0);std::fill_n(loss,hg41::View{}.size(),0);return j==0;}
 auto a=r.dl41.view(j,t);auto b=r.loss_book.view(j,t);std::copy(a.begin(),a.end(),dual);std::copy(b.begin(),b.end(),loss);return 1;
}
extern "C" int hg_owner_live_snapshot(void*p,OwnerSnapshot*out){
 if(!p||!out)return 0;auto&r=*static_cast<ReplayState*>(p);int j=r.next-1;
 if(j<0||j>=r.n)return 0;*out={r.st.bal,r.st.bal,0,int64_t(r.open.size()),0,INT64_MAX};
 const auto now=r.q[j].t;
 for(const auto&v:r.open){out->eq+=v.units*cash(r.q,v.f,j,v.s);out->margin+=v.margin;out->pending+=v.phase==3;
  int64_t due=v.phase==3?v.order.t:std::min(v.due,v.session_flatten);out->remain=std::min(out->remain,std::max<int64_t>(0,due-now));}
 return 1;
}

extern "C" int hg_pair_bounded_packets(void*p){
 if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||r.dl41.enabled||r.learning().enabled()||r.native_forward_schedule)return 0;
 r.current_packet_only=true;r.order_receipts.init();std::vector<int64_t>().swap(r.receipt);return 1;
}
extern "C" int64_t hg_pair_memory_stat(void*p,int k){
 if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);
 if(k==0)return r.learning().context_resident();
 if(k==1)return r.learning().context_high_water();
 if(k==2)return r.dl41_views.capacity()*sizeof(int64_t)+r.loss_views.capacity()*sizeof(int64_t)+r.sense42_features.capacity()*sizeof(float)+r.sense42_clocks.capacity()*sizeof(int64_t)+r.cap31_trace.capacity()*sizeof(int64_t)+r.dl41_authority.capacity()*sizeof(int64_t)+r.cap31_chosen.capacity()*sizeof(int8_t);
 if(k==3)return sizeof(hg3::ContextRecord);
 return -1;
}

extern "C" int hg_h06r4r_observed_bind(void*p,H06R4RObserve cb){
 if(!p||!cb)return 0;auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||a.h06r4r_observe||!a.dl41.enabled||!a.loss_book.enabled||!a.learning().enabled())return 0;
 a.h06r4r_observe=cb;return 1;
}
extern "C" int64_t hg_h06r4r_observed_count(void*p){return p?static_cast<ReplayState*>(p)->h06r4r_deliveries:-1;}

extern "C" int hg_h06r4t_fill_bind(void*p,H06R4TFill cb){
 if(!p||!cb)return 0;auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4r_observe||a.h06r4t_fill)return 0;
 a.h06r4t_fill=cb;return 1;
}
extern "C" int64_t hg_h06r4t_fill_count(void*p){return p?static_cast<ReplayState*>(p)->h06r4t_deliveries:-1;}

extern "C" int hg_h06r4u_bind(void*p,H06R4UObserve obs,H06R4UResolved res){
 if(!p||!obs||!res)return 0;auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4t_fill||a.h06r4u_observe)return 0;
 a.h06r4u_observe=obs;a.h06r4u_resolved=res;return 1;
}
extern "C" int64_t hg_h06r4u_count(void*p,int kind){if(!p)return -1;auto&a=*static_cast<ReplayState*>(p);return kind==0?a.h06r4u_observations:kind==1?a.h06r4u_resolutions:-1;}

extern "C" int hg_h06r4w_bind(void*p,H06R4WMature cb){
 if(!p||!cb)return 0;auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4u_observe||a.h06r4w_mature)return 0;
 a.h06r4w_mature=cb;return 1;
}
extern "C" int64_t hg_h06r4w_count(void*p){return p?static_cast<ReplayState*>(p)->h06r4w_deliveries:-1;}

extern "C" int hg_h06r4n_bind(void*p,H06R4NObserve cb){
 if(!p||!cb)return 0;auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4w_mature||a.h06r4n_observe)return 0;
 a.h06r4n_observe=cb;return 1;
}
extern "C" int64_t hg_h06r4n_count(void*p){return p?static_cast<ReplayState*>(p)->h06r4n_deliveries:-1;}

extern "C" int hg_h06r4b_bind(void*p,H06R4BObserve obs,H06R4BResolved res){
 if(!p||!obs||!res)return 0;auto&a=*static_cast<ReplayState*>(p);
 if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4n_observe||a.h06r4b_observe)return 0;
 a.h06r4b_observe=obs;a.h06r4b_resolved=res;return 1;
}
extern "C" int64_t hg_h06r4b_count(void*p,int kind){if(!p)return -1;auto&a=*static_cast<ReplayState*>(p);return kind==0?a.h06r4b_events:kind==1?a.h06r4b_resolutions:-1;}

extern "C" int hg_h06r4d_enable(void*p){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4b_observe||a.h06r4d_enabled)return 0;a.h06r4d_enabled=true;return 1;}
extern "C" int64_t hg_h06r4d_count(void*p){if(!p)return -1;auto&a=*static_cast<ReplayState*>(p);return a.h06r4d_rows.size();}
extern "C" int hg_h06r4d_copy(void*p,int32_t*out,int64_t n){if(!p||!out)return 0;auto&a=*static_cast<ReplayState*>(p);if(n!=int64_t(a.h06r4d_rows.size()))return 0;static_assert(sizeof(H06R4DRow)==10*sizeof(int32_t),"row layout");std::memcpy(out,a.h06r4d_rows.data(),n*sizeof(H06R4DRow));return 1;}

extern "C" int hg_h06r4e_bind(void*p,H06R4EObserve cb){if(!p||!cb)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4d_enabled||a.h06r4e_observe)return 0;a.h06r4e_observe=cb;return 1;}
extern "C" int64_t hg_h06r4e_count(void*p,int kind){if(!p)return -1;auto&a=*static_cast<ReplayState*>(p);return kind==0?a.h06r4e_events:kind==1?a.h06r4e_rows.size():-1;}
extern "C" int hg_h06r4e_copy(void*p,int32_t*out,int64_t n){if(!p||!out)return 0;auto&a=*static_cast<ReplayState*>(p);if(n!=int64_t(a.h06r4e_rows.size()))return 0;static_assert(sizeof(H06R4ERow)==11*sizeof(int32_t),"row layout");std::memcpy(out,a.h06r4e_rows.data(),n*sizeof(H06R4ERow));return 1;}

extern "C" int hg_h06r4f_enable(void*p){if(!p)return 0;auto&a=*static_cast<ReplayState*>(p);if(a.next!=a.start_j||a.finalized||a.failed||!a.h06r4e_observe||a.h06r4f_enabled)return 0;a.h06r4f_enabled=true;return 1;}
extern "C" int64_t hg_h06r4f_count(void*p,int kind){if(!p)return -1;auto&a=*static_cast<ReplayState*>(p);return kind==0?a.h06r4f_rows.size():kind==1?a.h06r4f_paths.size():-1;}
extern "C" int hg_h06r4f_copy(void*p,int32_t*ids,float*features,int64_t n){if(!p||!ids||!features)return 0;auto&a=*static_cast<ReplayState*>(p);if(n!=int64_t(a.h06r4f_rows.size()))return 0;for(int64_t i=0;i<n;i++){auto&r=a.h06r4f_rows[i];std::memcpy(ids+i*15,&r,15*sizeof(int32_t));std::memcpy(features+i*29,r.x,29*sizeof(float));}return 1;}
extern "C" int hg_h06r4f_paths(void*p,int32_t*out,int64_t n){if(!p||!out)return 0;auto&a=*static_cast<ReplayState*>(p);if(n!=int64_t(a.h06r4f_paths.size()))return 0;static_assert(sizeof(H06R4FPath)==10*sizeof(int32_t),"4F path ABI");std::memcpy(out,a.h06r4f_paths.data(),n*sizeof(H06R4FPath));return 1;}

extern "C" int hg_pair_reserve(void*p,int n,const int*f,const int8_t*side,const int*off,const float*score,const int8_t*parent,const float*frame,const uint8_t*valid){
 if(!p||!f||!side||!off||!score||!parent||!frame||!valid||n%2)return 0;
 std::lock_guard<std::mutex> lk(event_mutex);
 auto&r=*static_cast<ReplayState*>(p);
 if(!r.current_packet_only||r.finalized||r.failed||r.native_forward_schedule||r.pair_schedule||n<r.N||r.cap31_mode||r.cap31_cond||r.sp43.advice||r.loss_specialist.advice||r.routes.enabled()||r.advanced.enabled()||r.range05.enabled()||r.range05full.enabled()||off[n]!=0){
  fprintf(stderr,"pair reserve guard packets=%d finalized=%d failed=%d schedule=%d new=%d old=%d modes=%d/%d sp=%d loss=%d routes=%d advanced=%d range=%d/%d off=%d\n",r.current_packet_only,r.finalized,r.failed,r.native_forward_schedule,n,r.N,r.cap31_mode,r.cap31_cond,bool(r.sp43.advice),bool(r.loss_specialist.advice),r.routes.enabled(),r.advanced.enabled(),r.range05.enabled(),r.range05full.enabled(),off[n]);return 0;
 }
 try{
  ReplayState::Activation active(r);int old=r.N;
  if(!r.order_receipts.enabled()){r.receipt.resize(size_t(n)*COLS);for(int i=old;i<n;i++)std::fill_n(r.receipt.data()+size_t(i)*COLS+1,4,-1);}
  r.dl41.by_id.resize(n,-1);r.loss_book.grow_forward(n);r.learning().reserve_pair_ids(n/2);
  r.N=n;r.f=f;r.side=side;r.off7=r.off9=r.offE=off;if(r.hft_source){if(r.hold.off!=r.hft_off)throw std::logic_error("native HoldBook ownership");}else if(r.hold.enabled())throw std::logic_error("historical HoldBook not supported in dynamic paired owner");r.cap31_scores=score;r.cap31_old=parent;
  r.native_trail_valid=valid;r.native_trail_rows=n;tl_context::get<49>(hgtrail::entry)=frame;tl_context::get<50>(hgtrail::entry_n)=n;
  return 1;
 }catch(const std::exception&e){r.failed=true;fprintf(stderr,"paired identity reserve: %s\n",e.what());return 0;}
}

extern "C" int hg_pair_final_state(void*p,State*s,int64_t*d){
 if(!p||!s||!d)return 0;auto&r=*static_cast<ReplayState*>(p);if(!r.finalized||r.failed||!r.order_receipts.enabled())return 0;
 *s=r.st;std::copy(r.diagnostics.begin(),r.diagnostics.end(),d);return 1;
}
extern "C" int hg_pair_export_orders(void*p,FILE*f,int count){
 if(!p||!f)return 0;auto&r=*static_cast<ReplayState*>(p);
 return r.finalized&&!r.failed&&r.order_receipts.enabled()&&r.order_receipts.export_to(f,count);
}

extern "C" int hg_native_trail_source_bind(void*p,ReplayState::NativeTrailLookup fn,void*ctx){
 if(!p||!fn||!ctx)return 0;auto&r=*static_cast<ReplayState*>(p);
 if(r.next!=r.start_j||r.finalized||r.failed||!r.native_trail_valid||r.native_trail_lookup)return 0;
 r.native_trail_lookup=fn;r.native_trail_context=ctx;return 1;
}

extern "C" int hg_pair_identity_bind(void*obs,void*act){
 if(!obs||!act||obs==act)return 0;auto&o=*static_cast<ReplayState*>(obs);auto&a=*static_cast<ReplayState*>(act);
 if(o.n!=a.n||a.n>INT_MAX/2||a.n<2)return 0;
 for(auto*r:{&o,&a})if(!r->order_receipts.enabled()||r->next!=r->start_j||r->cursor||r->pair_schedule||r->native_forward_schedule||r->cap31_mode||r->cap31_cond||!r->native_trail_lookup||!r->hft_source||!r->protection_source||r->rt.p||r->sp43.advice||r->loss_specialist.advice||r->routes.enabled()||r->advanced.enabled()||r->range05.enabled()||r->range05full.enabled())return 0;
 try{for(auto*r:{&o,&a}){int bound=2*r->n;r->dl41.by_id.resize(bound,-1);r->loss_book.grow_forward(bound);r->learning().reserve_pair_ids(bound/2);r->N=bound;r->pair_schedule=&a.pair_owned_schedule;}
  if(o.learning().enabled()&&a.learning().enabled()&&!o.learning().aovl().enabled()&&!a.learning().aovl().enabled()&&!o.range05full.enabled()&&!a.range05full.enabled()&&!o.joint_entry_consumer&&!a.joint_entry_consumer&&o.learning().decisions()==0&&a.learning().decisions()==0){
    a.shared_learning=&o.reciprocal;
  }
  a.hold.market_peer=&o.hold;
  o.dl41.bind_pair_transition(&a.joint_profit,false);a.dl41.bind_pair_transition(&a.joint_profit,true);
  o.loss_book.bind_pair_transition(&a.joint_loss,false);a.loss_book.bind_pair_transition(&a.joint_loss,true);
  return 1;}catch(...){return 0;}
}
extern "C" int hg_pair_identity_issue(void*obs,void*act,int fill,int side){
 if(!obs||!act||side<0||side>1)return 0;auto&o=*static_cast<ReplayState*>(obs);auto&a=*static_cast<ReplayState*>(act);auto&v=a.pair_owned_schedule;
 if(o.pair_schedule!=&v||a.pair_schedule!=&v||a.failed||o.failed||a.finalized||o.finalized||fill!=a.next||fill!=o.next||fill>=a.n||a.cursor!=o.cursor||a.cursor!=2*(v.ordinal+1)||(v.ordinal>=0&&fill<=v.fill))return 0;
 v={v.ordinal+1,fill,side};return 1;
}
extern "C" int64_t hg_pair_active_identity_stat(void*p,int k){if(!p)return -1;auto&r=*static_cast<ReplayState*>(p);switch(k){case 0:return r.pair_schedule?1:0;case 1:return r.pair_schedule?r.pair_schedule->ordinal+1:0;case 2:return r.shadows.resident()+r.cs.resident()+r.ps.resident();case 3:return r.shadows.peak()+r.cs.peak()+r.ps.peak();case 4:return r.shadows.size()+r.cs.size()+r.ps.size();default:return -1;}}

extern "C" uint64_t hg_pair_operational_stat(void*p,int k){if(!p)return 0;auto&r=*static_cast<ReplayState*>(p);switch(k){case 0:return r.order_receipts.first*sizeof(OrderReceiptOwner::Row);case 1:return r.order_receipts.hash;case 2:return r.native_drained*sizeof(hgtrail::Episode);case 3:return r.native_trail_digest;default:return 0;}}

#ifdef TL_PAIR_LEARNING_QC
// Offline stress: deliberately different monetary settlements after fork.
// Compare every numeric relationship/forecast member to an independent
// original learner across the causal pre-divergence and divergent branches.
extern "C" int hg_paired_learning_synthetic_qc(){
 try{
  hg3::Framework shared,branch,ref0,ref1;
  hg41::Ledger dual[2];maxloss::Ledger loss[2];
  for(auto*r:{&shared,&branch,&ref0,&ref1})r->init(64,true);
  for(int x=0;x<2;x++){dual[x].init(128);loss[x].init(128);}
  float fast[180]{},top[84]{};std::array<int64_t,80> clock{};
  uint64_t fields=0;int differences=0;
  for(int j=0;j<100;j++){
   int64_t t=1000LL*j;int b=10000+(j%23)*13,a=b+10;
   for(int x=0;x<2;x++){dual[x].quote(j,t,b,a);loss[x].quote(j,t,b,a);}
   if(j%2==0&&j<80){int k=j/2;
    for(int z=0;z<180;z++)fast[z]=float((z+j)%19-9)/4;for(int z=0;z<84;z++)top[z]=float((z+j)%7-3)/3;
    shared.learn(k,j,t,fast,top,clock,dual[0],loss[0]);
    ref0.learn_reference(k,j,t,fast,top,clock,dual[0],loss[0]);
    ref1.learn_reference(k,j,t,fast,top,clock,dual[1],loss[1]);
    fields+=shared.check_learning(ref0);
    if(k==12){branch.fork_learning_from(shared);fields+=branch.check_learning(ref1);}
    else if(k>12){branch.learn(k,j,t,fast,top,clock,dual[1],loss[1]);fields+=branch.check_learning(ref1);}
    else fields+=shared.check_learning(ref1);
    if(k>12){auto&x=shared.learner(hg3::ACTUAL).published[hg3::ACTUAL][0][0];auto&y=branch.learner(hg3::ACTUAL).published[hg3::ACTUAL][0][0];differences+=x.sum!=y.sum;}
    for(int x=0;x<2;x++){dual[x].fill(2*k,j,t,b,a,k%2,1);loss[x].fill(2*k,j,t,b,a,k%2,1);}
   }
   if(j%2==1&&j<80){int k=j/2;for(int x=0;x<2;x++){int net=(k>=12&&x==1)?-200:100;dual[x].settle(2*k,j,t,net);loss[x].settle(2*k,j,t,net);}}
  }
  fprintf(stderr,"PAIR_LEARNING_SYNTHETIC fields=%llu distinct_post_fork_publications=%d\n",(unsigned long long)fields,differences);
  return differences>0?1:0;
 }catch(const std::exception&e){fprintf(stderr,"PAIR_LEARNING_SYNTHETIC failure: %s\n",e.what());return 0;}
}
#endif

extern "C" int hg_shadow20_fixed_lot_probe(){auto z=hg::governor::tier(10000000LL);return 10*z.units+z.slots;}
extern "C" int hg_mp_path_bind(void*h,const float*w,const uint64_t*n){
 if(!h||!w)return 0;auto&a=*static_cast<ReplayState*>(h);if(a.next!=a.start_j||a.mp_enabled)return 0;
 size_t ncell=2*peak10::PK*peak10::PB;a.mp_table.resize(ncell);
 for(size_t k=0;k<ncell*4;++k)if(!std::isfinite(w[k]))return 0;
 std::memcpy(a.mp_table.data(),w,ncell*sizeof(peak10::Cell));a.mp_enabled=true;return 1;
}
extern "C" int hg_mp_context(void*h,int id,const float*x){if(!h||!x)return 0;auto&a=*static_cast<ReplayState*>(h);if(!a.mp_enabled)return 1;for(int k=0;k<16;k++)if(!std::isfinite(x[k]))return 0;std::copy_n(x,16,a.mp_context_values);a.mp_context_id=id;return 1;}
extern "C" uint64_t hg_shadow20_policy_stat(void*h,int k){return h&&k>=0&&k<3?static_cast<ReplayState*>(h)->mp_stats[k]:0;}
static void mp_update(ReplayState&a,const Position&p,int j){
 if(!a.mp_enabled||p.s<0||p.s>1||p.units!=1||j<p.f)return;
 if(a.mp_identity!=p.i){a.mp_path.start(a.q[p.f],p.s);if(a.mp_context_id!=p.i)throw std::runtime_error("winner missing entry context");a.mp_path.context(a.mp_context_values);a.mp_identity=p.i;a.mp_j=p.f;}
 if(j>a.mp_j){if(j!=a.mp_j+1)throw std::runtime_error("winner path received frontier");a.mp_path.receive(a.q[j]);a.mp_j=j;}
}
static int mp_advice(ReplayState&a,const Position&p,int j,int task){
 if(!a.hft_source||p.s<0||p.s>1||p.units!=1||p.phase==3||p.gap||p.forced||p.order.t>=0||a.open.size()!=1||j<=p.f)return 0;
 int64_t now=a.q[j].t,age=now-a.q[p.f].t;int mark=cash(a.q,p.f,j,p.s);
 if(age<0||age>=30000||p.session_flatten<=now||(a.protection_floor>=0&&a.st.bal<a.protection_floor)||a.episode_debt>0)return 0;
 if(a.ph_id!=p.i){a.ph_id=p.i;a.ph_quote=-1;a.ph_time=-1;a.ph_ref=a.ph_immediate=a.ph_cont=a.ph_stop=a.ph_stop_ready=0;}
 if(a.ph_quote!=j&&(a.hft_delivery_mask&1)){
  NativeHftMenu m{};int v=a.hft_source(a.hft_context,7,p.i,p.f,p.s,j,&m);
  if(v<0)throw std::logic_error("HFT07 native profit authority");
  if(v){
   NativeHftMenu n{};int z=0;
   if(a.hft_delivery_mask&2){z=a.hft_source(a.hft_context,9,p.i,p.f,p.s,j,&n);if(z<0)throw std::logic_error("HFT09 native profit authority");}
   auto view=tl_profit::cooperate(m.native_anchor,m.native_ref,m.native_immediate,m.native_continuation,n.native_ref,n.native_immediate,n.native_continuation,z>0,m.native_stop,n.native_stop,m.native_stop_ready>0&&n.native_stop_ready>0);
   a.ph_quote=j;a.ph_time=now;a.ph_ref=view.target;a.ph_immediate=view.immediate;a.ph_cont=view.continuation;a.ph_stop=view.stop;a.ph_stop_ready=view.stop_ready;++a.mp_stats[0];
  }
 }
 if(a.ph_time<0||now-a.ph_time>500)return 0;
 const tl_profit::View view{a.ph_ref,a.ph_immediate,a.ph_cont,a.ph_stop,a.ph_stop_ready};
 int verdict=tl_profit::advice(view,mark*.01f,age,a.ph_quote==j,task);
 if(getenv("TL_WF_TRACE"))fprintf(stderr,"WF_AUTH %d %d %d %d %lld %d %d %d %.9g %.9g %.9g %.9g %d\n",p.i,p.f,p.s,j,(long long)age,mark,task,verdict,view.target,view.immediate,view.continuation,view.stop,int(view.stop_ready));
 return verdict;
}
