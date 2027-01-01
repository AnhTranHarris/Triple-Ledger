"""External matured-event consumer; bounded verification, no trade archive.

Use iter_packets() with a specialist-specific learner later. This command only
validates the exact mature stream and emits counts/digests, not fitted weights.
The runtime has no access to this process or its outputs.
"""
import argparse, collections, hashlib, json, struct, sys
from pathlib import Path
MAGIC=0x544c4d4154555245
HEADER=struct.Struct('<15q')
# Exact field layouts in sink.hpp/install_source.py and production_owner/virtual.hpp.
SCHEMA={
 0:('actual_settlement',7060),
 1:('profit_and_loss_independent_buy_sell',7052),
 17:('V17_regime',10976),
 18:('V18_path',5536),
 19:('V19_executable',7444),
 20:('V20_passage',6132),
 21:('V21_renewal',5456),
}
def read_exact(f,n,optional=False):
    a=bytearray()
    while len(a)<n:
        b=f.read(n-len(a))
        if not b:
            if optional and not a:return None
            raise EOFError('truncated mature stream')
        a.extend(b)
    return bytes(a)
def iter_packets(f):
    while True:
        raw=read_exact(f,HEADER.size,True)
        if raw is None:return
        h=HEADER.unpack(raw)
        magic,ver,stage,phase,origin,d,fill,k,bank,j,dt,ft,mt,pop,n=h
        if magic!=MAGIC or ver!=1 or stage not in SCHEMA or n!=SCHEMA[stage][1]:raise ValueError(f'unknown packet schema {h}')
        if phase not in ((0,1) if stage==17 else (0,)):raise ValueError(f'invalid phase {h}')
        if not (0<=d<fill<=j and dt<=ft<=mt and 1<=bank<=12):raise ValueError(f'causal frontier {h}')
        if stage==1 and mt<=ft+30000:raise ValueError('unmatured virtual target')
        if stage>=17 and phase==0 and mt<ft+32000:raise ValueError(f'unmatured specialist target {h}')
        if stage==17 and phase==1 and mt<=dt+125000:raise ValueError('unmatured V17 branch')
        yield h,read_exact(f,n),raw
def consume(f,teacher=None):
    by=collections.Counter();side=collections.Counter();hsh={};recent=collections.deque();ids=set();peak=0;last_j=-1;last_t=-1;families=set();cash=0;source_actual=0;broad_actual=0;valid_virtual=0;robust=collections.Counter();robust_hash=hashlib.sha256()
    for h,p,raw in iter_packets(f):
        _,_,stage,phase,origin,d,fill,k,bank,j,dt,ft,mt,pop,n=h
        if j<last_j or mt<last_t:raise ValueError(f'nonchronological delivery {h}, after {(last_j,last_t)}')
        last_j=j;last_t=mt;families.add(bank)
        while recent and recent[0][0]<mt-130000:
            _,old=recent.popleft();ids.remove(old)
        key=(stage,phase,origin,d,fill,k)
        if key in ids:raise ValueError(f'duplicate matured identity {key}')
        ids.add(key);recent.append((mt,key));peak=max(peak,len(ids))
        if peak>30000:raise ValueError('external training verification envelope exceeded')
        label=f'{stage}:{phase}';by[label]+=1
        digest=hsh.setdefault(label,hashlib.sha256());digest.update(raw);digest.update(p)
        if stage==0:
            flags=struct.unpack_from('<5i',p,1714*4+18*4)
            oid,actual_side,units,cents=struct.unpack_from('<4q',p,len(p)-32)
            if oid!=origin or actual_side!=k or k not in (0,1) or units<=0 or flags[0] not in (0,1) or flags[1] not in (0,1):raise ValueError('actual identity/feature mask')
            if not (flags[0] or flags[1]):raise ValueError('actual has no causal feature source')
            side[str(k)]+=1;cash+=cents*units;source_actual+=flags[1];broad_actual+=flags[0]
        elif stage==1:
            # Independently recompute the four directional labels per teacher
            # from the executable extrema; no selecting a direction "after".
            ep0,ep1,lp0,lp1,el0,el1,ml0,ml1=struct.unpack_from('<8d',p,len(p)-96)
            profit,loss=struct.unpack_from('<4i',p,len(p)-32),struct.unpack_from('<4i',p,len(p)-16)
            if profit!=(int(ep0>=1.5),int(lp0>=1.5),int(ep1>=1.5),int(lp1>=1.5)):raise ValueError('profit target mismatch')
            if loss!=(int(el0<-3),int(ml0<-3 and lp0<1.5),int(el1<-3),int(ml1<-3 and lp1<1.5)):raise ValueError('loss target mismatch')
            valid_virtual+=1
            if teacher is not None:
                mask,z=teacher.query(d,fill,j)
                robust[str(mask)]+=1
                robust_hash.update(struct.pack('<3q4d',d,fill,mask,*z))
    return {'status':'causal_stream_verified_not_fitted','counts':dict(by),'stage_names':{str(k):v[0] for k,v in SCHEMA.items()},'sha256':{k:v.hexdigest() for k,v in hsh.items()},'last_received_quote':last_j,'model_families':sorted(families),'actual_settled_buy_sell':dict(side),'actual_cash_cents':cash,'actual_with_source_frame':source_actual,'actual_with_broad_frame':broad_actual,'independent_profit_teacher_packets':valid_virtual,'independent_loss_teacher_packets':valid_virtual,'peak_external_duplicate_identity_window':peak,'retained_training_rows':0,'model_fitting':False,'strict_latency_teacher_mask_counts':dict(robust),'strict_latency_teacher_sha256':robust_hash.hexdigest() if teacher is not None else None,'strict_latency_teacher':teacher.stats() if teacher is not None else None}
def main():
    p=argparse.ArgumentParser();p.add_argument('--fifo',type=Path,required=True);p.add_argument('--receipt',type=Path,required=True);p.add_argument('--tape',type=Path);p.add_argument('--offset',type=int);p.add_argument('--n',type=int);a=p.parse_args()
    if not a.fifo.is_fifo():raise ValueError('mature evidence requires FIFO, not archival file')
    teacher=None
    if a.tape:
        from teacher import Teacher
        teacher=Teacher(a.tape,a.offset,a.n)
    try:
        with a.fifo.open('rb',buffering=65536) as f:r=consume(f,teacher)
    finally:
        if teacher is not None:teacher.close()
    a.receipt.write_text(json.dumps(r,indent=2)+'\n')
    print('MATURE_EXTERNAL',json.dumps(r),flush=True)
if __name__=='__main__':main()
