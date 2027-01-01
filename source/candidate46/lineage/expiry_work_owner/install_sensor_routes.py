from pathlib import Path
import sys
b=Path(sys.argv[1])
def change(p,f):
 x=p.read_text();y=f(x);assert x!=y,p;p.write_text(y)
def one(x,a,b):
 assert x.count(a)==1,(a,x.count(a));return x.replace(a,b)
def sensor(x):
 x=one(x,'std::array<int64_t,BroadSamplingPlan::N> sample{};','std::array<int64_t,BroadSamplingPlan::N> sample{},next_change{};')
 x=one(x,'sample.fill(-1);adjacent=-1;','sample.fill(-1);next_change.fill(-1);adjacent=-1;')
 a='''  if(bracket(q,d,target,old)){++bracket_reuses;}
  else if(bracket(q,d,target,adjacent)){sample[k]=adjacent;++adjacent_reuses;}
  else{sample[k]=predecessor(q,d,target);++sample_builds;}
  adjacent=sample[k];sampled[k]=true;'''
 b='''  // Frontiers and target times are monotone. An as-of sample with a
  // known next arrival remains exact until that timestamp. A sample at the
  // previous frontier has no known successor and is revalidated.
  if(old>=0&&target<next_change[k]){++bracket_reuses;}
  else if(bracket(q,d,target,old)){++bracket_reuses;}
  else if(bracket(q,d,target,adjacent)){sample[k]=adjacent;++adjacent_reuses;}
  else{sample[k]=predecessor(q,d,target);++sample_builds;}
  auto s=sample[k];next_change[k]=s<d?q[s+1].t:-1;
  adjacent=s;sampled[k]=true;'''
 x=one(x,a,b)
 x=one(x,'else{sample[k]=predecessor(q,d,target);++sample_builds;}','else if(old>=0&&old<d&&bracket(q,d,target,old+1)){sample[k]=old+1;++step_reuses;}\n  else{sample[k]=predecessor(q,d,target);++sample_builds;}')
 x=one(x,'backward_queries=0;','backward_queries=0, step_reuses=0;')
 x=one(x,'if(k==19)return owner.backward_queries;return 0;','if(k==19)return owner.backward_queries;if(k==20)return owner.step_reuses;return 0;')
 # Return direct local indexes for already prepared packets, no function-level
 # readiness/branch dispatch for each field; lazy path retained for direct calls.
 return x
def routes(x):
 a='static Cell& cell(State&s,int level,int code,Tx*u){if(code<0||code>=263)throw runtime_error("route context");auto&c=s.book[level][code];if(u)u->save(c);return c;}'
 b=a+'''
 // Reading an unseen context is a zero-evidence query, not an admission.
 // Do not materialize a heap node (or a transaction snapshot) for it.
 static Cell& read_cell(State&s,int level,int code,Tx*u){
  if(code<0||code>=263)throw runtime_error("route context");
  auto&book=s.book[level];auto i=book.find(code);
  if(i!=book.end()){if(u)u->save(i->second);return i->second;}
  static thread_local Cell zero;
  zero.last=-1;zero.v.fill(0);return zero;
 }'''
 x=one(x,a,b)
 import re
 x,n=re.subn(r'auto&c=cell\(([^;]+)\);c\.age\(',r'auto&c=read_cell(\1);c.age(',x)
 assert n==4,n
 return x
def timecells(x):
 a='''  double e=last<0?1:std::exp(-double(t-last)/tau);for(auto&x:v)x*=e;last=t;'''
 b='''  // Empty context has exactly zero sufficient statistics. Only the
  // chronology advances; there is no exponentiation or bucket traversal.
  if(first==bins.size()){last=t;v.fill(0);if(!preview_depth){bins.clear();first=0;}return;}
  double e=last<0||last==t?1:std::exp(-double(t-last)/tau);for(auto&x:v)x*=e;last=t;'''
 return one(x,a,b)
change(b/'lineage/shared_sensor_owner/sensors.cpp',sensor)
change(b/'lineage/finite_policy_owner/routes.cpp',routes)
change(b/'lineage/finite_policy_owner/time_cells.hpp',timecells)
