"""Chronologically matured Actual-only orthogonal fit. Temporary compressed
constraint bases preserve the original frozen 43; never serving inputs."""
import argparse,collections,ctypes as C,heapq,json,struct,os,hashlib
from pathlib import Path
import numpy as np
from consume import HEADER,MAGIC,SCHEMA,read_exact
from frozen_entry_fit import CooperativeProjection
QT=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
WIDTHS=(228,324,180,192,72,64,60,370,84,140)
class Projector(CooperativeProjection):
 def add(self,x,flags,target,weight):
  z=x/(1+np.abs(x));d=np.zeros(len(self.prior),'f8');off=0
  for k,w in enumerate(self.widths):
   d[self.slices[k]]=.08*np.r_[1.,z[off:off+w]];off+=w;self.support[k]+=1
  mask,primary=flags[2:4];g=0 if primary else 1 if mask&3 else 2 if mask&252 else 3 if mask&(4095<<8) else 4
  d[self.slices[10+g]]=.20*np.r_[1.,z[228:552]];self.support[10+g]+=1
  return d
def main():
 ap=argparse.ArgumentParser()
 for k in ('fifo','receipt','tape','entry','entry-out','lifecycle-out','lifecycle-in','source-in','source-out'):ap.add_argument('--'+k,type=Path,required=k in ('fifo','receipt','tape','entry'))
 for k in ('offset','n'):ap.add_argument('--'+k,type=int,required=True)
 ap.add_argument('--qc',action='store_true');a=ap.parse_args();assert a.qc
 mode=os.environ['TL_REENTRY_FIT_MODE'];assert mode in ('basis','extend','new','buy_lock','buy_fix')
 q=np.memmap(a.tape,QT,'r',offset=16*a.offset,shape=(a.n,));assert a.fifo.is_fifo()
 orig=Path(os.environ['TL_FROZEN_LIFECYCLE_GRADE']);assert hashlib.sha256(orig.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
 fix={x['fill_quote']:(-1 if x['teacher_side'] is None else x['teacher_side'],x['buy']['peak_cents'],x['sell']['peak_cents']) for rows in json.loads(orig.read_text())['groups'].values() for x in rows}
 lib=C.CDLL(str(Path(__file__).with_name('native_path_fit.so')));fn=lib.tl_native_label;fn.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_void_p];fn.restype=C.c_int
 proj=Projector(Path(os.environ['TL_REENTRY_PRIOR']),WIDTHS)
 labels=np.empty(9,'i4');pending=[];last=-1;pk=0;g=collections.Counter();seen=set();anchors=[]
 basis=np.empty((0,len(proj.prior)),'f8') if mode=='basis' else np.load(os.environ['TL_REENTRY_BASIS'],allow_pickle=False)
 U=np.empty((0,len(proj.prior)),'f8');delta=np.zeros_like(proj.prior)
 def remove(v,mat):
  if len(mat):v=v-(mat@v)@mat;v=v-(mat@v)@mat
  return v
 def mature(f,j,s,p):
  nonlocal basis,U,delta
  if int(q[j]['t'])-int(q[f]['t'])>120000:g['expired']+=1;return
  r=f+1+int(np.searchsorted(q['t'][f+1:j+1],int(q[f]['t'])+30000,'right'));assert r<=j
  assert fn(q.ctypes.data,r+1,f,r,labels.ctypes.data)>=0
  status,_,_,bp,be,sp,se,win,direction=map(int,labels)
  if status!=0:return
  g['matured']+=1;g['correct']+=direction==s
  if f in fix:assert fix[f]==(direction,bp,sp)
  if mode=='basis':assert f in fix
  seen.add(f)
  flags=struct.unpack_from('<5i',p,1714*4+18*4);co=np.frombuffer(p,'<f8',2,1714*4+18*4+5*4)
  anchors.append(dict(fill_quote=f,actual_side=s,teacher_side=direction,buy_peak_cents=bp,sell_peak_cents=sp,buy_peak_quote=be,sell_peak_quote=se,causal_pred_buy=float(co[0]),causal_pred_sell=float(co[1]),broad=bool(flags[0]),source=bool(flags[1])))
  if direction<0:return
  if not flags[0]:g['source_only']+=1;return
  x=proj.add(np.frombuffer(p,'<f4',1714),flags,None,1)
  if mode in ('basis','extend','buy_lock'):
   if mode=='extend' and f in fix:return
   if mode=='buy_lock' and (f in fix or (direction==0 and s==1)):return
   u=remove(x,basis);n=np.linalg.norm(u)
   if n>1e-6:basis=np.vstack([basis,u/n])
   g['broad']+=1;return
  if f in fix:g['existing_anchor']+=1;return
  if mode=='buy_fix' and not (direction==0 and s==1):return
  y=np.empty(16,'f8');fill=q[f];qq=q[f+1:r];ts=qq['t'];valid=ts>=fill['t']+10000
  for ss,peak,ep in ((0,bp,be),(1,sp,se)):
   marks=(fill['b']-qq['a']-2 if ss else qq['b']-fill['a']-2).astype('i4')
   lo=min(0,int(marks[:ep-f].min()));ii=np.arange(len(marks));ix=np.searchsorted(ts,ts+250);iy=np.searchsorted(ts,ts+1000);m=valid&(ix<len(marks))&(iy<len(marks))&(ii+1<len(marks))
   robust=int(np.minimum(np.minimum(marks[np.minimum(ii+1,len(marks)-1)],marks[np.minimum(ix,len(marks)-1)]),marks[np.minimum(iy,len(marks)-1)])[m].max()) if m.any() else peak
   y[ss*8:ss*8+8]=[np.clip(peak*.01,-20,40),peak>=150,peak>=300,peak>=500,ss==direction,np.clip(-lo*.01,0,40),lo<-300 and peak<150,np.clip(robust*.01,-20,40)]
  u=remove(remove(x,basis),U);norm=np.linalg.norm(u)
  if norm<=1e-6:g['dependent']+=1;return
  before=x@(proj.prior+delta);delta+=np.outer(u/norm,(y-before)/norm)
  U=np.vstack([U,u/norm]);g['broad']+=1;g['previous_correct_peak_order']+=int((before[0]>before[8])==(direction==0));g['corrected_peak_order']+=int(((x@(proj.prior+delta))[0]>(x@(proj.prior+delta))[8])==(direction==0))
 with a.fifo.open('rb',buffering=65536) as stream:
  while True:
   h=read_exact(stream,HEADER.size,True)
   if h is None:break
   magic,version,stage,phase,oid,d,f,s,bank,j,dt,ft,mt,pop,n=HEADER.unpack(h)
   assert magic==MAGIC and version==1 and n==(9108 if stage==0 else 1 if stage==33 else SCHEMA.get(stage,(None,-1))[1]) and bank==9 and 0<=d<f<=j<a.n and j>=last and dt<=ft<=mt
   p=read_exact(stream,n);last=j
   while pending and pending[0][0]<mt:
    _,ff,ss,pp=heapq.heappop(pending);mature(ff,j,ss,pp)
   if stage!=0:continue
   k,side,units,cash=struct.unpack_from('<4q',p,len(p)-32);assert (k,side,units)==(oid,s,1);g['settlements']+=1;g['net_cents']+=cash
   if mt>ft+30000:mature(f,j,s,p)
   else:heapq.heappush(pending,(ft+30000,f,s,p))
   pk=max(pk,len(pending));assert pk<=1200
 assert last==a.n-1
 g['unmatured_boundary']=len(pending);pending.clear()
 if mode in ('basis','extend','buy_lock'):
  if mode=='basis':assert seen==set(fix),(len(seen),len(fix))
  np.save(os.environ['TL_REENTRY_BASIS'],basis,allow_pickle=False)
  if mode in ('extend','buy_lock'):Path(os.environ['TL_NEW_MATURED_ANCHORS']).write_text(json.dumps(anchors))
 else:
  assert len(U)>0
  w=(proj.prior+delta).astype('f4');assert np.isfinite(w).all()
  with Path(os.environ['TL_REENTRY_OUT']).open('wb') as f:
   f.write(struct.pack('<i',15))
   for sl in proj.slices:f.write(struct.pack('<i',sl.stop-sl.start-1));f.write(w[sl].T.astype('<f4').tobytes())
  g['constraint_rank']=len(basis);g['new_constraint_rank']=len(U);g['frozen_basis_max_displacement']=float(np.max(np.abs(basis@delta)));g['relative_coefficient_change']=float(np.linalg.norm(delta)/np.linalg.norm(proj.prior))
  Path(os.environ['TL_NEW_MATURED_ANCHORS']).write_text(json.dumps(anchors))
 report=dict(mode=mode,grade=dict(g),basis_rank=len(basis),peak_pending=pk,retained_raw_rows=0,last_received_quote=last)
 a.receipt.write_text(json.dumps(report,indent=2)+'\n');print('REENTRY_FIT',json.dumps(report),flush=True)
if __name__=='__main__':main()
