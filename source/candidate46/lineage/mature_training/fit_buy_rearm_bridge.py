"""Repair a newly and actually executed wrong-direction rearm: the independent
market readout improperly vetoed the correct settlement signal. Preserve all
original and newly observed correct independent scores, all frozen locks,
and never put quote identity or future outcomes in runtime inputs."""
from pathlib import Path
import numpy as np,json,struct,hashlib
w=Path('work');p=w/'rearm_final/lineage/single_execution_owner/market_direction.bin'
F=1714;D=3520;idx=np.r_[np.arange(F),np.arange(2*F+64,2*F+80),np.array([D-12,D-6,D-5,D-4,D-3,D-2])]
a=np.load(w/'buy_base_trace_replay/rearm_fit_temporary.npz',allow_pickle=False);b=np.load(w/'buy_chain_trace_replay/rearm_fit_temporary.npz',allow_pickle=False)
def design(z):
 x=z['X'].astype('f8');return x[:,idx]/x[:,D-12,None]
A=design(a);B=design(b);am=a['meta'];bm=b['meta'];f=bm[:,0].astype(int)
actual={c['fill_quote']:c for c in json.load(open(w/'buy_chain_chrono_replay/mature_stream_receipt.json'))['case_grades']}
target=7384;r=actual[target];assert r['actual_side']!=r['teacher_side']==1
j=np.flatnonzero((f==target)&(bm[:,3]==0));assert len(j)==1;j=j[0]
# Preserve all prior accepted actual/frozen readouts plus all other candidate
# actual/frozen readouts. The only correction is the proven conflicting veto.
L=np.concatenate([A,B[np.arange(len(B))!=j]])
raw=p.read_bytes();magic,d=struct.unpack_from('<II',raw);assert magic==0x4d4b5431 and d==B.shape[1];old=np.frombuffer(raw,'<f4',offset=8).astype('f8')
x=B[j];base=bm[j,2];prior=base+x@old;y=(r['teacher_buy_cents']-r['teacher_sell_cents'])*.01;assert prior>0 and y<0
_,s,V=np.linalg.svd(L,full_matrices=False);V=V[s>1e-7]
u=x-(x@V.T)@V;u-= (u@V.T)@V
assert x@u>1e-8
delta=u*((y-prior)/(x@u));nw=(old+delta).astype('<f4');de=nw.astype('f8')-old
assert np.max(np.abs(L@de))<1e-3 and abs(base+x@nw-y)<1e-3
out=w/'buy_bridge_market.bin';out.write_bytes(struct.pack('<II',magic,d)+nw.tobytes())
res=dict(actual_fill=target,actual_side=r['actual_side'],teacher_side=r['teacher_side'],teacher_peak_cents=r['teacher_sell_cents'],base=float(base),prior_independent=float(prior),repaired_independent=float(base+x@nw),lock_rows=len(L),lock_rank=len(V),max_lock_displacement=float(np.max(np.abs(L@de))),delta_norm=float(np.linalg.norm(de)),sha256=hashlib.sha256(out.read_bytes()).hexdigest(),retained_raw_rows=0)
(w/'buy_bridge_market.json').write_text(json.dumps(res,indent=2)+'\n');print(res)
