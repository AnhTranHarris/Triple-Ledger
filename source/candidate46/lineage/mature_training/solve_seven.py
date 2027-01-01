"""Offline minimum-displacement repair of matured wrong direction opportunities.
Lock the entire previous known correct/frozen direction basis; no runtime trade IDs."""
import argparse,json,hashlib,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('constraints','prior','out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();d=np.load(a.constraints)
B=d['locks'];U=d['wrong'];y=d['target']
_,s,V=np.linalg.svd(B,full_matrices=False);V=V[s>1e-6]
P=U-(U@V.T)@V;P-=P@V.T@V
delta=np.linalg.lstsq(P,y,rcond=1e-6)[0]
raw=a.prior.read_bytes();magic,D=struct.unpack_from('<II',raw);assert magic==0x53455431
w0=np.frombuffer(raw,'<f4',D,8).astype('f8');w=(w0+delta).astype('<f4')
assert np.isfinite(w).all();a.out.write_bytes(struct.pack('<II',magic,D)+w.tobytes())
dd=w.astype('f8')-w0
r=dict(lock_rank=len(V),wrong_rank=len(y),projected_rank=int(np.linalg.matrix_rank(P,tol=1e-6)),max_lock_displacement=float(np.max(np.abs(B@dd))),max_target_residual=float(np.max(np.abs(U@dd-y))),increment_norm=float(np.linalg.norm(dd)),model_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),retained_raw_rows=0)
a.out.with_suffix('.json').write_text(json.dumps(r,indent=2)+'\n');print(r)
