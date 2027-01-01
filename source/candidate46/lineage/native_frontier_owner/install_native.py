from pathlib import Path
import sys,shutil
s=Path(sys.argv[1]);h=Path(__file__).resolve().parent
shutil.copy2(h/'ring.hpp',s/'frontier_ring.hpp')
def edit(name,subs):
 p=s/name;x=p.read_text()
 for a,b in subs:
  if x.count(a)!=1:raise ValueError((name,a,x.count(a)))
  x=x.replace(a,b)
 if p.is_symlink():p.unlink()
 p.write_text(x)
edit('v17_regime_received.hpp',[
 ('#include <deque>','#include "frontier_ring.hpp"'),
 ('array<deque<Extreme>,4> extremes;','array<tl_frontier::Ring<Extreme>,4> extremes;'),
 ('auto it=lower_bound(e.begin(),e.end(),l,[](const Extreme&a,int b){return a.index<b;});\n  if(it==e.end())throw logic_error("V17 shared extreme frontier");\n  return *it;',
 'size_t lo=0,hi=e.size();while(lo<hi){size_t m=lo+(hi-lo)/2;if(e[m].index<l)lo=m+1;else hi=m;}\n  if(lo==e.size())throw logic_error("V17 shared extreme frontier");\n  return e[lo];')
])
edit('rolling_market.hpp',[
 ('#include <deque>','#include <deque>\n#include "frontier_ring.hpp"'),
 ('std::deque<B> bins;','tl_frontier::Ring<B> bins;'),
 ('std::deque<Witness> q;','tl_frontier::Ring<Witness> q;'),
 ('std::deque<B>q;','tl_frontier::Ring<B>q;')
])
