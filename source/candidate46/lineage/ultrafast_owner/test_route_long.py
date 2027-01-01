"""Compare active frozen finite policies on a long causal sequence, with bursts,
expiry and speculative backstep. Independent libraries maintain their own state."""
import ctypes as C,sys,time
from pathlib import Path
import numpy as np
root,old,new=map(Path,sys.argv[1:]);sys.path.insert(0,str(new/'lineage/historical_independence'))
from finite_bridge import Finite
libs=[Finite(root,x/'candidate/finite_routes.so').lib for x in (old,new)]
N=12000;rng=np.random.default_rng(22011)
r0=np.load(root/'v9_fixture_capture.npz')['r'];r=np.empty(N,dtype=r0.dtype);r[:]=np.resize(r0,N);assert r.dtype.itemsize==112
r['f']=np.cumsum(rng.integers(1,5,N));r['dt']=1789967276000+np.cumsum(rng.integers(10,1800,N));r['dt'][6000:]+=3700000;r['t']=r['dt']+1;r['valid']=1;r['y']=rng.integers(-300,350,(N,2));r['group'][:,1:3]=rng.integers(0,4,(N,2))
p9=rng.integers(-1,2,(N,2),dtype='i4')
p10=rng.random((N,4),dtype='f4');p10[:,::2]=p9
p11=rng.random((N,10),dtype='f4');p11[:,[0,4,5,9]]=rng.integers(-1,2,(N,4))
z9=rng.random((N,40));z10=rng.random((N,244),dtype='f4');z10[:,[120,121,242,243]]=rng.integers(0,2,(N,4));z11=rng.random((N,32),dtype='f4')
for m in (0,16):
 z11[:,m:m+5]=rng.integers(0,2,(N,5));z11[:,m+12:m+16]=rng.integers(0,8,(N,4));z11[:,m+11]=rng.uniform(-1,1,N)
paths=rng.integers(0,30001,(N,2,4),dtype='i4')
spec=[(9,p9,z9,paths,78),(10,p10,z10,None,34),(11,p11,z11,None,18)]
times=[0.,0.]
for v,_,_,_,_ in spec:
 for lib in libs:
  f=getattr(lib,f'finite{v}');f.argtypes=[C.c_int,C.c_int]+[C.c_void_p]*(5 if v==9 else 4);f.restype=C.c_int
for k in range(1,N+1):
 lo=np.searchsorted(r['dt'],r[k-1]['dt']-120000);a=r[lo:k].copy();a['valid'][a['t']+32000>a[-1]['dt']]=0;a[-1]['t']=a[-1]['dt'];a[-1]['valid']=0
 for v,p,z,x,width in spec:
  args=[a,p[lo:k],z[lo:k]]+([x[lo:k]] if x is not None else [])
  out=[np.empty(width,'f8'),np.empty(width,'f8')]
  for j,lib in enumerate(libs):
   fn=getattr(lib,f'finite{v}');st=time.perf_counter();assert fn(9,len(a),*[q.ctypes.data for q in args],out[j].ctypes.data),(v,k,a[-1]);times[j]+=time.perf_counter()-st
  assert out[0].tobytes()==out[1].tobytes(),(v,k)
print(f'FINITE_ROUTE_ORACLE exact=true events={N} output_fields={N*130} reference_s={times[0]:.6f} candidate_s={times[1]:.6f}')
