"""Offline handoff repair after an actual frozen-case settlement correction.
Current prefix margin constraints freeze the already-tested chronology; only
matured errors after the changed settlement supply new economic targets."""
import argparse,json,hashlib,struct
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('original','current','regression','tail','prior','out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();o=np.load(a.original);c=np.load(a.current);r=np.load(a.regression);t=np.load(a.tail)
B=np.concatenate([o['locks'],c['locks'],r['locks'],r['wrong'],r['fixed_wrong'],t['locks']])
U=t['wrong'];y=t['target'];_,s,V=np.linalg.svd(B,full_matrices=False);V=V[s>1e-6]
P=U-(U@V.T)@V;P-=P@V.T@V
delta=np.linalg.lstsq(P,y,rcond=1e-5)[0]
raw=a.prior.read_bytes();magic,D=struct.unpack_from('<II',raw);w0=np.frombuffer(raw,'<f4',D,8).astype('f8');w=(w0+delta).astype('<f4');assert np.isfinite(w).all()
a.out.write_bytes(struct.pack('<II',magic,D)+w.tobytes());dd=w.astype('f8')-w0
rec=dict(lock_rank=len(V),target_rank=len(y),projected_rank=int(np.linalg.matrix_rank(P,tol=1e-5)),max_lock_displacement=float(np.max(np.abs(B@dd))),max_target_residual=float(np.max(np.abs(U@dd-y))),increment_norm=float(np.linalg.norm(dd)),model_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),retained_raw_rows=0)
a.out.with_suffix('.json').write_text(json.dumps(rec,indent=2)+'\n');print(rec)
