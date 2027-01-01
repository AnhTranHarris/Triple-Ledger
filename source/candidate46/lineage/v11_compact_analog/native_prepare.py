"""Bind the already-pinned NumPy CPU kernels once, not per quote.

The capsule lifetime is retained for the entire owner. Never call a Python
ufunc callback from C++. Fail closed on ABI/version/stride disagreement.
"""
import ctypes as C
from pathlib import Path
import numpy as np
P=C.c_void_p
class _Info(C.Structure):
    _fields_=[('loop',P),('context',P),('aux',P),('requires_pyapi',C.c_uint8),('no_fp',C.c_uint8)]
class NativePrepare:
    def __init__(self,lib):
        if np.__version__!='2.5.5':raise RuntimeError('V11 native NumPy kernel ABI requires pinned 2.5.5')
        dt=np.dtype('f4')
        ds,self.cap=np.tanh._resolve_dtypes_and_context((dt,dt))
        if ds!=(dt,dt):raise RuntimeError('V11 float32 tanh dtype')
        np.tanh._get_strided_loop(self.cap,fixed_strides=(4,4))
        get=C.pythonapi.PyCapsule_GetPointer
        get.argtypes=[C.py_object,C.c_char_p];get.restype=P
        inf=_Info.from_address(get(self.cap,b'numpy_1.24_ufunc_call_info'))
        if inf.requires_pyapi or not inf.loop or not inf.context:raise RuntimeError('NumPy tanh native loop not authorized')
        # The pinned NumPy wheel ships this ILP64 CBLAS, which implements
        # NumPy's existing float32 projection; no extra model or approximation.
        libs=list((Path(np.__file__).resolve().parent.parent/'numpy.libs').glob('*openblas*'))
        if len(libs)!=1:raise RuntimeError('V11 NumPy CBLAS ABI not found')
        self.blas=C.CDLL(str(libs[0]));gemv=C.cast(self.blas.scipy_cblas_sgemv64_,P).value
        self.tail=(inf.loop,inf.context,inf.aux,gemv)
        self.prepare=lib.tl_v11_prepare;self.prepare.argtypes=[P]*9;self.prepare.restype=C.c_int
        self.event=lib.tl_v11_static_event;self.event.argtypes=[P]*16;self.event.restype=C.c_int
        self.hw=np.ascontiguousarray(np.random.default_rng(4911).choice(np.array([-1,1],'f4'),(136,32)))
        self.hw.setflags(write=False)
        # Independent small bootstrap proves exact kernel semantics for the
        # selected CPU, including the frozen structural hash.
        rng=np.random.default_rng(4911)
        g=np.ascontiguousarray(rng.normal(0,.6,(1,370)),dtype='f4')
        g[:,320:]=abs(g[:,320:]);z=np.empty((1,371),'f4');tr=np.empty((1,136),'f4');cd=np.empty((1,4),'u2')
        for i in range(8):
            if i:g[:,:320]*=.75
            if not self.prepare(*(x.ctypes.data for x in (g,self.hw,z,tr,cd)),*self.tail):raise RuntimeError('V11 kernel bootstrap')
            bz=np.column_stack([np.ones(1,'f4'),np.tanh(3*g[:,:192]),np.tanh(2*g[:,192:320]),np.sqrt(np.maximum(g[:,320:],0))*2]).astype('f4')
            a=g[:,:192].reshape(-1,8,8,3)
            bt=np.column_stack([a[:,:,:,:2].reshape(-1,128)*3,a[:,:,:,2].mean(2)*.7]).astype('f4')
            bc=((bt@self.hw>0).reshape(-1,4,8)*np.array([1,2,4,8,16,32,64,128],'u2')).sum(2,dtype='u2')
            if not all(np.array_equal(x,y) for x,y in ((z,bz),(tr,bt),(cd,bc))):raise RuntimeError('V11 native loop not exact for this CPU')
