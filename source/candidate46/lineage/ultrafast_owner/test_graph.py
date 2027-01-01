"""Compare all frozen stage outputs (including independent policy fields) bit-for-bit."""
import ctypes as C,sys,time
from pathlib import Path
import numpy as np
P=C.c_void_p;I=C.c_int;L=C.c_int64
dirs=[Path(sys.argv[1])/'lineage/native_source_graph',Path(__file__).resolve().parents[1]/'native_source_graph']
libs=[C.CDLL(str(d/'source_graph.so')) for d in dirs]
for lib,d in zip(libs,dirs):
 lib.source_graph_load.argtypes=[C.c_char_p];lib.source_graph_load.restype=I
 assert lib.source_graph_load(str(d/'source_graph.bin').encode())
rng=np.random.default_rng(18211);counts={};timing={}
def rf(n):return rng.normal(0,.7,n).astype('f4')
def compare(name,types,args,sizes):
 a=[];ts=timing.setdefault(name,[0.,0.])
 for q,lib in enumerate(libs):
  fn=getattr(lib,name);fn.argtypes=types;fn.restype=I
  zz=[np.zeros(n,dtype) for n,dtype in sizes]
  args2=[x.ctypes.data if isinstance(x,np.ndarray) else x for x in args+zz]
  t=time.perf_counter();assert fn(*args2),name;ts[q]+=time.perf_counter()-t;a.append(zz)
 for x,y in zip(*a):
  # Non-NaN bytes including signed zeros must match.
  np.testing.assert_array_equal(x,y,err_msg=name)
  if x.dtype.kind=='f':assert x[~np.isnan(x)].tobytes()==y[~np.isnan(y)].tobytes(),name
 counts[name]=counts.get(name,0)+sum(n for n,_ in sizes)
for m in range(1,10):
 for i in range(80):
  origin=1000*m+i;dt=1788300000000+i*1000;pop=i%4;pa=np.array([0,1] if i%3 else [-1,1],'i4')
  compare('graph17',[I,I]+[P]*4,[m,pop,rf(72),rf(84),rf(84)],[(1340,'f8')])
  px=rf(104)
  for k in range(3):
   x=rf(72);reg=rf(84);d=origin+k
   compare('graph19',[I,I,I,I,L,L,L,I,I]+[P]*5,[m,origin,d,k,dt+k*100,dt,dt+k*100,pop,1,pa,x],[(854,'f8'),(48,'i4'),(48,'f4')])
   compare('graph20',[I,I,I,I,L,L,L,I,I]+[P]*7,[m,origin,d,k,dt+k*100,dt,dt+k*100,pop,1,pa,x,reg,px],[(696,'f8'),(40,'i4'),(40,'f4')])
  for k in range(2):
   compare('graph21',[I,I,I,I,I,I]+[P]*8,[m,origin,k,i%972,1,pop,pa,pa,rf(60),rf(84),rf(96)],[(593,'f8'),(38,'i4'),(38,'f4')])
print('GRAPH_ORACLE exact=true families=9 field_comparisons='+str(counts)+' seconds='+str(timing))
