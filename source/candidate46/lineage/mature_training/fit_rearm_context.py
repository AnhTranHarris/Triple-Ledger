"""Repair the observed post-settlement directional reversal using paired
actual contexts, retaining all original accepted margins and the corrected
directions. Only actual-matured rows and frozen regression locks are used."""
import argparse,json,struct,hashlib
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
for k in ('original','alternate','prior','out','audit','original-audit','context-out'):p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args();b=np.load(a.original,allow_pickle=False);c=np.load(a.alternate,allow_pickle=False)
B=b['X'].astype('f8');bm=b['meta'];C=c['X'].astype('f8');cm=c['meta'];D=B.shape[1];F=1714;ix=np.r_[np.arange(F),np.arange(2*F+64,2*F+80),np.array([D-12,D-6,D-5,D-4,D-3,D-2])]
raw=a.prior.read_bytes();magic,d=struct.unpack_from('<II',raw);assert d==D and magic==0x53455431
w=np.frombuffer(raw,'<f4',D,8).astype('f8')
# Actual first divergent next-entry anchor observed in both chronologies.
orig=8046
i=np.flatnonzero((bm[:,0]==orig)&(bm[:,3]==0));j=np.flatnonzero((cm[:,0]==orig)&(cm[:,3]==0));assert len(i)==len(j)==1;i,j=i[0],j[0]
u=B[i];v=C[j];base=bm[i,2];assert abs(base-cm[j,2])<1e-7
assert np.max(np.abs(u[ix]/u[D-12]-v[ix]/v[D-12]))<2e-6
y=base+u@w;before=base+v@w;assert y>0 and before<0
# Preserve the old correctly oriented score at all original actual/frozen
# contexts; lock additionally observed alternate actual rows before the first
# divergence and all alternate frozen locks. New context is a distinct row.
lock=np.r_[np.ones(len(B),bool)]
altlock=(cm[:,0]<orig)|(cm[:,3]==1)
L=np.concatenate([B,C[altlock]])
_,s,V=np.linalg.svd(L,full_matrices=False);V=V[s>1e-7]
P=v-(v@V.T)@V;P-= (P@V.T)@V;norm=float(P@v);assert norm>1e-8
delta=P*((y-before)/norm);nw=(w+delta).astype('<f4');de=nw.astype('f8')-w;changed=base+v@nw
assert np.max(np.abs(L@de))<1e-3 and abs(changed-y)<1e-3
a.out.write_bytes(struct.pack('<II',magic,D)+nw.tobytes())
def entries(path,fill):
 lines=path.read_text().splitlines()
 out={}
 for l in lines:
  x=l.split()
  if x and x[0] in ('ENTRY_STOP_CONTEXT','ENTRY_PROFIT_PRIOR') and int(x[1])+1==fill:out[x[0]]=x
 return out
n=entries(a.audit,orig);old=entries(a.original_audit,orig)
sc=n['ENTRY_STOP_CONTEXT'];assert int(sc[2])==1 and int(old['ENTRY_STOP_CONTEXT'][2])==0
ctx=list(map(float,sc[4:]));age=ctx[0];prev=ctx[1]
z=lambda x:x/(1+abs(x))
ctx[5]=age*z(changed);ctx[6]=age*z(changed-base);ctx[7]=prev
# Use the same observed fill's BUY anchor forecast from the correct rearmed
# chronology. Altered context is derived from the actual settlement and
# fitted margin, not from future price.
lines=[' '.join(old['ENTRY_PROFIT_PRIOR']),f'ENTRY_STOP_CONTEXT {orig-1} 0 {sc[3]} '+' '.join(f'{x:.9g}' for x in ctx)]
a.context_out.write_text('\n'.join(lines)+'\n')
report=dict(first_divergent_actual_entry=orig,base=base,original_correct_score=float(y),new_settlement_wrong_score=float(before),repaired_score=float(changed),same_market_feature_max_displacement=float(np.max(np.abs(u[ix]/u[D-12]-v[ix]/v[D-12]))),lock_rank=len(V),lock_rows=len(L),increment_norm=float(np.linalg.norm(de)),max_lock_displacement=float(np.max(np.abs(L@de))),sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),hold_context=ctx,retained_raw_rows=0)
a.out.with_suffix('.json').write_text(json.dumps(report,indent=2)+'\n');print(report)
