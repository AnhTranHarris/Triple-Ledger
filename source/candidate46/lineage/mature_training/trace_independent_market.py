"""Actual-matured teacher authority trace. Existing 1714 pure-market geometry,
16 source forecasts, and native market-margin summaries only. No settlement
cash, side, surprise, age, identity or raw teacher label in serving features."""
import argparse,collections,ctypes as C,heapq,json,hashlib,struct,os
from pathlib import Path
import numpy as np
from consume import HEADER,MAGIC,SCHEMA,read_exact
F=1714;D=2*F+2*32+16+12;Q=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
# Current design: first 1714 pure DataPlane market geometry, native source
# forecasts, constant and broad/source/base margins plus source presence.
MIDX=np.r_[np.arange(F),np.arange(2*F+64,2*F+80),np.array([D-12,D-6,D-5,D-4,D-3,D-2])]
MD=len(MIDX);assert MD==1736
class Trace:
 def __init__(self):self.x=[];self.y=[];self.c=[]
 def add(self,x,b,t,meta):self.x.append(x.astype('f4'));self.y.append(t-b);self.c.append(meta)
def main():
 p=argparse.ArgumentParser()
 for k in ('fifo','receipt','tape','entry','entry-out','lifecycle-out','lifecycle-in','source-in','source-out'):p.add_argument('--'+k,type=Path,required=k in ('fifo','receipt','tape','entry'))
 for k in ('offset','n'):p.add_argument('--'+k,type=int,required=True)
 p.add_argument('--qc',action='store_true');a=p.parse_args();assert a.qc
 q=np.memmap(a.tape,Q,'r',offset=a.offset*16,shape=(a.n,));f=Path(os.environ['TL_FROZEN_LIFECYCLE_GRADE']);assert hashlib.sha256(f.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fixed={x['fill_quote']:(x['teacher_side'],x['buy']['peak_cents'],x['sell']['peak_cents']) for v in json.loads(f.read_text())['groups'].values() for x in v}
 lib=C.CDLL(str(Path(__file__).with_name('native_path_fit.so')));fn=lib.tl_native_label;fn.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_void_p];fn.restype=C.c_int
 raw=Path(os.environ['TL_SETTLEMENT_PRIOR_MODEL']).read_bytes();assert struct.unpack_from('<II',raw)==(0x53455431,D)
 prior=np.frombuffer(raw,'<f4',D,8).astype('f8')
 trace=Trace();stats=collections.Counter();active=None;issue=None;pending=[];last=-1;pk=0;labels=np.empty(9,'i4');cases=[]
 def add(f,b,x,s,teacher,bp,sp,isfixed,cash=None):
  if teacher is None or teacher<0:return
  inc=float(x@prior);v=b+inc;ms=x[MIDX]/x[D-12];assert 0<x[D-12]<=1 and np.isfinite(ms).all()
  target=(bp-sp)*.01;assert (target>0)==(teacher==0)
  # Margin target uses only matured actual trades or immutable original teacher regression.
  m=dict(fill=f,actual_side=s,teacher_side=teacher,teacher_buy_cents=bp,teacher_sell_cents=sp,base=b,inc=inc,final=v,market_part=float(x[MIDX]@prior[MIDX]),other_part=inc-float(x[MIDX]@prior[MIDX]),cash=cash,frozen=isfixed,conflict=(b>0)!=(v>0))
  trace.add(ms,b,target,m)
  if not isfixed:cases.append(m)
 def mature(des,j,s,cash):
  f,b,x=des;assert int(q[j]['t'])>int(q[f]['t'])+30000
  if int(q[j]['t'])-int(q[f]['t'])>120000:stats['expired']+=1;return
  r=int(np.searchsorted(q['t'],int(q[f]['t'])+30000,'right'));assert r<=j
  assert fn(q.ctypes.data,r+1,f,r,labels.ctypes.data)>=0
  status,_,_,bp,be,sp,se,win,direction=map(int,labels)
  if status!=0:return
  stats['actual_matured']+=1
  if f in fixed:return # already constrained using immutable original actual record
  add(f,b,x,s,direction,bp,sp,False,cash)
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
    b=struct.unpack_from('<d',raw)[0];x=np.frombuffer(raw,'<f4',D,8).astype('f8');assert np.isfinite(x).all()
    if f in fixed:
     t,bp,sp=fixed[f];add(f,b,x,s,t,bp,sp,True);stats['fixture_locks']+=1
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
 # Temporary offline fit inputs only; never embedded with production bank.
 np.savez(os.environ['TL_MARKET_CONSTRAINTS'],X=np.array(trace.x,'f4'),y=np.array(trace.y,'f8'),metadata=np.array(json.dumps(trace.c)))
 receipt=dict(status='actual_matured_market_authority',stats=dict(stats),rows=len(trace.x),peak_pending=pk,retained_runtime_raw_rows=0,case_audit=trace.c)
 a.receipt.write_text(json.dumps(receipt,indent=2)+'\n');print('INDEPENDENT_MARKET',dict(stats),len(trace.x),flush=True)
if __name__=='__main__':main()
