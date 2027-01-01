"""Teacher-supervised side-specific culmination correction in the inherited HFT readouts.
One constrained optimum, preserving the 44 frozen signs for all bounded context,
all original same-side stopping prefixes, and every opposite-side byte. Raw training rows
are temporary. The teacher is available only in this offline fit."""
import argparse,ctypes as C,hashlib,json,struct,sys
from pathlib import Path
import numpy as np
from scipy.optimize import linprog
P=C.c_void_p;I=C.c_int;SH=64;H=65;K=8;SIDE=1
p=argparse.ArgumentParser();p.add_argument("--side",type=int,choices=[0],default=0);p.add_argument("--mode",choices=["handoff"],default="handoff");p.add_argument("--handoff",type=Path,required=True);p.add_argument("--alternate-audit",type=Path);p.add_argument("--alternate-through",type=int,default=0)
for k in ('bundle','fixture','audit','actual','actual_grade','frozen_grade','tape','out'):p.add_argument('--'+k.replace('_','-'),type=Path,required=True)
a=p.parse_args();SIDE=a.side;mt=a.bundle/'lineage/mature_training';sys.path.insert(0,str(mt))
from frozen_hold_train import D,SH as SHAPES
from fit_robust_settlement_hold import read_audit,augment,hidden
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(a.fixture)=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
fixture=json.load(open(a.fixture));base_path=a.bundle/'lineage/native_lifecycle/hft_9.bin';raw=base_path.read_bytes()
offset=8;old=[]
for shape in SHAPES:
 n=int(np.prod(shape));old.append(np.frombuffer(raw,'<f4',n,offset).reshape(shape).copy());offset+=n*4
assert struct.unpack_from('<I',raw,offset)[0]==0x53544f50;offset+=4
offset7=offset;stop7=np.frombuffer(raw,'<f4',2*(159*64+65),offset).reshape(2,-1).copy();offset+=stop7.nbytes
offset9=offset;stop9=np.frombuffer(raw,'<f4',2*(133*64+65),offset).reshape(2,-1).copy();offset+=stop9.nbytes
assert struct.unpack_from('<II',raw,offset)==(0x53484c44,K);offset+=8
offsetco=offset;co=np.frombuffer(raw,'<f4',4*K*H,offset).reshape(2,2,K,H).copy();assert offset+co.nbytes==len(raw)
pr,ctx=read_audit(a.audit);fx=json.load(open(a.frozen_grade));ac=json.load(open(a.actual_grade));seq=json.load(open(a.actual))
handoff={r['fill_quote']:r for r in json.load(open(a.handoff))['all_actual_settlements']}
alt_pr,alt_ctx=read_audit(a.alternate_audit) if a.alternate_audit else ({},{})
cases={};frozen={c['fill_quote']:c for c in fx['cases']};actual={c['fill_quote']:c for c in ac['cases']}
for c in fx['cases']:
 f=c['fill_quote'];s,v=pr[f]
 if s==SIDE:cases[f]=dict(f=f,frozen=True,grade=c,actual=actual.get(f))
for c in ac['cases']:
 f,s=c['fill_quote'],c['actual_side']
 if s==SIDE and f not in cases:cases[f]=dict(f=f,frozen=False,grade=c,actual=c)
q=np.memmap(a.tape,D,'r',offset=16*fixture['offset'],shape=(fixture['quotes'],))
lib=C.CDLL(str(mt/'frozen_hold_fit.so'));fn=lib.tl_native_path_events
fn.argtypes=[P,I,I,I,P,P,P,P,P,I,P,C.c_bool];fn.restype=I
x7=np.empty((1200,131),'f4');y7=np.empty((1200,640),'f4');x9=np.empty((1200,120),'f4');y9=np.empty((1200,110),'f4');gs=np.empty(1200,'i4');ords=np.empty(1200,'i4')
cols=[1+k*14+h for k in range(5) for h in (1,3,4,5,6)]
data=[];lib.tl_native_fit_reset()
for f,c in sorted(cases.items()):
 s,anc=pr[f];ss,expiry,context=ctx[f];assert s==ss==SIDE
 t=int(q['t'][f]);r=int(np.searchsorted(q['t'],t+30000,'right'));hard=int(np.searchsorted(q['t'],t+28000,'right'))
 n=fn(q.ctypes.data,f,r,SIDE,x7.ctypes.data,y7.ctypes.data,x9.ctypes.data,y9.ctypes.data,gs.ctypes.data,1200,ords.ctypes.data,True);assert n>0
 j=ords[:n];age=q['t'][j]-t;mark=(q['b'][f]-q['a'][j]-2 if SIDE else q['b'][j]-q['a'][f]-2);cash=(q['b'][f]-q['a'][j+1]-2 if SIDE else q['b'][j+1]-q['a'][f]-2);timer=int(q['b'][f]-q['a'][hard]-2 if SIDE else q['b'][hard]-q['a'][f]-2)
 eligible=(age>=10000)&(age<28000)&(q['t'][j+1]<=t+30000)&(mark>0)
 if not eligible.any():continue
 j=j[eligible];cash=cash[eligible];mark=mark[eligible]*.01
 z7=np.empty((len(j),156),'f4');gg=gs[:n][eligible];xx=x7[:n][eligible]
 for g in range(4):
  m=gg==g
  if m.any():z7[m]=np.column_stack([xx[m],np.clip(xx[m]@old[0][g],0,1)[:,cols]])
 xx=x9[:n][eligible];z=xx@old[6][SIDE];z[:,[0,7]]=np.clip(z[:,[0,7]],-20,20)/10;z[:,[1,2,3,4,5,6,8,9]]=np.clip(z[:,[1,2,3,4,5,6,8,9]],0,1)
 z9=np.column_stack([xx,z]).astype('f4')
 h7,l7=hidden(augment(z7,mark,anc),stop7[SIDE]);h9,l9=hidden(augment(z9,mark,anc),stop9[SIDE])
 h=np.column_stack([h7,h9]).astype('f8');m0=(l7+l9).astype('f8');G=(h7@co[0,SIDE].T+h9@co[1,SIDE].T).astype('f8')
 cx=np.where((q['t'][j]<=expiry)[:,None],context[None,:],0.).astype('f8');score=m0+np.sum(cx*G,axis=1)
 g=c['grade'];req=g['isolated_request_quote'];actual_index=np.flatnonzero(j==req)
 if req>=0 and not len(actual_index):raise RuntimeError((f,req,j[-1]))
 first=int(actual_index[0]) if len(actual_index) else len(j)
 past=np.flatnonzero(score>=0);model_first=int(past[0]) if len(past) else len(j)
 assert model_first==first,(f,req,model_first,first,float(score[min(first,len(j)-1)]))
 # Optimize teacher profit under the observed entry-handoff interval,
 # preserving all immutable grades and independently controlled protective
 # decisions. The interval is used ONLY to construct offline labels.
 acase=c['actual'];full=np.r_[cash,timer];ex=np.r_[j+1,hard]
 best=int(full.max());prior_exit=int(acase['exit_quote']) if acase else int(ex[first])
 exact_opt=min(np.flatnonzero(full==best),key=lambda i:abs(int(q['t'][ex[i]]-q['t'][prior_exit])))
 opt=exact_opt;late=int(ex[exact_opt])<prior_exit;coop_best=None;lower=None;upper=None;target=False
 u=handoff.get(f)
 if u and acase and not c['frozen'] and acase['teacher_side']==SIDE and u['actual_profit_exit']:
  lower=u['handoff_lower'];upper=u['handoff_upper_exclusive']
  safe=(ex>=lower)&(ex<upper)
  if safe.any():
   coop_best=int(full[safe].max())
   opt=int(min(np.flatnonzero(safe&(full==coop_best)),key=lambda i:abs(int(q['t'][ex[i]]-q['t'][prior_exit]))))
   target=bool(coop_best>max(acase['cash_cents'],g['isolated_cash_cents']))
 d=dict(f=f,coop_best=coop_best,lower=lower,upper=upper,teacher_case=c['grade'],late=late,exact_opt=int(exact_opt),prior_exit=prior_exit,freeze=c['frozen'],target=target,h=h,base=m0,G=G,cx=cx,score=score,j=j,cash=cash,timer=timer,first=first,opt=opt,best=best,regret=max(0,(coop_best or 0)-g['isolated_cash_cents']))
 if f<=a.alternate_through and f in alt_ctx and f in alt_pr and c['actual'] and alt_pr[f][0]==SIDE and alt_ctx[f][0]==SIDE:
  ap=alt_pr[f];_,ae,ax=alt_ctx[f]
  assert abs(ap[1]-anc)<1e-6,(f,ap,anc)
  acx=np.where((q['t'][j]<=ae)[:,None],ax[None,:],0.).astype('f8')
  alt=m0+np.sum(acx*G,axis=1)
  if not np.array_equal(alt,score):d['alternate_score']=alt
 data.append(d)
print('side',SIDE,'trade cases',len(data),'targets',[(d['f'],int(d['j'][d['opt']]) if d['opt']<len(d['j']) else -1,d['best'],d['regret']) for d in data if d['target']],flush=True)
assert sum(d['target'] for d in data)>0
# Freeze the observed prefix of every other actual SELL, including wrong
# directions and timer closures. Freeze the immutable SELL cases robustly
# over the whole settlement-context cone c0=[0,1], |ci|<=c0.
A=[];B=[];sl=[];targets=[d for d in data if d["target"]];targetids={d["f"]:i for i,d in enumerate(targets)}
for d in data:
 k=d['opt'] if d['target'] else d['first'];n=min(k+1,len(d['j']));h=d['h'][:n];score=d['score'][:n]
 sign=np.where(np.arange(n)==k,1.,-1.)
 # For the new teacher request, impose a nonzero margin. For inherited
 # decisions keep the old signed margin when close to a boundary.
 floor=np.full(n,.25) if d['target'] else np.minimum(.1,np.maximum(0.,sign*score)*.5)
 A.append(sign[:,None]*h);B.append(floor-sign*score);sl.extend([targetids.get(d["f"],-1)]*n)
 if 'alternate_score' in d:
  alt=d['alternate_score'][:n];f=np.full(n,.25) if d['target'] else np.maximum(.1,np.minimum(.25,np.abs(score)*.5))
  A.append(sign[:,None]*h);B.append(f-sign*alt);sl.extend([targetids.get(d["f"],-1)]*n)
  print('alternate actual settlement context',d['f'],float(np.min(sign*alt)),flush=True)
 if d['freeze']:
  G=d['G'][:n];base=d['base'][:n];worst=sign*base+np.minimum(0.,sign*G[:,0]-np.sum(np.abs(G[:,1:]),axis=1))
  print('frozen',d['f'],'min robust',float(worst.min()),flush=False)
  assert worst.min()>-.002,(d['f'],worst.min())
  f=np.minimum(.1,np.maximum(0.,worst)*.5)
  A.append(sign[:,None]*h);B.append(f-worst);sl.extend([-1]*n)
A=np.concatenate(A);B=np.concatenate(B)
# Minimum maximum coefficient displacement in the 130-dimensional existing
# two-head readout. A single LP solves all hard teacher and protection constraints.
n=A.shape[1];nt=len(targets);eye=np.eye(n)
# One maximum signed-margin deficiency per trade: no bias toward densely quoted paths.
S=np.zeros((len(A),nt))
for i,t in enumerate(sl):
 if t>=0:S[i,t]=1
weights=np.array([d['regret']/max(1.,float(np.max(np.abs(d['score'][:min(d['opt']+1,len(d['score']))])))) for d in targets])
block=np.column_stack([np.r_[-A,eye,-eye], np.r_[-S,np.zeros((2*n,nt))], np.r_[np.zeros(len(A)),-np.ones(2*n)]])
rhs=np.r_[-B,np.zeros(2*n)];obj=np.r_[np.zeros(n),weights,0.]
bounds=[(None,None)]*n+[(0,None)]*(nt+1)
res=linprog(obj,A_ub=block,b_ub=rhs,bounds=bounds,method='highs')
print('REGRET_SOLVE',res.message,'constraints',len(B),'weighted deficiency',res.fun,flush=True)
if not res.success:raise RuntimeError('Hard frozen constraints infeasible')
# Lexicographic minimum disturbance after economic optimality.
optimal=res.fun
res=linprog(np.r_[np.zeros(n+nt),1.],A_ub=np.r_[block,obj[None,:]],b_ub=np.r_[rhs,optimal+1e-6],bounds=bounds,method='highs')
print('DISTURBANCE_SOLVE',res.message,flush=True)
assert res.success
delta=res.x[:n];x7=stop7.copy();x9=stop9.copy();x7[SIDE,-H:]+=delta[:H].astype('f4');x9[SIDE,-H:]+=delta[H:].astype('f4')
# Float32 export is tested again on native replay, not inferred from LP alone.
buf=bytearray(raw);buf[offset7:offset7+stop7.nbytes]=x7.astype('<f4').tobytes();buf[offset9:offset9+stop9.nbytes]=x9.astype('<f4').tobytes()
assert np.array_equal(x7[1-SIDE],stop7[1-SIDE]) and np.array_equal(x9[1-SIDE],stop9[1-SIDE]);assert bytes(buf[offsetco:])==raw[offsetco:]
a.out.write_bytes(buf)
dd=np.r_[x7[SIDE,-H:]-stop7[SIDE,-H:],x9[SIDE,-H:]-stop9[SIDE,-H:]].astype('f8')
report=dict(side=SIDE,mode='rearmed_actual_buy_handoff',targets=[],constraints=len(B),weighted_deficiency=float(optimal),alternate_context_cases=[d["f"] for d in data if "alternate_score" in d],solver='lexicographic economic margin and minimum-Linf constrained LP',max_displacement=float(np.max(np.abs(dd))),min_constraint_slack=float((A@dd+S@res.x[n:n+nt]-B).min()),baseline_sha=sha(base_path),new_sha=sha(a.out),retained_raw_rows=0,case_grades=[])
for d in data:
 z=d['score']+d['h']@dd;ii=np.flatnonzero(z>=0);new=int(ii[0]) if len(ii) else len(z);cash=int(d['cash'][new]) if new<len(z) else d['timer']
 r=dict(fill=d['f'],cooperative_peak_cents=d['coop_best'],handoff_lower=d['lower'],handoff_upper=d['upper'],late=d['late'],previous_exit=d['prior_exit'],frozen=d['freeze'],target=d['target'],prior_req=int(d['j'][d['first']]) if d['first']<len(z) else -1,new_req=int(d['j'][new]) if new<len(z) else -1,profit_cents=cash,teacher_executable_cents=d['best'],target_request=int(d['j'][d['opt']]) if d['opt']<len(z) else -1)
 report['case_grades'].append(r)
 if d['target']:report['targets'].append(r)
 print(r)
a.out.with_suffix('.deep_exit.json').write_text(json.dumps(report,indent=2)+'\n')
