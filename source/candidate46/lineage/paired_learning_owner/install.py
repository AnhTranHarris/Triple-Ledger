"""Install a cooperative downstream owner after the protected paired overlays.
The full source-plane specialist connection is not merged or disabled.
"""
from pathlib import Path
import sys,shutil
p=Path(sys.argv[1]); stage=Path.cwd(); h=Path(__file__).resolve().parent
def rep(s,a,b):
 if s.count(a)!=1:raise RuntimeError((a,s.count(a)))
 return s.replace(a,b)
def write(f,s):
 if f.is_symlink():f.unlink()
 f.write_text(s)
# H7 common market witness; each lane still owns its close, net, calibration and action.
f=stage/'parent/c43/native_headers/h7_path_owner.hpp';s=f.read_text()
s=rep(s,'int result=-1,result_value=0,result_net=0;', 'int result=-1,result_value=0;')
s=rep(s,'if(result>=0){if(net!=result_net)throw std::logic_error("H7 independent economic witness");value=result_value;return result;}\n  result_net=net;value=std::max(0,net);int acbest=0;', 'if(result>=0){value=std::max(0,net);if(result_value>value){value=result_value;return result;}return 0;}\n  value=0;int acbest=0;')
s=rep(s,'result=acbest;result_value=value;return result;', 'result=acbest;result_value=value;value=std::max(0,net);if(result_value>value){value=result_value;return result;}return 0;')
write(f,s)
f=stage/'parent/c43/native_headers/holding_feedback.hpp';s=f.read_text()
s=rep(s,'std::map<int,H7ForwardPath> paths;', '''std::map<int,std::shared_ptr<H7ForwardPath>> paths;
 HoldBook* market_peer=nullptr;
 uint64_t shared_anchors=0,shared_receives=0,market_builds=0;''')
s=rep(s,'it->second.anchor!=p.hold_anchor','it->second->anchor!=p.hold_anchor')
s=rep(s,'auto&v=paths[p.i];v.init(q,p.f,p.s,j);++path_resets;', '''auto&v=paths[p.i];v.reset();
   if(market_peer){auto z=market_peer->paths.find(p.i);if(z!=market_peer->paths.end()){auto&x=*z->second;if(x.f==p.f&&x.s==p.s&&x.anchor==j&&x.last==j){v=z->second;++shared_anchors;}}}
   if(!v){v=std::make_shared<H7ForwardPath>();v->init(q,p.f,p.s,j);++market_builds;}++path_resets;''')
s=s.replace('it->second.f','it->second->f').replace('it->second.s','it->second->s').replace('it->second.anchor','it->second->anchor')
s=rep(s,'return it->second.best(q,a.net,value);','return it->second->best(q,a.net,value);')
s=rep(s,'if(forward_delivery)for(auto&[id,v]:paths)if(!v.invalid&&!v.complete){v.receive(q,j);++path_steps;}','''if(forward_delivery)for(auto&[id,p]:paths){auto&v=*p;if(v.last==j){++shared_receives;continue;}if(!v.invalid&&!v.complete){v.receive(q,j);++path_steps;}}''')
# Across all action arms: still separate books and per-recipient statistics.
# Cumulative weights retain original per-action newest-to-oldest operation order.
a=s.index('  for(int r=off[h];r<off[h+1];r++){')
b=s.index('   for(int m=0;m<4;m++){',a)
old=s[a:b]
s=s[:a]+'''  // One causal chronological sweep per economic book rather than polling
  // each book again for every action and time window. Sum order is unchanged.
  struct Sum{double w=0,y=0;};Sum aa[71][4]{},cc[71][4]{};
  bool requested[71]{};bool any=false;
  for(int r=off[h];r<off[h+1];r++){int a=act[r];if(a<1||a>70)throw std::logic_error("H7 action");if(t7(a)>prev&&pred[3LL*r+(prev>0)]+.35001f>=.30f){requested[a]=true;any=true;}}
  if(any){
   auto accumulate=[&](const auto&book,Sum (*out)[4],bool corrective){
    for(auto it=book.rbegin();it!=book.rend();++it){auto delta=now-it->t;bool in=false;for(int w=0;w<4;w++)in|=delta<=W[w];if(!in)break;
     int a=it->action;if(a<1||a>70||!requested[a])continue;
     double wt=std::exp(-std::abs(it->mark-mark)/100.)*(it->trend==tr?1.:.25)*std::exp(-std::abs(it->age-age)/5000.);
     double y=wt*(corrective?std::min(1.,it->cash/500.):double(it->success));
     for(int w=0;w<4;w++)if(delta<=W[w]){out[a][w].w+=wt;out[a][w].y+=y;}
    }
   };accumulate(actual[g],aa,false);accumulate(correct[g],cc,true);
  }
  for(int r=off[h];r<off[h+1];r++){int a=act[r];if(t7(a)<=prev)continue;float sc=pred[3LL*r+(prev>0)],pr=pred[3LL*r+2];double adj=0,bonus=0;
   if(sc+.35001f>=.30f)for(int w=0;w<4;w++){auto x=aa[a][w],y=cc[a][w];if(x.w){adj+=WT[w]*(x.y-pr*x.w)/(x.w+8);++stats[2];}if(y.w){bonus+=WT[w]*.10*y.y/(y.w+8);++stats[3];}}
''' +s[b:]
# Original menu may legitimately include action 0; t7 check filters it in
# legacy path. Do not reject zero if present; preserve its original action.
s=s.replace('if(a<1||a>70)throw','if(a<0||a>70)throw').replace('if(a<1||a>70||!requested[a])','if(a<0||a>70||!requested[a])')
write(f,s)
# Common current cooperative six-edge learner, with explicit fork.
f=stage/'cooperative_learning.hpp';s=f.read_text()
s=rep(s,'    int64_t decisions()const{return processed;}', '''    // Valid only on the paired operational lanes: AOVL/route producers are
    // separately owned by the source engine; a bound producer may never fork.
    void fork_learning_from(const Framework&src){
        if(!active_||!src.active_||!bounded_context||!src.bounded_context||source_aovl.enabled()||src.source_aovl.enabled()||context_limit!=src.context_limit||range05_published||range05_matured||src.range05_published||src.range05_matured)throw std::logic_error("unqualified cooperative learning fork");
        rolling_context=src.rolling_context;context_first=src.context_first;context_peak=src.context_peak;
        students=src.students;frontier=src.frontier;now=src.now;processed=src.processed;opportunity=src.opportunity;
    }
    int64_t decisions()const{return processed;}''')
# Preserve the original learner as a reference only in the separate QC build.
a=s.index('    void learn(int k,int64_t d,int64_t t,const float*fast')
b=s.index('\n};\n}',a)
legacy=s[a:b].replace('    void learn(', '    void learn_reference(',1)
# Reuse the old context reference, and build available outcome masks once. The
# original directional/horizon ordering and every accumulation remain unchanged.
s=rep(s,'const double wt=age<=120000?hg43::Specialist::similarity(cur.context,context_at(old).context):0.;','''const auto&past=context_at(old);
            const double wt=age<=120000?hg43::Specialist::similarity(cur.context,past.context):0.;
            unsigned masks[B][S]{};bool available[B]{};
            for(int b=0;b<B;b++)for(int s=0;s<S;s++)for(int h=0;h<H;h++)if(o[b][s][h].available){masks[b][s]|=1u<<h;available[b]=true;}
''')
s=rep(s,'for(int th=0;th<H;th++)for(int rh=0;rh<H;rh++){\n                        const auto&u=o[e[0]][a0][th];const auto&v=o[e[1]][b0][rh];\n                        if(!u.available||!v.available)continue;', '''for(unsigned tm=masks[e[0]][a0];tm;tm&=tm-1)for(unsigned rm=masks[e[1]][b0];rm;rm&=rm-1){
                        int th=__builtin_ctz(tm),rh=__builtin_ctz(rm);
                        const auto&u=o[e[0]][a0][th];const auto&v=o[e[1]][b0][rh];''')
s=rep(s,'bool teacher_mature=false;\n                    for(int ts=0;ts<S;ts++)for(int th=0;th<H;th++)\n                        teacher_mature|=o[e[0]][ts][th].available;\n                    if(teacher_mature)', 'if(available[e[0]])')
s=s.replace('const auto&f=context_at(old).published[e[0]][origin][ts][th];','const auto&f=past.published[e[0]][origin][ts][th];')
s=s.replace('if(f.known()&&f.latest>=context_at(old).ordinal)','if(!f.known())continue;if(f.latest>=past.ordinal)')
b=s.index('\n};\n}',s.index('    void learn(int k,int64_t d,int64_t t,const float*fast'))
s=s[:b]+'''
#ifdef TL_PAIR_LEARNING_QC
'''+legacy+'''
    // Explicit exact-value comparison; avoid comparing struct padding.
    uint64_t check_learning(const Framework&ref)const{
      if(frontier!=ref.frontier||now!=ref.now||processed!=ref.processed||opportunity!=ref.opportunity||context_first!=ref.context_first||rolling_context.size()!=ref.rolling_context.size()){
        fprintf(stderr,"learning QC frontier: %lld/%lld time %lld/%lld processed %lld/%lld opportunity %d/%d first %zu/%zu size %zu/%zu\\n",(long long)frontier,(long long)ref.frontier,(long long)now,(long long)ref.now,(long long)processed,(long long)ref.processed,opportunity,ref.opportunity,context_first,ref.context_first,rolling_context.size(),ref.rolling_context.size());throw std::logic_error("learning QC frontier");}
      uint64_t count=0;
      auto chk=[&](const auto&x,const auto&y){if(x!=y)throw std::logic_error("learning QC mismatch");++count;};
      auto fc=[&](const Forecast&x,const Forecast&y){chk(x.w,y.w);chk(x.sum,y.sum);chk(x.square,y.square);chk(x.latest,y.latest);};
      auto sig=[&](const Signals&x,const Signals&y){for(int b=0;b<B;b++)for(int s=0;s<S;s++)for(int h=0;h<H;h++)fc(x[b][s][h],y[b][s][h]);};
      for(int b=0;b<B;b++){
       const auto&u=students[b];const auto&v=ref.students[b];chk(u.book,v.book);sig(u.published,v.published);
       for(int z=0;z<2;z++){
        const auto&x=u.teacher[z];const auto&y=v.teacher[z];chk(x.teacher,y.teacher);chk(x.recipient,y.recipient);chk(x.cases,y.cases);chk(x.window_count,y.window_count);
        for(size_t k=0;k<x.pair.size();k++){const auto&a=x.pair[k];const auto&b=y.pair[k];
#define TL_CHK(field) chk(a.field,b.field)
         TL_CHK(weight);TL_CHK(teacher_sum);TL_CHK(receiver_sum);TL_CHK(teacher_sq);TL_CHK(receiver_sq);TL_CHK(cross);TL_CHK(signs);TL_CHK(unique);TL_CHK(latency_weight);TL_CHK(latency_teacher);TL_CHK(latency_receiver);TL_CHK(latency_cross);TL_CHK(persistence_teacher);TL_CHK(persistence_receiver);TL_CHK(teacher_total);TL_CHK(receiver_total);TL_CHK(count);TL_CHK(latest);
        }
        for(size_t k=0;k<x.calibration.size();k++){const auto&a=x.calibration[k];const auto&b=y.calibration[k];TL_CHK(weight);TL_CHK(sum_forecast);TL_CHK(sum_outcome);TL_CHK(forecast_sq);TL_CHK(outcome_sq);TL_CHK(cross);TL_CHK(squared_error);TL_CHK(count);TL_CHK(latest);}
#undef TL_CHK
       }
      }
      const auto&x=context_at(opportunity);const auto&y=ref.context_at(opportunity);chk(x.ordinal,y.ordinal);chk(x.time,y.time);chk(x.clocks,y.clocks);chk(x.context.g,y.context.g);chk(x.context.valid,y.context.valid);for(int b=0;b<B;b++)sig(x.published[b],y.published[b]);return count;
    }
#endif
'''+s[b:]
write(f,s)
s=p.read_text()
# All accessors and policies see their lane's same exact canonical learning state.
s=rep(s,'hg3::Framework reciprocal;', '''hg3::Framework reciprocal;
 hg3::Framework* shared_learning=nullptr;
 uint64_t learning_built=0,learning_delivered=0,learning_forks=0,learning_expiration_reused=0,learning_qc_fields=0;
 hg3::Framework& learning(){return shared_learning?*shared_learning:reciprocal;}
 const hg3::Framework& learning()const{return shared_learning?*shared_learning:reciprocal;}
 void split_learning(){if(shared_learning){reciprocal.fork_learning_from(*shared_learning);shared_learning=nullptr;++learning_forks;}}
''')
s=s.replace('reciprocal.','learning().')
# Fix intentional local storage dereference in fork, and pass-through ABI references.
s=s.replace('learning().fork_learning_from(*shared_learning)','reciprocal.fork_learning_from(*shared_learning)')
s=s.replace('advanced.bind_learning(k,reciprocal,routes)','advanced.bind_learning(k,learning(),routes)')
s=s.replace('->reciprocal;if(!f.enabled())','->learning();if(!f.enabled())')
a='''if(learning().enabled()){
     std::array<float,84> peer_top{}; hg43::feature(sense42->sensor.clocks.q,int(sense42->sensor.clocks.q.size())-1,peer_top.data());'''
b='''if(learning().enabled()&&shared_learning){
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
     ++learning_built;std::array<float,84> peer_top{}; hg43::feature(sense42->sensor.clocks.q,int(sense42->sensor.clocks.q.size())-1,peer_top.data());'''
s=rep(s,a,b)
s=rep(s,'if(learning().enabled())learning().publish_entry(k,native_entry);','''if(learning().enabled()){if(shared_learning){for(const auto&e:native_entry)if(e.valid)throw std::logic_error("independent adviser requires learning split");}else learning().publish_entry(k,native_entry);}''')
s=rep(s,'learning().expire_context(now);','''if(shared_learning){++learning_expiration_reused;
#ifdef TL_PAIR_LEARNING_QC
 reciprocal.expire_context(now);
#endif
 }else learning().expire_context(now);''')
s=rep(s,'hold.paths.at(a.id).f','hold.paths.at(a.id)->f')
s=rep(s,'hold.paths.at(a.id).s','hold.paths.at(a.id)->s')
# Only activate at empty bootstrap after all original authorities are configured.
s=rep(s,'r->pair_schedule=&a.pair_owned_schedule;}return 1;', '''r->pair_schedule=&a.pair_owned_schedule;}
  if(o.learning().enabled()&&a.learning().enabled()&&!o.learning().aovl().enabled()&&!a.learning().aovl().enabled()&&!o.range05full.enabled()&&!a.range05full.enabled()&&!o.joint_entry_consumer&&!a.joint_entry_consumer&&o.learning().decisions()==0&&a.learning().decisions()==0){
    a.shared_learning=&o.reciprocal;
  }
  a.hold.market_peer=&o.hold;
  return 1;''')
# Proven divergence at current market frontier. The learning step used the
# preceding frontier and therefore may be shared even when this quote splits.
s=rep(s,'a.book_equivalent=false;++a.book_splits;', 'a.book_equivalent=false;++a.book_splits;a.split_learning();')
s=rep(s,'o.equivalent_view=nullptr;\n  if(common)', '''o.equivalent_view=nullptr;
  // Diagnostic forced fork exercises exactly the same copy-on-divergence path.
  #ifdef TL_PAIR_LEARNING_QC
  static const int forced=[](){auto*x=getenv("TL_PAIR_FORCE_FORK");return x?atoi(x):-1;}();
  if(j==forced)a.split_learning();
  #endif
  if(common)''')
# The original record is exclusively a diagnostic export; no runtime reader.
s=rep(s,'r08_commit_records.push_back({p.i,p.trailing.first_commit});','if(!order_receipts.enabled())r08_commit_records.push_back({p.i,p.trailing.first_commit});')
s=rep(s,'case 23:return r.book_rejoins;', '''case 23:return r.book_rejoins;
 case 24:return r.learning_built;case 25:return r.learning_delivered;case 26:return r.learning_forks;case 27:return r.learning_expiration_reused;
 case 28:return r.hold.market_builds;case 29:return r.hold.shared_anchors;case 30:return r.hold.shared_receives;case 31:return r.r08_commit_records.size();case 32:return r.learning_qc_fields;''')
s+='\n'+(h/'synthetic_qc.inc').read_text()
p.write_text(s)
