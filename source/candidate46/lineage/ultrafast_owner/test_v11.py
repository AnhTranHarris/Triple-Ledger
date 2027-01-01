"""Exact independent V11 static/ridge/grammar/R46 student/meta packet oracle."""
import ctypes as C,sys,time
from pathlib import Path
import numpy as np
P=C.c_void_p;I=C.c_int
parent,root=map(Path,sys.argv[1:3]);here=Path(__file__).resolve().parents[1]/'v11_compact_analog'
libs=[C.CDLL(str(p/'compact.so')) for p in (parent/'lineage/v11_compact_analog',here)]
ws=[];students=[];ths=[]
for mode in (0,1):
 with np.load(root/'original_v11'/f'model_{mode}_9.npz') as z:
  act=z['actual'].transpose(0,2,1).reshape(6,371)[[0,3,1,4,2,5]]
  ws.append(np.ascontiguousarray(np.concatenate([p.ravel() for p in (z['native'].T,act,z['perfect'].T,z['grammar_w'],z['grammar_prior'],z['meta'].transpose(0,2,1))]),'f4'))
 with np.load(here/f'analog_mode{mode}_family9.npz') as z:students.append(np.ascontiguousarray(np.concatenate([z[k].ravel() for k in ('a','ab','b','bb','o','ob','s')]),'f4'))
 ths.append(np.linspace(.01,.1,16))
rng=np.random.default_rng(1459);w=np.random.default_rng(4911).choice(np.array([-1,1],'f4'),(136,32));bits=np.array([1,2,4,8,16,32,64,128],'u2')
times=[0.,0.];n=5000
for i in range(n):
 g=rng.normal(0,.5,(1,370)).astype('f4');g[:,320:]=np.abs(g[:,320:])
 z=np.column_stack([np.ones(1,'f4'),np.tanh(3*g[:,:192]),np.tanh(2*g[:,192:320]),np.sqrt(np.maximum(g[:,320:],0))*2]).astype('f4')
 a=g[:,:192].reshape(-1,8,8,3);tr=np.column_stack([a[:,:,:,:2].reshape(-1,128)*3,a[:,:,:,2].mean(2)*.7]).astype('f4');cd=((tr@w>0).reshape(-1,4,8)*bits).sum(2,dtype='u2')
 rp=rng.uniform(0,1,12).astype('f4');p=rng.uniform(0,1,10).astype('f4');p[[0,5]]=rng.integers(-1,2,2);v10=rng.uniform(0,1,1258).astype('f8')
 outs=[np.empty(1201,'f8'),np.empty(1201,'f8')]
 for j,lib in enumerate(libs):
  fn=lib.tl_v11_static;fn.argtypes=[P]*14;fn.restype=I
  args=(g,z,tr,cd,rp,p,v10,*ws,*students,*ths,outs[j]);t=time.perf_counter();assert fn(*(x.ctypes.data for x in args));times[j]+=time.perf_counter()-t
 assert outs[0].tobytes()==outs[1].tobytes(),i
print(f'V11_STATIC_ORACLE cases={n} outputs={n*1201} exact=true reference_s={times[0]:.6f} candidate_s={times[1]:.6f}')
