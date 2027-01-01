"""Compare every policy and priority when explanatory payload is omitted."""
import ctypes as C,sys
from pathlib import Path
import numpy as np
P=C.c_void_p;I=C.c_int;L=C.c_int64
paths=[Path(sys.argv[1])/'lineage/native_source_graph',Path(__file__).resolve().parents[1]/'native_source_graph']
libs=[C.CDLL(str(p/'source_graph.so')) for p in paths]
for l,p in zip(libs,paths):
 l.source_graph_load.argtypes=[C.c_char_p];l.source_graph_load.restype=I
 assert l.source_graph_load(str(p/'source_graph.bin').encode())
rng=np.random.default_rng(547);fields=0
def rf(n):return rng.normal(0,.8,n).astype('f4')
for m in range(1,10):
 for i in range(180):
  origin=m*10000+i;dt=1788300000000+i*1000;pop=i%4;pa=np.array([-1,-1] if i%4==0 else [0,1],'i4');px=rf(104)
  x=rf(72);reg=rf(84)
  for k in range(3):
   # Repeated prefix and changing anchor-specific coordinates exercise exact transform reuse.
   x[-8:]=rf(8);reg[-14:]=rf(14)
   for name,width,npol,extra in [('graph19',854,48,[x]),('graph20',696,40,[x,reg,px])]:
    pols=[];pris=[]
    for z,l in enumerate(libs):
     f=getattr(l,name);f.argtypes=[I,I,I,I,L,L,L,I,I]+[P]*(4+len(extra));f.restype=I
     p=np.empty(npol,'i4');pri=np.empty(npol,'f4');out=np.empty(width,'f8')
     assert f(m,origin,origin+k,k,dt,dt+k*100,dt+k*100,pop,1,pa.ctypes.data,*[a.ctypes.data for a in extra],None if z else out.ctypes.data,p.ctypes.data,pri.ctypes.data)
     pols.append(p);pris.append(pri)
    assert pols[0].tobytes()==pols[1].tobytes() and pris[0].tobytes()==pris[1].tobytes()
    fields+=2*npol
print(f'COMPACT_GRAPH_ORACLE exact={fields} policy/priority fields; nine families, full/omitted feature outputs')
