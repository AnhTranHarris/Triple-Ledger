"""BUY-only cooperative stopping-readout correction on two actual chronological
sequences. Offline labels only, reuse native HFT07/09 hidden geometry. Freeze
all prior BUY stopping prefixes across bounded settlement contexts. SELL bytes
and all hidden/peak heads are unchanged. No runtime anchor lookup."""
import argparse,ctypes as C,json,hashlib,struct
from pathlib import Path
import numpy as np
import torch
from frozen_hold_train import load,D
from fit_robust_settlement_hold import read_audit,augment,hidden,bank_prefix,K,SH
P=C.c_void_p;I=C.c_int;H=SH+1;N=K*H

def main():
 p=argparse.ArgumentParser()
 for k in ('fixture','fixed-grade','tape','base','warm','current','out'):p.add_argument('--'+k,type=Path,required=True)
 p.add_argument('--episode',nargs=3,action='append',required=True,metavar=('ACTUAL','GRADE','AUDIT'));a=p.parse_args()
 assert hashlib.sha256(a.fixture.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fx=json.loads(a.fixture.read_text());fixed={x['fill_quote']:x for x in json.loads(a.fixed_grade.read_text())['cases']}
 raw,prev7,prev9=bank_prefix(a);current=a.current.read_bytes();assert current.startswith(raw) and len(current)==len(raw)+8+4*4*N
 assert struct.unpack_from('<II',current,len(raw))==(0x53484c44,K)
 oldco=np.frombuffer(current,'<f4',4*N,len(raw)+8).copy().reshape(2,2,N)
 old=load(a.base);ep=[]
 for actual,grade,audit in a.episode:
  pr,ctx=read_audit(Path(audit));ep.append((json.loads(Path(actual).read_text())['case_grades'],{x['fill_quote']:x for x in json.loads(Path(grade).read_text())['cases']},pr,ctx))
 rows={}
 def add(f,peak,prior,ctx,frozen,baseline,source):
  side,anchor=prior[f];ss,expiry,c=ctx[f];assert side==ss==0
  e=dict(peak=peak,anchor=anchor,expiry=expiry,c=c,frozen=frozen,baseline=baseline,source=source)
  candidates=rows.setdefault(f,[])
  if not any(x['anchor']==anchor and x['expiry']==expiry and np.array_equal(x['c'],c) for x in candidates):candidates.append(e)
 # Frozen prefix signs are defended independently of observed context. Fixed
 # entry forecasts come from the same full-system arbitration as the replay.
 for x in fx['groups']['BUY']:
  f=x['fill_quote'];add(f,x['buy']['peak_cents'],ep[-1][2],ep[-1][3],True,fixed[f],'frozen')
 for e,(actual,grade,pr,ctx) in enumerate(ep):
  for x in actual:
   f=x['fill_quote']
   if x['teacher_side']==x['actual_side']==0 and f not in fixed:
    add(f,x['teacher_buy_cents'],pr,ctx,False,grade[f],f'actual{e}')
 q=np.memmap(a.tape,D,'r',offset=16*fx['offset'],shape=(fx['quotes'],))
 lib=C.CDLL(str(Path(__file__).with_name('frozen_hold_fit.so')))
 fn=lib.tl_native_path_events;fn.argtypes=[P,I,I,I,P,P,P,P,P,I,P,C.c_bool];fn.restype=I
 label=lib.tl_native_label;label.argtypes=[P,I,I,I,P];label.restype=I
 x7=np.empty((1200,131),'f4');y7=np.empty((1200,640),'f4');x9=np.empty((1200,120),'f4');y9=np.empty((1200,110),'f4');gs=np.empty(1200,'i4');ord=np.empty(1200,'i4');lbl=np.empty(9,'i4')
 cols=[1+k*14+h for k in range(5) for h in (1,3,4,5,6)]
 data=[];lib.tl_native_fit_reset()
 for f,entries in sorted(rows.items()):
  t=q['t'][f];r=int(np.searchsorted(q['t'],t+30000,'right'));hard=int(np.searchsorted(q['t'],t+28000,'right'))
  assert label(q.ctypes.data,len(q),f,r,lbl.ctypes.data)==1 and lbl[0]==0
  n=fn(q.ctypes.data,f,r,0,x7.ctypes.data,y7.ctypes.data,x9.ctypes.data,y9.ctypes.data,gs.ctypes.data,1200,ord.ctypes.data,True);assert n>0
  j=ord[:n];age=q['t'][j]-t;mark=q['b'][j]-q['a'][f]-2;cash=q['b'][j+1]-q['a'][f]-2;timer=int(q['b'][hard]-q['a'][f]-2)
  eligible=(age>=10000)&(age<28000)&(q['t'][j+1]<=t+30000)&(mark>0)
  if not eligible.any():continue
  cash=cash[eligible];mark=mark[eligible]*.01;j=j[eligible];best=max(timer,int(cash.max()));suffix=np.maximum.accumulate(np.r_[cash,timer][::-1])[::-1][:-1]
  z7=np.empty((len(j),156),'f4');gg=gs[:n][eligible];xx=x7[:n][eligible]
  for g in range(4):
   m=gg==g
   if m.any():z7[m]=np.column_stack([xx[m],np.clip(xx[m]@old[0][g],0,1)[:,cols]])
  xx=x9[:n][eligible];z=xx@old[6][0];z[:,[0,7]]=np.clip(z[:,[0,7]],-20,20)/10;z[:,[1,2,3,4,5,6,8,9]]=np.clip(z[:,[1,2,3,4,5,6,8,9]],0,1);z9=np.column_stack([xx,z]).astype('f4')
  for e in entries:
   peak=e['peak'];assert lbl[3]==peak,(f,lbl,peak)
   basecash=e['baseline']['isolated_cash_cents'];frozen=e['frozen'];preserve=frozen or basecash>=best or basecash*100>=87*peak
   if preserve:
    req=e['baseline']['isolated_request_quote'];yes=j==req;first=int(np.flatnonzero(yes)[0]) if yes.any() else len(j)
    if req>=0:assert yes.any(),(f,req)
   else:
    yes=cash>=suffix;ix=np.flatnonzero(cash==best);first=int(ix[0]) if len(ix) else len(j)
   i=np.arange(len(j));before=i<first;weights=np.zeros(len(j),'f4')
   if before.any():
    regret=(suffix-cash).astype('f4')/max(20,abs(best));mass=1.+np.minimum(regret[before],2.);weights[before]=mass/mass.sum()
   if first<len(j):weights[first]=1.
   after=i>first
   if not preserve and after.any():weights[after]=.15/after.sum()
   if preserve:weights*=8. if frozen else 4.
   else:weights*=1.+max(0,best-basecash)/max(20,abs(best))
   h7,l7=hidden(augment(z7,mark,e['anchor']),prev7[0]);h9,l9=hidden(augment(z9,mark,e['anchor']),prev9[0]);h=np.column_stack((h7,h9))
   ctx=np.where((q['t'][j]<=e['expiry'])[:,None],e['c'][None,:],0.).astype('f4')
   design=np.concatenate([h,np.einsum('ij,ik->ijk',ctx,h7).reshape(len(j),-1),np.einsum('ij,ik->ijk',ctx,h9).reshape(len(j),-1)],axis=1)
   data.append(dict(f=f,source=e['source'],design=design,hidden=h,base=l7+l9,yes=yes,weight=weights,preserve=preserve,frozen=frozen,first=first,cash=cash,timer=timer,peak=peak,best=best,basecash=basecash))
 torch.set_num_threads(1);torch.set_num_interop_threads(1)
 x=torch.from_numpy(np.concatenate([v['design'] for v in data]));z=torch.from_numpy(np.concatenate([v['base'] for v in data]));y=torch.from_numpy(np.concatenate([v['yes'] for v in data]).astype('f4')*2-1);w=torch.from_numpy(np.concatenate([v['weight'] for v in data]));w/=w.sum()
 hh=[];sign=[];margin=[]
 for c in data:
  if not c['frozen']:continue
  n=min(c['first']+1,len(c['cash']));hh.append(c['hidden'][:n]);s=c['yes'][:n].astype('f4')*2-1;sign.append(s);margin.append(s*c['base'][:n])
 h=torch.from_numpy(np.concatenate(hh));sg=torch.from_numpy(np.concatenate(sign));bm=torch.from_numpy(np.concatenate(margin))
 v0=torch.from_numpy(np.r_[np.zeros(2*H,'f4'),oldco[0,0],oldco[1,0]].astype('f4'))
 def robust(v):
  G=h@torch.cat([v[2*H:2*H+N].reshape(K,H),v[2*H+N:].reshape(K,H)],dim=1).T
  return bm+sg*(h@v[:2*H])+torch.minimum(torch.zeros_like(bm),sg*G[:,0]-G[:,1:].abs().sum(1))
 initial=robust(v0).detach();print('initial robust min',float(initial.min()),'rows',len(initial),flush=True)
 assert float(initial.min())>-0.001
 # Frozen base signs can never reverse for any bounded context; keep at least
 # one percent of the old certified margin, subject to float-rounding guard.
 floor=torch.maximum(torch.zeros_like(initial),.01*initial)
 coef=torch.nn.Parameter(v0.clone());opt=torch.optim.LBFGS([coef],lr=1.,max_iter=500,max_eval=650,history_size=40,tolerance_grad=1e-7,tolerance_change=1e-10,line_search_fn='strong_wolfe');steps=0
 def closure():
  nonlocal steps
  opt.zero_grad();pred=z+x@coef
  violation=torch.relu(floor-robust(coef))
  loss=(torch.relu(1-y*pred).square()*w).sum()+1e-5*(coef-v0).square().sum()+3000*violation.square().mean()
  loss.backward();steps+=1
  if steps%100==0:print('BUY_JOINT_FIT',steps,float(loss.detach()),flush=True)
  return loss
 opt.step(closure)
 with torch.no_grad():
  # The robust bound is concave. Convex interpolation from the feasible
  # accepted bank certifies every frozen prefix, not a parameter sweep.
  fin=robust(coef);m=fin<floor
  alpha=min(1.,float(torch.min((initial[m]-floor[m])/(initial[m]-fin[m])))) if m.any() else 1.
  alpha=max(0.,alpha*.999 if alpha<1 else alpha);coef.copy_(v0+alpha*(coef-v0))
  score=(z+x@coef).numpy();v=coef.detach().numpy().astype('<f4')
 report=dict(status='actual_only_buy_joint_stop_readout',certified_scale=alpha,evaluations=steps,frozen_constraints=len(initial),min_robust_margin=float(robust(coef).min()),case_grades=[],retained_raw_rows=0)
 k=0
 for c in data:
  zz=score[k:k+len(c['cash'])];k+=len(zz);ii=np.flatnonzero(zz>=0);j=int(ii[0]) if len(ii) else len(zz);pnl=int(c['cash'][j]) if j<len(zz) else c['timer']
  report['case_grades'].append(dict(fill_quote=c['f'],source=c['source'],frozen=c['frozen'],preserve=c['preserve'],before_cents=c['basecash'],after_cents=pnl,teacher_cents=c['peak'],executable_ceiling_cents=c['best'],expected_request=c['first'],actual_request=j))
 # Data layout unchanged: update only BUY final readout and BUY context
 # readout; retain all original hidden weights and all SELL bytes.
 p7=prev7.copy();p9=prev9.copy();p7[0,-H:]+=v[:H];p9[0,-H:]+=v[H:2*H]
 co=oldco.copy();co[0,0]=v[2*H:2*H+N];co[1,0]=v[2*H+N:]
 new=a.base.read_bytes()+struct.pack('<I',0x53544f50)+p7.astype('<f4').tobytes()+p9.astype('<f4').tobytes()+struct.pack('<II',0x53484c44,K)+co.astype('<f4').tobytes()
 assert len(new)==len(current);a.out.write_bytes(new);report['candidate_sha256']=hashlib.sha256(new).hexdigest();report['previous_sha256']=hashlib.sha256(current).hexdigest();a.out.with_suffix('.json').write_text(json.dumps(report,indent=2)+'\n')
 for source in sorted({x['source'] for x in report['case_grades']}):
  c=[x for x in report['case_grades'] if x['source']==source];print(source,len(c),sum(x['before_cents'] for x in c),sum(x['after_cents'] for x in c),sum(x['teacher_cents'] for x in c),'changed_locked',sum(x['preserve'] and x['actual_request']!=x['expected_request'] for x in c),flush=True)
 print('CERTIFIED',alpha,report['min_robust_margin'],flush=True)
if __name__=='__main__':main()
