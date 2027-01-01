"""One actual trade, one retrospective winner, one cooperative training label.
Fitting is after received 30s maturity and actual settlement; all obsolete
feature rows are discarded. No virtual opportunity other than actual anchor."""
import argparse,collections,ctypes as C,heapq,json,math,struct,shutil
from pathlib import Path
import numpy as np
from consume import HEADER,MAGIC,SCHEMA,read_exact
QT=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
EN=1731;SN=33;PN=32
EK,BK,PK,PB=16,8192,12,4096
class Winner:
    def __init__(self,lib):
        self.tab=np.zeros((EK,BK,4),'f4');self.path=np.zeros((2,PK,PB,4),'f4')
        self.count=np.zeros(6,np.uint64);self.sc=0;self.check=collections.Counter()
        self.support=np.zeros((2,3),np.uint64);self.keys=np.empty(EK,'i4')
        self.ek=lib.tl_entry_keys;self.ek.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_void_p];self.ek.restype=C.c_int
        self.pfit=lib.tl_fit_path;self.pfit.argtypes=[C.c_void_p,C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_void_p,C.c_void_p];self.pfit.restype=C.c_int;self.roll=np.empty(3,"i4")
    def entry(self,c,grp,src,side,win,peak,other):
        assert self.ek(c.ctypes.data,grp,int(src),self.keys.ctypes.data)==EK
        ix=(np.arange(EK),self.keys);v=self.tab[ix];n=v[:,0];valid=n>=12
        if valid.sum()>=4:
            z=v[valid];w=z[:,0]/(z[:,0]+24.);mean=(w*z[:,1]/z[:,0]).sum()/w.sum();vote=(w*z[:,3]/z[:,0]).sum()/w.sum()
            pred=int(mean<0) if mean*vote>0 and abs(mean)>.02 else side
            self.check['motif_n']+=1;self.check['motif_correct']+=pred==win;self.check['native_correct']+=side==win
        delta=np.clip((peak-other)*.01,-20,20)*(1 if win==0 else -1)
        self.tab[ix]+=np.array([1,delta,delta*delta,1 if win==0 else -1],np.float32)
        if src:self.sc+=1
        else:self.count[0]+=1;self.count[grp]+=1
    def fit_path(self,s,x,t,absolute):
        if not len(x):return
        assert self.pfit(x.ctypes.data,t.ctypes.data,len(x),s,absolute,self.path.ctypes.data,self.roll.ctypes.data)==len(x)
        self.check["prior_policy_winner_rollouts"]+=1;self.check["prior_policy_winner_cash_cents"]+=int(self.roll[0]);self.check["prior_policy_winner_consultations"]+=int(self.roll[2])
        self.support[s,0]+=1;self.support[s,1]+=bool((t[:,3]==0).any());self.support[s,2]+=bool((t[:,3]==1).any())
    def save(self,folder):
        for a in (self.tab,self.path):
            den=np.maximum(a[...,0:1],1);a[...,1:]/=den;assert np.isfinite(a).all()
        (folder/'winner_entry.bin').write_bytes(b'TLMOT001'+self.tab.astype('<f4').tobytes())
        (folder/'winner_path.bin').write_bytes(self.path.astype('<f4').tobytes())
def main():
    ap=argparse.ArgumentParser()
    for name in ('fifo','receipt','tape','entry','entry-out','lifecycle-out','lifecycle-in','source-in','source-out'):ap.add_argument('--'+name,type=Path,required=name in ('fifo','receipt','tape','entry'))
    for name in ('offset','n'):ap.add_argument('--'+name,type=int,required=True)
    ap.add_argument('--qc',action='store_true');a=ap.parse_args()
    q=np.memmap(a.tape,QT,'r',offset=16*a.offset,shape=(a.n,));assert a.fifo.is_fifo()
    lib=C.CDLL(str(Path(__file__).with_name('shadow_api.so')));fn=lib.tl_winner_case
    fn.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_void_p,C.c_void_p,C.c_void_p,C.c_int,C.c_void_p];fn.restype=C.c_int
    labels=np.empty(9,'i4');x=np.empty((1200,PN),'f4');t=np.empty((1200,4),'i4')
    model=Winner(lib);grade=collections.Counter();packets=collections.Counter();pending=[];last=-1;peak_pending=0
    schema={**SCHEMA,0:('actual_winner_context',7188),33:('received_clock',1),30:('old_actual_frame',256)}
    def mature(f,j,s,p):
        if int(q[j]['t'])-int(q[f]['t'])>120000:grade['censored_expired']+=1;return
        end=int(q[f]['t'])+30000;lo=f+1;hi=j
        while lo<hi:
            k=(lo+hi)//2
            if int(q[k]['t'])<=end:lo=k+1
            else:hi=k
        r=lo
        if q[r]['t']<=end:raise RuntimeError('teacher before maturity')
        cx=np.frombuffer(p,'<f4',count=32,offset=1714*4+18*4+5*4+16+64)
        count=fn(q.ctypes.data,r+1,f,r,labels.ctypes.data,x.ctypes.data,t.ctypes.data,1200,cx.ctypes.data)
        if count<0:raise RuntimeError('teacher error')
        status,_,_,bp,be,sp,se,winner,direction=map(int,labels)
        grade[f'teacher_status_{status}']+=1
        if status!=0:return
        _,_,_,cash=struct.unpack_from('<4q',p,len(p)-32);peaks=(bp,sp)
        grade['teacher_covered']+=1
        if direction<0:grade['teacher_ties']+=1;return
        grade['unique_direction']+=1;grade['correct_direction']+=s==direction
        flags=struct.unpack_from('<5i',p,1714*4+18*4)
        cx=np.frombuffer(p,'<f4',count=32,offset=1714*4+18*4+5*4+16+64)
        if not np.isfinite(cx).all():raise ValueError('nonfinite causal context')
        if not a.qc:
            mask,primary=flags[2:4];grp=1 if primary else 2 if mask&3 else 3 if mask&252 else 4 if mask&(4095<<8) else 5
            model.entry(cx,5 if flags[1] else grp,bool(flags[1]),s,direction,peaks[direction],peaks[1-direction])
        if winner<0:grade['no_positive_winner']+=1;return
        best=peaks[winner];other=peaks[1-winner];chosen=peaks[s]
        grade['positive_unique_winner']+=1;grade['positive_correct_side']+=s==winner
        grade['teacher_absolute_cents']+=best;grade['actual_on_teacher_positive_cents']+=cash
        grade['same_side_possible_cents']+=max(0,chosen);grade['entry_direction_gap_cents']+=best-max(0,chosen);grade['hold_exit_gap_cents']+=max(0,chosen)-cash
        if not a.qc:
            # Even a wrong-side actual trade teaches the correct winner path.
            if count:
                model.fit_path(winner,x[:count],t[:count],best);grade['winner_path_rows']+=count;grade['winner_paths']+=1;grade['wrong_side_winner_paths']+=s!=winner
                grade['winner_adverse_100c_then_positive_peak']+=bool(np.any(t[:count,1]<-100))
        # File stage0 packet remembers actual exit quote separately; do not assign
        # virtual winner cash to the realized Actual ledger.
        exitq=exit_ord.pop(f);age=int(q[exitq]['t'])-int(q[f]['t'])
        grade['actual_exit_over_30s']+=age>30000;grade['actual_exit_under_10s']+=age<10000
        grade['joint_exact']+=(s==winner and cash>=best and 10000<=age<=30000)
        grade['joint_87pct']+=(s==winner and 100*cash>=87*best and 10000<=age<=30000)
        grade['joint_95pct']+=(s==winner and 100*cash>=95*best and 10000<=age<=30000)
    # Only pending actual settlements are retained, bounded by the teacher's
    # maturity and inherited 120s absolute cutoff. Exit identities share same lifetime.
    exit_ord={}
    with a.fifo.open('rb',buffering=65536) as stream:
        while True:
            h=read_exact(stream,HEADER.size,True)
            if h is None:break
            magic,version,stage,phase,oid,d,f,s,bank,j,dt,ft,mt,pop,n=HEADER.unpack(h)
            if magic!=MAGIC or version!=1 or stage not in schema or n!=schema[stage][1] or bank!=9 or not 0<=d<f<=j<a.n or j<last or not dt<=ft<=mt:raise ValueError('mature packet frontier')
            p=read_exact(stream,n);packets[str(stage)]+=1;last=j
            while pending and pending[0][0]<mt:
                _,ff,ss,pp=heapq.heappop(pending);mature(ff,j,ss,pp);exit_ord.pop(ff,None)
            if stage!=0:continue
            k,side,units,cash=struct.unpack_from('<4q',p,len(p)-32)
            if (k,side,units)!=(oid,s,1):raise ValueError('actual lot/identity')
            grade['settlements']+=1;grade['net_cents']+=cash;grade[f'actual_side_{s}']+=1
            age=mt-ft;grade['all_exit_under_10s']+=age<10000;grade['all_exit_over_30s']+=age>30000;grade['all_exit_within_window']+=10000<=age<=30000
            exit_ord[f]=j
            if mt>ft+30000:mature(f,j,s,p);exit_ord.pop(f,None)
            else:heapq.heappush(pending,(ft+30000,f,s,p))
            peak_pending=max(peak_pending,len(pending))
            if peak_pending>1200:raise RuntimeError('pending capacity')
    if last!=a.n-1:raise RuntimeError(('incomplete January',last,a.n))
    grade['unmatured_boundary']=len(pending);pending.clear();exit_ord.clear()
    if not a.qc:model.save(a.receipt.parent)
    result=dict(status='frozen_grade' if a.qc else 'actual_anchored_matured_winner_fit',grade=dict(grade),packets=dict(packets),preupdate=dict(model.check),entry_counts=model.count.tolist(),source_count=model.sc,path_distinct_trade_support=model.support.tolist(),actual_only=True,teacher_unique_direction=True,retained_raw_rows=0,peak_pending=peak_pending,last_received_quote=last)
    a.receipt.write_text(json.dumps(result,indent=2)+'\n');print('WINNER_TEACHER',json.dumps(result),flush=True)
if __name__=='__main__':main()
