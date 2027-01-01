"""Terminal-teacher agendas belong to the explicit research stream only.
Preserve every live policy and the V17 early evidence consumed by V18–V21."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def edit(name,pairs):
 p=root/name;s=p.read_text()
 for a,b in pairs:
  if s.count(a)!=1:raise RuntimeError((name,a,s.count(a)))
  s=s.replace(a,b)
 if p.is_symlink():p.unlink()
 p.write_text(s)
edit("v16_received.hpp",[
 ("  for(int d:labels.ready(q[j].t))", "#ifdef TL_MATURE_STREAM\n  for(int d:labels.ready(q[j].t))"),
 ("  if(qmonth.size()<2)return;", "#endif\n  if(qmonth.size()<2)return;"),
 ("labels.add(r.t+32000,r.d);finals.add(max(r.t+32000,r.dt+125001),r.d);rows.emplace(r.d,std::move(r));inputs.push_back(j-1);pending.insert(j-1);", """
#ifdef TL_MATURE_STREAM
 labels.add(r.t+32000,r.d);finals.add(max(r.t+32000,r.dt+125001),r.d);pending.insert(j-1);
#endif
 rows.emplace(r.d,std::move(r));inputs.push_back(j-1);"""),
])
edit("v17_received.hpp",[
 ("labels.add(r.t+32000,r.d);finals.add(max(r.t+32000,r.dt+125001),r.d);issued=&r;inputs.push_back(j-1);peak_rows=max(peak_rows,rows.size());pending.insert(j-1);", """labels.add(r.t+32000,r.d);
#ifdef TL_MATURE_STREAM
 finals.add(max(r.t+32000,r.dt+125001),r.d);pending.insert(j-1);
#endif
 issued=&r;inputs.push_back(j-1);peak_rows=max(peak_rows,rows.size());"""),
 ('r.teacher=j;if(!teach(r.m,d,0,r.y.data(),r.tg.data()))throw logic_error("V17 label");}}','''r.teacher=j;
#ifdef TL_MATURE_STREAM
 if(!teach(r.m,d,0,r.y.data(),r.tg.data()))throw logic_error("V17 label");
#endif
 }}'''),
 (" for(int d:finals.ready(q[j].t))", "#ifdef TL_MATURE_STREAM\n for(int d:finals.ready(q[j].t))"),
 ('else throw logic_error("source agenda final frontier");}}','else throw logic_error("source agenda final frontier");}\n#endif\n }'),
])
print("Separate terminal teacher agendas from operational policy receipt")
