"""Bind the pinned NumPy 2.5.5 numerical loops, never execute Python on a quote."""
import ctypes as C
from pathlib import Path
import numpy as np
P=C.c_void_p
class Info(C.Structure):
 _fields_=[('loop',P),('context',P),('aux',P),('requires_pyapi',C.c_uint8),('no_fp',C.c_uint8)]
class ExactBasis:
 def __init__(self,lib,reference):
  if np.__version__!='2.5.5':raise RuntimeError('R99 exact native requires pinned NumPy 2.5.5')
  dt=np.dtype('f4');self.caps=[];args=[]
  get=C.pythonapi.PyCapsule_GetPointer;get.argtypes=[C.py_object,C.c_char_p];get.restype=P
  for f in (np.tanh,np.cos):
   ds,cap=f._resolve_dtypes_and_context((dt,dt));assert ds==(dt,dt)
   f._get_strided_loop(cap,fixed_strides=(4,4));info=Info.from_address(get(cap,b'numpy_1.24_ufunc_call_info'))
   if info.requires_pyapi or not info.loop or not info.context:raise RuntimeError('R99 native loop not authorized')
   self.caps.append(cap);args.extend((info.loop,info.context,info.aux))
  libs=list((Path(np.__file__).resolve().parent.parent/'numpy.libs').glob('*openblas*'));assert len(libs)==1
  self.blas=C.CDLL(str(libs[0]));args.append(C.cast(self.blas.scipy_cblas_sgemv64_,P).value)
  lib.native_r99_bind_exact.argtypes=[P]*7;lib.native_r99_bind_exact.restype=C.c_int
  assert lib.native_r99_bind_exact(*args)
  lib.native_r99_exact_basis.argtypes=[P]*3;lib.native_r99_exact_basis.restype=C.c_int
  lib.native_r99_direct_fallbacks.restype=C.c_uint64
  from v16_frozen_domain import original_frozen_mask
  rng=np.random.default_rng(934561)
  for n in range(64):
   x=np.ascontiguousarray(rng.normal(0,6,(1,140)),'f4');mask=np.array([rng.integers(0,512),rng.integers(0,512)],'i4')
   a=dict(x=x,mask=original_frozen_mask(mask).reshape(1,2))
   ref=np.stack([reference.r['basis'](a,s)[0] for s in (0,1)])
   out=np.empty((2,239),'f4');assert lib.native_r99_exact_basis(x.ctypes.data,mask.ctypes.data,out.ctypes.data)
   if ref.tobytes()!=out.tobytes():
    k=np.flatnonzero(ref.ravel().view('u4')!=out.ravel().view('u4'))[0]
    raise RuntimeError(f'R99 exact CPU basis mismatch field={k} old={ref.ravel()[k]} new={out.ravel()[k]}')
  print('R99_NATIVE_EXACT_BASIS 64 bootstrap cases byte identical',flush=True)
