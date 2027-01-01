from pathlib import Path
import re,sys,shutil
s=Path(sys.argv[1]);here=Path(__file__).resolve().parent
shutil.copy2(here/'selected_owner.hpp',s/'selected_owner.hpp')
def edit(name,fn):
 p=s/name;x=p.read_text();y=fn(x)
 if x==y:raise RuntimeError(name)
 if p.is_symlink():p.unlink()
 p.write_text(y)
def one(x,a,b):
 if x.count(a)!=1:raise RuntimeError((a,x.count(a)))
 return x.replace(a,b)
def select(x):
 x=one(x,'#pragma once','#pragma once\n#include "selected_owner.hpp"')
 x=one(x,'array<set<int>,POLICIES>selected;','tl_expiry::Selected<POLICIES> selected;')
 x=one(x,'for(auto&s:selected)s.clear();','selected.clear();')
 x=one(x,'!selected[v].count(r.origin)','!selected.contains(r.origin,v)')
 x=one(x,'selected[v].insert(r.origin);','selected.insert(r.origin,v);')
 x=one(x,'for(auto&s:selected)while(!s.empty()&&stable-q[*s.begin()].t>120000)s.erase(s.begin());','selected.expire(q,stable);')
 x=one(x,'size_t ids=0;for(const auto&s:selected)ids+=s.size();','size_t ids=selected.memberships();')
 return x
for v in (19,21):edit(f'v{v}_received.hpp',select)
# The shared evidence map has exact stable node/reference and sorted-expiry
# semantics. Reuse blocks through its existing per-owner allocator.
edit('shared_evidence.hpp',lambda x:one(one(x,'#pragma once','#pragma once\n#include "tl_reuse.hpp"'),'std::map<int,Path> paths_;','tl_reuse::Map<int,Path> paths_;'))
# V15 has small forward branches, no need for independent heap nodes/bucket
# arrays on each seed. Stable ordered node ownership, no iteration over map.
edit('native_v1415.hpp',lambda x:one(x,'std::array<std::unordered_map<int,Branch15>,2> pending;','std::array<tl_reuse::Map<int,Branch15>,2> pending;'))
# Membership lookups in the event book are small, short lived. Use per-owner
# pools for residual ordered nodes, preserving the precise iteration semantics.
edit('aovl_native.hpp',lambda x:x.replace('std::set<size_t>','tl_reuse::Set<size_t>'))
# Route frame building is bounded by current event rows; reusable scratch
# vectors retain capacity only, not contents, and are cleared before use.
def scratch(x):
 a='std::vector<V6Row>nr;std::vector<float>ns,es;std::vector<EventRow>er;'
 b='static thread_local std::vector<V6Row>nr;static thread_local std::vector<float>ns,es;static thread_local std::vector<EventRow>er;nr.clear();ns.clear();es.clear();er.clear();'
 return one(x,a,b)
edit('aovl_native.hpp',scratch)
