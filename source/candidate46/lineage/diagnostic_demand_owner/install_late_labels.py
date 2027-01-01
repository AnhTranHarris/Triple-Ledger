"""Separate terminal V19–V21 supervised labels from operational inference.

V20 passage learner remains unconditional; actual V21 observed_basis and
observed_target remain unconditional. V19/V20 current policy frames go
directly to the next stage and retire on acknowledged delivery.
"""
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
edit("v19_received.hpp",[
 ("pending.insert(id);}", "\n#ifdef TL_MATURE_STREAM\n pending.insert(id);\n#endif\n }"),
 ("settle(q,j,evidence);}", "\n#ifdef TL_MATURE_STREAM\n settle(q,j,evidence);\n#endif\n }"),
 (" const Record& source_frame(size_t k)const", """ void release_through(size_t end){
#ifndef TL_MATURE_STREAM
 if(end!=rows.size())throw logic_error("V19 undelivered source frame");while(!rows.empty())rows.pop_front();
#endif
 }
 const Record& source_frame(size_t k)const"""),
])
edit("v20_received.hpp",[
 ("h[k].learn(c,f,y,duration,now.t,anchor);auto&r=rows[record];r.y[5+2*k]=y;r.y[6+2*k]=duration;", """h[k].learn(c,f,y,duration,now.t,anchor);
#ifdef TL_MATURE_STREAM
 auto&r=rows[record];r.y[5+2*k]=y;r.y[6+2*k]=duration;
#endif
 """),
 ("++processed;}\n if(first<rows.size())", "++processed;}\n prior.release_through(processed);\n if(first<rows.size())"),
 (" while(settled<prior.count(true))", "#ifdef TL_MATURE_STREAM\n while(settled<prior.count(true))"),
 ("r.mature=j;own.push_back(k);}}", "r.mature=j;own.push_back(k);}\n#endif\n }"),
 (" const Record& source_frame(size_t k)const", """ void release_through(size_t end){
#ifndef TL_MATURE_STREAM
 if(end!=rows.size())throw logic_error("V20 undelivered source frame");while(!rows.empty())rows.pop_front();
#endif
 }
 const Record& source_frame(size_t k)const"""),
])
edit("v21_received.hpp",[
 ("const hgaovl20::Connection&prior", "hgaovl20::Connection&prior"),
 ("r.prior_id=index;record_by_prior[index]=id;if(r.k==0)", """r.prior_id=index;
#ifdef TL_MATURE_STREAM
 record_by_prior[index]=id;
#endif
 if(r.k==0)"""),
 ("record_by_origin[r.origin]=id;}\n if(first<rows.size())", "record_by_origin[r.origin]=id;}\n prior.release_through(processed);\n if(first<rows.size())"),
 ("clock.add(q[j],monthq.empty()?nullptr:&monthq.back());while(settled<prior.count(true))", "clock.add(q[j],monthq.empty()?nullptr:&monthq.back());\n#ifdef TL_MATURE_STREAM\n while(settled<prior.count(true))"),
 ("r.mature=j;own.push_back(it->second);}}", "r.mature=j;own.push_back(it->second);}\n#endif\n }"),
])
print("Separate V19–V21 terminal labels; V19/V20 current frames acknowledged before release")
