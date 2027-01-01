"""Actual-matured rearm correction in the inherited independent and settlement
readouts. Exact orthogonal locks retain both banks' scores at every other
actual and frozen observed flat offer. Only matured actual anchors can set
economic correction targets. No quote identity enters inference."""
import argparse,json,struct,hashlib
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('bundle','cases','features','chain','out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
D=3520;F=1714;MIDX=np.r_[np.arange(F),np.arange(2*F+64,2*F+80),np.array([D-12,D-6,D-5,D-4,D-3,D-2])];assert len(MIDX)==1736
z=np.load(a.features,allow_pickle=False);X=z['X'].astype('f8');meta=z['meta'];f=meta[:,0].astype(int);base=meta[:,2];frozen=meta[:,3]==1
M=X[:,MIDX]/X[:,D-12,None]
cases={x['fill_quote']:x for x in json.load(open(a.cases))['case_grades']}
chain={x['fill_quote']:x for x in json.load(open(a.chain))['audit']}
# Teacher winner must have positive executable handoff profit, be directionally
# wrong in actual chronology, and be preferable to present actual result.
# Preserve the wrong BUY→SELL at 2049 because its teacher SELL maximum was
# not executable under the positive-mark native close authority before rearm.
targets={}
for q,c in cases.items():
 s=c['teacher_side']
 if s<0 or s==c['actual_side'] or q not in set(f[~frozen]):continue
 peak=chain[q]['executable_maxima']['BUY' if s==0 else 'SELL']['before_next']
 if peak is not None and peak[0]>max(0,c['cash_cents']):
  targets[q]=(1 if s==0 else -1)*abs(c['teacher_buy_cents']-c['teacher_sell_cents'])*.01
assert set(targets)=={4325,7836},targets
assert not any(frozen & np.isin(f,list(targets)))
target=np.isin(f,list(targets))&~frozen
report=dict(targets=[],lock_rows=int((~target).sum()))
for name,design,magic in [('settlement_conditioned',X,0x53455431),('market_direction',M,0x4d4b5431)]:
 path=a.bundle/'lineage/single_execution_owner'/(name+'.bin');raw=path.read_bytes();assert struct.unpack_from('<II',raw)==(magic,design.shape[1]);w=np.frombuffer(raw,'<f4',offset=8).astype('f8');pred=base+design@w
 # Lock independent positive agreement where it already supports target, e.g.
 # 7836; do not unnecessarily amplify the market forecast.
 idx=np.array([i for i in np.flatnonzero(target) if name=='settlement_conditioned' or pred[i]*targets[f[i]]<=0],int)
 lock=np.ones(len(f),bool);lock[idx]=False;B=design[lock];U=design[idx];y=np.array([targets[f[i]] for i in idx])-pred[idx]
 _,ss,V=np.linalg.svd(B,full_matrices=False);V=V[ss>1e-7]
 P=U-(U@V.T)@V;P-= (P@V.T)@V
 dd=np.linalg.lstsq(P,y,rcond=1e-7)[0];nw=(w+dd).astype('<f4');de=nw.astype('f8')-w;final=base+design@nw
 maxlock=float(np.max(np.abs(B@de)));err=float(np.max(np.abs(U@de-y)))
 assert maxlock<1e-3 and err<1e-3,(name,maxlock,err)
 out=a.out/(name+'.bin');out.write_bytes(struct.pack('<II',magic,design.shape[1])+nw.tobytes())
 report[name]=dict(lock_rank=len(V),constraints=len(idx),max_lock_displacement=maxlock,max_target_residual=err,increment_norm=float(np.linalg.norm(de)),sha256=hashlib.sha256(out.read_bytes()).hexdigest())
 for i in np.flatnonzero(target):report['targets'].append(dict(bank=name,fill=int(f[i]),base=float(base[i]),before=float(pred[i]),after=float(final[i]),teacher_margin=targets[f[i]]))
 print(name,report[name])
report['retained_raw_rows']=0;report['source']='actual-only matured rows, frozen existing regression constraints; economic handoff excludes unattainable teacher peak'
(a.out/'rearm_fit.json').write_text(json.dumps(report,indent=2)+'\n')
print(report['targets'])
