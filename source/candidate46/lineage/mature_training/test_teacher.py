"""Independent brute-force strict delayed-exit oracle on received tick data."""
import sys,json
from pathlib import Path
import numpy as np
from teacher import Teacher
p=Path(sys.argv[1]);offset=int(sys.argv[2]);n=int(sys.argv[3])
qt=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
q=np.memmap(p,dtype=qt,mode='r',offset=16*offset,shape=(n,))
t=q['t'];b=q['b'];a=q['a']
gap=np.zeros(n,dtype='i8');gap[1:]=np.cumsum(np.diff(t)>2000)
ref=Teacher(p,offset,n);matched=0;coverage=[0,0];censored=0
for d in range(0,n-2,17):
 f=d+1;end=int(t[f])+30000;j=int(np.searchsorted(t,end,side='right'))
 if j>=n:break
 mask,z=ref.query(d,f,j);expect=0;out=[0.]*4
 if j-d<1200 and gap[d]==gap[j]:
  for fl,ds in enumerate(((0,250,1000),(0,250,1000,2000))):
   lo=int(np.searchsorted(t,int(t[f])+15000,side='left'));mb=[];ma=[]
   for k in range(max(lo,f+1),j):
    if t[k]>=end:break
    ids=[k+1]+[max(k+1,int(np.searchsorted(t,int(t[k])+delay,side='left'))) for delay in ds[1:]]
    if ids[-1]>=j or t[ids[-1]]>=end:continue
    mb.append(min(int(b[x]) for x in ids));ma.append(max(int(a[x]) for x in ids))
   if mb:
    expect|=1<<fl;out[fl*2]=.01*(max(mb)-int(a[f]))-.02;out[fl*2+1]=.01*(int(b[f])-min(ma))-.02
 if expect!=mask or tuple(out)!=z:raise AssertionError((d,f,j,expect,mask,out,z))
 matched+=1;coverage[0]+=bool(mask&1);coverage[1]+=bool(mask&2);censored+=not mask
print(json.dumps(dict(matched=matched,strict_0_250_1000=coverage[0],stress_2000=coverage[1],censored=censored,stats=ref.stats(),exact=True),indent=2));ref.close()
