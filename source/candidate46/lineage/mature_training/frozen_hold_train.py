"""Two chronological passes over only the 44 immutable actual-fill anchors.
Native HFT07/09 basis, all original outputs; no added inference model.
Temporary per-trade frames disappear after sufficient statistics publication.
"""
import argparse,ctypes as C,json,hashlib,struct
from pathlib import Path
import numpy as np
P=C.c_void_p;I=C.c_int
D=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
SH=((4,131,71),(4,156,71,5),(4,156),(4,71,5),(4,156,71,3),(4,71,3,5),(2,120,10),(2,130,18),(2,13,130,6),(2,130,3))
class Stat:
 def __init__(self,p):
  self.p=np.array(p,'f8');self.xx=np.zeros((p.shape[0],p.shape[0]),'f8');self.xy=np.zeros_like(self.p);self.n=0
 def add(self,x,y,w):
  x=np.asarray(x,'f8');y=np.asarray(y,'f8');w=np.asarray(w,'f8')
  self.xx+=x.T@(x*w[:,None]);self.xy+=x.T@(y*w[:,None]);self.n+=len(x)
 def solve(self):
  if not self.n:return self.p.astype('f4')
  # Preserve native prior; derive one numerical conditioning bound from
  # the observed design Gram matrix, not from a performance parameter sweep.
  eig,v=np.linalg.eigh(self.xx);lam=max(float(eig[-1])*1e-4,1e-10)
  return (self.p+v@((v.T@(self.xy-self.xx@self.p))/(eig[:,None]+lam))).astype('f4')
def load(p):
 b=p.read_bytes();assert struct.unpack_from('<ii',b)==(0x48465437,9);off=8;out=[]
 for s in SH:
  n=np.prod(s);out.append(np.frombuffer(b,'<f4',n,off).reshape(s).copy());off+=n*4
 assert off==len(b);return out
def save(p,a):
 with p.open('wb') as f:
  f.write(struct.pack('<ii',0x48465437,9))
  for x,s in zip(a,SH):assert x.shape==s and np.isfinite(x).all();f.write(x.astype('<f4').tobytes())
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--fixture',type=Path,required=True);ap.add_argument('--entry-receipt',type=Path,required=True);ap.add_argument('--tape',type=Path,required=True);ap.add_argument('--bank',type=Path,required=True);ap.add_argument('--out',type=Path,required=True);a=ap.parse_args()
 assert hashlib.sha256(a.fixture.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fixture=json.loads(a.fixture.read_text());entry=json.loads(a.entry_receipt.read_text())
 tie={x['decision_quote']:x['calibrated_side'] for x in entry['fixed_case_verdicts']['TIE']}
 rows=[]
 for g,rs in fixture['groups'].items():
  for x in rs:
   s=x['teacher_side'] if g!='TIE' else tie[x['decision_quote']]
   rows.append((x['fill_quote'],s,x['sell' if s else 'buy']['peak_cents'],x['sell' if s else 'buy']['peak_quote'],g))
 rows.sort();assert len(rows)==44
 q=np.memmap(a.tape,D,'r',offset=16*fixture['offset'],shape=(fixture['quotes'],))
 lib=C.CDLL(str(Path(__file__).with_name('frozen_hold_fit.so')))
 fn=lib.tl_native_path_events;fn.argtypes=[P,I,I,I,P,P,P,P,P,I,P,C.c_bool];fn.restype=I
 label=lib.tl_native_label;label.argtypes=[P,I,I,I,P];label.restype=I
 old=load(a.bank);x7=np.empty((1200,131),'f4');y7=np.empty((1200,640),'f4');x9=np.empty((1200,120),'f4');y9=np.empty((1200,110),'f4');gs=np.empty(1200,'i4');ord=np.empty(1200,'i4');lbl=np.empty(9,'i4')
 counts=np.zeros(2,'i8');tradecounts=np.zeros(2,'i8')
 def each():
  lib.tl_native_fit_reset()
  for f,s,peak,ep,g in rows:
   r=int(np.searchsorted(q['t'],q[f]['t']+30000,side='right'))
   assert label(q.ctypes.data,len(q),f,r,lbl.ctypes.data)==1 and lbl[0]==0 and lbl[3+2*s]==peak and lbl[4+2*s]==ep
   n=fn(q.ctypes.data,f,r,s,x7.ctypes.data,y7.ctypes.data,x9.ctypes.data,y9.ctypes.data,gs.ctypes.data,1200,ord.ctypes.data,True)
   if n<=0:raise RuntimeError(('path',f,n))
   j=ord[:n];age=q['t'][j]-q['t'][f];nextmark=(q[f]['b']-q['a'][j+1]-2 if s else q['b'][j+1]-q[f]['a']-2)
   # Equal trade mass and equal economically distinct phases. This gives
   # the rare high-profit exit labels as much weight as dense hold frames.
   phases=np.where(age<10000,0,np.where(nextmark>=.95*peak,2,np.where(j<ep,1,3)))
   w=np.zeros(n,'f8')
   for k in np.unique(phases):
    u=phases==k;w[u]=1/(len(np.unique(phases))*u.sum())
   yield s,n,w,f,peak,ep
 t7=[Stat(v) for v in old[0]];t9=[Stat(v) for v in old[6]]
 for s,n,w,f,teacher_peak,ep in each():
  counts[s]+=n;tradecounts[s]+=1
  for g in range(4):
   m=gs[:n]==g
   if m.any():t7[g].add(x7[:n][m],y7[:n][m,:71],w[m])
  t9[s].add(x9[:n],y9[:n,:10],w)
 a7=np.array([x.solve() for x in t7]);a9=np.array([x.solve() for x in t9])
 # Old immediate coefficients were absolute cash, not incremental cash.
 co_prior=[v.reshape(156,355).copy() for v in old[1]]
 for v in co_prior:v[:,0]=0
 co=[Stat(v) for v in co_prior];ref=[Stat(v[:,None]) for v in old[2]];ps=[Stat(v.reshape(156,213)) for v in old[4]]
 pk=[Stat(v) for v in old[7]];ac_prior=[v.transpose(1,0,2).reshape(130,78).copy() for v in old[8]]
 for v in ac_prior:v[:,0]=0
 ac=[Stat(v) for v in ac_prior];tail=[Stat(v) for v in old[9]]
 cols=[1+k*14+h for k in range(5) for h in (1,3,4,5,6)]
 def feats7(X,g):return np.column_stack([X,np.clip(X@a7[g],0,1)[:,cols]]).astype('f4')
 def feats9(X,s):
  t=X@a9[s];t[:,[0,7]]=np.clip(t[:,[0,7]],-20,20)/10;t[:,[1,2,3,4,5,6,8,9]]=np.clip(t[:,[1,2,3,4,5,6,8,9]],0,1)
  return np.column_stack([X,t]).astype('f4')
 for s,n,w,f,teacher_peak,ep in each():
  for g in range(4):
   m=gs[:n]==g
   if not m.any():continue
   X=feats7(x7[:n][m],g);Y=y7[:n][m];W=w[m]
   co[g].add(X,Y[:,71:426],W);ref[g].add(X,Y[:,639:640],W);ps[g].add(X,Y[:,426:639],W)
  X=feats9(x9[:n],s);Y=y9[:n]
  pk[s].add(X,Y[:,10:28],w);ac[s].add(X,Y[:,28:106],w)
  m=Y[:,109]>0
  if m.any():tail[s].add(X[m],Y[m,106:109],w[m])
 aco=np.array([x.solve().reshape(156,71,5) for x in co]);arf=np.array([x.solve()[:,0] for x in ref]);aps=np.array([x.solve().reshape(156,71,3) for x in ps]);apk=np.array([x.solve() for x in pk]);aac=np.array([x.solve().reshape(130,13,6).transpose(1,0,2) for x in ac]);atl=np.array([x.solve() for x in tail])
 tn=np.zeros_like(old[3],'f8');ty=tn.copy();pn=np.zeros_like(old[5],'f8');py=pn.copy()
 # Joint least-change decision correction of ONLY the two existing
 # immediate-execution cash columns, using economic exit/no-exit constraints.
 # The other 71/13 contract heads and their training remain independent.
 from scipy.optimize import minimize
 margin_qc=[]
 for side in (0,1):
  mats=[];marks=[];thresholds=[];labels=[];weights=[]
  for ss,n,w,f,teacher_peak,ep in each():
   if ss!=side:continue
   j=ord[:n];age=q['t'][j]-q['t'][f]
   mm=(q[f]['b']-q['a'][j]-2 if side else q['b'][j]-q[f]['a']-2).astype('f8')*.01
   nm=(q[f]['b']-q['a'][j+1]-2 if side else q['b'][j+1]-q[f]['a']-2).astype('f8')*.01
   target=teacher_peak*.01
   mask=(age>=10000)&(age<28000)&(mm>=.87*target)&(q['t'][j+1]-q['t'][f]<=30000)
   if not mask.any():continue
   g=gs[:n][mask];A=np.zeros((int(mask.sum()),442),'f8')
   for local in (0,1):
    z=g==2*side+local
    if z.any():A[z,local*156:(local+1)*156]=.5*feats7(x7[:n][mask][z],2*side+local)
   A[:,312:]=.5*feats9(x9[:n][mask],side)
   yes=nm[mask]>=.95*target
   W=np.zeros(len(yes),'f8')
   for cls in np.unique(yes):
    z=yes==cls;W[z]=1/(len(np.unique(yes))*z.sum())
   mats.append(A);marks.append(mm[mask]);thresholds.append(np.full(len(yes),.95*target));labels.append(np.where(yes,1.,-1.));weights.append(W)
  if not mats:continue
  F=np.concatenate(mats);M=np.concatenate(marks);T=np.concatenate(thresholds);Y=np.concatenate(labels);W=np.concatenate(weights)
  coeff=np.r_[aco[2*side,:,0,0],aco[2*side+1,:,0,0],aac[side,0,:,0]].astype('f8')
  gap=M+F@coeff-T
  # Native coefficient displacement regularized by observed design scale.
  gram=F.T@(F*W[:,None]);lam=max(float(np.linalg.eigvalsh(gram)[-1])*1e-4,1e-9)
  def objective(d):
   h=np.maximum(.005-Y*(gap+F@d),0)
   return float(np.sum(W*h*h)+lam*(d@d)), -2*F.T@(W*Y*h)+2*lam*d
  z=minimize(objective,np.zeros_like(coeff),jac=True,method='L-BFGS-B',options={'maxiter':500,'ftol':1e-12,'gtol':1e-8})
  c=(coeff+z.x).astype('f4')
  aco[2*side,:,0,0]=c[:156];aco[2*side+1,:,0,0]=c[156:312];aac[side,0,:,0]=c[312:]
  after=M+F@c-T
  margin_qc.append(dict(side=side,eligible_events=len(Y),positive_events=int((Y>0).sum()),correct_before=int(((gap>=0)==(Y>0)).sum()),correct_after=int(((after>=0)==(Y>0)).sum()),optimization_status=int(z.status),displacement_norm=float(np.linalg.norm(z.x))))
  del mats,marks,thresholds,labels,weights,F,M,T,Y,W,gram,A
 # Recompute the native calibration tables on the NEW stacked predictions.
 for s,n,w,f,teacher_peak,ep in each():
  for g in range(4):
   m=gs[:n]==g
   if not m.any():continue
   X=feats7(x7[:n][m],g);Y=y7[:n][m];W=w[m]
   pred=(X@aco[g].reshape(156,355)).reshape(-1,71,5)[:,:,1]
   pp=(X@aps[g].reshape(156,213)).reshape(-1,71,3)
   bi=np.minimum(4,(np.clip(pred,0,1)*5).astype('i4'))
   bp=np.minimum(4,(np.clip(pp,0,1)*5).astype('i4'))
   ai=np.broadcast_to(np.arange(71),bi.shape);np.add.at(tn[g],(ai,bi),W[:,None]);np.add.at(ty[g],(ai,bi),W[:,None]*Y[:,:71])
   ai=np.broadcast_to(np.arange(71)[None,:,None],bp.shape);li=np.broadcast_to(np.arange(3),bp.shape)
   np.add.at(pn[g],(ai,li,bp),W[:,None,None]);np.add.at(py[g],(ai,li,bp),W[:,None,None]*Y[:,426:639].reshape(-1,71,3))
 # Original prior table contributes one trade-equivalent, preventing empty-bin invention.
 out=[a7,aco,arf,(ty+old[3])/(tn+1),aps,(py+old[5])/(pn+1),a9,apk,aac,atl]
 save(a.out,out)
 report=dict(status='entry_fixed_44_native_HFT07_HFT09_only',teacher_sha256=hashlib.sha256(a.fixture.read_bytes()).hexdigest(),teacher_unique_buy=20,teacher_unique_sell=23,tie_single_side=int(rows[[r[4] for r in rows].index('TIE')][1]),training_trades_by_side=tradecounts.tolist(),native_geometry_rows_by_side=counts.tolist(),hft07_groups=[x.n for x in t7],hft09_groups=[x.n for x in t9],native_bank_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),retained_raw_rows=0,immediate_economic_constraints=margin_qc,relative_coeff_changes=[float(np.linalg.norm(x-y)/max(np.linalg.norm(y),1e-12)) for x,y in zip(out,old)])
 a.out.with_suffix('.fit.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report),flush=True)
if __name__=='__main__':main()
