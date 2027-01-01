"""One authoritative, native per-quote execution owner.
Source specialists remain separately bound; the source engine consumes matched
actual fills/settlements rather than opening and closing its own account.
"""
import ctypes as C
import os,sys,runpy,subprocess,tempfile
from pathlib import Path
D=Path(__file__).resolve().parent;R=Path(os.environ['TL_INHERITED_RUNTIME']).resolve()
P=C.c_void_p;I=C.c_int;L=C.c_int64
# Match the approved rolling/R03 benchmark, not the compatibility geometry.
os.environ.setdefault('TL_GEOMETRY_CAP','1');os.environ.setdefault('TL_EVENT_UNION_NATIVE','1')
class Packet(C.Structure):
 _fields_=[('d',C.c_int32),('chosen',C.c_int32),('t',L),('frame',C.c_float*16)]
class Owner:
 def __init__(self,a,here,q):
  import lightgbm
  os.environ["TL_SHARED_GEOMETRY"]=str(D.parent/'event_policy_plane/geometry.so')
  os.environ["TL_SHARED_SENSOR_GEOMETRY"]=str(Path(os.environ["TL_HISTORICAL_STAGE"])/"v6_geometry_view.so")
  self.lib=C.CDLL(str(D/'owner.so'))
  base=D.parent;root=R
  from owner_catalog import authorize
  approved=authorize(root,base,os.environ.get('TL_QUOTE_TAPE',str(root.parent/'tl_range05_scratch/raw/month09.bin')),a.offset,a.n)
  bank=approved.bundle
  live.authorized_catalog=approved.catalog
  live.authorized_session_calendar=approved.session_calendar
  lgb=next(Path(lightgbm.__file__).parent.rglob('lib_lightgbm.so'))
  out=here/a.tag
  args=['owner',approved.tape,a.offset,a.n,root/'engine_native_trailing_owner.so',approved.path('models'),Path(os.environ['TL_SHADOW20_ENTRY_IN']) if os.getenv('TL_SHADOW20_ENTRY_IN') else approved.path('weights'),approved.path('projection'),out,4096,approved.path('source_lib'),approved.path('source_bank'),bank['source_id'],approved.path('hft_bank'),root/'original_plerci',lgb,approved.path('protection_bank'),approved.session_calendar,1,1,(-9223372036854775808 if os.getenv('TL_SHADOW20_FROZEN_CURRENT')=='1' else bank['available_ms'])]
  self.argv=(C.c_char_p*len(args))(*[os.fsencode(str(x)) for x in args])
  # Keep the authenticated, read-only NumPy mapping alive for both native lanes
  # and the specialist producer. No independent native tape allocation.
  assert q.dtype==live.QT and q.dtype.itemsize==16 and len(q)==a.n and q.flags.c_contiguous and not q.flags.writeable
  self.quotes=q
  self.lib.owner_create_from_source.argtypes=[I,C.POINTER(C.c_char_p),P,I];self.lib.owner_create_from_source.restype=P
  self.lib.owner_offer.argtypes=[P,C.POINTER(Packet)];self.lib.owner_offer.restype=I
  self.lib.owner_step.argtypes=[P,I,I,P,P];self.lib.owner_step.restype=I
  self.lib.owner_stat.argtypes=[P,I];self.lib.owner_stat.restype=L
  self.lib.owner_free.argtypes=[P];self.lib.owner_free.restype=None
  self.h=self.lib.owner_create_from_source(len(args),self.argv,P(q.ctypes.data),len(q));assert self.h,'shared source owner initialization'
  self.step=C.cast(self.lib.owner_step,P);self.views=C.cast(self.lib.owner_views,P);events=(L*18)();snapshot=(L*6)()
  assert self.lib.owner_step(self.h,0,-1,C.addressof(events),C.addressof(snapshot))==0
  self.out=out;self.finished=False
  self.shadow_source=None;self.shadow_consulted=0;self.shadow_flips=0
  if os.getenv("TL_SHADOW20_SOURCE_IN"):
   import numpy as np
   with np.load(os.environ["TL_SHADOW20_SOURCE_IN"],allow_pickle=False) as z:
    w=np.asarray(z["w"],dtype="f4");n=np.asarray(z["n"],dtype="u8")
    if w.shape!=(2,2,2,17) or n.shape!=(2,) or not np.isfinite(w).all():raise ValueError("actual source model")
    self.shadow_source=(w,n)
 def offer(self,d,side,t,frame):
  if d>=0:
   if self.shadow_source is not None and side in (0,1):
    import numpy as np
    w,n=self.shadow_source
    if n[side]>=1000:
     x=np.asarray(frame,dtype="f4");z=np.append(x/(1+np.abs(x)),np.float32(1))
     v=w[side]@z;other=1-side;self.shadow_consulted+=1
     # Keep original source admission and preserve every protection. Only
     # a strong actual-trade-trained directional correction can flip side.
     if v[other,1]>1.0986123 and v[side,1]<-1.0986123 and v[other,0]>0 and v[other,0]-v[side,0]>1.5:
      side=other;self.shadow_flips+=1
   p=Packet(d,side,t,(C.c_float*16)(*frame));assert self.lib.owner_offer(self.h,C.byref(p)),'owner offer boundary'
 def bind(self,lib,h):
  fn=lib.hg_owner_source_bind;fn.argtypes=[P,P,P,P];fn.restype=I
  assert fn(h,self.step,self.views,self.h),'source projection binding'
 def finish(self,n):
  import json
  stats=[self.lib.owner_stat(self.h,i) for i in range(6)]
  assert stats[0]==n and stats[3]==0,stats
  (Path(str(self.out)+'.owner.json')).write_text(json.dumps(dict(quotes=stats[0],projected_actual_fills=stats[1],broad_only_actual_fills=stats[2],completion_status=stats[3],canonical_book_view_deliveries=stats[4],native_owner_step_s=stats[5]/1e9,independent_source_execution=False,shadow_source_consulted=self.shadow_consulted,shadow_source_flips=self.shadow_flips),indent=2)+'\n')
  if os.getenv("TL_OWNER_PHASE_PROFILE"):
   keys=('source_offer','hft_market','paired_native_execution','virtual_evidence','research_hold_journal','broad_prediction','publication_and_snapshot')
   print("WHOLE_OWNER_PHASE_NS",dict(zip(keys,[self.lib.owner_stat(self.h,i) for i in range(6,13)])),flush=True)
  G=C.CDLL(os.environ["TL_SHARED_GEOMETRY"]);G.rolling_shared_stat.argtypes=[I];G.rolling_shared_stat.restype=C.c_uint64
  keys=('received_advances','broad_feature_reads','cache_hits','peak_5s_summaries','retired_raw_rows','expired_summaries','probe_updates','summary_bytes','raw_row_bytes','final_raw_rows','delayed_snapshot_reads','snapshot_bytes')
  values=dict(zip(keys,[G.rolling_shared_stat(i) for i in range(len(keys))]))
  assert values['received_advances']==n,values
  (Path(str(self.out)+'.market.json')).write_text(json.dumps(values,indent=2)+'\n')
  if os.getenv("TL_DEMAND_GEOMETRY_AUDIT"):
   print("DEMAND_GEOMETRY_STATS",dict(zip(('snapshot_captures','saved_endpoint_copies','extrema_reads','retired_extrema_nodes','fixed_delta_capacity'),[G.rolling_shared_stat(i) for i in range(12,17)])),flush=True)
  print("ACCOUNT_PUBLICATION",dict(settlement_refresh=self.lib.owner_stat(self.h,15),offer_demands=self.lib.owner_stat(self.h,16),oracle_quotes=self.lib.owner_stat(self.h,17)),flush=True)
  print("SINGLE_SOURCE_MAPPING",dict(mappings=1,replay_pages_released_bytes=self.lib.owner_stat(self.h,13),release_calls=self.lib.owner_stat(self.h,14)),flush=True)
  self.finished=True
 def close(self):
  if self.h:self.lib.owner_free(self.h);self.h=None

with tempfile.TemporaryDirectory() as t:
 subprocess.run([sys.executable,str(D.parent/'rolling_ledger_plane/install.py'),str(R),t],check=True)
 sys.path.insert(0,t)
 import test_native_forward_entry as live
 # The production source port cannot allocate archival identities or a
 # historical projection. It has no optional shadow provider.
 sys.path.insert(0,str(D.parent/'production_owner'))
 import source_port
 sys.modules['production_source_port']=source_port
 live.ForwardOperationalR99Port=source_port.Port
 # The inherited registration code already owns the explicit bind flags.
 # Serving never binds the five pretraining-only connections; full mode
 # retains the exact complete graph. No fake success callbacks or fallback.
 if os.getenv('TL_SOURCE_PLANE')=='serving':
  base_callbacks=live.callbacks
  def serving_callbacks():
   ns=base_callbacks();setup=ns['setup']
   def bind_serving(lib,h):
    keys=tuple('ENABLE_V'+str(v) for v in range(17,22))
    old={k:os.environ.get(k) for k in keys}
    for k in keys:os.environ[k]='0'
    try:return setup(lib,h)
    finally:
     for k,value in old.items():
      if value is None:os.environ.pop(k,None)
      else:os.environ[k]=value
   ns['setup']=bind_serving
   return ns
  live.callbacks=serving_callbacks
 if os.getenv('TL_MEMORY_LANE_QC')!='1' and os.getenv('TL_COPY_SOURCE_REFERENCE')!='1':
  sys.path.insert(0,str(D.parent/'source_receipt_owner'))
  from current_bank import install as install_current_bank
  install_current_bank(live)
 s=(R/'test_native_forward_entry.py').read_text()
 if os.getenv("TL_SHADOW20_JOINT")=="1":
  capital=int(os.environ["TL_STRESS_CAPITAL_CENTS"])
  assert capital>0
  old="st=np.array([50000,50000,50000,0,0,50000,1e20,1e20,0,0,0],'f8')"
  assert s.count(old)==1
  s=s.replace(old,f"st=np.array([{capital},{capital},{capital},0,0,{capital},1e20,1e20,0,0,0],'f8')")
  anchor=";B=lambda name,args,ret=I:bind(lib,name,args,ret)"
  assert s.count(anchor)==1
  s=s.replace(anchor,";assert lib.hg_shadow20_fixed_lot_probe()==11;B=lambda name,args,ret=I:bind(lib,name,args,ret)")
 assert s.count('catalog=ModelCatalog.approved_archive()')==1
 s=s.replace('catalog=ModelCatalog.approved_archive()','catalog=authorized_catalog')
 if os.getenv('TL_HISTORICAL_STAGE'):
  needle="ns['setup'](lib,h)"
  assert s.count(needle)==1
  s=s.replace(needle,"catalog.bind_native(lib,h);"+needle)

 if os.getenv('TL_R03_GOVERNOR'):
  s=s.replace("B('configure_leverage',[F],None)(500.);h=",'''B('configure_leverage',[F],None)(500.);calendar=np.ascontiguousarray(np.loadtxt(authorized_session_calendar,delimiter=',',skiprows=1,dtype='i8'));B('configure_governor',[I,P,I],None)(2,ptr(calendar),len(calendar));h=''')
  assert 'calendar=np.ascontiguousarray' in s
 s=s.replace("nb=B('dl41_count',[P])(h);",'rolling=[B("hg_rolling_book_stat",[P,I],L)(h,i) for i in range(8)];print("SOURCE_ROLLING",rolling,flush=True);nb=B(\'dl41_count\',[P])(h);')
 s=s.replace("raw=np.memmap(path,QT,'r')[:n]","raw=path[:n] if isinstance(path,np.ndarray) else np.memmap(path,QT,'r')[:n]")
 # Shared read-only replay tape. Native n is extended only to the next
 # received batch, never to an allocated future capacity. Preserve the live
 # copying reference for explicit independent causal checks.
 if os.getenv('TL_COPY_SOURCE_REFERENCE')!='1':
  def replace_exact(a,b):
   global s
   assert s.count(a)==1,(a,s.count(a));s=s.replace(a,b)
  replace_exact("q=np.zeros(32 if dynamic else n,QT);q[0]=raw[0]","q=raw[:1] if dynamic else np.array(raw,copy=True)")
  replace_exact("while quote_cap<end:quote_cap*=2","quote_cap=end")
  replace_exact("q=np.zeros(quote_cap,QT);q[:j]=oldq[:j]","q=raw[:quote_cap]")
  # Research-only snapshot/gap/anchor bridge is absent. The canonical
  # native source ledger still owns all received book views and gap clocks.
  replace_exact("for sd in (0,1):port.anchor[d+1,sd]=2*k+sd","assert j_is_current(d,k,port)")
  live.j_is_current=lambda d,k,port: port.last==d and len(port)==k+1
  replace_exact("oldtimes=port._times;oldgap=port.gap;port.q=q;port._times=np.zeros(len(q),'i8');port._times[:j]=oldtimes[:j];port.gap=np.zeros(len(q),oldgap.dtype);port.gap[:j]=oldgap[:j]","port.q=q")
  replace_exact("for z in range(j,end):port.gap[z]=port.gap[z-1]+int(q['t'][z]-q['t'][z-1]>2000)","pass")
  replace_exact("q[j:end]=raw[j:end];port._times[j:end]=q['t'][j:end]","assert q.ctypes.data==raw.ctypes.data and len(q)==end")
  replace_exact("f==(32 if dynamic else n)","f==(1 if dynamic else n)")
  # Distinguish a new quote frontier from actual capacity expansion. The native
  # extension advances n only, with no offer tail rewrites or pointer rebinding.
  match="bank.grow_storage(newcap);observer.grow_storage(newcap)\n     assert B('hg3_native_forward_grow',[P,P,I,I]+[P]*10)(h,ptr(q),len(q),newcap,*[ptr(a) for a in bank.native_arrays()],*[ptr(a) for a in bank.loss_arrays()]),(j,newcap,quote_cap)"
  replacement="if newcap!=capacity:\n      bank.grow_storage(newcap);observer.grow_storage(newcap)\n      assert B('hg3_native_forward_grow',[P,P,I,I]+[P]*10)(h,ptr(q),len(q),newcap,*[ptr(a) for a in bank.native_arrays()],*[ptr(a) for a in bank.loss_arrays()]),(j,newcap,quote_cap)\n     else:\n      assert B('hg3_native_forward_extend',[P,P,I])(h,ptr(q),len(q)),(j,quote_cap)"
  replace_exact(match,replacement)
  replace_exact("capacity=newcap;growth.append([j,len(q),capacity])","if newcap!=capacity:growth.append([j,len(q),newcap])\n     capacity=newcap")
  if os.getenv('TL_MEMORY_LANE_QC')!='1':
   replace_exact("assert B('cap31_init',[P,I,I,P,P,P,P])(h,0,0,ptr(scores),ptr(parent),None,ptr(th));","assert B('hg_pair_bounded_packets',[P])(h);assert B('cap31_init',[P,I,I,P,P,P,P])(h,0,0,ptr(scores),ptr(parent),None,ptr(th));")
   replace_exact("count=B('hg3_native_forward_count',[P])(h);","print('SOURCE_CURRENT_MEMORY',[B('hg_pair_memory_stat',[P,I],L)(h,k) for k in range(4)],flush=True);count=B('hg3_native_forward_count',[P])(h);")

 if os.getenv('TL_MEMORY_LANE_QC')=='1':
  anchor="count=B('hg3_native_forward_count',[P])(h);"
  assert s.count(anchor)==1
  s=s.replace(anchor,"from native_lane_qc import run as lane_qc;lane_qc(B,h,n);"+anchor)
 if os.getenv('TL_OPERATIONAL_REPLAY')=='1':
  if os.getenv('TL_COPY_SOURCE_REFERENCE')=='1' or os.getenv('TL_MEMORY_LANE_QC')=='1':raise RuntimeError('operational replay excludes archival QC')
  live.CooperativeEntry=source_port.CurrentAdmission
  # All final archive reads were research-only. Verify native union, callback
  # identity and count online, and preserve exact paired account economics.
  begin=s.index("  if dynamic:out=np.zeros((capacity*2,17),'i8')")
  end=s.index("  assert np.all(f==",begin)
  s=s[:begin]+"""  assert B('hg_event_finish',[P])(h)
  count=B('hg3_native_forward_count',[P])(h);assert count==len(port.offer_history)==observer.counts['callbacks'] and count>0
  coverage=joint.coverage();assert coverage['complete'] and coverage['matched']==count and not ns['errors'] and not joint.error and not bank.error
  stats=[B('hg_source_operational_stat',[P,I],L)(h,k) for k in range(8)]
  assert stats[0]==1 and stats[3]==0 and stats[5]==0,stats
  print('SOURCE_OPERATIONAL_RETIREMENT',dict(zip(('enabled','active_orders','peak_orders','receipt_bytes','fill_bytes','journal_bytes','side_offset_bytes','rejected_rows_avoided'),stats)),flush=True)
  nb=B('dl41_count',[P])(h);assert nb==B('ml_count',[P])(h)
  fills=journal=a=b=None;out=np.empty((0,17),'i8')
"""+s[end:]
 a=s.index('def run(path,n,chunk):');b=s.index('\nif __name__',a)
 exec(compile(s[a:b],str(R/'test_native_forward_entry.py'),'exec'),live.__dict__)
 old=runpy.run_path
 def run_path(path,*args,**kwargs):
  p=Path(path)
  if p.name=='run_graph.py':
   code=p.read_text()
   old_tape="ROOT.parent/'tl_range05_scratch/raw/month09.bin'"
   assert code.count(old_tape)==1
   code=code.replace(old_tape,"Path(os.environ.get('TL_QUOTE_TAPE',str(ROOT.parent/'tl_range05_scratch/raw/month09.bin')))")

   a=code.index('proc=subprocess.Popen(');b=code.index('old=live.callbacks',a)
   code=code[:a]+'''owner=Owner(a,here,q)
def send(d,side,t,frame=None):
 owner.offer(d,side,t,frame)
# Research owner consumes the already published native packet at the current
# joint prefill callback. Keep the original admission result, not a new order.
if os.getenv("TL_SHADOW20_JOINT")=="1" and os.getenv("TL_OPERATIONAL_REPLAY")=="1":
 from production_source_port import CurrentAdmission
 from inherited_dual_entry.route_handoff import FRAME
 import ctypes as C
 import numpy as np
 class NativeCooperativeAdmission(CurrentAdmission):
  def __init__(self,n):
   super().__init__(n);self.route=np.zeros(1,FRAME)
   self.publish=owner.lib.owner_publish_source_evidence
   self.publish.argtypes=[C.c_void_p,C.c_int]+[C.c_float]*10;self.publish.restype=C.c_int
   self.peer_publications=0
  def __call__(self,joint,h,k,d,t,state,parent,dual):
   selected=super().__call__(joint,h,k,d,t,state,parent,dual)
   if joint.projection(h,k,self.route.ctypes.data)!=1:raise RuntimeError("current source forecast unavailable")
   v=self.route[0]["value"];valid=self.route[0]["valid"]
   loss=joint.specialist(2,0,1);peer=joint.specialist(1,0,1)
   if not (valid[0,0,0] and valid[0,1,0]) or loss is None or peer is None:
    raise RuntimeError("incomplete authorized Actual/Max Loss entry cooperation")
   if int(loss[0][0])!=d or int(peer[0][0])!=d:raise RuntimeError("stale loss entry cooperation")
   st=int(loss[0][3])
   if not 0<=st<7 or int(peer[0][3])!=st:raise RuntimeError("current source state mismatch")
   gain=3+4*st
   # Current original Max Profit reservation-specific incremental economics,
   # positive-superior outcome probability, and loss-trained severity.
   if not (valid[1,:,gain].all() and valid[1,:,2].all() and valid[2,:,0].all()):
    raise RuntimeError("incomplete three-ledger economic evidence")
   if self.publish(owner.h,d,float(v[0,0,0]),float(v[0,1,0]),float(loss[1][4]),float(peer[1][4]),float(v[1,0,gain]),float(v[1,1,gain]),float(v[1,0,2]),float(v[1,1,2]),float(v[2,0,0]),float(v[2,1,0]))!=1:
    raise RuntimeError("current source cooperation handoff")
   self.peer_publications+=1
   return selected
 live.CooperativeEntry=NativeCooperativeAdmission
'''+code[b:]
   code=code.replace("if name!='hg_event_advance':return f",'''if name=='hg3_native_forward_enable':
  def enable(h):
   status=f(h)
   if status:owner.bind(lib,h)
   return status
  return enable
 if name!='hg_event_advance':return f''')
   code=code.replace('if status:send(-2,-1,end-1);proc.stdin.flush()','if status:send(-2,-1,end-1)')
   code=code.replace('send(-3,-1,a.n);proc.stdin.flush();proc.stdin.close()\n assert proc.wait()==0','owner.finish(a.n)')
   code=code.replace("temp=here/(a.tag+'.input.bin');temp.write_bytes(q.tobytes())","temp=None")
   code=code.replace("live.run(temp,a.n,a.chunk)","live.run(q,a.n,a.chunk)")
   code=code.replace("temp.unlink(missing_ok=True)","pass")
   if os.getenv('TL_OPERATIONAL_REPLAY')!='1':
    code=code.replace("owner.finish(a.n)","owner.finish(a.n)\n np.savez_compressed(here/(a.tag+'.projection.npz'),actual_profit=engine[-2],loss=engine[-1])")
   code=code.replace('if proc.poll() is None:proc.kill();proc.wait()','owner.close()')
   assert 'proc.' not in code
   g={'__file__':str(p),'__name__':'__main__','Owner':Owner};exec(compile(code,str(p),'exec'),g);return g
  return old(path,*args,**kwargs)
 runpy.run_path=run_path
 p=D.parent/'event_policy_plane/run_geometry.py'
 code=p.read_text().replace('engine_aovl_event_policy.so','engine_aovl_single_owner.so')
 exec(compile(code,str(p),'exec'),{'__file__':str(p),'__name__':'__main__'})
