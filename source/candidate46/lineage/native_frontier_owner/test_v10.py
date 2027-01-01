import ctypes as C,numpy as np,sys
from pathlib import Path
p=Path(sys.argv[1]);a=C.CDLL(str(p/'candidateC/candidate/v10_scan_view.so'));b=C.CDLL(str(p/'v10build/v10_scan_view.so'))
for l in a,b:
 l.aovl10_event_received.argtypes=[C.c_void_p,C.c_int,C.c_void_p];l.aovl10_event_received.restype=C.c_int
rng=np.random.default_rng(142)
q=np.empty(180000,dtype=[('t','i8'),('b','i4'),('a','i4')])
dt=rng.integers(0,450,len(q));dt[10000::12000]=3600000;q['t']=np.cumsum(dt)+1780000000000
q['b']=190000+np.cumsum(rng.integers(-7,8,len(q)));q['a']=q['b']+rng.integers(8,24,len(q))
x=np.empty(94,'f4');y=np.empty_like(x);n=1;checks=0
while n<=len(q):
 for d in (n,max(1,n-1),max(1,n-2)):
  for lib,o in ((a,x),(b,y)):assert lib.aovl10_event_received(q.ctypes.data,d,o.ctypes.data)==1,d
  assert x.tobytes()==y.tobytes(),(d,np.where(x!=y))
  checks+=94
 n+=int(rng.integers(1,64))
print('PASS exact V10 feature coordinates',checks)
