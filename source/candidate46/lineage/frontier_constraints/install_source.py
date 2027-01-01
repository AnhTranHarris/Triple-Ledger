from pathlib import Path
import shutil,sys
s=Path(sys.argv[1]);h=Path(__file__).resolve().parent
shutil.copy2(h/'dominance.hpp',s/'constraint_dominance.hpp')
def edit(name,f):
 p=s/name;x=p.read_text();y=f(x)
 assert x!=y,name
 if p.is_symlink():p.unlink()
 p.write_text(y)
def one(x,a,b):
 assert x.count(a)==1,(a,x.count(a))
 return x.replace(a,b)
def v13(x):
 x=one(x,'#include <deque>','#include <deque>\n#include "constraint_dominance.hpp"')
 a=x.index('struct W {');b=x.index('constexpr int F13',a)
 x=x[:a]+'struct W {int n,lo=0,hi=0;W(int n):n(n){}};\n'+x[b:]
 x=one(x,'array<W,4>w{W(8),W(32),W(128),W(512)};', 'array<W,4>w{W(8),W(32),W(128),W(512)};ConstraintDominance<int,false,4> lows;ConstraintDominance<int,true,4> highs;')
 x=one(x,'for(auto &v:w){v.lo.clear();v.hi.clear();}','lows.clear();highs.clear();')
 x=one(x,'for(auto&v:w)v.add(q,i,oldest);','lows.append(i,[&](int k){return q[k].a;});highs.append(i,[&](int k){return q[k].b;});lows.retire(oldest);highs.retire(oldest);for(int k=0;k<4;++k){int l=max(oldest,i-w[k].n);w[k].lo=lows.read(k,l);w[k].hi=highs.read(k,l);}')
 return x.replace('.lo.front()','.lo').replace('.hi.front()','.hi')
def v11(x):
 x=one(x,'#pragma once','#pragma once\n#include "constraint_dominance.hpp"')
 a=x.index('struct Window{');b=x.index('void emitfeat',a)
 x=x[:a]+'''struct Window{int64_t ms;int l=0,lo=0,hi=0;double tv=0;Window(int64_t t):ms(t){}
 void add(const EventView&q,int i,double change){tv+=change;while(l<i&&q[l].t<q[i].t-ms){tv-=abs(double(q[l+1].b)+q[l+1].a-q[l].b-q[l].a);l++;}}
};
'''+x[b:]
 x=one(x,'array<Window,4>w{Window(2000),Window(10000),Window(30000),Window(120000)};', 'array<Window,4>w{Window(2000),Window(10000),Window(30000),Window(120000)};ConstraintDominance<int,false,4> lows;ConstraintDominance<int,true,4> highs;')
 x=one(x,'q.clear();w={Window(2000),Window(10000),Window(30000),Window(120000)};', 'q.clear();lows.clear();highs.clear();w={Window(2000),Window(10000),Window(30000),Window(120000)};')
 x=one(x,'for(auto&v:w)v.add(q,i);','double change=i?abs(double(q[i].b)+q[i].a-q[i-1].b-q[i-1].a):0.;for(auto&v:w)v.add(q,i,change);lows.append(i,[&](int k){return q[k].a;});highs.append(i,[&](int k){return q[k].b;});lows.retire(w[3].l);highs.retire(w[3].l);for(int k=0;k<4;++k){w[k].lo=lows.read(k,w[k].l);w[k].hi=highs.read(k,w[k].l);}')
 return x.replace('.lo.front()','.lo').replace('.hi.front()','.hi')
edit('v13_received.hpp',v13);edit('v11_event_clock.hpp',v11)
def ordinals(x):
 x=one(x,'#include <deque>','#include <deque>\n#include "frontier_ring.hpp"')
 x=one(x,'std::deque<int> ids','tl_frontier::Ring<int> ids')
 return one(x,'return ids.at(k-first);','if(!valid(k))throw std::out_of_range("expired ordinal");return ids[k-first];')
edit('native_retention.hpp',ordinals)
# Record lifetimes remain unchanged; storage is recycled, not tracked by old identities.
edit('v17_received.hpp',lambda x:one(one(x,'map<int,Record> rows;set<int> pending;','tl_reuse::Map<int,Record> rows;tl_reuse::Set<int> pending;'),'#include "source_records.hpp"','#include "source_records.hpp"\n#include "tl_reuse.hpp"'))
edit('v21_received.hpp',lambda x:one(x,'map<int,int>record_by_prior,record_by_origin;','tl_reuse::Map<int,int>record_by_prior,record_by_origin;'))
