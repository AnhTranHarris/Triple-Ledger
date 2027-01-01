"""Bind complete V11 pair score assembly to one native scalar event kernel.
Keep original precomputed basis, trajectory/hash, independent frozen heads and thresholds.
"""
import ctypes as C
import numpy as np
from native_prepare import NativePrepare
P=C.c_void_p
def install(v,check):
 a=v.analog;fn=a.lib.tl_v11_static;fn.argtypes=[P]*14;fn.restype=C.c_int
 a.lib.tl_v11_coeff_count.restype=C.c_int;a.lib.tl_v11_coeff_count.argtypes=[]
 w=[];th=[];old=v.static
 for m in (0,1):
  z=v.models[m,9];assert z is not None and z['meta'].shape==(2,75,2)
  # Original actual group side channels reorder from [buy3,sell3] to
  # [buy_win,sell_win,buy_cash,sell_cash,buy_tail,sell_tail].
  act=z['actual'].transpose(0,2,1).reshape(6,371)[[0,3,1,4,2,5]]
  blocks=[z['native'].T,act,z['perfect'].T,z['grammar_w'],z['grammar_prior'],z['meta'].transpose(0,2,1)]
  w.append(np.ascontiguousarray(np.concatenate([p.ravel() for p in blocks]),'f4'))
  th.append(np.ascontiguousarray(v.th[m,9],'f8'))
  assert w[-1].size==a.lib.tl_v11_coeff_count() and th[-1].shape==(16,)
  w[-1].setflags(write=False);th[-1].setflags(write=False)
 # Drop the duplicate Python-owned coefficient snapshot after native packing.
 # Diagnostics alone retain original weights for the independent reference.
 a.native_head_bytes=sum(x.nbytes for x in w)
 a.released_head_bytes=0
 if not check:
  for mode in (0,1):
   a.released_head_bytes+=sum(x.nbytes for x in v.models[mode,9].values())
   v.models[mode,9]=None
 # The original hash matrix is deterministic and identical for every event.
 preparation=NativePrepare(a.lib);a.native_preparation=preparation
 a.fused_calls=0;a.fused_checks=0;a.fused_max_abs=0.
 # Retain the immutable borrowed arrays, preparation capsule and BLAS CDLL.
 # The callback is bound after the rest of the inherited graph initializes.
 if not check:
  a.direct_inputs=(preparation.hw,*w,*a.w,*th)
  bind=a.lib.tl_v11_direct_bind;bind.argtypes=[P]*11;bind.restype=C.c_int
  assert bind(*(x.ctypes.data for x in a.direct_inputs),*preparation.tail)
  a.direct_stat=a.lib.tl_v11_direct_stat;a.direct_stat.argtypes=[];a.direct_stat.restype=C.c_uint64

 def static(m,r,parent,V10,geo):
  if m!=9:raise RuntimeError('native V11 family not authorized')
  if len(r)!=1:raise RuntimeError('native V11 scalar owner requires one received event')
  p=np.ascontiguousarray(r['p'],'f4');out=np.empty((1,1201),'f8')
  args=(geo,preparation.hw,p,parent,V10,w[0],w[1],a.w[0],a.w[1],th[0],th[1],out)
  assert all(x.flags.c_contiguous for x in args)
  if not preparation.event(*(x.ctypes.data for x in args),*preparation.tail):raise RuntimeError('native V11 static event rejected')
  a.fused_calls+=1
  if check:
   reference=old(m,r,parent,V10,geo)
   if not np.allclose(out,reference,atol=3e-6,rtol=3e-6,equal_nan=True):
    bad=np.flatnonzero(~np.isclose(out,reference,atol=3e-6,rtol=3e-6,equal_nan=True))[0]
    raise RuntimeError(f'V11 native score packet mismatch {bad}: {out.flat[bad]} vs {reference.flat[bad]}')
   # Original static packet decision fields must be bit-exact.
   for b in (881,1041):
    assert np.array_equal(out[:,b+127:b+132],reference[:,b+127:b+132]) and np.array_equal(out[:,b+148:b+153],reference[:,b+148:b+153])
   mask=np.isfinite(out)&np.isfinite(reference)
   a.fused_max_abs=max(a.fused_max_abs,float(np.max(np.abs(out[mask]-reference[mask]))));a.fused_checks+=1
  else:a.calls+=1;a.queries+=2
  return out
 v.static=static
