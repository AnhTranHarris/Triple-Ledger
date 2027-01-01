"""Install only in a fresh isolated full-pretraining source stage."""
from pathlib import Path
import shutil,sys
root=Path(sys.argv[1]).absolute();here=Path(__file__).resolve().parent
def put(p,s):
 if p.is_symlink():p.unlink()
 p.write_text(s)
def patch(p,anchor,call):
 s=p.read_text()
 if s.count(anchor)!=1:raise RuntimeError((p,anchor,s.count(anchor)))
 put(p,s.replace(anchor,anchor+'\n#ifdef TL_MATURE_STREAM\n'+call+'\n#endif\n'))
def call(stage,phase,origin='r.d',kind='0',fields=''):
 times='r.dt,r.t' if stage==17 else 'q[r.d].t,q[r.f].t'
 return f'tl_mature::send({stage},{phase},{origin},r.d,r.f,{kind},r.m,j,{times},q[j].t,r.pop,{fields});'
dst=root/'mature_sink.hpp'
if dst.is_symlink():dst.unlink()
shutil.copy2(here/'sink.hpp',dst)
for k in range(17,22):
 p=root/f'v{k}_received.hpp';s=p.read_text()
 if not s.startswith('#pragma once\n'):raise RuntimeError(p)
 put(p,s.replace('#pragma once\n','#pragma once\n#ifdef TL_MATURE_STREAM\n#include "mature_sink.hpp"\n#endif\n',1))
p=root/'v17_received.hpp'
patch(p,'if(!teach(r.m,d,0,r.y.data(),r.tg.data()))throw logic_error("V17 label");',call(17,0,fields='r.x,r.p,r.o,r.y,r.tg,r.mask'))
patch(p,'if(!teach(r.m,r.d,1,r.y.data(),r.tg.data()))throw logic_error("V17 branch");',call(17,1,fields='r.x,r.p,r.o,r.y,r.tg,r.mask'))
p=root/'v18_received.hpp'
patch(p,'if(!teach(r.d,r.g.data()))throw logic_error("V18 teach");',call(18,0,fields='r.x,r.p,r.o,r.y,r.g,r.mask'))
for k in range(19,22):
 p=root/f'v{k}_received.hpp'
 # There is one genuine final maturity, no event when merely offering.
 patch(p,'r.mature=j;',call(k,0,'r.origin','r.k','r.x,r.p,r.offer,r.admit,r.priority,r.y,r.mask,r.eligible'))
print('V17 independent teacher+counterfactual, V18–V21 native maturity transport installed')
