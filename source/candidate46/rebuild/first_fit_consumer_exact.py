"""Actual-anchored native-bank retargeting. No new prediction model or raw archive."""
import argparse,collections,ctypes as C,heapq,json,struct
from pathlib import Path
import numpy as np
from consume import HEADER,MAGIC,SCHEMA,read_exact
QT=np.dtype([('t','<i8'),('b','<i4'),('a','<i4')])
WIDTHS=(228,324,180,192,72,64,60,370,84,140)
P=C.c_void_p;I=C.c_int
class Ridge:
    """Fixed-size sufficient statistics; prior is the inherited native coefficient matrix."""
    def __init__(self,prior,reg=80):
        self.prior=np.ascontiguousarray(prior,'f4');d,k=self.prior.shape
        self.xx=np.zeros((d,d),'f8');self.xy=np.zeros((d,k),'f8');self.n=0;self.reg=reg
    def add(self,x,y,w=1.):
        x=np.asarray(x,'f4').reshape(-1,self.prior.shape[0]);y=np.asarray(y,'f4').reshape(-1,self.prior.shape[1])
        if not len(x):return
        if np.isscalar(w):
            if w!=1:x=x*np.float32(w**.5);y=y*np.float32(w**.5)
        else:
            w=np.sqrt(np.asarray(w,'f4')).reshape(-1,1);x=x*w;y=y*w
        self.xx+=x.T@x;self.xy+=x.T@y;self.n+=len(x)
    def solve(self):
        if self.n==0:return self.prior.copy()
        M=self.xx.copy();M.flat[::len(M)+1]+=self.reg
        # Preserve native prior as regularizer; learn all outputs, not one
        # directional overlay. No replay-dependent setting sweep.
        z=np.linalg.solve(M,self.xy+self.reg*self.prior).astype('f4')
        if not np.isfinite(z).all():raise ValueError('native fit nonfinite')
        return z
class Entry:
    def __init__(self,path):
        b=path.read_bytes();off=4;assert struct.unpack_from('<i',b)[0]==15
        self.head=[]
        for w in WIDTHS+(324,)*5:
            assert struct.unpack_from('<i',b,off)[0]==w;off+=4
            o=np.frombuffer(b,'<f4',16*(w+1),off).reshape(16,w+1).T
            self.head.append(Ridge(o,100));off+=16*(w+1)*4
        assert off==len(b)
        self.support=np.zeros(15,'i8')
    def add(self,x,flags,y,w):
        # training_frame=f before model.predict mutates the coordinates.
        # Exactly the inherited runtime transform ONCE.
        # Native CooperativeHead stores its intercept FIRST; the prior and design must agree.
        z=x/(1+np.abs(x));off=0
        for k,n in enumerate(WIDTHS):
            self.head[k].add(np.r_[np.float32(1),z[off:off+n]],y,w);off+=n;self.support[k]+=1
        mask,primary=flags[2:4];g=0 if primary else 1 if mask&3 else 2 if mask&252 else 3 if mask&(4095<<8) else 4
        self.head[10+g].add(np.r_[np.float32(1),z[228:552]],y,w);self.support[10+g]+=1
    def save(self,p):
        with p.open('wb') as f:
            f.write(struct.pack('<i',15))
            for h in self.head:
                f.write(struct.pack('<i',h.prior.shape[0]-1));f.write(h.solve().T.astype('<f4').tobytes())
class Legacy:
    def __init__(self,lib,src):
        self.lib=lib;self.src=src
        self.fit=lib.tl_heritage_fit;self.fit.argtypes=[P,P]
        self.leaves=lib.tl_heritage_leaves;self.leaves.argtypes=[I,I,I,P,I]
        lib.tl_heritage_open.argtypes=[C.c_char_p];assert lib.tl_heritage_open(str(src).encode())==1
    def add(self,x,y):
        assert self.fit(x.ctypes.data,y.ctypes.data)==1
    def save(self,out):
        out.mkdir()
        for g in range(3):
            for s in range(2):
                for a in range(2):
                    name=f'r{g+1}_{s}_{("prob","peak")[a]}.txt' if g<2 else f'r3_{s}_{a}_execution.txt'
                    n=self.leaves(g,s,a,None,0);z=np.empty(n,'f8');assert self.leaves(g,s,a,z.ctypes.data,n)==n
                    lines=(self.src/name).read_text().splitlines(keepends=True);k=0
                    for i,line in enumerate(lines):
                        if line.startswith('leaf_value='):
                            w=len(line.partition('=')[2].split());lines[i]='leaf_value='+' '.join(format(v,'.17g') for v in z[k:k+w])+'\n';k+=w
                    assert k==n;(out/name).write_text(''.join(lines))
class Source:
    """Retarget existing R99 matrices in their existing 239/318-coordinate basis.
    Actual outcome heads only receive genuine settled cash, not teacher P/L.
    Reserve/censor columns retain the protected learned occupancy economics."""
    SHAPES=((239,2),(318,4),(239,2),(239,1),(318,4),(239,2),(239,1))
    COLS=[1,2,5,6,8,9,10,12,15,17,22,23,26,27,30,38,40,45,54,72,89,104,121,138]
    def __init__(self,p):
        self.data=bytearray(p.read_bytes());b=self.data;assert struct.unpack_from('<I',b)[0]==0x53524333
        off=4+(158*48+48)*4;self.h={};self.tree={}
        for m in range(2,10):
            off+=(4*161*(5+4*5+3+1)+2*161*9)*4
            for mode in range(2):
                for s in range(2):
                    for k,shape in enumerate(self.SHAPES):
                        n=int(np.prod(shape));w=np.frombuffer(b,'<f4',n,off).reshape(shape)
                        if m==9:
                            # Preserve rightmost state/censor fields of admission
                            # heads: the actual-only teacher cannot observe them.
                            self.h[mode,s,k]=(off,shape,Ridge(w[:,:2] if k in (1,4) else w,120))
                        off+=n*4
                    nt=struct.unpack_from('<I',b,off)[0];off+=4
                    ts=[]
                    for t in range(nt):
                        ns=struct.unpack_from('<I',b,off)[0];off+=4
                        nodes=np.empty(ns,[('f','<i4'),('l','<i4'),('r','<i4'),('v','<f8')])
                        nodes[:]=np.frombuffer(b,nodes.dtype,ns,off);off+=ns*20
                        if m==9:ts.append((nodes,off,np.zeros(ns+1,'u8')))
                        off+=(ns+1)*8
                    if m==9:self.tree[mode,s]=ts
        assert off==len(b),(off,len(b))
        self.count=np.zeros((2,2,7),'i8');self.tree_count=np.zeros((2,2),'i8')
    def add(self,basis,side,win,peaks,cash,weight):
        for mode in range(2):
            state=int(basis[478+mode])
            if state not in range(7):continue
            for s in range(2):
                z=basis[239*s:239*(s+1)];f=np.zeros(318,'f4');f[:239]=z;f[239+state]=1;f[246+24*(state//3):246+24*(state//3)+24]=z[self.COLS]
                cashpeak=peaks[s]*.01;other=peaks[1-s]*.01
                y=np.array([cashpeak,float(win==s)],'f4')
                for k in (0,1,3,4,6):
                    out=np.array([cashpeak-other,1. if win==s else -1.],'f4') if k==0 else y[:1]*0+float(win==s) if k in (3,6) else y
                    self.h[mode,s,k][2].add(f if k in (1,4) else z,out,weight);self.count[mode,s,k]+=1
                if side==s:
                    for k in (2,5):
                        self.h[mode,s,k][2].add(z,[cash*.01,cash>0]);self.count[mode,s,k]+=1
                # Preserve original tree topology, directly calibrate the
                # terminal leaves on same anchored economic direction target.
                ts=self.tree[mode,s];leaf=[];pred=0.
                for nodes,off,hits in ts:
                    n=0
                    while n>=0 and len(nodes):
                        a=nodes[n];n=int(a['l'] if f[a['f']]<=a['v'] else a['r'])
                    i=-n-1 if len(nodes) else 0
                    v=np.frombuffer(self.data,'<f8',len(hits),off);pred+=v[i];leaf.append((v,i,hits))
                err=np.clip(cashpeak+4*(float(win==s)-.805011)-pred,-20,20)
                for v,i,hits in leaf:
                    hits[i]+=1;v[i]+=.12*err/(len(ts)*np.sqrt(1.+hits[i]/30.))
                self.tree_count[mode,s]+=1
    def save(self,p):
        for _,(off,shape,h) in self.h.items():
            w=np.frombuffer(self.data,'<f4',int(np.prod(shape)),off).reshape(shape);v=h.solve();w[:,:v.shape[1]]=v
        p.write_bytes(self.data)
class Lifecycle:
    """Retrain HFT07 and HFT09's actual native design matrices and all
    action heads. Teacher forecasts are preupdate at each matured case."""
    SHAPES=((4,131,71),(4,156,71,5),(4,156),(4,71,5),(4,156,71,3),(4,71,3,5),(2,120,10),(2,130,18),(2,13,130,6),(2,130,3))
    def __init__(self,p,lib):
        b=p.read_bytes();assert struct.unpack_from('<ii',b)==(0x48465437,9);off=8;self.old=[]
        for s in self.SHAPES:
            n=int(np.prod(s));self.old.append(np.frombuffer(b,'<f4',n,off).reshape(s).copy());off+=4*n
        assert off==len(b)
        a=self.old
        self.t7=[Ridge(v,80) for v in a[0]];self.co7=[Ridge(v.reshape(156,355),120) for v in a[1]];self.ref7=[Ridge(v[:,None],80) for v in a[2]]
        self.ps7=[Ridge(v.reshape(156,213),120) for v in a[4]]
        self.tc9=[Ridge(v,80) for v in a[6]];self.pk9=[Ridge(v,80) for v in a[7]]
        self.ac9=[Ridge(v.transpose(1,0,2).reshape(130,78),100) for v in a[8]];self.tail9=[Ridge(v,80) for v in a[9]]
        self.x7=np.empty((1200,131),'f4');self.y7=np.empty((1200,640),'f4');self.x9=np.empty((1200,120),'f4');self.y9=np.empty((1200,110),'f4');self.groups=np.empty(1200,'i4')
        self.fn=lib.tl_native_path;self.fn.argtypes=[P,I,I,I,P,P,P,P,P,I];self.fn.restype=I
        self.tab_n=np.zeros_like(a[3],dtype='f8');self.tab_y=self.tab_n.copy();self.ptab_n=np.zeros_like(a[5],dtype='f8');self.ptab_y=self.ptab_n.copy()
        self.n=0;self.rows7=np.zeros(4,'i8');self.rows9=np.zeros(2,'i8');self.support=np.zeros(2,'i8')
        self.cur7=a[0].copy();self.cur9=a[6].copy();self.cur_co=a[1].copy();self.cur_ps=a[4].copy()
        self.cols=np.array([1+k*14+h for k in range(5) for h in (1,3,4,5,6)])
    def add(self,q,f,r,s):
        n=self.fn(q.ctypes.data,f,r,s,self.x7.ctypes.data,self.y7.ctypes.data,self.x9.ctypes.data,self.y9.ctypes.data,self.groups.ctypes.data,1200)
        if n<0:raise RuntimeError(('native lifecycle geometry',n,f,r,s))
        if not n:return
        self.n+=1;self.support[s]+=1
        for g in range(4):
            u=self.groups[:n]==g
            if not u.any():continue
            X=self.x7[:n][u];Y=self.y7[:n][u];w=1/max(1,len(X)) # one actual trade; no dense-tick bias
            t=np.clip(X@self.cur7[g],0,1);xx=np.column_stack([X,t[:,self.cols]]).astype('f4')
            co=Y[:,71:426].reshape(-1,71,5);ps=Y[:,426:639].reshape(-1,71,3)
            self.t7[g].add(X,Y[:,:71],w);self.co7[g].add(xx,co.reshape(-1,355),w);self.ref7[g].add(xx,Y[:,639:640],w);self.ps7[g].add(xx,ps.reshape(-1,213),w)
            a=np.minimum(4,(np.clip((xx@self.cur_co[g].reshape(156,355)).reshape(-1,71,5)[:,:,1],0,1)*5).astype('i4'))
            b=np.minimum(4,(np.clip((xx@self.cur_ps[g].reshape(156,213)).reshape(-1,71,3),0,1)*5).astype('i4'))
            np.add.at(self.tab_n[g],(np.broadcast_to(np.arange(71),a.shape),a),w);np.add.at(self.tab_y[g],(np.broadcast_to(np.arange(71),a.shape),a),w*Y[:,:71])
            ai=np.broadcast_to(np.arange(71)[None,:,None],b.shape);li=np.broadcast_to(np.arange(3),b.shape)
            np.add.at(self.ptab_n[g],(ai,li,b),w);np.add.at(self.ptab_y[g],(ai,li,b),w*ps)
            self.rows7[g]+=len(X)
        X=self.x9[:n];Y=self.y9[:n];w=1/n
        t=X@self.cur9[s];t[:,[0,7]]=np.clip(t[:,[0,7]],-20,20)/10;t[:,[1,2,3,4,5,6,8,9]]=np.clip(t[:,[1,2,3,4,5,6,8,9]],0,1)
        xx=np.column_stack([X,t]).astype('f4');self.tc9[s].add(X,Y[:,:10],w);self.pk9[s].add(xx,Y[:,10:28],w);self.ac9[s].add(xx,Y[:,28:106],w)
        u=Y[:,109]>0;self.tail9[s].add(xx[u],Y[u,106:109],w);self.rows9[s]+=n
        # One scheduled chronological re-estimation, not an experiment loop.
        # The stacked heads always see predictions prior to the current case.
        if self.n%512==0:
            self.cur7=np.array([v.solve() for v in self.t7]);self.cur9=np.array([v.solve() for v in self.tc9])
            self.cur_co=np.array([v.solve().reshape(156,71,5) for v in self.co7]);self.cur_ps=np.array([v.solve().reshape(156,71,3) for v in self.ps7])
    def save(self,p):
        a=self.old
        vals=[np.array([v.solve() for v in self.t7]),np.array([v.solve().reshape(156,71,5) for v in self.co7]),np.array([v.solve()[:,0] for v in self.ref7]),(self.tab_y+20*a[3])/(self.tab_n+20),np.array([v.solve().reshape(156,71,3) for v in self.ps7]),(self.ptab_y+20*a[5])/(self.ptab_n+20),np.array([v.solve() for v in self.tc9]),np.array([v.solve() for v in self.pk9]),np.array([v.solve().reshape(130,13,6).transpose(1,0,2) for v in self.ac9]),np.array([v.solve() for v in self.tail9])]
        with p.open('wb') as f:
            f.write(struct.pack('<ii',0x48465437,9))
            for v,shape in zip(vals,self.SHAPES):assert v.shape==shape and np.isfinite(v).all();f.write(v.astype('<f4').tobytes())
def main():
    ap=argparse.ArgumentParser()
    for name in ('fifo','receipt','tape','entry','entry-out','lifecycle-out','lifecycle-in','source-in','source-out'):ap.add_argument('--'+name,type=Path,required=name in ('fifo','receipt','tape','entry'))
    for name in ('offset','n'):ap.add_argument('--'+name,type=int,required=True)
    ap.add_argument('--qc',action='store_true');a=ap.parse_args()
    q=np.memmap(a.tape,QT,'r',offset=16*a.offset,shape=(a.n,));assert a.fifo.is_fifo()
    root=Path(__file__).resolve().parent.parent
    lib=C.CDLL(str(Path(__file__).with_name('native_path_fit.so')))
    entry=Entry(a.entry);legacy=Legacy(lib,a.entry.parent/'original_models');source=Source(root/'tl_native_source_routes/compiled_bank.bin');life=Lifecycle(root/'native_lifecycle/hft_9.bin',lib)
    sh=C.CDLL(str(Path(__file__).with_name('shadow_api.so')));fn=sh.tl_winner_case;fn.argtypes=[P,I,I,I,P,P,P,I,P];fn.restype=I
    labels=np.empty(9,'i4');x=np.empty((1200,32),'f4');t=np.empty((1200,4),'i4')
    grade=collections.Counter();packets=collections.Counter();pending=[];last=-1;peak_pending=0
    def mature(f,j,s,p):
        if int(q[j]['t'])-int(q[f]['t'])>120000:grade['censored_expired']+=1;return
        end=int(q[f]['t'])+30000;r=f+1+int(np.searchsorted(q['t'][f+1:j+1],end,side='right'))
        if r>j:raise RuntimeError('teacher before maturity')
        flags=struct.unpack_from('<5i',p,1714*4+18*4);cx=np.frombuffer(p,'<f4',32,1714*4+18*4+5*4+16+64)
        n=fn(q.ctypes.data,r+1,f,r,labels.ctypes.data,x.ctypes.data,t.ctypes.data,1200,cx.ctypes.data)
        if n<0:raise RuntimeError('teacher')
        status,_,_,bp,be,sp,se,winner,direction=map(int,labels);grade[f'teacher_status_{status}']+=1
        if status!=0:return
        _,_,_,cash=struct.unpack_from('<4q',p,len(p)-32);peaks=(bp,sp)
        grade['teacher_covered']+=1
        if direction<0:grade['teacher_ties']+=1;return
        grade['unique_direction']+=1;grade['correct_direction']+=s==direction
        if not a.qc:
            target=np.empty(16,'f4');fill=q[f];qq=q[f+1:r];ts=qq['t'];valid=ts>=fill['t']+10000
            # Distinct BUY, SELL outcome and adversity objectives. Depth is
            # measured only up to their peak; destruction depends on recovery.
            for ss,pk,ep in ((0,bp,be),(1,sp,se)):
                mark=(fill['b']-qq['a']-2 if ss else qq['b']-fill['a']-2).astype('i4')
                low=min(0,int(mark[:ep-f].min()));ii=np.arange(len(mark));ix=np.searchsorted(ts,ts+250);iy=np.searchsorted(ts,ts+1000);m=valid&(ix<len(mark))&(iy<len(mark))&(ii+1<len(mark))
                robust=int(np.minimum(np.minimum(mark[np.minimum(ii+1,len(mark)-1)],mark[np.minimum(ix,len(mark)-1)]),mark[np.minimum(iy,len(mark)-1)])[m].max()) if m.any() else pk
                target[ss*8:ss*8+8]=[np.clip(pk*.01,-20,40),pk>=150,pk>=300,pk>=500,ss==direction,np.clip(-low*.01,0,40),low<-300 and pk<150,np.clip(robust*.01,-20,40)]
            w=1+min(3,abs(bp-sp)/500.)
            if flags[0]:
                raw=np.frombuffer(p,'<f4',1714,0);entry.add(raw,flags,target,w);legacy.add(raw,target);grade['broad_native_entry_rows']+=1
            if flags[1]:
                b=np.frombuffer(p,'<f4',480,1714*4+18*4+5*4+16+64+128);source.add(b,s,direction,peaks,cash,w);grade['r99_actual_anchor_rows']+=1
            if winner>=0:
                life.add(q,f,r,winner);grade['native_hft_winner_paths']+=1;grade['wrong_side_winner_paths']+=s!=winner
        if winner<0:grade['no_positive_winner']+=1;return
        best=peaks[winner];grade['teacher_absolute_cents']+=best;grade['actual_on_teacher_positive_cents']+=cash;grade['positive_unique_winner']+=1;grade['positive_correct_side']+=s==winner
        grade['same_side_possible_cents']+=max(0,peaks[s]);grade['entry_direction_gap_cents']+=best-max(0,peaks[s]);grade['hold_exit_gap_cents']+=max(0,peaks[s])-cash
        exitq=exit_ord[f];age=int(q[exitq]['t'])-int(q[f]['t'])
        grade['joint_exact']+=s==winner and cash>=best and 10000<=age<=30000
        grade['joint_87pct']+=s==winner and 100*cash>=87*best and 10000<=age<=30000
        grade['joint_95pct']+=s==winner and 100*cash>=95*best and 10000<=age<=30000
    exit_ord={}
    with a.fifo.open('rb',buffering=65536) as stream:
        while True:
            h=read_exact(stream,HEADER.size,True)
            if h is None:break
            magic,version,stage,phase,oid,d,f,s,bank,j,dt,ft,mt,pop,n=HEADER.unpack(h)
            if magic!=MAGIC or version!=1 or n!=(9108 if stage==0 else 1 if stage==33 else SCHEMA.get(stage,(None,-1))[1]) or bank!=9 or not 0<=d<f<=j<a.n or j<last or not dt<=ft<=mt:raise ValueError(('packet frontier',stage,n))
            p=read_exact(stream,n);packets[str(stage)]+=1;last=j
            while pending and pending[0][0]<mt:
                _,ff,ss,pp=heapq.heappop(pending);mature(ff,j,ss,pp);exit_ord.pop(ff,None)
            if stage!=0:continue
            k,side,units,cash=struct.unpack_from('<4q',p,len(p)-32)
            if (k,side,units)!=(oid,s,1):raise ValueError('actual lot/identity')
            grade['settlements']+=1;grade['net_cents']+=cash;age=mt-ft
            grade['all_exit_under_10s']+=age<10000;grade['all_exit_over_30s']+=age>30000;grade['all_exit_within_window']+=10000<=age<=30000;exit_ord[f]=j
            if mt>ft+30000:mature(f,j,s,p);exit_ord.pop(f,None)
            else:heapq.heappush(pending,(ft+30000,f,s,p))
            peak_pending=max(peak_pending,len(pending))
            if peak_pending>1200:raise RuntimeError('pending capacity')
            if grade['settlements']%5000==0:print('NATIVE_TRAIN',last,grade['settlements'],grade['broad_native_entry_rows'],grade['r99_actual_anchor_rows'],life.rows7.tolist(),flush=True)
    if last!=a.n-1:raise RuntimeError(('incomplete replay',last,a.n))
    grade['unmatured_boundary']=len(pending);pending.clear();exit_ord.clear()
    if not a.qc:
        entry.save(a.receipt.parent/'native_four.bin');legacy.save(a.receipt.parent/'native_r123');source.save(a.receipt.parent/'native_r99.bin');life.save(a.receipt.parent/'native_hft.bin')
    result=dict(status='frozen_grade' if a.qc else 'native_actual_anchored_teacher_fit',grade=dict(grade),packets=dict(packets),broad_head_counts=entry.support.tolist(),r99_head_counts=source.count.tolist(),r99_tree_counts=source.tree_count.tolist(),hft07_native_rows=life.rows7.tolist(),hft09_native_rows=life.rows9.tolist(),hft_winner_trades=life.support.tolist(),actual_only=True,retained_raw_rows=0,peak_pending=peak_pending,last_received_quote=last)
    a.receipt.write_text(json.dumps(result,indent=2)+'\n');print('NATIVE_TEACHER',json.dumps(result),flush=True)
if __name__=='__main__':main()
