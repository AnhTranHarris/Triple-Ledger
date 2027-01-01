"""Actual-only settlement-aware HFT07/HFT09 stop-readout residual.
Keep all previous forecast and stop hidden weights intact; condition the readout
on observed settlement/entry context. Teacher labels used after maturity only.
No raw rows, IDs, market prices or teacher values are runtime bank fields."""
import argparse,ctypes as C,json,hashlib,struct
from pathlib import Path
import numpy as np
import torch
from frozen_hold_train import load,D
P=C.c_void_p;I=C.c_int;K=8;SH=64
def read_audit(p):
 prior={};ctx={}
 for l in p.read_text().splitlines():
  if l.startswith('ENTRY_PROFIT_PRIOR '):_,d,s,v=l.split();prior[int(d)+1]=(int(s),float(v))
  if l.startswith('ENTRY_STOP_CONTEXT '):
   _,d,s,e,*x=l.split();assert len(x)==K;ctx[int(d)+1]=(int(s),int(e),np.asarray(x,'f4'))
 return prior,ctx
def augment(x,mark,anchor):
 anchor=max(0.,anchor) if np.isfinite(anchor) else 0.
 return np.column_stack([x,np.full(len(x),np.tanh(anchor*.25),dtype='f4'),np.tanh((mark-anchor)*.5),np.clip(mark/max(.25,anchor),-2,2)*.5]).astype('f4')
def hidden(x,weights):
 d=x.shape[1];h=np.tanh(x@weights[:d*SH].reshape(d,SH))
 base=h@weights[d*SH:d*SH+SH]+weights[-1]
 return np.column_stack((h,np.ones(len(h),'f4'))),base
def bank_prefix(a):
 raw0=a.base.read_bytes();raw=a.warm.read_bytes()
 assert raw[:len(raw0)]==raw0 and struct.unpack_from('<I',raw,len(raw0))[0]==0x53544f50
 prev7=np.frombuffer(raw,'<f4',2*(159*SH+SH+1),len(raw0)+4).reshape(2,-1).copy()
 prev9=np.frombuffer(raw,'<f4',2*(133*SH+SH+1),len(raw0)+4+prev7.nbytes).reshape(2,-1).copy()
 assert len(raw)==len(raw0)+4+prev7.nbytes+prev9.nbytes
 return raw,prev7,prev9
def main():
 p=argparse.ArgumentParser()
 for k in ('fixture','actual','fixed-grade','actual-grade','audit','tape','base','warm','out'):p.add_argument('--'+k,type=Path,required=True)
 a=p.parse_args()
 assert hashlib.sha256(a.fixture.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fx=json.loads(a.fixture.read_text());prior,contexts=read_audit(a.audit)
 fixed={x['fill_quote']:x for x in json.loads(a.fixed_grade.read_text())['cases']}
 actual={x['fill_quote']:x for x in json.loads(a.actual_grade.read_text())['cases']}
 rows={}
 for g,xs in fx['groups'].items():
  for x in xs:
   f=x['fill_quote'];s,v=prior[f];assert g=='TIE' or s==x['teacher_side'];peak=x['sell' if s else 'buy']['peak_cents']
   rows[f]=(s,peak,v,True,fixed[f])
 for x in json.loads(a.actual.read_text())['case_grades']:
  f=x['fill_quote'];s=x['actual_side']
  if f in rows or x['teacher_side']!=s:continue
  c,v=prior[f];assert c==s
  rows[f]=(s,x['teacher_sell_cents' if s else 'teacher_buy_cents'],v,False,actual[f])
 q=np.memmap(a.tape,D,'r',offset=16*fx['offset'],shape=(fx['quotes'],))
 raw,prev7,prev9=bank_prefix(a);old=load(a.base)
 lib=C.CDLL(str(Path(__file__).with_name('frozen_hold_fit.so')))
 fn=lib.tl_native_path_events;fn.argtypes=[P,I,I,I,P,P,P,P,P,I,P,C.c_bool];fn.restype=I
 label=lib.tl_native_label;label.argtypes=[P,I,I,I,P];label.restype=I
 x7=np.empty((1200,131),'f4');y7=np.empty((1200,640),'f4');x9=np.empty((1200,120),'f4');y9=np.empty((1200,110),'f4');gs=np.empty(1200,'i4');ord=np.empty(1200,'i4');lbl=np.empty(9,'i4')
 cols=[1+k*14+h for k in range(5) for h in (1,3,4,5,6)]
 data=[[],[]];lib.tl_native_fit_reset()
 for f,(s,peak,anchor,frozen,baseline) in sorted(rows.items()):
  _,expiry,c=contexts[f];assert contexts[f][0]==s
  t=q['t'][f];r=int(np.searchsorted(q['t'],t+30000,'right'));hard=int(np.searchsorted(q['t'],t+28000,'right'))
  assert label(q.ctypes.data,len(q),f,r,lbl.ctypes.data)==1 and lbl[0]==0 and lbl[3+2*s]==peak
  n=fn(q.ctypes.data,f,r,s,x7.ctypes.data,y7.ctypes.data,x9.ctypes.data,y9.ctypes.data,gs.ctypes.data,1200,ord.ctypes.data,True);assert n>0
  j=ord[:n];age=q['t'][j]-t
  mark=(q['b'][f]-q['a'][j]-2 if s else q['b'][j]-q['a'][f]-2)
  cash=(q['b'][f]-q['a'][j+1]-2 if s else q['b'][j+1]-q['a'][f]-2)
  timer=int(q['b'][f]-q['a'][hard]-2 if s else q['b'][hard]-q['a'][f]-2)
  eligible=(age>=10000)&(age<28000)&(q['t'][j+1]<=t+30000)&(mark>0)
  if not eligible.any():continue
  cash=cash[eligible];mark=mark[eligible]*.01;j=j[eligible]
  best=max(timer,int(cash.max()));suffix=np.maximum.accumulate(np.r_[cash,timer][::-1])[::-1][:-1]
  # Frozen grades are exact timing locks. Already-preferred (95%) or
  # executable-ceiling cases retain the accepted native stopping action.
  basecash=baseline['isolated_cash_cents'];preserve=frozen or basecash>=best or basecash*100>=87*peak
  if preserve:
   req=baseline['isolated_request_quote'];yes=j==req;first=int(np.flatnonzero(yes)[0]) if yes.any() else len(j)
   if req>=0:assert yes.any(),(f,req)
  else:
   yes=cash>=suffix;ix=np.flatnonzero(cash==best);first=int(ix[0]) if len(ix) else len(j)
  # Only a request on the first optimal executable opportunity is required.
  # Prior hold decisions must survive; later events secondary to first fill.
  index=np.arange(len(j));before=index<first
  weights=np.zeros(len(j),'f4')
  if before.any():
   regret=(suffix-cash).astype('f4')/max(20,abs(best));mass=1.+np.minimum(regret[before],2.);weights[before]=mass/mass.sum()
  if first<len(j):weights[first]=1.
  after=index>first
  if not preserve and after.any():weights[after]=.15/after.sum()
  if preserve:weights*=8. if frozen else 4.
  z7=np.empty((len(j),156),'f4');gg=gs[:n][eligible];xx=x7[:n][eligible]
  for g in range(4):
   m=gg==g
   if m.any():z7[m]=np.column_stack([xx[m],np.clip(xx[m]@old[0][g],0,1)[:,cols]])
  xx=x9[:n][eligible];z=xx@old[6][s];z[:,[0,7]]=np.clip(z[:,[0,7]],-20,20)/10;z[:,[1,2,3,4,5,6,8,9]]=np.clip(z[:,[1,2,3,4,5,6,8,9]],0,1);z9=np.column_stack([xx,z]).astype('f4')
  h7,l7=hidden(augment(z7,mark,anchor),prev7[s]);h9,l9=hidden(augment(z9,mark,anchor),prev9[s])
  ctx=np.where((q['t'][j]<=expiry)[:,None],c[None,:],0.).astype('f4')
  design=np.concatenate([np.einsum('ij,ik->ijk',ctx,h7).reshape(len(j),-1),np.einsum('ij,ik->ijk',ctx,h9).reshape(len(j),-1)],axis=1)
  h=np.column_stack((h7,h9))
  data[s].append(dict(f=f,design=design,hidden=h,base=l7+l9,yes=yes,weight=weights,preserve=preserve,frozen=frozen,first=first,cash=cash,timer=timer,peak=peak,best=best,basecash=basecash))
 torch.set_num_threads(1);torch.set_num_interop_threads(1)
 results=[];out7=[];out9=[]
 for s in (0,1):
  cases=data[s];x=torch.from_numpy(np.concatenate([v['design'] for v in cases]));z=torch.from_numpy(np.concatenate([v['base'] for v in cases]));y=torch.from_numpy(np.concatenate([v['yes'] for v in cases]).astype('f4')*2-1);w=torch.from_numpy(np.concatenate([v['weight'] for v in cases]));w=w/w.sum()
  # Robust freeze for every bounded possible preceding settlement context.
  # c0=a in [0,1], |ci|<=a, so min signed residual over that cone is
  # min(0, sign*g0-sum(abs(g1..g7))). Preserve all frozen pre-stop signs.
  H=[];sign=[];margin=[]
  for c in cases:
   if not c['frozen']:continue
   n=min(c['first']+1,len(c['cash']))
   h=c['hidden'][:n];sg=(c['yes'][:n].astype('f4')*2-1);bm=sg*c['base'][:n]
   assert np.min(bm)>-1e-3, (c['f'],float(np.min(bm)))
   H.append(h);sign.append(sg);margin.append(np.maximum(0.,bm))
  H=torch.from_numpy(np.concatenate(H));sg=torch.from_numpy(np.concatenate(sign));bm=torch.from_numpy(np.concatenate(margin))
  coef=torch.nn.Parameter(torch.zeros(2*K*(SH+1)));opt=torch.optim.LBFGS([coef],lr=1.,max_iter=450,max_eval=600,history_size=30,tolerance_grad=1e-7,tolerance_change=1e-10,line_search_fn='strong_wolfe');steps=0
  def closure():
   nonlocal steps
   opt.zero_grad();pred=z+x@coef
   G=H@torch.cat([coef[:K*(SH+1)].reshape(K,SH+1),coef[K*(SH+1):].reshape(K,SH+1)],dim=1).T
   worst=torch.minimum(torch.zeros_like(bm),sg*G[:,0]-G[:,1:].abs().sum(1))
   # The freeze condition is a hard certificate at export, not a trading threshold.
   violation=torch.relu(-(bm*.99+worst));loss=(torch.relu(1-y*pred).square()*w).sum()+1e-5*coef.square().sum()+1000*violation.square().mean();loss.backward();steps+=1
   if steps%100==0:print('SETTLE_HOLD_FIT',s,steps,float(loss.detach()),flush=True)
   return loss
  opt.step(closure)
  with torch.no_grad():
   G=H@torch.cat([coef[:K*(SH+1)].reshape(K,SH+1),coef[K*(SH+1):].reshape(K,SH+1)],dim=1).T
   worst=torch.minimum(torch.zeros_like(bm),sg*G[:,0]-G[:,1:].abs().sum(1))
   m=worst<0;alpha=min(1.,float(torch.min(.99*bm[m]/(-worst[m])))) if m.any() else 1.
   alpha=max(0.,alpha);coef.mul_(alpha);score=(z+x@coef).numpy();v=coef.detach().numpy().astype('<f4')
  k=0;report=dict(side=s,cases=len(cases),frozen_count=sum(c['frozen'] for c in cases),preserved_count=sum(c['preserve'] for c in cases),repaired_count=sum(not c['preserve'] for c in cases),evaluations=steps,coefficient_norm=float(np.linalg.norm(v)),robust_frozen_constraints=len(bm),certified_scale=alpha,frozen_cents=0,frozen_teacher_cents=0,new_before_cents=0,new_after_cents=0,new_teacher_cents=0,locked_exit_changes=0,correct_prefix=0,case_grades=[])
  for c in cases:
   zc=score[k:k+len(c['cash'])];k+=len(zc);ii=np.flatnonzero(zc>=0);j=int(ii[0]) if len(ii) else len(zc);pnl=int(c['cash'][j]) if j<len(zc) else c['timer']
   report['correct_prefix']+=int(j==c['first'])
   if c['preserve'] and j!=c['first']:report['locked_exit_changes']+=1
   if c['frozen']:report['frozen_cents']+=pnl;report['frozen_teacher_cents']+=c['peak']
   else:report['new_before_cents']+=c['basecash'];report['new_after_cents']+=pnl;report['new_teacher_cents']+=c['peak']
   report['case_grades'].append(dict(fill_quote=c['f'],frozen=c['frozen'],preserve=c['preserve'],before_cents=c['basecash'],after_cents=pnl,teacher_cents=c['peak'],executable_ceiling_cents=c['best']))
  results.append(report);print('SETTLE_HOLD_TRAIN_GRADE',{k:v for k,v in report.items() if k!='case_grades'},flush=True)
  out7.append(v[:K*(SH+1)]);out9.append(v[K*(SH+1):])
  del x,z,y,w,score,coef,opt;data[s].clear()
 new=raw+struct.pack('<II',0x53484c44,K)+np.stack(out7).tobytes()+np.stack(out9).tobytes();a.out.write_bytes(new)
 receipt=dict(status='offline_actual_only_robust_frozen_settlement_hold_readout',warm_sha256=hashlib.sha256(raw).hexdigest(),candidate_sha256=hashlib.sha256(new).hexdigest(),context_width=K,side_reports=results,retained_raw_rows=0,architecture='original HFT and stop arrays byte-identical; two context-conditioned 65-value readouts per side, computed once per position')
 a.out.with_suffix('.json').write_text(json.dumps(receipt,indent=2)+'\n')
if __name__=='__main__':main()
