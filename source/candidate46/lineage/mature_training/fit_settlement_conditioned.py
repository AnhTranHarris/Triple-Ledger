"""Actual-fill-only settlement-aware full-frame projection. Keep only orthogonal
constraint sufficient statistics after actual label maturity; no raw rows stored."""
import argparse,collections,ctypes as C,heapq,json,hashlib,struct,os
from pathlib import Path
import numpy as np
from consume import HEADER,MAGIC,SCHEMA,read_exact
D=2*1714+2*32+16+12; QT=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
class Constraints:
 def __init__(self):self.U=np.empty((0,D),'f8');self.v=np.empty(0,'f8');self.dependent=0
 def add(self,x,y):
  u=np.array(x,'f8');a=u@self.U.T;u-=a@self.U;b=u@self.U.T;u-=b@self.U;a+=b;r=np.linalg.norm(u)
  if r<1e-6:self.dependent+=1;return
  self.U=np.vstack([self.U,u/r]);self.v=np.r_[self.v,(y-a@self.v)/r]
def main():
 p=argparse.ArgumentParser()
 for k in ('fifo','receipt','tape','entry','entry-out','lifecycle-out','lifecycle-in','source-in','source-out'):p.add_argument('--'+k,type=Path,required=k in ('fifo','receipt','tape','entry'))
 for k in ('offset','n'):p.add_argument('--'+k,type=int,required=True)
 p.add_argument('--qc',action='store_true');a=p.parse_args();assert a.qc
 q=np.memmap(a.tape,QT,'r',offset=a.offset*16,shape=(a.n,));f=Path(os.environ['TL_FROZEN_LIFECYCLE_GRADE']);assert hashlib.sha256(f.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fixed={x['fill_quote']:(x['teacher_side'],x['buy']['peak_cents'],x['sell']['peak_cents']) for v in json.loads(f.read_text())['groups'].values() for x in v}
 lib=C.CDLL(str(Path(__file__).with_name('native_path_fit.so')));fn=lib.tl_native_label;fn.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_void_p];fn.restype=C.c_int
 prior_path=os.getenv('TL_SETTLEMENT_PRIOR_MODEL')
 prior=None
 if prior_path:
  with open(prior_path,'rb') as f:
   assert struct.unpack('<II',f.read(8))==(0x53455431,D);prior=np.frombuffer(f.read(),'<f4').astype('f8');assert len(prior)==D
 locks=Constraints();wrong=Constraints();stats=collections.Counter();active=None;issue=None;pending=[];last=-1;pk=0;labels=np.empty(9,'i4');cases=[]
 def mature(des,j,s,cash):
  f,b,x=des;assert int(q[j]['t'])>int(q[f]['t'])+30000
  if int(q[j]['t'])-int(q[f]['t'])>120000:stats['expired']+=1;return
  r=int(np.searchsorted(q['t'],int(q[f]['t'])+30000,'right'));assert r<=j
  assert fn(q.ctypes.data,r+1,f,r,labels.ctypes.data)>=0
  status,_,_,bp,be,sp,se,win,direction=map(int,labels)
  if status!=0:return
  stats['actual_matured']+=1
  if direction<0 or f in fixed or direction==s:
   locks.add(x,0.);stats['actual_locks']+=1;return
  target=(1. if direction==0 else -1.)*min(abs(bp-sp)*.01,abs(b))
  wrong.add(x,target-b);stats['wrong_buy' if direction==0 else 'wrong_sell']+=1
  cases.append(dict(fill_quote=f,actual_side=s,teacher_side=direction,teacher_buy_cents=bp,teacher_sell_cents=sp,cash_cents=cash,old_margin=b,target_margin=target))
 with a.fifo.open('rb',buffering=65536) as stream:
  while True:
   h=read_exact(stream,HEADER.size,True)
   if h is None:break
   magic,ver,stage,phase,oid,d,f,s,bank,j,dt,ft,mt,pop,n=HEADER.unpack(h)
   assert magic==MAGIC and ver==1 and bank==9 and 0<=d<f<=j<a.n and j>=last and dt<=ft<=mt
   assert n==(9108 if stage==0 else 8+4*D if stage==34 else 1 if stage in (33,35) else SCHEMA.get(stage,(None,-1))[1]),(stage,n)
   raw=read_exact(stream,n);last=j
   while pending and pending[0][0]<mt:
    _,old,ss,cash=heapq.heappop(pending);mature(old,j,ss,cash)
   if issue is not None and issue[0]<j:issue=None
   if stage==34:
    b=struct.unpack_from('<d',raw)[0];x=np.frombuffer(raw,'<f4',D,8).copy();assert np.isfinite(x).all()
    if prior is not None:b+=float(x@prior)
    if f in fixed:locks.add(x,0.);stats['fixture_locks']+=1
    issue=(f,b,x);stats['flat_offers']+=1
   elif stage==35:
    assert active is None;stats['fills']+=1
    if issue is not None and issue[0]==f:active=issue
    issue=None
   elif stage==0:
    k,side,units,cash=struct.unpack_from('<4q',raw,len(raw)-32);assert (k,side,units)==(oid,s,1)
    stats['settlements']+=1;stats['net_cents']+=cash
    if active is not None:
     assert active[0]==f;v=active;active=None
     if mt>ft+30000:mature(v,j,s,cash)
     else:heapq.heappush(pending,(ft+30000,v,s,cash))
    pk=max(pk,len(pending));assert pk<=4
   del raw
 assert last==a.n-1
 stats['boundary_pending']=len(pending);pending.clear();issue=active=None
 np.savez(os.environ['TL_SETTLEMENT_CONSTRAINTS'],locks=locks.U,wrong=wrong.U,target=wrong.v)
 receipt=dict(status='settlement_conditioned_actual_maturity',stats=dict(stats),lock_rank=len(locks.U),wrong_rank=len(wrong.U),lock_dependent=locks.dependent,wrong_dependent=wrong.dependent,peak_pending=pk,retained_raw_rows=0,wrong_cases=cases)
 a.receipt.write_text(json.dumps(receipt,indent=2)+'\n');print('SETTLEMENT_FIT',json.dumps(receipt),flush=True)
if __name__=='__main__':main()
