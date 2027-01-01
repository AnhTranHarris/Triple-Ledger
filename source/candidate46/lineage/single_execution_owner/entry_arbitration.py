"""Training-only native owner repair: one quote-bound order intent, two native paths."""
def repair(s):
    def replace(old,new):
        assert s.count(old)==1,old
        return s.replace(old,new)
    # The received quote determines source eligibility, not direction. Never read
    # its bid/ask for direction; both native evidence sets are from the decision.
    s=replace(' double wait_s=0;', ' double wait_s=0;\n Issue broad_pending;\n const bool entry_audit=getenv("TL_ENTRY_ARBITRATION_AUDIT")!=nullptr;')
    a=s.index('  if(exact){\n   if(src.t!=')
    b=s.index('  mark(0);',a)
    s=s[:a]+r'''  if(exact){
   if(i==0||src.t!=q[i-1].t||src.chosen<-1||src.chosen>1)throw runtime_error("source clock");
   for(float x:src.frame)if(!isfinite(x))throw runtime_error("source frame");
   ++source_rows;source_selected+=src.chosen>=0;
  }
  const bool have_broad=broad_pending.d>=0;
  if(have_broad&&broad_pending.d!=i-1)throw runtime_error("pending broad cutoff");
  const bool have_source=exact&&src.chosen>=0;
  if(have_broad||have_source){
   int broad_side=have_broad?broad_pending.side:-1;
   int source_side=have_source?src.chosen:-1;
   double broad_margin=0,source_margin=0;
   int chosen=have_broad?broad_side:source_side;
   ensure_identity();
   int ord=engine.offer_n;
   if(have_broad)sink.pending=std::move(broad_pending);
   else sink.pending=Issue{};
   broad_pending=Issue{};
   sink.pending.d=i-1;sink.pending.ordinal=ord;sink.pending.decision_ms=q[i-1].t;
   if(have_broad){
    const auto*c=sink.pending.context;
    broad_margin=double(c[0])-c[1]+.40*c[8]+.30*c[9];
   }
   if(have_source){
    ++source_qualified;source_overlap+=have_broad;
    sink.pending.has_source=true;
    copy_n(src.frame,16,sink.pending.source_frame);
    if(!have_broad)copy_n(source_context,32,sink.pending.context);
    if(!source_capture(q[i-1].t,sink.pending.source_basis))throw runtime_error("native source teaching basis clock");
    const float state=sink.pending.source_basis[479];
    if(isfinite(state)&&state>=0&&state<7&&state==int(state)){
     const int k=2*int(state);
     // Native source already incorporates profit, adversity and admissibility.
     // Only credit its margin if consistent with its own admitted direction.
     double m=double(src.frame[k])-src.frame[k+1];
     if((m>0&&source_side==0)||(m<0&&source_side==1))source_margin=m;
    }
    if(have_broad&&broad_side!=source_side){
     // Compare two native quality differences, retaining broad's entire
     // inherited forecast and contextual ledger vote. No teacher input.
     const double combined=broad_margin+source_margin;
     if(combined>0)chosen=0;else if(combined<0)chosen=1;
    }
    trail_frames.put(ord,src.frame);
   }
   sink.pending.side=chosen;
   engine.issue(i-1,chosen);protection->issue(i);
   if(paired){correction.pending=sink.pending;observer->offer_n=engine.offer_n;observer_protection->issue(i);}
   if(entry_audit)fprintf(stderr,"ENTRY_ARBITRATION %d %d %d %d %.9g %.9g\n",i-1,chosen,broad_side,source_side,broad_margin,source_margin);
  }
'''+s[b:]
    a=s.index('  if(i+1<n&&broad){')
    b=s.index('  if((i+1)%50000',a)
    s=s[:a]+'''  if(i+1<n&&broad){
   broad_pending.d=i;broad_pending.side=side;broad_pending.decision_ms=q[i].t;
   broad_pending.has_broad=true;broad_pending.frame=predictor.training_frame;
   copy_n(predictor.pred,2,broad_pending.pred);copy_n(predictor.context,32,broad_pending.context);
  }
'''+s[b:]
    return s
