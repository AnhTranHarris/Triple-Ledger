"""Continual settlement-conditioned correction: preserve previous directions and
current correct decisions; train only new matured wrong-side opportunities."""
import argparse,json,hashlib,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('gate','transfer','refined','prior','out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();g=np.load(a.gate);t=np.load(a.transfer);r=np.load(a.refined)
B=np.concatenate([g['locks'],t['locks'],g['wrong'],t['wrong'],r['locks']]);U=r['wrong'];y=r['target']
_,s,V=np.linalg.svd(B,full_matrices=False);V=V[s>1e-6]
P=U-(U@V.T)@V;P-=P@V.T@V
delta=np.linalg.lstsq(P,y,rcond=1e-5)[0]
raw=a.prior.read_bytes();magic,D=struct.unpack_from('<II',raw);assert magic==0x53455431;w0=np.frombuffer(raw,'<f4',D,8).astype('f8')
w=(w0+delta).astype('<f4');assert np.isfinite(w).all()
a.out.write_bytes(struct.pack('<II',magic,D)+w.tobytes())
d=w.astype('f8')-w0
res=dict(lock_rank=len(V),new_wrong_constraints=len(y),wrong_projected_rank=int(np.linalg.matrix_rank(P,tol=1e-5)),max_lock_displacement=float(np.max(abs(B@d))),max_equation_residual=float(np.max(abs(U@d-y))),increment_norm=float(np.linalg.norm(d)),total_norm=float(np.linalg.norm(w)),model_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),retained_raw_rows=0)
a.out.with_suffix('.json').write_text(json.dumps(res,indent=2)+'\n');print(res)
