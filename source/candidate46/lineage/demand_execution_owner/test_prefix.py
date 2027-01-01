"""Bit-exact old/new native inference, all frozen families plus mask stress."""
import ctypes as C,json,os,sys,time
from pathlib import Path
import numpy as np
root=Path(os.environ["TL_INHERITED_RUNTIME"])
old,new=map(Path,sys.argv[1:3])
sys.path.insert(0,str(root))
sys.path.insert(0,str(new))
from bridge import Packet
from v16_stream_exact import StreamingV16
ptr=lambda a:C.c_void_p(a.ctypes.data)
ref=StreamingV16()
# Loading only the existing frozen weights; do not rebuild or fit.
def load(path):
 p=Packet.__new__(Packet);p.lib=C.CDLL(str(path/'source_packet.so'))
 l=p.lib;I=C.c_int;P=C.c_void_p
 l.route_load.argtypes=[C.c_char_p];l.route_load.restype=I
 l.adviser_loss_load.argtypes=[C.c_char_p];l.adviser_loss_load.restype=I
 l.native_r99_static.argtypes=[I,P,P,P,P];l.native_r99_static.restype=I
 l.native_r99_fallback.argtypes=[P];l.native_r99_fallback.restype=None
 l.native_r99_fallbacks.restype=C.c_uint64
 l.native_advisers.argtypes=[I,I,I,I,P,P,P,P];l.native_advisers.restype=I
 assert l.route_load(os.fsencode(path/'compiled_bank.bin'))
 assert l.adviser_loss_load(os.fsencode(path/'compiled_loss.bin'))
 p.register_reference(ref)
 return p
a,b=map(load,(old.resolve(),new.resolve()))
v=np.load(root/'v16_fixture_capture.npz');r=np.load(root/'v12_fixture_capture.npz')
xs=np.asarray(v['x'],'f4');masks=np.asarray(v['mask'],'i4');ps=np.asarray(v['p'],'i4')
rng=np.random.default_rng(123)
N=len(xs);data=[(x,m,p) for x,m,p in zip(xs,masks,ps)]
for k in range(2048):
 data.append((xs[k%N],np.array([rng.integers(1,512),rng.integers(1,512)],'i4'),np.array([rng.integers(-1,2),rng.integers(-1,2)],'i4')))
n=advisers=0;errors=[];elapsed=[0.,0.]
for m in range(1,10):
 for k,(x,mask,p) in enumerate(data):
  x,mask,p=map(np.ascontiguousarray,(x,mask,p))
  out=[np.empty(790,'f8'),np.empty(790,'f8')]
  for i,lib in enumerate((a.lib,b.lib)):
   t=time.perf_counter();assert lib.native_r99_static(m,ptr(x),ptr(mask),ptr(p),ptr(out[i]));elapsed[i]+=time.perf_counter()-t
  if out[0].tobytes()!=out[1].tobytes():raise AssertionError((m,k,np.max(abs(out[0]-out[1]))))
  n+=1
  if m>1:
   basis=np.ascontiguousarray(out[0][140:618],'f4')
   # Real R61 basis input coordinates; both authorities receive identical values.
   other=np.resize(np.asarray(r['features'][k%len(r['features'])],'f4'),322)
   scores=[np.empty(336,'f4'),np.empty(336,'f4')];valid=[np.empty(336,'u1'),np.empty(336,'u1')]
   for i,lib in enumerate((a.lib,b.lib)):
    assert lib.native_advisers(m,k%4,k%2,(k//2)%2,ptr(basis),ptr(other),ptr(scores[i]),ptr(valid[i]))
   assert scores[0].tobytes()==scores[1].tobytes() and valid[0].tobytes()==valid[1].tobytes(),(m,k)
   advisers+=1
 print('family',m,'exact',n,'advisers',advisers,flush=True)
assert a.lib.native_r99_fallbacks()==b.lib.native_r99_fallbacks()
print(json.dumps(dict(r99_packets_exact=n,adviser_packets_exact=advisers,original_boundary_fallbacks=a.lib.native_r99_fallbacks(),parent_kernel_seconds=elapsed[0],candidate_kernel_seconds=elapsed[1])),flush=True)
