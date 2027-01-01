import ctypes as C,sys
import numpy as np
from pathlib import Path
P=C.c_void_p; I=C.c_int;L=C.c_int64
lib=C.CDLL(str(Path(sys.argv[1]).resolve()))
class Info(C.Structure):
 _fields_=[('loop',P),('context',P),('aux',P),('requires_pyapi',C.c_uint8),('no_fp',C.c_uint8)]
get=C.pythonapi.PyCapsule_GetPointer;get.argtypes=[C.py_object,C.c_char_p];get.restype=P
dt=np.dtype('f4');caps=[];args=[]
for f in (np.tanh,np.cos):
 ds,cap=f._resolve_dtypes_and_context((dt,dt));f._get_strided_loop(cap,fixed_strides=(4,4));i=Info.from_address(get(cap,b'numpy_1.24_ufunc_call_info'));assert not i.requires_pyapi;caps.append(cap);args.extend((i.loop,i.context,i.aux))
blas=C.CDLL(str(next((Path(np.__file__).resolve().parent.parent/'numpy.libs').glob('*openblas*'))));args.append(C.cast(blas.scipy_cblas_sgemv64_,P).value)
lib.native_r99_bind_exact.argtypes=[P]*7;lib.native_r99_bind_exact.restype=I;assert lib.native_r99_bind_exact(*args)
fn=lib.native_advice_assemble;fn.argtypes=[P,I,I,I,I,L,L,P,P,P,P];fn.restype=I
rng=np.random.default_rng(412963); t=0;slots0=np.full(3,-1,'i8');slots1=slots0.copy();count=0
def original(values,which,parent,available):
 v=values[:,which];raw=v[:,:,3:31].reshape(1,2,7,4);direct=raw[:,:,:,0]+4*(raw[:,:,:,1]-.805011*raw[:,:,:,2])-.15*raw[:,:,:,3]
 a=np.full((1,7,9),np.nan,'f4');a[:,:,0]=np.tanh(direct[:,1]-direct[:,0]);a[:,:,1]=(.65*(np.clip(v[:,1,1],0,1)-np.clip(v[:,0,1],0,1))+.35*np.tanh(v[:,1,0]-v[:,0,0]))[:,None];z=values[:,1 if which==0 else 2,:,2];a[:,:,2]=(z[:,1]-z[:,0])[:,None];p=np.array([parent],'i1');a[:,:,3]=np.where(p<0,0,2*p-1)[:,None];a[:,:,4]=np.tanh(v[:,1,31:38]-v[:,0,31:38])
 if available:a[:,:,5:]=v[:,0,None,52:56]
 return a
for j in range(50000):
 x=rng.normal(0,10 if j%2 else .02,(1,3,2,56)).astype('f4');parent=int(rng.integers(-1,2));available=j%3!=0;eligible=j%4!=0;selected=int(rng.integers(-1,2));t+=int(rng.integers(0,3000));fill=t+int(rng.integers(0,1000))
 a=np.full((1,7,9),np.nan,'f4');b=a.copy();state=np.empty(1,'i1')
 assert fn(x.ctypes.data,parent,available,eligible,selected,t,fill,slots1.ctypes.data,a.ctypes.data,b.ctypes.data,state.ctypes.data)
 r=original(x,0,parent,available);l=original(x,2,parent,available) if eligible else np.full_like(b,np.nan)
 assert a.tobytes()==r.tobytes(),(j,np.where(a.view('u4')!=r.view('u4')))
 assert b.tobytes()==l.tobytes(),(j,np.where(b.view('u4')!=l.view('u4')))
 free=np.flatnonzero(slots0<t);n=len(free);remain=min((int(z-t) for z in slots0 if z>=t),default=2**63-1);s=-1 if n==0 else 6 if n==3 else (n-1)*3+(0 if remain<5000 else 1 if remain<15000 else 2)
 if n and selected>=0:slots0[free[0]]=fill+30000
 assert int(state[0])==s and slots0.tobytes()==slots1.tobytes()
 count+=2*63+4
print('PASS exact adviser and reserve coordinates',count)
