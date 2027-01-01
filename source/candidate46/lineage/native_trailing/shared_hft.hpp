#include <memory>
#include "../operational_retirement/receipt_sink.hpp"
#pragma once
#include "../native_lifecycle/hft_forecasts.hpp"
struct UniqueHft {
 shared_ptr<HftMarket> market_ptr;shared_ptr<const HftBank> bank_ptr;HftMarket&market;const HftBank&bank;bool owns_clock;UniqueHft* primary;shared_ptr<hftgeom::Path> path=make_shared<hftgeom::Path>();const Q*q;float frame[96]{};int fill=-1,side=-1,ord=-1;bool eligible=false,ready7=false;float profit_anchor=0;float settlement7[HftBank::SH+1]{},settlement9[HftBank::SH+1]{};int settlement_id=-1;int64_t settlement_expiry=-1;bool settlement_live=false;
 // One active BUY continuation commitment; no quote history and no new
 // execution owner. State expires on settlement, identity change or due.
 int hold_state=0,hold_decision_quote=-1,hold_decision=0;int64_t hold_due=-1;float hold_target=0.f;
 void reset_hold(){hold_state=0;hold_decision_quote=-1;hold_decision=0;hold_due=-1;hold_target=0.f;}
 struct Memo{int id=-1,j=-1,type=0;HftMenu value{};tl_temporal_buy::Value temporal{};float features[90]{};float timed[2]{-1.f,-std::numeric_limits<float>::infinity()};};Memo memo7,memo9;HftMenu cache9{};bool ready9=false,nine_evaluated=false;size_t frame_publications=0,nine_evaluations=0;size_t h7=0,h9=0,h9requests=0,h7menus=0,h9menus=0,path_evals=0,path_reuse=0,geometry7_reuse=0,geometry9_reuse=0;op_sink::ReceiptSink out;
 UniqueHft(const Q*t,const string&model,const string&stem,UniqueHft* upstream=nullptr,int expected=0):market_ptr(upstream?upstream->market_ptr:make_shared<HftMarket>(t)),bank_ptr(upstream?upstream->bank_ptr:make_shared<HftBank>(model)),market(*market_ptr),bank(*bank_ptr),owns_clock(!upstream),primary(upstream),q(t),out(stem+".hft",ios::binary){if(expected>0?bank.month!=expected:(bank.month!=9||q[0].t<1788220800000LL))throw runtime_error("HFT model cutoff");}
 static int bucket(int age){return age<4000?age/250:16+(age-4000)/500;}
 void advance(int i,int f,int s,int id,double objective=0,const float*ctx=nullptr,int64_t expiry=-1){
  if(owns_clock)market.advance(i);else if(market.j!=i)throw runtime_error("shared market clock");eligible=ready9=ready7=nine_evaluated=false;
  if(f<0){reset_hold();profit_anchor=0;if(settlement_id>=0){settlement_id=-1;settlement_expiry=-1;settlement_live=false;std::fill_n(settlement7,HftBank::SH+1,0.f);std::fill_n(settlement9,HftBank::SH+1,0.f);}
   // Release path/memo data at settlement. The observer may still own a
   // shared path; never reset its live object through the actual lane.
   if(fill>=0){path=make_shared<hftgeom::Path>();fill=side=ord=-1;memo7=Memo{};memo9=Memo{};cache9=HftMenu{};std::fill_n(frame,96,0.f);}
   return;}
  if(settlement_live&&q[i].t>settlement_expiry){settlement_live=false;std::fill_n(settlement7,HftBank::SH+1,0.f);std::fill_n(settlement9,HftBank::SH+1,0.f);}
  if(f!=fill||id!=ord||s!=side)reset_hold();if(i<=f||market.gap>f||q[i].t-q[f].t>=30000){reset_hold();return;}
  if(bank.settle_owner&&settlement_id!=id){
   settlement_id=id;settlement_expiry=expiry;settlement_live=ctx&&expiry>=q[i].t;
   bank.settlement_weights(s,settlement_live?ctx:nullptr,settlement7,settlement9);
  }
  profit_anchor=std::isfinite(objective)&&objective>0?float(objective):0.f;
  // A path is determined only by the common received quotes and exact
  // position identity. The corrective lane retains its own authority and
  // may continue the shared path after the actual lane settles.
  if(primary&&primary->eligible&&primary->fill==f&&primary->side==s&&primary->ord==id){
   path=primary->path;fill=f;side=s;ord=id;++path_reuse;
  }else{
   if(f!=fill){if(!path.unique())path=make_shared<hftgeom::Path>();path->init(q,f,s);fill=f;side=s;ord=id;}
   if(s!=side||id!=ord||path->last!=i-1)throw runtime_error("HFT position identity");
   path->receive(i);++path_evals;
  }eligible=true;
  int mark=hftgeom::cash(q,f,i,s),prev=hftgeom::cash(q,f,i-1,s),age=q[i].t-q[f].t;
  const int prevAge=q[i-1].t-q[f].t;
  bool anchor=i==f+1||bucket(age)!=bucket(prevAge);for(int a:{0,100,200,215,300,315,500,700,1000})anchor|=(mark>=a&&prev<a)||(mark<a&&prev>=a);
  // Keep the historical action clock and supplement high-profit/new-mark
  // observations in the legal window, including the final two seconds.
  const bool near=age>=10000&&mark>0&&mark!=prev&&(profit_anchor<=0||mark*.01f>=.87f*profit_anchor);
  // Stopping authority sees each legal changed-price/unchanged-price event:
  // a one-quote adverse move can erase the observed peak, so the existing
  // tier clock alone is insufficient. Reuses same HFT07/HFT09 basis/memo.
  const bool legal_stop=bank.stop_owner&&age>=10000&&age<28000;
  ready7=(anchor||near||age>=28000||legal_stop)&&age<30000;
  bool cross=false;for(int a:{200,215,300,315,500,700,1000})cross|=mark>=a&&prev<a;
  // Tier crossing is received on every eligible quote; the forecast is
  // materialized only for delegated authority or an explicit QC witness.
  ready9=ready7||(cross&&age<30000&&mark>=100);
  if(ready9){++h9;if(out.enabled())get_nine(i);}
 }
 void get_nine(int i){
  if(nine_evaluated)return;nine_evaluated=true;float x[90];cache9={};
  auto&m=primary?primary->memo9:memo9;
  if(m.id==ord&&m.j==i){cache9=m.value;if(out.enabled())copy_n(m.features,90,x);++geometry9_reuse;}
  else{hold_witness::Scope witness(!primary,fill,i,side);market.nine(fill,side,*path,x);bank.nine(x,side,cache9,profit_anchor,settlement_live?settlement9:nullptr,m.timed,int(q[i].t-q[fill].t),&m.temporal);++nine_evaluations;m.id=ord;m.j=i;m.type=9;m.value=cache9;if(out.enabled())copy_n(x,90,m.features);}
  for(auto k:cache9.mask9)h9menus+=k;
  if(out.enabled())record(9,ord,i,x,90,nullptr,0,cache9);
 }
 void record(int type,int id,int j,const float*x,int nx,const float*g,int ng,const HftMenu&m){
  int32_t h[]={type,id,fill,side,j,nx,ng};out.write((char*)h,sizeof h);out.write((const char*)x,nx*4);out.write((const char*)g,ng*4);
  // Canonical fixed-width receipt. No native layout padding in disk contract.
  out.write((const char*)&m.count,4);out.write((const char*)&m.trend,4);out.write((const char*)m.fixed,4);out.write((const char*)m.action,70);out.write((const char*)m.pred,210*4);out.write((const char*)m.score9,13*4);out.write((const char*)m.pred9,13*4);out.write((const char*)m.mask9,13);
  if(!out)throw runtime_error("HFT receipt");
 }
 int delivery_mask()const{return (ready7?1:0)|(ready9?2:0);}
 static int select(void*ctx,int type,int id,int f,int s,int j,HftMenu*m){
  auto&v=*static_cast<UniqueHft*>(ctx);try{
   if(!v.eligible)return 0;if(v.fill!=f||v.side!=s||v.ord!=id||v.market.j!=j)throw runtime_error("HFT active identity");
   if(type==7){if(!v.ready7)return 0;
    float g[20];auto&memo=v.primary?v.primary->memo7:v.memo7;
    if(memo.id==id&&memo.j==j){*m=memo.value;if(v.out.enabled()){v.path->emit(v.frame);++v.frame_publications;copy_n(memo.features,20,g);}++v.geometry7_reuse;}
    else{hold_witness::Scope witness(!v.primary,f,j,s);v.path->emit(v.frame);++v.frame_publications;v.market.seven(s,g);v.bank.seven(v.frame,g,s,int(v.q[j].t-v.q[f].t),*m,v.profit_anchor,v.settlement_live?v.settlement7:nullptr,s==0?&memo.temporal:nullptr);memo.id=id;memo.j=j;memo.type=7;memo.value=*m;if(v.out.enabled())copy_n(g,20,memo.features);}
    m->native_anchor=v.profit_anchor;if(getenv("TL_WF_TRACE")&&!v.primary)fprintf(stderr,"WF_HFT 7 %d %d %d %d %d %.9g %.9g %.9g %.9g %.9g %d\n",id,f,s,j,hftgeom::cash(v.q,f,j,s),m->native_anchor,m->native_ref,m->native_immediate,m->native_continuation,m->native_stop,int(m->native_stop_ready));++v.h7;v.h7menus+=m->count;if(v.out.enabled())v.record(7,id,j,v.frame,96,g,20,*m);return 1;
   }
   if(type==9){if(!v.ready9)return 0;v.get_nine(j);*m=v.cache9;m->native_anchor=v.profit_anchor;
    // BUY-only corroborated economic exit. The two native specialists must
    // independently agree the executable immediate profit captures >=95% of
    // each own remaining reference and continuation estimates. Keep all
    // original stop/entry/protection/timer decisions otherwise.
    const auto&h=v.primary?v.primary->memo7:v.memo7;
    if(s==0&&v.ready7&&h.id==id&&h.j==j&&h.type==7&&h.value.native_stop_ready>0&&m->native_stop_ready>0&&v.q[j].t-v.q[f].t>=10000){
      const auto&a=h.value;
      const float mark=hftgeom::cash(v.q,f,j,s)*.01f;
      if(std::isfinite(a.native_ref)&&std::isfinite(a.native_immediate)&&std::isfinite(a.native_continuation)&&std::isfinite(m->native_ref)&&std::isfinite(m->native_immediate)&&std::isfinite(m->native_continuation)&&std::isfinite(a.native_stop)&&std::isfinite(m->native_stop)&&a.native_stop+m->native_stop<0.f&&mark>0&&std::min({mark,a.native_immediate,m->native_immediate})>=.95f*std::max({.01f,a.native_ref,m->native_ref,a.native_continuation,m->native_continuation})){
        const float prior=m->native_stop;
        // Publish an ordinary EXIT through the existing combined-stop ABI;
        // no individual cached forecast or native bank row is altered.
        m->native_stop=-a.native_stop;
        if(getenv("TL_BUY_ECONOMIC_AUDIT"))fprintf(stderr,"BUY_ECONOMIC_EXIT %d %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n",f,j,mark,a.native_ref,a.native_immediate,a.native_continuation,m->native_ref,m->native_immediate,m->native_continuation,a.native_stop,prior);
      }
    }
// BUY-only bounded continuation commitment. A deferred ordinary
    // profit exit remains a pending proposal, not a lost authority.
    // Admission requires both native immediate forecasts already positive;
    // loss protection remains in its own inherited authority.
    const auto &tm=v.primary?v.primary->memo9:v.memo9;
    if(s==0&&v.ready7&&h.id==id&&h.j==j&&h.type==7&&tm.id==id&&tm.j==j&&tm.type==9&&h.value.native_stop_ready>0&&m->native_stop_ready>0){
      const auto &a=h.value;
      const int age=int(v.q[j].t-v.q[f].t);
      const float mark=hftgeom::cash(v.q,f,j,s)*.01f;
      const float anchor=v.profit_anchor;
      const float current=std::max({0.f,mark,a.native_immediate,m->native_immediate});
      const float future=std::min({a.native_ref,m->native_ref,tm.timed[1]});
      const float when=tm.timed[0];
      if(v.hold_decision_quote!=j){
        v.hold_decision_quote=j;v.hold_decision=0;
        const bool finite=std::isfinite(anchor)&&std::isfinite(current)&&std::isfinite(future)&&std::isfinite(when)&&std::isfinite(a.native_stop)&&std::isfinite(m->native_stop)&&std::isfinite(a.native_immediate)&&std::isfinite(m->native_immediate);
        const bool native_exit=finite&&age>=10000&&mark>0&&a.native_stop+m->native_stop>=0.f;
        const bool gate=native_exit&&std::min(a.native_immediate,m->native_immediate)>0.f&&when>=.5f&&age+1000.f+1000.f*when<=28000.f&&anchor>0&&current<.95f*anchor&&future>=anchor&&std::min(a.native_stop,m->native_stop)<0.f;
        if(v.hold_state==1){
          const bool target=std::min({mark,a.native_immediate,m->native_immediate})>=.95f*v.hold_target;
          const bool expired=v.q[j].t>=v.hold_due;
          if(target||expired){
            v.hold_state=2;v.hold_target=0.f;v.hold_due=-1;
            if(mark>0&&age>=10000&&std::isfinite(a.native_stop)&&std::isfinite(m->native_stop))v.hold_decision=1;
          }else if(native_exit){
            if(gate)v.hold_decision=-1;
            else{v.hold_state=2;v.hold_target=0.f;v.hold_due=-1;}
          }
        }else if(v.hold_state==0&&gate){
          v.hold_state=1;v.hold_due=v.q[j].t+int64_t(std::ceil(when*1000.f));v.hold_target=future;v.hold_decision=-1;
        }
        if(v.hold_decision&&getenv("TL_BUY_CONTRACT_AUDIT"))fprintf(stderr,"BUY_CONTRACT %d %d %d %.9g %.9g %.9g %.9g %lld %.9g\n",f,j,v.hold_decision,mark,anchor,future,when,(long long)v.hold_due,v.hold_target);
      }
      if(v.hold_decision==-1&&a.native_stop+m->native_stop>=0.f)m->native_stop=std::nextafter(-a.native_stop,-std::numeric_limits<float>::infinity());
      if(v.hold_decision==1&&a.native_stop+m->native_stop<0.f)m->native_stop=-a.native_stop;
    }
    // Both native BUY stop specialists must independently support a
    // cash-valued correction beyond their earlier out-of-episode errors.
    // Existing hold commitment, protection, timer, direction and order
    // ownership remain authoritative and untouched.
    if(s==0&&h.id==id&&h.j==j&&h.type==7&&tm.id==id&&tm.j==j&&tm.type==9&&v.ready7&&m->native_stop_ready>0&&h.value.native_stop_ready>0&&v.hold_decision==0&&hftgeom::cash(v.q,f,j,s)>0){
      const float prior=m->native_stop,x=h.value.native_stop;
      if(std::isfinite(x)&&std::isfinite(prior)){
        const int action=tl_temporal_buy::cooperate(h.temporal,tm.temporal,x+prior>=0.f);
        if(action){
          m->native_stop=action>0?-x:std::nextafter(-x,-std::numeric_limits<float>::infinity());
          if(getenv("TL_WF_TRACE"))fprintf(stderr,"BUY_TEMPORAL_VALUE %d %d %d %.9g %.9g %.9g %.9g\n",f,j,action,h.temporal.cash,tm.temporal.cash,h.temporal.error,tm.temporal.error);
        }
      }
    }
    // HFT07 and HFT09 continue through their original combined stop ABI.
    // This only resolves a SELL HOLD when the received quote's existing
    // HFT09 recovery risk signal is ready and HFT07 has independently
    // supplied its current native stopping forecast. The original positive
    // profit exit, protection, timer and one-position manager still own
    // execution. No change to entry or BUY logic.
    if(s==1&&v.ready7&&h.id==id&&h.j==j&&h.type==7&&tm.id==id&&tm.j==j&&tm.type==9&&h.value.native_stop_ready>0&&m->native_stop_ready>0&&tm.temporal.ready&&v.profit_anchor<=0.f){
      const float prior=m->native_stop,x=h.value.native_stop;
      if(std::isfinite(x)&&std::isfinite(prior)&&x+prior<0.f){
        m->native_stop=-x;
        if(getenv("TL_WF_TRACE")&&!v.primary)fprintf(stderr,"SELL_RECOVERY_EXIT %d %d %.9g %.9g %.9g %.9g\n",f,j,tm.temporal.cash,tm.temporal.error,x,prior);
      }
    }
    // Ordinary SELL profit close must be economically executable, not
    // just positive at the displayed mark. Both original specialists
    // must agree non-positive executable cash, calibrated HFT09 next
    // cash must be within its own adverse allowance, and corrected
    // HFT07 continuation must support waiting. Keep inherited recovery,
    // protection, timer and all entry/BUY authorities unchanged.
    if(s==1&&v.ready7&&h.id==id&&h.j==j&&h.type==7&&tm.id==id&&tm.j==j&&tm.type==9&&h.value.native_stop_ready>0&&m->native_stop_ready>0){
      const auto&a=h.value;const int age=int(v.q[j].t-v.q[f].t);
      const float x=a.native_stop,prior=tm.value.native_stop,mark=hftgeom::cash(v.q,f,j,s)*.01f;
      if(age>=10000&&age<28000&&mark>0.f&&std::isfinite(x)&&std::isfinite(prior)&&x+prior>=0.f&&
         std::isfinite(tm.timed[0])&&std::isfinite(tm.timed[1])&&tm.timed[1]>0.f&&
         a.native_immediate<=0.f&&tm.timed[0]<=0.f&&m->native_immediate<tm.timed[1]&&a.native_ref>std::max(0.f,m->native_immediate)){
        m->native_stop=std::nextafter(-x,-std::numeric_limits<float>::infinity());
        if(getenv("TL_WF_TRACE")&&!v.primary)fprintf(stderr,"SELL_EXECUTABLE_HOLD %d %d %.9g %.9g %.9g %.9g\n",f,j,mark,a.native_ref,m->native_immediate,tm.timed[1]);
      }
    }
    if(getenv("TL_WF_TRACE")&&!v.primary)fprintf(stderr,"WF_HFT 9 %d %d %d %d %d %.9g %.9g %.9g %.9g %.9g %d\n",id,f,s,j,hftgeom::cash(v.q,f,j,s),m->native_anchor,m->native_ref,m->native_immediate,m->native_continuation,m->native_stop,int(m->native_stop_ready));++v.h9requests;return 1;
   }return -1;
  }catch(const exception&e){cerr<<e.what()<<"\n";return -1;}}
};
