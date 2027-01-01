"""Compare the direct fallback to the original checkpoint over actual and stressed frames."""
import sys, os, ctypes as C, json, importlib.util
from pathlib import Path
import numpy as np
parent=Path(sys.argv[1]).resolve()
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'tl_native_source_routes'))
from bridge import Packet,ROOT
from v16_stream_exact import StreamingV16
P=C.c_void_p
# As a separate DSO, keep the parent's original route and original callback.
spec=importlib.util.spec_from_file_location('parent_bridge',parent/'lineage/tl_native_source_routes/bridge.py')
old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
def load(cls,root):
 p=cls.__new__(cls);p.lib=C.CDLL(str(root/'lineage/tl_native_source_routes/source_packet.so'))
 p.lib.route_load.argtypes=[C.c_char_p];p.lib.route_load.restype=C.c_int
 p.lib.native_r99_static.argtypes=[C.c_int,P,P,P,P];p.lib.native_r99_static.restype=C.c_int
 p.lib.native_r99_fallback.argtypes=[P];p.lib.native_r99_fallback.restype=None
 p.lib.native_r99_calls.restype=C.c_uint64;p.lib.native_r99_fallbacks.restype=C.c_uint64
 assert p.lib.route_load(os.fsencode(root/'lineage/tl_native_source_routes/compiled_bank.bin'))
 return p
a=load(old.Packet,parent);b=load(Packet,here.parents[1]);ref=StreamingV16()
a.register_reference(ref);b.register_reference(ref)
v=np.load(ROOT/'v16_fixture_capture.npz');rng=np.random.default_rng(721)
idx=rng.choice(len(v['x']),min(1024,len(v['x'])),replace=False)
frames=[(v['x'][i],v['mask'][i],v['p'][i]) for i in idx]
frames.extend((rng.normal(0,6,140).astype('f4'),rng.integers(1,512,2,dtype='i4'),rng.integers(-1,2,2,dtype='i4')) for i in range(1024))
count=0
for m in range(2,10):
 for x,mask,p in frames:
  z=a.r99(m,x,mask,p);y=b.r99(m,x,mask,p)
  assert z.tobytes()==y.tobytes(),(m,count,np.max(np.abs(z-y)))
  count+=1
f=a.lib.native_r99_fallbacks();g=b.lib.native_r99_fallbacks();d=b.lib.native_r99_direct_fallbacks()
assert f==g==d and d>0,(f,g,d)
print(json.dumps(dict(packet_cases=count,values=count*790,exact=True,parent_fallbacks=f,candidate_fallbacks=g,native_fallbacks=d,python_fallbacks=g-d)))
