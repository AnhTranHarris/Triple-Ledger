"""Construct the native cooperative sequence/transition owner from pinned lineage."""
from pathlib import Path
import sys,hashlib
s=Path(sys.argv[1]).resolve();d=Path(__file__).resolve().parent
def replace(text,a,b):
    if text.count(a)!=1:raise RuntimeError('source path anchor '+a[:100])
    return text.replace(a,b)
def write(p,text):
    if p.is_symlink():p.unlink()
    p.write_text(text)
p=s/'original_v5/sequence.cpp'
source=p.read_bytes()
assert hashlib.sha256(source).hexdigest()==(d/'sequence_source.sha256').read_text().strip()
code=source.decode();a=code.index('void feat(');b=code.index('\nint main(',a)
feat=code[a:b].replace('void feat(const vector<Q>& q','template<class Q> inline void feat(const Q* q')
feat=feat.replace('if(j!=F)','if(j!=35)')
header=(d/'sequence_owner.hpp').read_text().replace('// PINNED_FEATURE_BODY',feat)
write(s/'sequence_owner.hpp',header)
write(s/'range_path.hpp',(d/'range_path.hpp').read_text())
p=s/'aovl_native.hpp';x=p.read_text()
x=replace(x,'#include "maturity_packet.hpp"','#include "maturity_packet.hpp"\n#include "sequence_owner.hpp"')
x=replace(x,'uint64_t maturity_full=0,','tl_sequence::Owner source_sequence;uint64_t maturity_full=0,')
x=replace(x,'profiling.report();','profiling.report();source_sequence.report();')
x=replace(x,'aovl5_sequence_received(q,d+1,seq.data())','source_sequence.sequence(q,d,seq.data())')
x=replace(x,'aovl5_transition_trigger(q,d,j,k,x.data())','source_sequence.trigger(q,d,j,k,x.data())')
x=replace(x,'transition(v.data()+342,q[d].t,q[j].t,x.data(),k,t.score.data())','source_sequence.score(transition,d,j,q[d].t,q[j].t,v.data()+342,x.data(),k,t.score.data())')
for name in ('a15','a30'):
    x=replace(x,f'aovl5_transition_path(q,j+1,t.fill,t.path.{name}.data())',f'source_sequence.path(q,j,t.fill,t.path.{name}.data())')
x=replace(x,'z=tl_chrono::scan(q,j+1,f,(const float*)nullptr,false).v4;++maturity_partial;','source_sequence.path(q,j,f,z.data());++maturity_partial;')
x=replace(x,'auto packet=tl_chrono::scan(q,j+1,f,exec?x:nullptr,true,actual_v1);++maturity_full;','auto packet=tl_chrono::scan(q,j+1,f,exec?x:nullptr,true,actual_v1);source_sequence.publish_path(j,f,packet.v4);++maturity_full;')
# One independent trigger evaluation while leaving the original meaning of
# merged clock/event probes unchanged (including both flags on the same quote).
x=replace(x,'int64_t z=q[j].t/30000;int m=q[j].b+q[j].a;if(z!=bucket){add_probe(1);bucket=z;}if(q[j].t-last_event>=15000&&(last_event<0||std::abs(m-event_mid)>=200)){add_probe(2);last_event=q[j].t;event_mid=m;}','if(evbucket!=bucket){add_probe(1);bucket=evbucket;}if(q[j].t-last_event>=15000&&(last_event<0||std::abs(evmid-event_mid)>=200)){add_probe(2);last_event=q[j].t;event_mid=evmid;}')
write(p,x)
p=s/'engine_aovl.cpp';x=p.read_text()
# The source owner does not simulate rejected orders. A rejected candidate
# remains represented by the unchanged offer identity and coverage counters.
x=replace(x,'if(i!=route31_pick){row(i)[0]=6;continue;}','if(i!=route31_pick){if(!operational_source)row(i)[0]=6;else ++source_rejected_rows_avoided;continue;}')
x=replace(x,'size_t source_order_peak=0;','size_t source_order_peak=0;uint64_t source_rejected_rows_avoided=0;')
# A source projection is an already owned real trade identity. No source
# receipt row is consumed in operational mode; the real ledgers own it.
x=replace(x,'auto*z=row(owner_local_id);z[1]=j;z[4]=now;z[5]=x.unit_cash;diag[1]++;','if(!operational_source){auto*z=row(owner_local_id);z[1]=j;z[4]=now;z[5]=x.unit_cash;}diag[1]++;')
x=replace(x,'auto*z=row(owner_local_id);z[0]=1;z[11]=x.side?q[j].b:q[j].a;z[12]=j-1;z[13]=1;z[16]=x.units;','if(!operational_source){auto*z=row(owner_local_id);z[0]=1;z[11]=x.side?q[j].b:q[j].a;z[12]=j-1;z[13]=1;z[16]=x.units;}')
x=replace(x,'if(operational_source)retire_source_orders();','if(operational_source&&!source_order_rows.empty())throw std::logic_error("unexpected operational source receipt allocation");')
x=replace(x,'case 6:return r.native_dynamic_sides.capacity()+r.native_empty_offsets.capacity()*sizeof(int);default:return -1;','case 6:return r.native_dynamic_sides.capacity()+r.native_empty_offsets.capacity()*sizeof(int);case 7:return r.source_rejected_rows_avoided;default:return -1;')
write(p,x)
