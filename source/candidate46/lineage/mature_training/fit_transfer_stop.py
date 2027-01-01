"""Continual, actual-only executable optimal-stopping supervision.
Warm-start the accepted cooperative stop heads; train side-specific transfer on matured actual positions.
Native HFT07/HFT09 stacked geometry; no teacher inputs in serving."""
import argparse,ctypes as C,json,hashlib,struct
from pathlib import Path
import numpy as np
import torch
from torch import nn
from frozen_hold_train import load,D
P=C.c_void_p;I=C.c_int;SH=64
def read_prior(p):
 out={}
 for line in p.read_text().splitlines():
  if line.startswith('ENTRY_PROFIT_PRIOR '):
   _,i,s,v=line.split();out[int(i)+1]=(int(s),float(v))
 return out
def augment(x,mark,anchor):
 anchor=max(0.,anchor) if np.isfinite(anchor) else 0.
 return np.column_stack([x,np.full(len(x),np.tanh(anchor*.25),dtype='f4'),np.tanh((mark-anchor)*.5),np.clip(mark/max(.25,anchor),-2,2)*.5]).astype('f4')
class StopNet(nn.Module):
 def __init__(self):
  super().__init__()
  self.a=nn.Sequential(nn.Linear(159,SH,bias=False),nn.Tanh(),nn.Linear(SH,1))
  self.b=nn.Sequential(nn.Linear(133,SH,bias=False),nn.Tanh(),nn.Linear(SH,1))
 def forward(self,x,y):return (self.a(x)+self.b(y))[:,0]
def main():
 p=argparse.ArgumentParser()
 for k in ('fixture','actual','history','prior','tape','bank','warm','out'):p.add_argument('--'+k,type=Path,required=True)
 a=p.parse_args()
 assert hashlib.sha256(a.fixture.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fx=json.loads(a.fixture.read_text());prior=read_prior(a.prior);rows={}
 for g,xs in fx['groups'].items():
  for x in xs:
   f=x['fill_quote'];s,anc=prior[f];assert g=='TIE' or s==x['teacher_side']
   y=x['sell' if s else 'buy'];rows[f]=(s,y['peak_cents'],y['peak_quote'],anc,True)
 # History contains actual settlements from the previous stop replay, not
 # invented teacher entry schedules. Only correct-direction executed trades.
 current=json.loads(a.actual.read_text())['case_grades']
 history=json.loads(a.history.read_text())['actual_sequential_native_receipt']['case_grades']
 stats=dict(history=0,current=0,source_unmatched=0,wrong_side_excluded=0)
 for origin,items in (('current',current),('history',history)):
  for x in items:
   f=x['fill_quote'];s=x['actual_side']
   if x['teacher_side']!=s:stats['wrong_side_excluded']+=1;continue
   if f in rows:continue
   if f not in prior or prior[f][0]!=s:stats['source_unmatched']+=1;continue
   rows[f]=(s,x['teacher_sell_cents' if s else 'teacher_buy_cents'],None,prior[f][1],False)
   stats[origin]+=1
 q=np.memmap(a.tape,D,'r',offset=16*fx['offset'],shape=(fx['quotes'],))
 lib=C.CDLL(str(Path(__file__).with_name('frozen_hold_fit.so')))
 fn=lib.tl_native_path_events;fn.argtypes=[P,I,I,I,P,P,P,P,P,I,P,C.c_bool];fn.restype=I
 label=lib.tl_native_label;label.argtypes=[P,I,I,I,P];label.restype=I
 raw0=a.bank.read_bytes();warm=a.warm.read_bytes();assert warm[:len(raw0)]==raw0 and struct.unpack_from('<I',warm,len(raw0))[0]==0x53544f50
 prev7=np.frombuffer(warm,'<f4',2*(159*SH+SH+1),len(raw0)+4).reshape(2,-1).copy()
 prev9=np.frombuffer(warm,'<f4',2*(133*SH+SH+1),len(raw0)+4+prev7.nbytes).reshape(2,-1).copy()
 assert len(warm)==len(raw0)+4+prev7.nbytes+prev9.nbytes
 old=load(a.bank);x7=np.empty((1200,131),'f4');y7=np.empty((1200,640),'f4');x9=np.empty((1200,120),'f4');y9=np.empty((1200,110),'f4');gs=np.empty(1200,'i4');ord=np.empty(1200,'i4');lbl=np.empty(9,'i4')
 cols=[1+k*14+h for k in range(5) for h in (1,3,4,5,6)]
 data=[[],[]];counts=np.zeros((2,2),'i8');bounds=np.zeros((2,2),'i8')
 lib.tl_native_fit_reset()
 for f,(s,peak,ep,anc,frozen) in sorted(rows.items()):
  t=q['t'][f];r=int(np.searchsorted(q['t'],t+30000,'right'));hard=int(np.searchsorted(q['t'],t+28000,'right'))
  assert label(q.ctypes.data,len(q),f,r,lbl.ctypes.data)==1 and lbl[0]==0 and lbl[3+2*s]==peak and (ep is None or lbl[4+2*s]==ep)
  n=fn(q.ctypes.data,f,r,s,x7.ctypes.data,y7.ctypes.data,x9.ctypes.data,y9.ctypes.data,gs.ctypes.data,1200,ord.ctypes.data,True);assert n>0
  j=ord[:n];age=q['t'][j]-t
  mark=(q['b'][f]-q['a'][j]-2 if s else q['b'][j]-q['a'][f]-2)
  cash=(q['b'][f]-q['a'][j+1]-2 if s else q['b'][j+1]-q['a'][f]-2)
  timer=int(q['b'][f]-q['a'][hard]-2 if s else q['b'][hard]-q['a'][f]-2)
  eligible=(age>=10000)&(age<28000)&(q['t'][j+1]<=t+30000)&(mark>0)
  if not eligible.any():continue
  cash=cash[eligible];mark=mark[eligible]*.01;j=j[eligible]
  best=max(timer,int(cash.max()));bounds[s]+=np.array([peak,best]) if frozen else 0
  suffix=np.maximum.accumulate(np.r_[cash,timer][::-1])[::-1][:-1];yes=(cash>=suffix)
  best_ix=np.where(cash==best)[0];first=int(best_ix[0]) if len(best_ix) else len(cash)
  regret=(suffix-cash).astype('f4')/max(20,abs(best));weights=np.zeros(len(cash),'f4')
  for k in (False,True):
   m=(yes==k);front=np.arange(len(cash))<=first
   if m.any():
    mass=np.where(front,1.,.2)*(1.+np.minimum(regret,2.));weights[m]=mass[m]/mass[m].sum()
  if first<len(cash):weights[first]+=1
  if frozen:weights*=4.
  z7=np.empty((int(eligible.sum()),156),'f4');gg=gs[:n][eligible];xx=x7[:n][eligible]
  for g in range(4):
   m=gg==g
   if m.any():z7[m]=np.column_stack([xx[m],np.clip(xx[m]@old[0][g],0,1)[:,cols]])
  xx=x9[:n][eligible];z=xx@old[6][s];z[:,[0,7]]=np.clip(z[:,[0,7]],-20,20)/10;z[:,[1,2,3,4,5,6,8,9]]=np.clip(z[:,[1,2,3,4,5,6,8,9]],0,1)
  z9=np.column_stack([xx,z]).astype('f4')
  data[s].append((augment(z7,mark,anc),augment(z9,mark,anc),yes.astype('f4'),weights,frozen,first,cash,timer,peak));counts[s,int(frozen)]+=1
 torch.manual_seed(34423);torch.set_num_threads(1);torch.set_num_interop_threads(1)
 out7=[];out9=[];report=[]
 for s in (0,1):
  cases=data[s];x=torch.from_numpy(np.concatenate([a[0] for a in cases]));y=torch.from_numpy(np.concatenate([a[1] for a in cases]));labels=torch.from_numpy(np.concatenate([a[2] for a in cases]));w=torch.from_numpy(np.concatenate([a[3] for a in cases]));w=w/w.sum()
  model=StopNet()
  with torch.no_grad():
   for branch,vec,d in ((model.a,prev7[s],159),(model.b,prev9[s],133)):
    branch[0].weight.copy_(torch.from_numpy(vec[:d*SH].reshape(d,SH).T))
    branch[2].weight.copy_(torch.from_numpy(vec[d*SH:d*SH+SH].reshape(1,SH)))
    branch[2].bias.copy_(torch.from_numpy(vec[-1:]))
  initial=[p.detach().clone() for p in model.parameters()]
  optimizer=torch.optim.LBFGS(model.parameters(),lr=1.,max_iter=450,max_eval=600,history_size=18,tolerance_grad=1e-7,tolerance_change=1e-9,line_search_fn='strong_wolfe')
  steps=0
  def closure():
   nonlocal steps
   optimizer.zero_grad();z=model(x,y)
   loss=(torch.nn.functional.softplus(-(2*labels-1)*z)*w).sum()+1e-6*sum((p-b).square().sum() for p,b in zip(model.parameters(),initial));loss.backward();steps+=1
   if steps%100==0:print('STOP_FIT',s,steps,float(loss.detach()),flush=True)
   return loss
  optimizer.step(closure)
  with torch.no_grad():
   score=model(x,y).numpy();rec=dict(side=s,rows=len(score),trades=len(cases),frozen_trades=int(counts[s,1]),new_trades=int(counts[s,0]),optimal_stop_rows=int(labels.sum()),classification_correct=int(((score>=0)==(labels.numpy()>0)).sum()),optimizer_evaluations=steps,frozen_isolated_replay_cents=0,frozen_teacher_cents=0,new_replay_cents=0,new_teacher_cents=0)
   k=0
   for ca in cases:
    a7,a9,t,w,frozen,first,cash,timer,peak=ca;z=score[k:k+len(t)];k+=len(t);stop=np.where(z>=0)[0];v=int(cash[stop[0]]) if len(stop) else timer;prefix='frozen' if frozen else 'new';rec[prefix+('_isolated_replay_cents' if frozen else '_replay_cents')]+=v;rec[prefix+'_teacher_cents']+=peak
   report.append(rec);print('STOP_TRAIN_GRADE',rec,flush=True)
   for branch,out in ((model.a,out7),(model.b,out9)):
    out.append(np.r_[branch[0].weight.detach().numpy().T.ravel(),branch[2].weight.detach().numpy().ravel(),branch[2].bias.detach().numpy()].astype('<f4'))
  del x,y,labels,w,score,model,optimizer,cases;data[s].clear()
 raw=a.bank.read_bytes()+struct.pack('<I',0x53544f50)+np.stack(out7).tobytes()+np.stack(out9).tobytes();a.out.write_bytes(raw)
 result=dict(status='offline_actual_only_warm_start_cooperative_stopping_transfer',source_counts=stats,warm_sha256=hashlib.sha256(warm).hexdigest(),fixture_sha256=hashlib.sha256(a.fixture.read_bytes()).hexdigest(),original_hft_sha256=hashlib.sha256(a.bank.read_bytes()).hexdigest(),candidate_sha256=hashlib.sha256(raw).hexdigest(),side_reports=report,frozen_conservative_ceiling_cents=bounds.tolist(),retained_raw_rows=0,architecture='two side-separated additive HFT07/HFT09 64-unit stop projections; original native forecast heads byte identical')
 a.out.with_suffix('.stop.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result),flush=True)
if __name__=='__main__':main()
