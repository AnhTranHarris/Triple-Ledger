"""Economic-separation projection on actual matured errors from two
chronological episodes; no raw labels or IDs in the exported bank."""
import argparse,json,hashlib,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('original','current','prior','out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();o=np.load(a.original);c=np.load(a.current)
B=np.concatenate([o['locks'],c['locks']]);U=np.concatenate([c['wrong'],o['wrong']]);y=np.r_[c['target'],o['target']]
_,s,V=np.linalg.svd(B,full_matrices=False);V=V[s>1e-6];P=U-(U@V.T)@V;P-=P@V.T@V
# Current chronology is priority. Project the residual on original chronology
# into nullspace of current correction. If original rows conflict with exact
# current direction locks, do not replace the accepted margins.
n=len(c['target']);P1=P[:n];P2=P[n:];delta=np.linalg.lstsq(P1,y[:n],rcond=1e-5)[0]
_,s1,Q=np.linalg.svd(P1,full_matrices=False);Q=Q[s1>1e-5];R=P2-(P2@Q.T)@Q;R-=R@Q.T@Q
rhs=y[n:]-P2@delta
# Some original wrong anchors now already possess a corrected direction.
# An exact-target conflict is resolved in favor of the current sequence.
d2=np.linalg.lstsq(R,rhs,rcond=1e-3)[0];delta+=d2
raw=a.prior.read_bytes();magic,D=struct.unpack_from('<II',raw);w0=np.frombuffer(raw,'<f4',D,8).astype('f8');w=(w0+delta).astype('<f4')
assert np.isfinite(w).all();a.out.write_bytes(struct.pack('<II',magic,D)+w.tobytes());dd=w.astype('f8')-w0
r=dict(lock_rank=len(V),current_rank=len(Q),original_residual_rank=int(np.linalg.matrix_rank(R,tol=1e-3)),max_lock_displacement=float(np.max(np.abs(B@dd))),max_current_target_residual=float(np.max(np.abs(U[:n]@dd-y[:n]))),max_original_target_residual=float(np.max(np.abs(U[n:]@dd-y[n:]))),increment_norm=float(np.linalg.norm(dd)),model_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),retained_raw_rows=0)
a.out.with_suffix('.json').write_text(json.dumps(r,indent=2)+'\n');print(r)
