"""Project wrong-direction economic margins onto nullspace of accepted actual
and fixed regression-lock requests. Only bounded coefficients are served."""
import argparse,json,hashlib,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser();p.add_argument('--gate',type=Path,required=True);p.add_argument('--transfer',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
g=np.load(a.gate);t=np.load(a.transfer);B=np.concatenate([g['locks'],t['locks']]);U=np.concatenate([g['wrong'],t['wrong']]);y=np.r_[g['target'],t['target']]
# Combine orthogonal sufficient statistics: only constrain nonzero singular directions.
_,s,V=np.linalg.svd(B,full_matrices=False);V=V[s>1e-6];P=U-(U@V.T)@V;P-=P@V.T@V
w=np.linalg.lstsq(P,y,rcond=1e-5)[0];assert np.isfinite(w).all()
w=w.astype('<f4');a.out.write_bytes(struct.pack('<II',0x53455431,len(w))+w.tobytes())
r=dict(lock_rank=len(V),wrong_constraints=len(y),wrong_projected_rank=int(np.linalg.matrix_rank(P,tol=1e-5)),max_lock_displacement=float(np.max(abs(B@w))),max_equation_residual=float(np.max(abs(U@w-y))),coefficient_norm=float(np.linalg.norm(w)),model_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),retained_raw_rows=0)
a.out.with_suffix('.json').write_text(json.dumps(r,indent=2)+'\n');print(r)
