import ctypes as C, numpy as np, sys, time,json
from pathlib import Path
old,new,tape=map(Path,sys.argv[1:4])
P=C.c_void_p;I=C.c_int
names=['aovl6_geometry_received','aovl7_geometry_received','aovl11_event_received']
libs=[C.CDLL(str(old/'candidate'/f'{f}_view.so')) for f in ['v6_geometry','v7_geometry','v11_scan']]
owner=C.CDLL(str(new/'candidate/v6_geometry_view.so'))
refs=[getattr(l,n) for l,n in zip(libs,names)];fns=[getattr(owner,n) for n in names]
for f in refs+fns:f.argtypes=[P,I,P];f.restype=I
broad=owner.tl_shared_broad_sensors;broad.argtypes=[P,I,I,P,P,P];broad.restype=I
stat=owner.tl_sensor_stat;stat.argtypes=[I];stat.restype=C.c_uint64
q=np.memmap(tape,dtype=[('t','i8'),('b','i4'),('a','i4')],mode='r',offset=5015135*16,shape=(450000,))
rng=np.random.default_rng(20261224)
s=q[:50000].copy();s['t']=s['t'][0]+np.cumsum(rng.choice([0,1,62,64,1000,7200000],len(s),p=[.17,.30,.25,.24,.039,.001]))
cases=0;fields=0;timings={}
def compare(data,step):
 global cases,fields
 # source and broad requests may arrive in either order and may use different
 # authorized bases; explicit last-frontier read verifies no lookahead.
 for d in range(1,len(data)+1,step):
  floor=max(0,d-int(rng.choice([32,550,1200,5000,999999])));x=[np.empty(w,'f4') for w in (180,192,370)];y=[a.copy() for a in x]
  if d%2: 
   for f,r,a,z in zip(fns,refs,x,y):
    assert f(data.ctypes.data,d,a.ctypes.data) and r(data.ctypes.data,d,z.ctypes.data)
    np.testing.assert_array_equal(a.view('u4'),z.view('u4'))
  assert broad(data.ctypes.data,d,floor,*[a.ctypes.data for a in x])
  for r,a,z in zip(refs,x,y):
   assert r(data.ctypes.data+floor*16,d-floor,z.ctypes.data)
   if not np.array_equal(a.view('u4'),z.view('u4')):
    ix=np.flatnonzero(a.view('u4')!=z.view('u4'));raise AssertionError((d,floor,ix[:10],a[ix[:10]],z[ix[:10]]))
  if not d%2:
   for f,r,a,z in zip(fns,refs,x,y):
    assert f(data.ctypes.data,d,a.ctypes.data) and r(data.ctypes.data,d,z.ctypes.data)
    np.testing.assert_array_equal(a.view('u4'),z.view('u4'))
  if d>2 and d%13==0:
   for f,r,a,z in zip(fns,refs,x,y):
    assert f(data.ctypes.data,d-1,a.ctypes.data) and r(data.ctypes.data,d-1,z.ctypes.data)
    np.testing.assert_array_equal(a.view('u4'),z.view('u4'));fields+=len(a)
  cases+=1;fields+=2*742
compare(q,37);compare(s,11)
print(json.dumps(dict(cases=cases,fields=fields,stats=[stat(k) for k in range(20)],exact=True)))
