"""Prioritize the frozen economic-direction regression, then correct remaining
actual matured wrong decisions in its nullspace. Both stages preserve all
observed correctly directed and earlier protected anchor margins."""
import argparse,json,hashlib,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('original','current','regression','prior','out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();o=np.load(a.original);c=np.load(a.current);r=np.load(a.regression)
B=np.concatenate([o['locks'],c['locks'],r['locks'],r['wrong']]);_,s,V=np.linalg.svd(B,full_matrices=False);V=V[s>1e-6]
def proj(U,V):
 P=U-(U@V.T)@V;return P-P@V.T@V
F=r['fixed_wrong'];fy=r['fixed_target'];W=r['wrong'];wy=r['target']
P=proj(F,V);delta=np.linalg.lstsq(P,fy,rcond=1e-5)[0]
_,ss,Q=np.linalg.svd(P,full_matrices=False);Q=Q[ss>1e-5]
R=proj(proj(W,V),Q);increment=np.linalg.lstsq(R,wy-W@delta,rcond=1e-3)[0]
raw=a.prior.read_bytes();magic,D=struct.unpack_from('<II',raw);w0=np.frombuffer(raw,'<f4',D,8).astype('f8')
for name,dd in [('sequence_lock',delta)]:
 w=(w0+dd).astype('<f4');assert np.isfinite(w).all()
 out=a.out.with_name(a.out.stem+'_'+name+'.bin');out.write_bytes(struct.pack('<II',magic,D)+w.tobytes());de=w.astype('f8')-w0
 rec=dict(mode=name,lock_rank=len(V),fixed_rank=len(Q),wrong_rank=int(np.linalg.matrix_rank(R,tol=1e-3)),max_lock_displacement=float(np.max(np.abs(B@de))),fixed_target_error=float(np.max(np.abs(F@de-fy))),wrong_target_error=float(np.max(np.abs(W@de-wy))),increment_norm=float(np.linalg.norm(de)),model_sha256=hashlib.sha256(out.read_bytes()).hexdigest(),retained_raw_rows=0)
 out.with_suffix('.json').write_text(json.dumps(rec,indent=2)+'\n');print(rec)
