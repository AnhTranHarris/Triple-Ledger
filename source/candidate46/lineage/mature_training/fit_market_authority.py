"""Separate BUY/SELL market-only economic readouts. Fit from actual-matured
teacher opportunities across the observed chronological sequences. The frozen
44 remain immutable regression targets. No settlement cash, age, previous
side, position ID, or teacher value is present in runtime market features."""
import argparse,hashlib,json,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser();p.add_argument('--inputs',nargs='+',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
X=[];meta=[]
for f in a.inputs:
 z=np.load(f,allow_pickle=False);X.append(z['X']);meta.extend(json.loads(str(z['metadata'])))
X=np.concatenate(X).astype('f8');base=np.array([v['base'] for v in meta])
teacher=np.array([[v['teacher_buy_cents'],v['teacher_sell_cents']] for v in meta],'f8')*.01
# Separate BUY/SELL economic targets; inherited signed market vote serves as
# prior, not previous trade outcome. Numerical rank follows float32 precision.
prior=np.column_stack((np.maximum(0,base),np.maximum(0,-base)))
coef,resid,rank,s=np.linalg.lstsq(X,teacher-prior,rcond=np.sqrt(np.finfo(np.float32).eps))
difference=(coef[:,0]-coef[:,1]).astype('<f4')
pred=base+X@difference.astype('f8');correct=(pred>0)==(teacher[:,0]>teacher[:,1])
fixed=np.array([v['frozen'] for v in meta]);assert correct[fixed].all()
a.out.write_bytes(struct.pack('<II',0x4d4b5431,len(difference))+difference.tobytes())
report=dict(rows=len(meta),rank=int(rank),distinct_anchors=len(set(v['fill'] for v in meta)),frozen_rows=int(fixed.sum()),frozen_correct=int(correct[fixed].sum()),cohorts={},retained_runtime_raw_rows=0,sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),
 architecture='separate buy and sell economic readouts, fused signed difference at runtime; pure inherited 1714 market geometry, 16 native source outputs, base margin summaries, no last-trade state. Arbitration only when settlement reverses independent market direction.')
for s in (0,1):
 c=np.array([v['teacher_side']==s for v in meta]);report['cohorts']['BUY' if s==0 else 'SELL']=dict(rows=int(c.sum()),correct=int(correct[c].sum()),conflict_rows=sum(v['conflict'] and v['teacher_side']==s for v in meta))
a.out.with_suffix('.json').write_text(json.dumps(report,indent=2)+'\n');print(report)
