"""January frozen-hold research QC only. Never instantiate a fitter or
retain raw entry/hold feature packets while grading. The separately
authorized frozen_hold_train.py is the only fitter for this candidate."""
import argparse,collections,ctypes as C,heapq,json,struct,os,hashlib
from pathlib import Path
import numpy as np
from consume import HEADER,MAGIC,SCHEMA,read_exact
QT=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
def main():
    ap=argparse.ArgumentParser()
    for name in ('fifo','receipt','tape','entry','entry-out','lifecycle-out','lifecycle-in','source-in','source-out'):ap.add_argument('--'+name,type=Path,required=name in ('fifo','receipt','tape','entry'))
    for name in ('offset','n'):ap.add_argument('--'+name,type=int,required=True)
    ap.add_argument('--qc',action='store_true');a=ap.parse_args()
    if not a.qc:raise RuntimeError('entry and lifecycle banks frozen; run separately authorized frozen_hold_train.py for fitting')
    q=np.memmap(a.tape,QT,'r',offset=16*a.offset,shape=(a.n,));assert a.fifo.is_fifo()
    lib=C.CDLL(str(Path(__file__).with_name('native_path_fit.so')))
    fn=lib.tl_native_label;fn.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_void_p];fn.restype=C.c_int
    labels=np.empty(9,'i4');grade=collections.Counter();by_side={0:collections.Counter(),1:collections.Counter(),-1:collections.Counter()};packets=collections.Counter();pending=[];last=-1;peak_pending=0
    actual_rows={}; all_settled=[]; cases=[];last_exit=-1;handoff={k:collections.Counter() for k in ("same_exit_quote","next_after_exit","later","initial")};fixture={};matched={0:collections.Counter(),1:collections.Counter(),-1:collections.Counter()};new=0
    if os.getenv('TL_FROZEN_LIFECYCLE_GRADE'):
        raw=Path(os.environ['TL_FROZEN_LIFECYCLE_GRADE']).read_bytes()
        if hashlib.sha256(raw).hexdigest()!='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9':raise RuntimeError('frozen teacher fixture hash')
        d=json.loads(raw)
        if (d['offset'],d['quotes'])!=(a.offset,a.n):raise RuntimeError('frozen fixture range')
        fixture={x['fill_quote']:(-1 if x['teacher_side'] is None else x['teacher_side'],x['buy']['peak_cents'],x['sell']['peak_cents']) for group in d['groups'].values() for x in group}
        del d,raw
    def mature(f,j,s,cash,exitq,category):
        nonlocal new
        if int(q[j]['t'])-int(q[f]['t'])>120000:grade['censored_expired']+=1;return
        end=int(q[f]['t'])+30000;r=f+1+int(np.searchsorted(q['t'][f+1:j+1],end,side='right'))
        if r>j:raise RuntimeError('teacher before maturity')
        n=fn(q.ctypes.data,r+1,f,r,labels.ctypes.data)
        if n<0:raise RuntimeError('teacher')
        status,_,_,bp,be,sp,se,winner,direction=map(int,labels);grade[f'teacher_status_{status}']+=1
        if status!=0:return
        if f in actual_rows:actual_rows[f]['label']=(bp,sp,direction)
        peaks=(bp,sp);grade['teacher_covered']+=1
        age=int(q[exitq]['t'])-int(q[f]['t'])
        h=handoff[category];h['count']+=1;h['cash_cents']+=cash;h['teacher_cents']+=max(bp,sp);h['direction_correct']+=int(direction>=0 and direction==s)
        cases.append(dict(fill_quote=f,decision_quote=f-1,exit_quote=exitq,actual_side=s,teacher_side=direction,teacher_buy_cents=bp,teacher_sell_cents=sp,cash_cents=cash,age_ms=age,handoff=category,frozen_anchor=f in fixture))
        co=by_side[direction];co['count']+=1;co['realized_cash_cents']+=cash;co['teacher_peak_cents']+=max(bp,sp)
        if direction>=0:co['correct']+=int(s==direction)
        if fixture:
            if f in fixture:
                if fixture[f]!=(direction,bp,sp):raise RuntimeError('frozen original teacher mismatch')
                m=matched[direction];m['count']+=1;m['cash_cents']+=cash;m['teacher_cents']+=max(bp,sp)
                m['within_window']+=10000<=age<=30000
                if direction>=0:m['correct']+=int(s==direction)
            else:new+=1
        if direction<0:grade['teacher_ties']+=1;return
        grade['unique_direction']+=1;grade['correct_direction']+=s==direction
        if winner<0:grade['no_positive_winner']+=1;return
        best=peaks[winner];grade['teacher_absolute_cents']+=best;grade['actual_on_teacher_positive_cents']+=cash;grade['positive_unique_winner']+=1;grade['positive_correct_side']+=s==winner
        grade['same_side_possible_cents']+=max(0,peaks[s]);grade['entry_direction_gap_cents']+=best-max(0,peaks[s]);grade['hold_exit_gap_cents']+=max(0,peaks[s])-cash
        grade['eligible_under_10s']+=age<10000;grade['eligible_over_30s']+=age>30000;grade['eligible_within_10_30']+=10000<=age<=30000
        grade['joint_exact']+=s==winner and cash>=best and 10000<=age<=30000
        grade['joint_87pct']+=s==winner and 100*cash>=87*best and 10000<=age<=30000
        grade['joint_95pct']+=s==winner and 100*cash>=95*best and 10000<=age<=30000
    with a.fifo.open('rb',buffering=65536) as stream:
        while True:
            h=read_exact(stream,HEADER.size,True)
            if h is None:break
            magic,version,stage,phase,oid,d,f,s,bank,j,dt,ft,mt,pop,n=HEADER.unpack(h)
            if magic!=MAGIC or version!=1 or n!=(9108 if stage==0 else 1 if stage==33 else SCHEMA.get(stage,(None,-1))[1]) or bank!=9 or not 0<=d<f<=j<a.n or j<last or not dt<=ft<=mt:raise ValueError(('packet frontier',stage,n))
            p=read_exact(stream,n);packets[str(stage)]+=1;last=j
            if stage==0:
                k,side,units,cash=struct.unpack_from('<4q',p,len(p)-32)
                if (k,side,units)!=(oid,s,1):raise ValueError('actual lot/identity')
                all_settled.append(dict(fill_quote=f,decision_quote=d,exit_quote=j,actual_side=s,unit_cash_cents=cash,units=units,decision_ms=dt,fill_ms=ft,exit_ms=mt,order_id=oid))
                if os.getenv('TL_QC_ACTUAL_CAPTURE'):
                    actual_rows[f]=dict(x=np.frombuffer(p,'<f4',1714).copy(),flags=np.frombuffer(p,'<i4',5,1732*4).copy(),legacy=np.frombuffer(p,'<f4',18,1714*4).copy(),pred=np.frombuffer(p,'<f8',2,1732*4+20).copy(),context=np.frombuffer(p,'<f4',32,1732*4+20+16+64).copy(),source_frame=np.frombuffer(p,'<f4',16,1732*4+20+16).copy(),source_basis=np.frombuffer(p,'<f4',480,1732*4+20+16+64+128).copy(),side=s,exitq=j,cash=cash)
            del p # raw features never enter pending queue
            while pending and pending[0][0]<mt:
                _,ff,ss,cc,ee,hh=heapq.heappop(pending);mature(ff,j,ss,cc,ee,hh)
            if stage!=0:continue
            grade['settlements']+=1;grade['net_cents']+=cash;age=mt-ft
            grade['all_exit_under_10s']+=age<10000;grade['all_exit_over_30s']+=age>30000;grade['all_exit_within_window']+=10000<=age<=30000
            category='initial' if last_exit<0 else 'same_exit_quote' if f==last_exit else 'next_after_exit' if f==last_exit+1 else 'later'
            if f<last_exit:raise RuntimeError('single-slot chronology')
            last_exit=j
            if mt>ft+30000:mature(f,j,s,cash,j,category)
            else:heapq.heappush(pending,(ft+30000,f,s,cash,j,category))
            peak_pending=max(peak_pending,len(pending))
            if peak_pending>1200:raise RuntimeError('pending capacity')
    if last!=a.n-1:raise RuntimeError(('incomplete replay',last,a.n))
    grade['unmatured_boundary']=len(pending);pending.clear()
    result=dict(handoff={k:dict(v) for k,v in handoff.items()},case_grades=cases,cohorts={name:dict(by_side[k]) for k,name in [(0,'BUY'),(1,'SELL'),(-1,'TIE')]},frozen_actual_intersection={name:dict(matched[k]) for k,name in [(0,'BUY'),(1,'SELL'),(-1,'TIE')]},new_matured_anchors=new,status='frozen_grade',grade=dict(grade),packets=dict(packets),broad_head_counts=[0]*15,r99_head_counts=[[[0]*7 for _ in range(2)] for _ in range(2)],r99_tree_counts=[[0,0],[0,0]],hft07_native_rows=[0]*4,hft09_native_rows=[0]*2,hft_winner_trades=[0]*2,actual_only=True,retained_raw_rows=0,peak_pending=peak_pending,last_received_quote=last)
    result['actual_settlements']=all_settled
    if os.getenv('TL_QC_ACTUAL_CAPTURE'):
        rows=[(f,v) for f,v in actual_rows.items() if 'label' in v]
        np.savez_compressed(a.receipt.with_suffix('.actual.npz'), fill=np.array([f for f,v in rows]), **{k:np.array([v[k] for f,v in rows]) for k in ('x','flags','legacy','pred','context','source_frame','source_basis','side','exitq','cash','label')})
    a.receipt.write_text(json.dumps(result,indent=2)+'\n');print('NATIVE_TEACHER',json.dumps(result),flush=True)
if __name__=='__main__':main()
