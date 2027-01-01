"""Single teacher-supervised projection of the inherited additive BUY/SELL heads.
Only the externally authorized matured actual-fill labels are eligible.
No new inference model, no replay ordinals, no adjustment to HOLD or EXIT.
"""
import numpy as np
import struct
from pathlib import Path
class CooperativeProjection:
    def __init__(self,path,widths):
        self.widths=tuple(widths);self.slices=[];self.rows=[];self.targets=[]
        b=path.read_bytes();off=4;k=0;parts=[]
        assert struct.unpack_from('<i',b)[0]==15
        for w in self.widths+(324,)*5:
            assert struct.unpack_from('<i',b,off)[0]==w;off+=4
            parts.append(np.frombuffer(b,'<f4',16*(w+1),off).reshape(16,w+1).T)
            self.slices.append(slice(k,k+w+1));off+=16*(w+1)*4;k+=w+1
        assert off==len(b)
        self.prior=np.vstack(parts).astype('f8')
        self.support=np.zeros(15,'i8')
    def add(self,x,flags,target,weight):
        if len(self.rows)>=43:raise RuntimeError('frozen unique-anchor capacity')
        z=x/(1+np.abs(x));d=np.zeros(len(self.prior),'f8');off=0
        for k,w in enumerate(self.widths):
            d[self.slices[k]]=.08*np.r_[1.,z[off:off+w]];off+=w;self.support[k]+=1
        mask,primary=flags[2:4]
        g=0 if primary else 1 if mask&3 else 2 if mask&252 else 3 if mask&(4095<<8) else 4
        d[self.slices[10+g]]=.20*np.r_[1.,z[228:552]]
        self.support[10+g]+=1
        self.rows.append(d);self.targets.append(np.array(target,'f8',copy=True))
    def save(self,path):
        d=np.stack(self.rows);t=np.stack(self.targets);before=d@self.prior
        # Orthogonal least-change correction of the combined native output.
        # Numerical rank cutoff only; no replay-based setting search.
        delta,_,rank,s=np.linalg.lstsq(d,t-before,rcond=1e-6)
        w=(self.prior+delta).astype('f4')
        assert np.isfinite(w).all()
        after=d@w.astype('f8')
        self.report=dict(rows=len(d),rank=int(rank),condition=float(s[0]/s[rank-1]),
                         before_rmse=float(np.mean((before-t)**2)**.5),after_rmse=float(np.mean((after-t)**2)**.5),
                         relative_coefficient_change=float(np.linalg.norm(delta)/max(np.linalg.norm(self.prior),1e-12)))
        with path.open('wb') as f:
            f.write(struct.pack('<i',15))
            for sl in self.slices:
                f.write(struct.pack('<i',sl.stop-sl.start-1));f.write(w[sl].T.astype('<f4').tobytes())
        self.rows.clear();self.targets.clear();del d,t,before,after,delta,w
