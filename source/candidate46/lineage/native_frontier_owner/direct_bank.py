"""Single current adviser publication; identical inherited arithmetic.
Native model projections write into the preallocated current Frame directly.
The Python control boundary retains exact NumPy float32 ufunc behavior,
model identity, independent policies and existing chronological admission.
"""
import numpy as np
class DirectAdviser:
    def __init__(self,packet,root,ptr):
        self.packet=packet;self.root=root;self.ptr=ptr
        self.verified=set();self.zero61=np.zeros((2,161),'f4')
        import ctypes as C
        P=C.c_void_p;I=C.c_int;L=C.c_int64
        self.native=packet.lib.native_advisers_assembled
        self.native.argtypes=[I,I,I,I,P,P,P,P,I,I,L,L,P,P,P,P]
        self.native.restype=I
    def __call__(self,bank,r,b,eligible,out):
        m=bank.month;d=r['d'];g=int(b['g']) if b is not None else 0
        if d!=bank.v16.rows[-1]['d'] or m!=int(bank.v16.month):raise ValueError('current source identity')
        if m not in self.verified:
            for h,src in zip(bank.weights,(self.root/f'original_v16/policy_heads_1_{m}.npz',self.root/f'original_v12/heads_1_{m}.npz')):
                with np.load(src) as z:
                    assert set(h)==set(z.files) and all(np.array_equal(h[k],z[k]) for k in h)
            self.verified.add(m)
        b99=np.asarray(r['x'][140:618],dtype='f4')
        b61=self.zero61 if b is None else np.asarray(b['x'][220:542],dtype='f4')
        if not (b99.flags.c_contiguous and b61.flags.c_contiguous and b99.size==478 and b61.size==322):raise ValueError('current basis ABI')
        values,valid=out['value'],out['valid']
        if not (values.flags.c_contiguous and valid.flags.c_contiguous):raise ValueError('current frame ABI')
        assert self.native(m,g,b is not None,eligible,self.ptr(b99),self.ptr(b61),self.ptr(values),self.ptr(valid),
            int(r['p'][1]),int(r['original_policy_out'][28]),int(r['dt']),int(r['t']),
            self.ptr(bank.slots),self.ptr(bank.advice),self.ptr(bank.loss_advice),self.ptr(bank.states))
        self.packet.adviser_calls+=1
        return values
