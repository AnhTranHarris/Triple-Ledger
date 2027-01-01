"""Independent exact feature/hash and full 1,201-field event oracle."""
import ctypes as C, numpy as np, sys,time,json
from pathlib import Path
parent,root=map(Path,sys.argv[1:3]);here=Path(__file__).resolve().parents[1]/'v11_compact_analog'
sys.path.insert(0,str(here))
from native_prepare import NativePrepare
reference=C.CDLL(str(parent/'lineage/v11_compact_analog/compact.so'))
native=NativePrepare(C.CDLL(str(here/'compact.so')))
fn=reference.tl_v11_static;fn.argtypes=[C.c_void_p]*14;fn.restype=C.c_int
ws=[];students=[];ths=[]
for mode in (0,1):
 with np.load(root/'original_v11'/f'model_{mode}_9.npz') as z:
  act=z['actual'].transpose(0,2,1).reshape(6,371)[[0,3,1,4,2,5]]
  ws.append(np.ascontiguousarray(np.concatenate([p.ravel() for p in (z['native'].T,act,z['perfect'].T,z['grammar_w'],z['grammar_prior'],z['meta'].transpose(0,2,1))]),'f4'))
 with np.load(here/f'analog_mode{mode}_family9.npz') as z:students.append(np.ascontiguousarray(np.concatenate([z[k].ravel() for k in ('a','ab','b','bb','o','ob','s')]),'f4'))
 ths.append(np.linspace(.01,.1,16))
rng=np.random.default_rng(1459);weights=native.hw;bits=np.array([1,2,4,8,16,32,64,128],'u2')
n=10000;tm=[0.,0.]
class Row(C.Structure):
 _fields_=[('dt',C.c_int64),('t',C.c_int64),('f',C.c_int32),('valid',C.c_int32),('sel',C.c_int32),('base_side',C.c_int32),('g',C.c_int32*5),('p',C.c_float*12),('y',C.c_int32*2)]
assert C.sizeof(Row)==112 and Row.p.offset==52
bind=native.blas # Keep pinned NumPy native capsule/BLAS alive.
lib=C.CDLL(str(here/'compact.so'));b=lib.tl_v11_direct_bind;b.argtypes=[C.c_void_p]*11;b.restype=C.c_int
assert b(*[x.ctypes.data for x in (weights,*ws,*students,*ths)],*native.tail)
direct=lib.tl_v11_direct_event;direct.argtypes=[C.c_int]+[C.c_void_p]*5;direct.restype=C.c_int
row=Row()
stat=lib.tl_v11_direct_stat;stat.argtypes=[];stat.restype=C.c_uint64

z0=np.empty((1,371),'f4');tr0=np.empty((1,136),'f4');c0=np.empty((1,4),'u2')
out0=np.empty(1201,'f8');out1=np.empty(1201,'f8')
for i in range(n):
 g=rng.normal(0,.5,(1,370)).astype('f4');g[:,320:]=abs(g[:,320:])
 if i%5==1:g[:,:320]=np.round(g[:,:320]*16)/16
 if i%5==2:g[:,::2]=0
 if i%5==3:g[:,:320]*=1e-6
 if i%5==4:g[:,:320]*=9
 if i==0:g.fill(0)
 rp=rng.uniform(0,1,12).astype('f4');p=rng.uniform(0,1,10).astype('f4');p[[0,5]]=rng.integers(-1,2,2);v10=rng.uniform(0,1,1258).astype('f8')
 t=time.perf_counter()
 z=np.column_stack([np.ones(1,'f4'),np.tanh(3*g[:,:192]),np.tanh(2*g[:,192:320]),np.sqrt(np.maximum(g[:,320:],0))*2]).astype('f4')
 a=g[:,:192].reshape(-1,8,8,3);tr=np.column_stack([a[:,:,:,:2].reshape(-1,128)*3,a[:,:,:,2].mean(2)*.7]).astype('f4');cd=((tr@weights>0).reshape(-1,4,8)*bits).sum(2,dtype='u2')
 args=(g,z,tr,cd,rp,p,v10,*ws,*students,*ths,out0);assert fn(*(x.ctypes.data for x in args));tm[0]+=time.perf_counter()-t
 assert native.prepare(*(x.ctypes.data for x in (g,weights,z0,tr0,c0)),*native.tail)
 # Float signed-zero can be semantically comparable but exact native
 # geometry calculations must match, including structural hash decisions.
 assert np.array_equal(z,z0) and np.array_equal(tr,tr0) and np.array_equal(cd,c0),(i,np.max(abs(z-z0)),np.max(abs(tr-tr0)),cd,c0)
 t=time.perf_counter()
 row.p[:]=rp;assert direct(9,C.addressof(row),p.ctypes.data,v10.ctypes.data,g.ctypes.data,out1.ctypes.data);tm[1]+=time.perf_counter()-t
 assert out0.tobytes()==out1.tobytes(),(i,np.max(abs(out0-out1)))
print(json.dumps({'cases':n,'basis_fields':n*371,'trajectory_fields':n*136,'hash_codes':n*4,'packet_fields':n*1201,'exact_packet_bytes':True,'parent_s':tm[0],'native_s':tm[1],'direct_callbacks':int(stat())},indent=2))
