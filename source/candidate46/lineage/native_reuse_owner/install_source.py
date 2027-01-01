"""Apply allocation ownership only to the final, fully inherited source graph."""
from pathlib import Path
import sys,shutil,re
s=Path(sys.argv[1]).resolve()
d=Path(__file__).resolve().parent
shutil.copy2(d/'reuse.hpp',s/'tl_reuse.hpp')
def edit(name, fn):
 p=s/name
 x=p.read_text();y=fn(x)
 if x==y:raise RuntimeError(f'no verified anchor in {name}')
 if p.is_symlink():p.unlink()
 p.write_text(y)
def one(x,a,b):
 if x.count(a)!=1:raise RuntimeError(f'expected one {a!r}, found {x.count(a)}')
 return x.replace(a,b)
def include(x):return one(x,'#pragma once','#pragma once\n#include "tl_reuse.hpp"')
def source_records(x):
 x=include(x)
 x=one(x,'std::deque<T> live;','tl_reuse::Deque<T> live;')
 x=one(x,'std::map<size_t,T> live;','tl_reuse::Map<size_t,T> live;')
 return x
edit('source_records.hpp',source_records)
def basis(x):
 x=include(x)
 x=one(x,'uint64_t basis_reused=0,basis_issued=0;','tl_reuse::A<DecisionBasis> basis_memory;uint64_t basis_reused=0,basis_issued=0;')
 if x.count('std::make_shared<DecisionBasis>()')!=2:raise RuntimeError('basis allocation anchors')
 return x.replace('std::make_shared<DecisionBasis>()','std::allocate_shared<DecisionBasis>(basis_memory)')
edit('aovl_native.hpp',basis)
for v in (12,13,14,15,16,18):
 def records(x):
  x=include(x)
  x,n=re.subn(r'(?<![:\w])map<int,Record>',r'tl_reuse::Map<int,Record>',x)
  if n!=1:raise RuntimeError(f'V{v} record map anchors {n}')
  x,n=re.subn(r'(?<![:\w])set<int>\s*pending',r'tl_reuse::Set<int> pending',x)
  if n!=1:raise RuntimeError(f'V{v} pending set anchors {n}')
  return x
 edit(f'v{v}_received.hpp',records)
print('Reusable source frame/basis/teacher arena installed')
# These handoffs only request the latest or immediately preceding ordinal.
# Keep the map fallback for the case when a new decision was already inserted.
for v in (12,13,14,15):
 def current(x):
  if v==12:
   a='auto it=records.find(d);if(it==records.end()||it->second.fill!=j)return false;out[0]=it->second.final[8];out[1]=it->second.final[19];'
   b='if(records.empty()||records.rbegin()->first<d)return false;auto it=records.rbegin()->first==d?std::prev(records.end()):records.find(d);if(it==records.end()||it->second.fill!=j)return false;out[0]=it->second.final[8];out[1]=it->second.final[19];'
  else:
   a='bool v16_new_offer(int d,int j,int32_t*out)const{auto i=rows.find(d);'
   b='bool v16_new_offer(int d,int j,int32_t*out)const{if(rows.empty()||rows.rbegin()->first<d)return false;auto i=rows.rbegin()->first==d?std::prev(rows.end()):rows.find(d);'
  return one(x,a,b)
 edit(f'v{v}_received.hpp',current)
for v in (20,21):
 def acknowledged(x):
  x=one(x,'size_t first=rows.size();','size_t first=rows.size();const size_t previous_processed=processed;')
  return one(x,' prior.release_through(processed);',' if(processed!=previous_processed)prior.release_through(processed);')
 edit(f'v{v}_received.hpp',acknowledged)
print('Direct current-source handoffs and nonempty frame acknowledgements installed')
