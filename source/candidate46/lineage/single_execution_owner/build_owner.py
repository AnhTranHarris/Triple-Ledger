from pathlib import Path
import subprocess
d=Path(__file__).resolve().parent;p=d.parent/'native_trailing'
s=(p/'driver.cpp').read_text()

# Candidate native ABI: availability is a manifest-derived bound, not a filename/calendar rule.
def exact(old,new):
 assert s.count(old)==1,old
 return s.replace(old,new)
s=exact('if(argc!=20)','if(argc!=21)')
s=exact('Tape t(argv[1]);int offset=stoi(argv[2]),n=stoi(argv[3]),batch=stoi(argv[9]);if(offset<0||n<2||batch<1||size_t(offset)+n>t.n)throw runtime_error("range");const Q*q=t.q+offset;',
 'int offset=stoi(argv[2]),n=stoi(argv[3]),batch=stoi(argv[9]);if(offset<0||n<2||batch<1||n!=owner.source_n||!owner.source)throw runtime_error("shared source range");const Q*q=owner.source;')
s=exact('string bank=filesystem::path(argv[6]).filename().string();if(bank!="four.bin"||q[0].t<1788220800000LL)throw runtime_error("QC bank not available at frontier (September or later)");','if(q[0].t<stoll(argv[20]))throw runtime_error("execution bank not yet causally eligible");')
s=exact('||m!=9)','||m<1||m>9)')
s=exact('UniqueHft hft(q,argv[13],out);','UniqueHft hft(q,argv[13],out,nullptr,stoi(argv[12]));')
s=exact('UniqueHft correction_hft(q,argv[13],out+".corrective",&hft);','UniqueHft correction_hft(q,argv[13],out+".corrective",&hft,stoi(argv[12]));')

s=s.replace('struct Lifecycle {int64_t id,fill,decision_quote,received_quote,time,side,units,unit_cash,kind;};','''#include <coroutine>
#include <utility>
#include "owner_abi.hpp"
using Lifecycle=OwnerEvent;
struct Task {
 struct promise_type {
  int result=-1;
  Task get_return_object(){return Task{std::coroutine_handle<promise_type>::from_promise(*this)};}
  std::suspend_always initial_suspend() noexcept{return {};}
  std::suspend_always final_suspend() noexcept{return {};}
  void return_value(int x){result=x;}
  void unhandled_exception(){result=-1;}
 };
 std::coroutine_handle<promise_type> h{};
 Task()=default;explicit Task(std::coroutine_handle<promise_type> x):h(x){}
 Task(Task&&x)noexcept:h(std::exchange(x.h,{})){}
 Task&operator=(Task&&x)noexcept{if(h)h.destroy();h=std::exchange(x.h,{});return *this;}
 ~Task(){if(h)h.destroy();}
};
struct Owner {
 Task task;OwnerPacket packet{};bool offered=false,ready=false;
 int entry_peer_d=-1;float entry_peer_cash[2]{},entry_peer_loss[2]{},entry_peer_profit_gain[2]{},entry_peer_profit_win[2]{},entry_peer_loss_severity[2]{};
 const Q*source=nullptr;int source_n=0;uintptr_t retired_page=0,mapping_start=0;int retire_cursor=0;uint64_t retired_bytes=0,retire_calls=0;int page_size=0;bool operational=false;
 void discard_replay_pages(int j){
  // Advisory file-backed residency only: no mutation or destruction of data.
  // Retain the authorized hour plus a two-minute guard and 1024 increment lag.
  // On Linux this releases duplicate RSS growth without limiting market intelligence.
  if(!operational||j<65536||j%65536||page_size<=0)return;
  int end=j-1024;auto cutoff=source[j].t-3720000LL;
  const Q*last=std::lower_bound(source+retire_cursor,source+end,cutoff,[](const Q&x,int64_t t){return x.t<t;});retire_cursor=int(last-source);
  auto page=(uintptr_t(last)/page_size)*page_size;
  if(page>retired_page){if(madvise((void*)retired_page,page-retired_page,MADV_RANDOM)!=0)throw runtime_error("retired mapping advice");retired_bytes+=page-retired_page;retired_page=page;}
  if(retired_page>mapping_start){if(madvise((void*)mapping_start,retired_page-mapping_start,MADV_DONTNEED)!=0)throw runtime_error("retired mapping release");++retire_calls;}
 }
 int awaiting=-1,completed=-1,count=0;OwnerEvent events[2]{};OwnerSnapshot snapshot{};
 using SnapshotFn=int(*)(void*,OwnerSnapshot*);SnapshotFn snapshot_fn=nullptr;uint64_t snapshot_refreshes=0,snapshot_demands=0,snapshot_oracle_checks=0;OwnerSnapshot eager_oracle{};
 uint64_t projected=0,broad_only=0,steps=0,views=0,native_ns=0;uint64_t phase[7]{};OwnerViews view_fn=nullptr;void*view_handle=nullptr;
};''')
s=s.replace('bool publish_actual=true;', 'bool publish_actual=true;Owner* owner=nullptr;')
s=s.replace('r.output.write((const char*)e,sizeof *e);return bool(r.output);','''if(r.owner){if(r.owner->count==2)return 0;r.owner->events[r.owner->count++]=*e;}
  r.output.write((const char*)e,sizeof *e);return bool(r.output);''')
s=s.replace('int main(int argc,char**argv){try{','Task run_owner(Owner&owner,int argc,char**argv){try{')
s=s.replace('("configure_governor")(3,calendar.data(),calendar.size());','("configure_governor")(getenv("TL_R03_GOVERNOR")?2:3,calendar.data(),calendar.size());')
s=s.replace('Receiver sink(links,out);','Receiver sink(links,out);sink.owner=&owner;')
a=s.index(' struct Source{');b=s.index('  if(exact){',a)
s=s[:a]+''' uint64_t source_rows=0,source_selected=0,source_overlap=0,source_qualified=0;
 double wait_s=0;
 auto snapshot=engine.fn<int(*)(void*,OwnerSnapshot*)>("hg_owner_live_snapshot");
 owner.snapshot_fn=snapshot;owner.view_fn=engine.fn<OwnerViews>("hg_owner_book_views");owner.view_handle=engine.handle;
 for(int base=0;base<n;base+=batch){for(int i=base;i<min(n,base+batch);i++){
  owner.awaiting=i;owner.ready=true;co_await std::suspend_always{};
  const auto&src=owner.packet;bool exact=owner.offered;
  if(exact&&src.d+1!=i)throw runtime_error("source frontier");
'''+s[b:]
s=s.replace('   read_source();\n','')
anchor='''  if(i+1<n&&broad){'''
assert s.count(anchor)==1
# snapshot after all policies are executed, before yielding the next quote.
a=s.index('\n }\n if(paired&&!drain',s.index(anchor))
s=s[:a]+'''
  // Settlement owns balance; source offers demand complete marked state.
  if(i==0||owner.count){if(!snapshot(engine.handle,&owner.snapshot))throw runtime_error("owner snapshot");++owner.snapshot_refreshes;}
  static const bool snapshot_oracle=getenv("TL_SNAPSHOT_ORACLE")!=nullptr;
  if(snapshot_oracle){if(!snapshot(engine.handle,&owner.eager_oracle)||owner.eager_oracle.bal!=owner.snapshot.bal)throw runtime_error("balance oracle");++owner.snapshot_oracle_checks;}
  owner.completed=i;owner.steps++;owner.offered=false;
'''+s[a:]
a=s.index(' while(input&&src.d==-2');b=s.index(' engine.finish();',a)
s=s[:a]+s[b:]
# Whole-owner phase audit: enable explicitly, no clock calls per phase otherwise.
s=exact(' const auto&src=owner.packet;bool exact=owner.offered;',""" const auto&src=owner.packet;bool exact=owner.offered;
  static const bool profile=getenv("TL_OWNER_PHASE_PROFILE")!=nullptr;
  auto phase_start=profile?chrono::steady_clock::now():chrono::steady_clock::time_point{};
  auto mark=[&](int k){if(profile){auto end=chrono::steady_clock::now();owner.phase[k]+=chrono::duration_cast<chrono::nanoseconds>(end-phase_start).count();phase_start=end;}};
""")
s=exact('  links.expire(q[i].t);','  mark(0);links.expire(q[i].t);')
s=exact('   if(i){if(!step(observer->handle','   mark(1);if(i){if(!step(observer->handle')
s=exact('}else if(i)engine.advance(i+1);trail_frames.retire(sink.active?sink.live.ordinal:-1,correction.active?correction.live.ordinal:-1);virt.advance(i,links,&parent);hold.advance(i,sink);','}else if(i)engine.advance(i+1);trail_frames.retire(sink.active?sink.live.ordinal:-1,correction.active?correction.live.ordinal:-1);mark(2);virt.advance(i,links,&parent);mark(3);hold.advance(i,sink);mark(4);')
s=exact('  bool broad=predictor.update(q[i],side,hash,pub,peer);','  bool broad=predictor.update(q[i],side,hash,pub,peer);mark(5);')
s=exact('  owner.completed=i;owner.steps++;owner.offered=false;', '  owner.completed=i;owner.steps++;owner.offered=false;mark(6);')
s=s.replace('engine.export_results(out);','''engine.export_results(out);
 {ofstream f(out+".ledger_window.json");f<<"{\\"quote_limit\\":"<<virt.market.cap<<",\\"normal_benchmark\\":"<<virt.market.normal_benchmark<<",\\"peak\\":"<<virt.market.peak<<",\\"resident\\":"<<(virt.market.next-virt.market.front)<<",\\"time_retired\\":"<<virt.market.time_retired<<",\\"count_retired\\":"<<virt.market.count_retired<<",\\"censored_outside_window\\":"<<virt.capacity_censored<<"}\\n";}

 auto memory_stat=engine.fn<int64_t(*)(void*,int)>("hg_pair_memory_stat");
 auto memory_report=[&](Engine&e){fprintf(stderr,"PAIR_MEMORY resident=%lld peak=%lld packet_bytes=%lld context_bytes=%lld\\n",(long long)memory_stat(e.handle,0),(long long)memory_stat(e.handle,1),(long long)memory_stat(e.handle,2),(long long)memory_stat(e.handle,3));};
 memory_report(engine);if(paired)memory_report(*observer);
 auto rolled=engine.fn<int64_t(*)(void*,int)>("hg_rolling_book_stat");
 {ofstream f(out+".rolling.json");auto emit=[&](Engine&e){f<<"[";for(int i=0;i<8;i++){if(i)f<<",";f<<rolled(e.handle,i);}f<<"]";};f<<"{\\"actual\\":";emit(engine);if(paired){f<<",\\"observer\\":";emit(*observer);}f<<"}\\n";}
''')
s=s.replace('return 0;\n }catch(exception&e){cerr<<e.what()<<"\\n";return 1;}}','co_return 0;\n }catch(exception&e){cerr<<e.what()<<"\\n";co_return 1;}}')
assert 'co_return 0' in s
s+='''
extern "C" void* owner_create_from_source(int argc,char**argv,const Q*source,int n){
 try{if(!source||n<2)return nullptr;auto o=std::make_unique<Owner>();o->source=source;o->source_n=n;o->page_size=int(sysconf(_SC_PAGESIZE));if(o->page_size>0)o->mapping_start=o->retired_page=(uintptr_t(source)/o->page_size)*o->page_size;o->operational=op_sink::operational();o->task=run_owner(*o,argc,argv);o->task.h.resume();if(o->task.h.done()||!o->ready)return nullptr;return o.release();}catch(...){return nullptr;}
}
extern "C" int owner_offer(void*p,const OwnerPacket*x){
 if(!p||!x)return 0;auto&o=*static_cast<Owner*>(p);
 if(o.offered||o.awaiting!=x->d+1)return 0;o.packet=*x;o.offered=true;return 1;
}
extern "C" int owner_publish_source_evidence(void*p,int d,float buy_cash,float sell_cash,float independent_loss,float peer_loss,float buy_gain,float sell_gain,float buy_win,float sell_win,float buy_severity,float sell_severity){
 if(!p)return 0;auto&o=*static_cast<Owner*>(p);
 if(!o.offered||o.awaiting!=d+1||o.packet.d!=d||o.entry_peer_d!=-1||
    !std::isfinite(buy_cash)||!std::isfinite(sell_cash)||!std::isfinite(independent_loss)||!std::isfinite(peer_loss)||
    !std::isfinite(buy_gain)||!std::isfinite(sell_gain)||!std::isfinite(buy_win)||!std::isfinite(sell_win)||!std::isfinite(buy_severity)||!std::isfinite(sell_severity))return 0;
 o.entry_peer_d=d;o.entry_peer_cash[0]=buy_cash;o.entry_peer_cash[1]=sell_cash;o.entry_peer_loss[0]=independent_loss;o.entry_peer_loss[1]=peer_loss;
 o.entry_peer_profit_gain[0]=buy_gain;o.entry_peer_profit_gain[1]=sell_gain;
 o.entry_peer_profit_win[0]=buy_win;o.entry_peer_profit_win[1]=sell_win;
 o.entry_peer_loss_severity[0]=std::max(0.f,buy_severity);o.entry_peer_loss_severity[1]=std::max(0.f,sell_severity);return 1;
}
extern "C" int owner_step(void*p,int j,int source_ordinal,OwnerEvent*out,OwnerSnapshot*snapshot){
 if(!p||!out||!snapshot)return -1;auto&o=*static_cast<Owner*>(p);
 if(o.task.h.done()||o.awaiting!=j||o.offered!=(source_ordinal>=0))return -1;
 o.count=0;static const bool time_steps=getenv("TL_OWNER_PHASE_PROFILE")||getenv("TL_OWNER_STEP_PROFILE");if(time_steps){auto start=chrono::steady_clock::now();o.task.h.resume();o.native_ns+=chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now()-start).count();}else o.task.h.resume();if(o.completed!=j|| (o.task.h.done()&&o.task.h.promise().result!=0))return -1;
 for(int k=0;k<o.count;k++){out[k]=o.events[k];if(out[k].kind==1){if(source_ordinal>=0)++o.projected;else ++o.broad_only;}}
 snapshot->bal=o.snapshot.bal;o.discard_replay_pages(j);return o.count;
}
extern "C" int owner_views(void*p,int j,int64_t t,int64_t*dual,int64_t*loss,OwnerSnapshot*current){
 if(!p)return 0;auto&o=*static_cast<Owner*>(p);
 if(o.task.h.done()||o.completed!=j||!o.view_fn||!o.snapshot_fn||!current)return 0;
 if(!o.snapshot_fn(o.view_handle,current)||current->bal!=o.snapshot.bal)return 0;
 if(o.snapshot_oracle_checks&&memcmp(current,&o.eager_oracle,sizeof(OwnerSnapshot)))return 0;
 ++o.snapshot_demands;
 if(!o.view_fn(o.view_handle,j,t,dual,loss))return 0;++o.views;return 1;
}
extern "C" int64_t owner_stat(void*p,int k){auto&o=*static_cast<Owner*>(p);switch(k){case 0:return o.steps;case 1:return o.projected;case 2:return o.broad_only;case 3:return o.task.h.done()?o.task.h.promise().result:-1;case 4:return o.views;case 5:return o.native_ns;case 13:return o.retired_bytes;case 14:return o.retire_calls;case 15:return o.snapshot_refreshes;case 16:return o.snapshot_demands;case 17:return o.snapshot_oracle_checks;default:return k>=6&&k<13?o.phase[k-6]:-1;}}
extern "C" void owner_free(void*p){delete static_cast<Owner*>(p);}
'''
import sys
training="--training-only" in sys.argv
sys.path.insert(0,str(d.parent/'production_owner'))
from rewrite import production
s=production(s)
if training:
 # Only the dedicated research artifact has a maturity sink. Keep the
 # exact live policy code and add current issued/fill evidence, never an archive.
 s=exact('struct Issue {int d=-1,side=-1,ordinal=-1;};', """struct Issue {int d=-1,side=-1,ordinal=-1;
 int64_t decision_ms=-1;bool has_broad=false,has_source=false;
 Frame frame{};double pred[2]{};float source_frame[16]{},context[32]{},source_basis[480]{};
 };""")
 # sink header must precede the Receiver, not only the later ProductionVirtual.
 s=exact('#include "owner_abi.hpp"', '#include "owner_abi.hpp"\n#include "../mature_training/sink.hpp"')
 s=exact('Owner* owner=nullptr;', 'Owner* owner=nullptr;int64_t train_fill_ms=-1;')
 s=exact('r.live=r.pending;r.active=true;++r.fills;', 'r.live=r.pending;r.active=true;++r.fills;r.train_fill_ms=e->time;')
 s=exact('r.active=false;++r.settled;', """if(r.owner){
 const int64_t outcome[]={e->id,e->side,e->units,e->unit_cash};
 const int32_t flags[]={r.live.has_broad,r.live.has_source,r.live.frame.sources,r.live.frame.primary,r.live.frame.eligible};
 tl_mature::send(0,0,int(e->id),int(e->decision_quote),int(e->fill),int(e->side),tl_mature::family,int(e->received_quote),r.live.decision_ms,r.train_fill_ms,e->time,r.live.frame.primary,r.live.frame.x,r.live.frame.legacy,flags,r.live.pred,r.live.source_frame,r.live.context,r.live.source_basis,outcome);
 }r.active=false;++r.settled;""")
 s=exact('int parent_group=0;double pred[2]{};', 'int parent_group=0;double pred[2]{};Frame training_frame{};')
 s=exact('Frame training_frame{};','Frame training_frame{};float context[32]{};mpwinner::RoleBook*winner=nullptr;ProductionVirtual*virtual_owner=nullptr;')
 s=exact('chosen=better(a,b);parent_group=g;', '''chosen=better(a,b);
  context[0]=a;context[1]=b;context[2]=score[0];context[3]=score[1];
  context[4]=books.profit(g,0);context[5]=books.profit(g,1);context[6]=books.state.loss(g,0);context[7]=books.state.loss(g,1);
  winner->publish(context,g);context[14]=y[4];context[15]=y[12];
  chosen=better(a+.20*context[8]+.15*context[9],b-.20*context[8]-.15*context[9]);
  virtual_owner->geometry(context);parent_group=g;''')
 s=exact('Prediction predictor(q,argv[5],argv[6],parent);','Prediction predictor(q,argv[5],argv[6],parent);predictor.winner=&virt.winner;predictor.virtual_owner=&virt;')
 s=exact('const auto&src=owner.packet;bool exact=owner.offered;', '''auto&src=owner.packet;bool exact=owner.offered;
  float source_context[32]{};
  if(exact&&src.chosen>=0){
   source_context[0]=src.chosen==0?1:0;source_context[1]=src.chosen==1?1:0;
   virt.winner.publish(source_context,5);virt.geometry(source_context);
  }''')
 s=exact('virt.advance(i,parent);mark(3);mark(4);','''for(int k=0;k<owner.count;k++)if(owner.events[k].kind==1){
   int g=sink.live.has_broad?sourceGroup(sink.live.frame.sources,sink.live.frame.primary):5;
   virt.actual_fill(int(owner.events[k].fill),g,sink.live.has_broad,sink.live.pred);
   if(!mp_context(engine.handle,int(owner.events[k].id),sink.live.context))throw runtime_error("winner role context bind");
  }
  virt.advance(i,parent);mark(3);mark(4);''')

 s=exact('auto f=p.make(&heritage,eligible);auto y=model.predict(f);','auto f=p.make(&heritage,eligible);training_frame=f;auto y=model.predict(f);')
 s=exact('SharedDirection parent;Receiver sink(out);','tl_mature::family=stoi(argv[12]);SharedDirection parent;Receiver sink(out);')
 s=exact('sink.pending={i-1,src.chosen,ord};','sink.pending={i-1,src.chosen,ord};sink.pending.decision_ms=q[i-1].t;')
 s=exact('trail_frames.put(ord,src.frame);','trail_frames.put(ord,src.frame);sink.pending.has_source=true;copy_n(src.frame,16,sink.pending.source_frame);copy_n(source_context,32,sink.pending.context);if(!source_capture(q[i-1].t,sink.pending.source_basis))throw runtime_error("native source teaching basis clock");')
 s=exact('sink.pending={i,side,ord};','sink.pending={i,side,ord};sink.pending.decision_ms=q[i].t;sink.pending.has_broad=true;sink.pending.frame=predictor.training_frame;copy_n(predictor.pred,2,sink.pending.pred);copy_n(predictor.context,32,sink.pending.context);')
if training:
 s=exact('q[0].t<v.front().start','q[0].t<(getenv("TL_SHADOW20_FROZEN_CURRENT")?1767225600000LL:v.front().start)')
 s=exact('bool eligible=q.t>=1780272000000LL;','bool eligible=getenv("TL_SHADOW20_FROZEN_CURRENT")||q.t>=1780272000000LL;')
 # External received-frame observer (actual lane only, research-only).
 s=exact('Engine engine(argv[4],q,n,cap,configure);','''Engine engine(argv[4],q,n,cap,configure);
 if(engine.fn<int(*)()>("hg_shadow20_fixed_lot_probe")()!=11)throw runtime_error("research lot probe");
 auto mp_context=engine.fn<int(*)(void*,int,const float*)>("hg_mp_context");
 auto teachlib=dlopen(argv[10],RTLD_NOW|RTLD_LOCAL);
 if(!teachlib)throw runtime_error("native source teaching library");
 auto source_capture=reinterpret_cast<int(*)(int64_t,float*)>(dlsym(teachlib,"native_r99_mature_capture"));
 if(!source_capture)throw runtime_error("native source teaching basis ABI");
 if(const char*path=getenv("TL_WINNER_PATH")){
  std::vector<float> w(2*12*4096*4);std::ifstream f(path,std::ios::binary);
  if(!f.read((char*)w.data(),w.size()*sizeof(float))||f.peek()!=EOF||!engine.fn<int(*)(void*,const float*,const uint64_t*)>("hg_mp_path_bind")(engine.handle,w.data(),nullptr))throw runtime_error("winner lifecycle bank");
 }''')
 s=exact('owner.completed=i;owner.steps++;owner.offered=false;mark(6);','''if(i>0){
  if(i+1==n||q[i].t/1000!=q[i-1].t/1000){
   int8_t clock=0;
   tl_mature::send(33,0,-1,i-1,i,-1,tl_mature::family,i,q[i-1].t,q[i].t,q[i].t,0,clock);
  }
 }
 owner.completed=i;owner.steps++;owner.offered=false;mark(6);''')
if training:
 s=exact('engine.finish();fprintf(stderr,',r'''engine.finish();
 {std::ofstream f(out+".winner_book.json");f<<"{\"mature\":"<<virt.winner.mature<<",\"expired\":"<<virt.winner.expired<<",\"peak\":"<<virt.winner.peak<<",\"resident\":"<<virt.winner.live.size()<<"}\n";}
 {auto stat=engine.fn<uint64_t(*)(void*,int)>("hg_shadow20_policy_stat");
  std::ofstream r(out+".shadow20_policy.json");
  r<<"{\"consulted\":"<<stat(engine.handle,0)<<",\"hold_deferrals\":"<<stat(engine.handle,1)<<",\"profit_exit_requests\":"<<stat(engine.handle,2)<<"}\n";}
 fprintf(stderr,''')
if not training:
 s=exact('auto y=model.predict(f);','auto y=model.predict_active(f);')
if training:
 from entry_arbitration import repair
 s=repair(s)
 s=exact('hft.advance(i,sink.active?sink.live.d+1:-1,sink.active?sink.live.side:-1,sink.active?2*sink.live.ordinal+sink.live.side:-1);','hft.advance(i,sink.active?sink.live.d+1:-1,sink.active?sink.live.side:-1,sink.active?2*sink.live.ordinal+sink.live.side:-1,sink.active&&sink.live.has_broad?sink.live.pred[sink.live.side]:0.);')
 s=exact('correction_hft.advance(i,correction.active?correction.live.d+1:-1,correction.active?correction.live.side:-1,correction.active?2*correction.live.ordinal+correction.live.side:-1);','correction_hft.advance(i,correction.active?correction.live.d+1:-1,correction.active?correction.live.side:-1,correction.active?2*correction.live.ordinal+correction.live.side:-1,correction.active&&correction.live.has_broad?correction.live.pred[correction.live.side]:0.);')
 s=exact('if(entry_audit)fprintf(stderr,"ENTRY_ARBITRATION %d %d %d %d %.9g %.9g\\n",i-1,chosen,broad_side,source_side,broad_margin,source_margin);','if(entry_audit){fprintf(stderr,"ENTRY_ARBITRATION %d %d %d %d %.9g %.9g\\n",i-1,chosen,broad_side,source_side,broad_margin,source_margin);fprintf(stderr,"ENTRY_PROFIT_PRIOR %d %d %.9g\\n",i-1,chosen,sink.pending.has_broad?sink.pending.pred[chosen]:0.);}')

if training:
 s=exact('#include "owner_abi.hpp"', '#include "owner_abi.hpp"\n#include "settlement_entry.hpp"')
 s=exact('int64_t train_fill_ms=-1;', 'int64_t train_fill_ms=-1;tl_settle::State last_settlement;')
 s=exact('}r.active=false;++r.settled;', '}r.last_settlement.finished(e->time,int(e->side),int(e->unit_cash),r.live.has_broad?r.live.pred[e->side]:0.);r.active=false;++r.settled;')
 s=exact('double wait_s=0;\n Issue broad_pending;', 'double wait_s=0;tl_settle::Bank settlement_bank;\n Issue broad_pending;')
 s=exact('   sink.pending.side=chosen;', '''   // Correct only fresh flat-account decisions after an observed settlement.
   // All inherited geometry, peak forecasts, source offers and exit authority remain.
   int settlement_geometry_side=-1;\n   sink.last_settlement.expire(q[i-1].t);
   if(!sink.active&&sink.last_settlement.ready(q[i-1].t)&&(settlement_bank.fitted||settlement_bank.trace)){
    const double base=(chosen==0?1.:-1.)*std::max(1e-5,std::abs(broad_margin+source_margin));
    auto design=tl_settle::Bank::design(sink.last_settlement,q[i-1].t,sink.pending.frame.x.data(),have_broad,sink.pending.context,sink.pending.source_frame,have_source,broad_margin,source_margin,base);
    if(settlement_bank.trace)tl_mature::send(34,0,ord,i-1,i,chosen,tl_mature::family,i,q[i-1].t,q[i].t,q[i].t,0,base,design);
    if(settlement_bank.fitted){const double v=base+settlement_bank.score(design);if(v>0)chosen=0;else if(v<0)chosen=1;}
   }
   sink.pending.side=chosen;''')
 s=exact('for(int k=0;k<owner.count;k++)if(owner.events[k].kind==1){','''for(int k=0;k<owner.count;k++)if(owner.events[k].kind==1){
   if(settlement_bank.trace){const auto&e=owner.events[k];int8_t yes=1;tl_mature::send(35,0,int(e.id),int(e.decision_quote),int(e.fill),int(e.side),tl_mature::family,i,q[i-1].t,q[i].t,q[i].t,0,yes);}''')
 s=exact(' owner.completed=i;owner.steps++;owner.offered=false;mark(6);',' sink.last_settlement.expire(q[i].t);correction.last_settlement.expire(q[i].t);\n owner.completed=i;owner.steps++;owner.offered=false;mark(6);')

if training:
 s=exact('Frame frame{};double pred[2]{};float source_frame[16]{},context[32]{},source_basis[480]{};', 'Frame frame{};double pred[2]{};float source_frame[16]{},context[32]{},source_basis[480]{},stop_context[8]{};int64_t stop_expiry=-1;')
 s=exact('if(settlement_bank.fitted){const double v=base+settlement_bank.score(design);if(v>0)chosen=0;else if(v<0)chosen=1;}','''if(settlement_bank.fitted){
     double inc=settlement_bank.score(design),v=base+inc;
     // Settlement intelligence retains its learned authority when the native
     // market vote agrees. A reversal requires independent corroboration
     // from market geometry, not a prior trade's realized PnL.
     if(settlement_bank.market_fitted&&base*v<0.){
       const double independent=base+settlement_bank.market_score(design);
       const bool veto=std::isfinite(independent)&&independent*base>0.;
       if(entry_audit)fprintf(stderr,"MARKET_AUTHORITY %d %.9g %.9g %.9g %d\\n",i-1,base,v,independent,int(veto));
       if(veto){v=independent;inc=v-base;}
       else if(have_broad&&!have_source&&sink.pending.entry.current_geometry_side==chosen){
        settlement_geometry_side=chosen;v=base;inc=0.;
        if(entry_audit)fprintf(stderr,"SETTLEMENT_NATIVE_CORROBORATION %d %d %.9g %.9g\\n",i-1,chosen,base,independent);
       }
     }
     if(v>0)chosen=0;else if(v<0)chosen=1;
     const auto&st=sink.last_settlement;const float a=1.f/(1.f+float(q[i-1].t-st.time)/30000.f);
     const float dir=chosen==0?1.f:-1.f;const float prev=st.side==0?1.f:-1.f;
     const float c[]={a,a*prev,a*tl_settle::z(st.cash),a*tl_settle::z(st.cash-st.prior),a*tl_settle::z(float(q[i-1].t-st.time)*.001f),a*tl_settle::z(float(dir*v)),a*tl_settle::z(float(dir*inc)),a*prev*dir};
     std::copy_n(c,8,sink.pending.stop_context);sink.pending.stop_expiry=st.time+120000;
    }''')
 s=exact('   sink.pending.side=chosen;', '''   sink.pending.side=chosen;
   if(entry_audit){fprintf(stderr,"ENTRY_STOP_CONTEXT %d %d %lld",i-1,chosen,(long long)sink.pending.stop_expiry);for(float v:sink.pending.stop_context)fprintf(stderr," %.9g",v);fprintf(stderr,"\\n");}''')
 s=exact('sink.active&&sink.live.has_broad?sink.live.pred[sink.live.side]:0.);','sink.active&&sink.live.has_broad?sink.live.pred[sink.live.side]:0.,sink.active?sink.live.stop_context:nullptr,sink.active?sink.live.stop_expiry:-1);')
 s=exact('correction.active&&correction.live.has_broad?correction.live.pred[correction.live.side]:0.);','correction.active&&correction.live.has_broad?correction.live.pred[correction.live.side]:0.,correction.active?correction.live.stop_context:nullptr,correction.active?correction.live.stop_expiry:-1);')
 s=exact('r.live.has_broad?r.live.pred[e->side]:0.);r.active=false;', 'r.live.has_broad?r.live.pred[e->side]:0.);std::fill_n(r.live.stop_context,8,0.f);r.live.stop_expiry=-1;r.active=false;')
 s=exact('sink.last_settlement.expire(q[i].t);correction.last_settlement.expire(q[i].t);','''sink.last_settlement.expire(q[i].t);correction.last_settlement.expire(q[i].t);
 auto retire_stop=[&](Issue&x){if(x.stop_expiry>=0&&q[i].t>x.stop_expiry){std::fill_n(x.stop_context,8,0.f);x.stop_expiry=-1;}};
 retire_stop(sink.live);retire_stop(sink.pending);retire_stop(correction.live);retire_stop(correction.pending);''')

if training:
 s=exact(' Issue broad_pending;', ' Issue broad_pending; const int warmup_quotes=getenv("TL_REPLAY_WARMUP_QUOTES")?stoi(getenv("TL_REPLAY_WARMUP_QUOTES")):0; if(warmup_quotes<0||warmup_quotes>=n)throw runtime_error("warmup boundary");')
 s=exact('  if(have_broad||have_source){', '''  if(i<warmup_quotes){
    if(have_source){++source_qualified;source_overlap+=have_broad;}broad_pending=Issue{};
  }else if(have_broad||have_source){''')

if training:
 # Use the SAME native specialist forecast on demand when the independent
 # source admits a quote that did not trigger broad. The shared geometry was
 # already advanced on the decision quote, and is not advanced a second time.
 s=exact('  if(!p.next(q))return false;\n  bool eligible=', '  if(!p.next(q))return false;return forecast(q,chosen);\n }\n bool forecast(Q q,int&chosen){\n  bool eligible=')
 s=exact('  const bool have_broad=broad_pending.d>=0;', '  bool have_broad=broad_pending.d>=0;const bool original_broad=have_broad;')
 s=exact('  const bool have_source=exact&&src.chosen>=0;',r"""  const bool have_source=exact&&src.chosen>=0;
  if(i>=warmup_quotes&&have_source&&!have_broad){
    if(i<1||predictor.p.cursor!=size_t(i-1)||virt.market.next!=size_t(i))throw runtime_error("source demand forecast frontier");
    int side=-1;predictor.forecast(q[i-1],side);
    broad_pending.d=i-1;broad_pending.side=side;broad_pending.decision_ms=q[i-1].t;
    broad_pending.has_broad=true;broad_pending.frame=predictor.training_frame;
    copy_n(predictor.pred,2,broad_pending.pred);copy_n(predictor.context,32,broad_pending.context);
    have_broad=true;
    if(entry_audit)fprintf(stderr,"SOURCE_BROAD_DEMAND %d %d %.9g %.9g\n",i-1,side,predictor.pred[0],predictor.pred[1]);
  }""")
 s=exact('++source_qualified;source_overlap+=have_broad;\n    sink.pending.has_source=true;', '++source_qualified;source_overlap+=original_broad;\n    sink.pending.has_source=true;')

if training:
 s=exact('training_frame=f;auto y=model.predict(f);double score[2];',r"""training_frame=f;auto y=model.predict(f);double score[2];
  if(getenv("TL_WF_TRACE")){fprintf(stderr,"WF_HEADS %zu %d %d",p.cursor,f.sources,f.primary);for(double v:y)fprintf(stderr," %.9g",v);for(float v:f.legacy)fprintf(stderr," %.9g",v);fprintf(stderr,"\n");}""")
 s=exact('  if(i<warmup_quotes){',r"""  if(getenv("TL_WF_TRACE")&&i>0)fprintf(stderr,"WF_CLOCK %d %lld %d %d %d %d %d %lld\n",i-1,(long long)q[i-1].t,int(have_broad),int(have_source),int(sink.active),sink.active?sink.live.side:-1,sink.active?sink.live.d+1:-1,(long long)sink.last_settlement.time);
  if(i<warmup_quotes){""")

# Assessment-only order admission; all native forecasts and lifecycle rules remain intact.
if training:
 s=exact('if(warmup_quotes<0||warmup_quotes>=n)throw runtime_error("warmup boundary");', '''if(warmup_quotes<0||warmup_quotes>=n)throw runtime_error("warmup boundary");
 const char* assessment_end_env=getenv("TL_ASSESSMENT_END_QUOTE");
 if(!assessment_end_env)throw runtime_error("assessment boundary required");
 const int assessment_end_quote=stoi(assessment_end_env);
 if(assessment_end_quote<=warmup_quotes||assessment_end_quote>n)throw runtime_error("assessment boundary out of range");
 uint64_t blocked_cooldown=0,blocked_tail=0;''')
 s=exact('  if(i<warmup_quotes){', '''  const bool cooldown=i>0&&sink.last_settlement.time>=0&&q[i-1].t<sink.last_settlement.time+30000;
  if((have_broad||have_source)&&i>=warmup_quotes){
    if(i>=assessment_end_quote)++blocked_tail;
    else if(cooldown)++blocked_cooldown;
  }
  if(i<warmup_quotes||i>=assessment_end_quote||cooldown){''')
 s=exact('engine.finish();',r'''engine.finish();
 fprintf(stderr,"ASSESSMENT_GATE blocked_cooldown=%llu blocked_tail=%llu end=%d\n",(unsigned long long)blocked_cooldown,(unsigned long long)blocked_tail,assessment_end_quote);''')

if training:
 s=exact('chosen=better(a+.20*context[8]+.15*context[9],b-.20*context[8]-.15*context[9]);','chosen=better(a+(0.0607502484623356)*context[8]+(-0.099547478016534796)*context[9],b-(0.0607502484623356)*context[8]-(-0.099547478016534796)*context[9]);')
 s=exact('broad_margin=double(c[0])-c[1]+.40*c[8]+.30*c[9];','broad_margin=double(c[0])-c[1]+(0.1215004969246712)*c[8]+(-0.19909495603306959)*c[9];')


# External-only witness. No extra forecasting, no order authority, schedule or teacher.
if training:
 s=exact('virtual_owner->geometry(context);parent_group=g;',r"""virtual_owner->geometry(context);parent_group=g;
  if(const char* path=getenv("TL_ENTRY_FULL_FRAME")){
   static FILE*trace=fopen(path,"wb");if(!trace)throw runtime_error("full entry frame trace");
   int32_t meta[]={int32_t(p.cursor),f.sources,f.primary,chosen,int(f.eligible)};
   fwrite(meta,sizeof(int32_t),5,trace);
   fwrite(f.x.data(),sizeof(float),1714,trace);fwrite(f.legacy.data(),sizeof(float),18,trace);
   fwrite(context,sizeof(float),32,trace);for(auto a:y){float z=float(a);fwrite(&z,sizeof(float),1,trace);}
  }""")
 s=exact('  const bool cooldown=i>0&&sink.last_settlement.time>=0&&q[i-1].t<sink.last_settlement.time+30000;',r"""  const bool cooldown=i>0&&sink.last_settlement.time>=0&&q[i-1].t<sink.last_settlement.time+30000;
  if(const char*path=getenv("TL_ENTRY_FULL_CLOCK")){
   static FILE*trace=fopen(path,"wb");if(!trace)throw runtime_error("full entry clock trace");
   int64_t meta[]={i-1,i>0?q[i-1].t:-1,int(original_broad),int(have_broad),int(exact),exact?src.chosen:-1,int(have_source),int(sink.active),sink.active?sink.live.side:-1,sink.active?sink.live.d+1:-1,sink.last_settlement.time,int(cooldown),broad_pending.d,broad_pending.side,engine.offer_n};
   fwrite(meta,sizeof(int64_t),15,trace);
   float sf[16]{};if(exact)std::copy_n(src.frame,16,sf);fwrite(sf,sizeof(float),16,trace);
  }""")


# Research-only original LN family reconnection: one current causal observation,
# direction-specific specialist credits at the existing score cooperation.
if training:
 s=exact('#include "owner_abi.hpp"', '#include "owner_abi.hpp"\n#include "ln_entry_credit.hpp"')
 s=exact('Frame training_frame{};', 'Frame training_frame{};std::unique_ptr<ln_current::Source> ln;int64_t ln_ordinal=0;')
 s=exact('predictor.virtual_owner=&virt;', 'predictor.virtual_owner=&virt;const char* ln_root=getenv("TL_LN_MODEL_ROOT");if(!ln_root)throw runtime_error("LN original model root required");predictor.ln=std::make_unique<ln_current::Source>(ln_root);')
 s=exact('if(!p.next(q))return false;return forecast(q,chosen);', 'ln->receive(ln_ordinal++,q.t,q.b,q.a);if(!p.next(q))return false;return forecast(q,chosen);')
 s=exact('int g=sourceGroup(f.sources,f.primary);double a=', 'ln_current::entry_credit(ln->frame(),score);int g=sourceGroup(f.sources,f.primary);double a=')

# Source publication is consumed at the existing arbitration only after the
# native current-frontier cooperative adviser callback.
if training:
 s=exact('if(o.task.h.done()||o.awaiting!=j||o.offered!=(source_ordinal>=0))return -1;',
         'if(o.task.h.done()||o.awaiting!=j||o.offered!=(source_ordinal>=0)||(o.offered&&o.entry_peer_d!=j-1))return -1;')
 s=exact('owner.completed=i;owner.steps++;owner.offered=false;mark(6);',
         'owner.completed=i;owner.steps++;owner.offered=false;owner.entry_peer_d=-1;std::fill_n(owner.entry_peer_cash,2,0.f);std::fill_n(owner.entry_peer_loss,2,0.f);std::fill_n(owner.entry_peer_profit_gain,2,0.f);std::fill_n(owner.entry_peer_profit_win,2,0.f);std::fill_n(owner.entry_peer_loss_severity,2,0.f);mark(6);')
 s=exact('const double combined=broad_margin+source_margin;',r"""const double polarity=source_side==0?1.:-1.;
     // Conditional source quality (relative gain/probability terms) alone is not
     // absolute net cash. A destructive-source contrast points TOWARD loss,
     // hence its sign must be inverted when evaluating trading direction.
     const bool source_economic=owner.entry_peer_cash[source_side]>0.;
     const bool loss_corroborates=polarity*owner.entry_peer_loss[0]>=0.&&polarity*owner.entry_peer_loss[1]>=0.;
     const double raw_source_margin=source_margin;
     // A composite destructive-quality contrast cannot veto a positive
     // source forecast when all current direct economics and the independent
     // loss-severity head corroborate that direction. Preserve the inherited
     // loss constraint in every other case. No new forecast or future data.
     const int other=1-source_side;
     const bool direct_economic_support=
       owner.entry_peer_cash[source_side]>std::max(0.f,owner.entry_peer_cash[other])&&
       owner.entry_peer_profit_gain[source_side]>owner.entry_peer_profit_gain[other]&&
       owner.entry_peer_profit_win[source_side]>owner.entry_peer_profit_win[other]&&
       owner.entry_peer_loss_severity[source_side]<owner.entry_peer_loss_severity[other];
     if(!source_economic||(!loss_corroborates&&!direct_economic_support))source_margin=0.;
     if(entry_audit&&direct_economic_support&&!loss_corroborates)fprintf(stderr,"ENTRY_DIRECT_LEDGER_SUPPORT %d %d %.9g %.9g %.9g %.9g %.9g %.9g\n",i-1,source_side,owner.entry_peer_profit_gain[0],owner.entry_peer_profit_gain[1],owner.entry_peer_profit_win[0],owner.entry_peer_profit_win[1],owner.entry_peer_loss_severity[0],owner.entry_peer_loss_severity[1]);
     if(entry_audit)fprintf(stderr,"ENTRY_PEER_COOP %d %d %d %.9g %.9g %.9g %.9g %.9g %d %d\n",i-1,broad_side,source_side,owner.entry_peer_cash[0],owner.entry_peer_cash[1],owner.entry_peer_loss[0],owner.entry_peer_loss[1],raw_source_margin,int(source_economic),int(loss_corroborates));
     const double combined=broad_margin+source_margin;""")

# Existing broad winner probability is dimensionless.  Convert it into
# incremental expected cash using the independent side residual calibration.
# The 16 geometry/economic outputs and the original risk and legacy terms
# remain unchanged, including the independent selected-direction exit prior.
if training:
 s=exact('2.5*(z[4]-.5)', '(s==0?0.78926248565209944:0.22219887605136329)*(z[4]-.5)')


# Reconnect the existing Max Profit Entry recipient. It consumes the
# original full native forecasts and produces independent BUY/SELL
# probabilities and absolute peak estimates. This is a research-only
# replacement of the unused historical motif table, never an order owner.
if training:
 s=exact('#include "owner_abi.hpp"','#include "owner_abi.hpp"\n#include "../production_owner/winner_entry.hpp"')
 s=exact('Frame frame{};double pred[2]{};', 'Frame frame{};double pred[2]{};mpwinner::Entry::Readout entry{};')
 s=exact('int parent_group=0;double pred[2]{};', 'int parent_group=0;double pred[2]{};mpwinner::Entry::Readout entry{};')
 s=exact('training_frame=f;auto y=model.predict(f);double score[2];','training_frame=f;mpwinner::Entry::Native native{};auto y=model.predict(f,&native);double score[2];')
 s=exact('virtual_owner->geometry(context);parent_group=g;',r"""virtual_owner->geometry(context);parent_group=g;
  const auto&lnf=ln->frame();double raw[26];std::copy_n(lnf.raw15,8,raw);std::copy_n(lnf.raw16,8,raw+8);std::copy_n(lnf.raw04,3,raw+16);std::copy_n(lnf.raw12,3,raw+19);std::copy_n(lnf.fusion,4,raw+22);
  entry=mpwinner::Entry::forecast(native,f.legacy.data(),raw,g,f.sources,context,score[0]-score[1]-.4*clip(ld,-3,3),y.data());
  if(const char*path=getenv("TL_MP_RECIPIENT_TRACE")){
   static FILE*fp=fopen(path,"wb");if(!fp)throw runtime_error("recipient trace");int32_t id=int32_t(p.cursor);fwrite(&id,sizeof(id),1,fp);
   for(double v:entry.probability){float x=float(v);fwrite(&x,sizeof(x),1,fp);}
   for(double v:entry.cash){float x=float(v);fwrite(&x,sizeof(x),1,fp);}
  }""")
 anchor='copy_n(predictor.pred,2,broad_pending.pred);copy_n(predictor.context,32,broad_pending.context);'
 assert s.count(anchor)==2
 s=s.replace(anchor,'copy_n(predictor.pred,2,broad_pending.pred);broad_pending.entry=predictor.entry;predictor.entry.recovery_preference=-1;predictor.entry.current_geometry_side=-1;predictor.entry.source_continuation_side=-1;copy_n(predictor.context,32,broad_pending.context);')
 # The single existing actual native order owner still makes one choice.
 s=exact('   sink.pending.side=chosen;','   if(have_broad){\n    const int original=chosen;const int requested=mpwinner::Entry::choose(sink.pending.entry,chosen,have_source);chosen=requested;\n    if(settlement_geometry_side==original&&requested!=original){chosen=original;if(entry_audit)fprintf(stderr,"SETTLEMENT_RECIPIENT_CONFLICT %d %d %d\\n",i-1,original,requested);}\n    if(entry_audit&&original!=chosen&&sink.pending.entry.recovery_preference==chosen)fprintf(stderr,"SOURCE_RISK_COOP %d %d %d\\n",i-1,original,chosen);\n    sink.pending.entry.recovery_preference=-1;sink.pending.entry.current_geometry_side=-1;sink.pending.entry.source_continuation_side=-1;\n    if(original!=chosen&&sink.pending.stop_expiry>=0){for(int k:{5,6,7})sink.pending.stop_context[k]=-sink.pending.stop_context[k];}\n    if(entry_audit&&original!=chosen)fprintf(stderr,"MP_RECIPIENT_CORRECTION %d %d %d %.9g %.9g %.9g %.9g\\n",i-1,original,chosen,sink.pending.entry.probability[0],sink.pending.entry.probability[1],sink.pending.entry.cash[0],sink.pending.entry.cash[1]);\n   }\n   sink.pending.side=chosen;')

# BUY-only selected-direction economic handoff. Correct a categorical
# missing objective, once on actual fill, only if the existing independent Max
# Profit probability AND peak forecast support the chosen BUY direction.
# No change to selection, entry authorization, settlement credit, SELL,
# or the original positive economic anchor.
if training:
 s=exact('Frame frame{};double pred[2]{};mpwinner::Entry::Readout entry{};', 'Frame frame{};double pred[2]{};mpwinner::Entry::Readout entry{};float hold_objective=0.f;')
 s=exact('r.live=r.pending;r.active=true;', r"""r.live=r.pending;r.active=true;
   const int chosen=int(e->side);
   const double broad_anchor=r.live.has_broad?r.live.pred[chosen]:0.;
   r.live.hold_objective=std::isfinite(broad_anchor)?float(broad_anchor):0.f;
   if(chosen==0&&r.live.has_broad&&r.live.hold_objective<=0.f){
    const auto&mp=r.live.entry;
    if(std::isfinite(mp.cash[0])&&std::isfinite(mp.cash[1])&&mp.cash[0]>std::max(0.,mp.cash[1])&&mp.probability[0]>mp.probability[1]){
     r.live.hold_objective=float(0.53252124826048586*mp.cash[0]+0.27730430906506626);
     if(getenv("TL_ENTRY_ARBITRATION_AUDIT"))fprintf(stderr,"BUY_MISSING_OBJECTIVE %d %.9g %.9g %.9g\n",int(e->decision_quote),broad_anchor,mp.cash[0],r.live.hold_objective);
    }
   }
   // SELL selected-direction objective was missing although the existing
   // Max Profit entry head supported profitable SELL. Deliver its native
   // cash forecast directly, only if both economic and direction confidence
   // select SELL; do not inject a BUY-calibrated forecast or modify entry.
   if(chosen==1&&r.live.has_broad&&r.live.hold_objective<=0.f){
    const auto&mp=r.live.entry;
    if(std::isfinite(mp.cash[0])&&std::isfinite(mp.cash[1])&&mp.cash[1]>std::max(0.,mp.cash[0])&&mp.probability[1]>mp.probability[0]){
     r.live.hold_objective=float(mp.cash[1]);
     if(getenv("TL_ENTRY_ARBITRATION_AUDIT"))fprintf(stderr,"SELL_MISSING_OBJECTIVE %d %.9g %.9g %.9g\n",int(e->decision_quote),broad_anchor,mp.cash[1],r.live.hold_objective);
    }
   }""")
 s=exact('r.live.stop_expiry=-1;r.active=false;', 'r.live.stop_expiry=-1;r.live.hold_objective=0.f;r.active=false;')
 s=exact('sink.active&&sink.live.has_broad?sink.live.pred[sink.live.side]:0.,sink.active?sink.live.stop_context', 'sink.active?sink.live.hold_objective:0.,sink.active?sink.live.stop_context')
 s=exact('correction.active&&correction.live.has_broad?correction.live.pred[correction.live.side]:0.,correction.active?correction.live.stop_context', 'correction.active?correction.live.hold_objective:0.,correction.active?correction.live.stop_context')

src=d/'owner_generated.cpp';src.write_text(s)
output=d.parent.parent/'training/owner_training.so' if training else d/'owner.so'
output.parent.mkdir(parents=True,exist_ok=True)
try:subprocess.run(['g++','-O3','-std=c++20','-ffp-contract=off','-DTL_SHARED_MARKET_REQUIRED','-DTL_PRODUCTION_OWNER',*(['-DTL_MATURE_STREAM'] if training else []),'-shared','-fPIC','-I'+str(p),'-I'+str(d),str(src),'-ldl','-o',str(output)],check=True)
finally:src.unlink()
