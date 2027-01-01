"""One immutable inference basis per source decision, two separate lifecycle identities."""
from pathlib import Path
import re,sys
s=Path(sys.argv[1]).resolve()
def replace(x,a,b):
    if x.count(a)!=1:raise RuntimeError('basis anchor '+a[:100])
    return x.replace(a,b)
def write(p,x):
    if p.is_symlink():p.unlink()
    p.write_text(x)
p=s/'source_records.hpp';x=p.read_text()
x=replace(x,'T& activate(size_t k){','template<class... Args> T& activate(size_t k,Args&&...args){')
x=replace(x,'live.try_emplace(k).first->second','live.try_emplace(k,std::forward<Args>(args)...).first->second')
write(p,x)
p=s/'aovl_native.hpp';x=p.read_text()
fields=[('V11','v11'),('V10','v10'),('V9','v9'),('V8','v8'),('V7','v7'),('V6','v6'),('V5Local','local'),('R2','r2'),('R3','r3'),('R4','r4'),('R5A','r5a'),('R5B','r5b'),('R5CDE','r5cde'),('V4','v4'),('V5','v5')]
basis='struct DecisionBasis {'+''.join(f'{t} {n}{{}};' for t,n in fields)+'};\n'
for cls in ('Frame','Probe'):
    start=x.index('struct '+cls+' {');end=x.index('};\n',start)+2
    z=x[start:end]
    z=z.replace('struct '+cls+' {','struct '+cls+' {std::shared_ptr<const DecisionBasis> basis;explicit '+cls+'(std::shared_ptr<const DecisionBasis> b):basis(std::move(b)){};')
    for t,n in fields:
        a='x' if cls=='Probe' and n=='r2' else n
        z=replace(z,f'{t} {a}{{}};',f'const {t}& {a}=basis->{n};')
    x=x[:start]+(basis if cls=='Frame' else '')+z+x[end:]
# Locate the already computed, immutable decision payload before activation.
# R1 is still evaluated separately for the Frame, exactly as before.
a=x.index(' template<class Students> void decision(int k,int d,');b=x.index(' void observe_probes(',a)
z=x[a:b]
search='const Probe* source=nullptr;for(auto it=probes.rbegin();it!=probes.rend();++it){if(it->decision<d)break;if(it->decision==d){source=&*it;break;}}'
z=replace(z,search,'')
z=replace(z,'auto&f=frames.activate(k);',search+'''
 std::shared_ptr<DecisionBasis> built;
 std::shared_ptr<const DecisionBasis> basis;
 if(source&&r2){basis=source->basis;++basis_reused;}else{built=std::make_shared<DecisionBasis>();basis=built;++basis_issued;}
 auto&f=frames.activate(k,std::move(basis));''')
a1=z.index('if(source&&r2){const auto&p=*source;');b1=z.index('}else{if(r2){',a1)
reuse=z[a1:b1]
reuse=reuse.replace('const auto&p=*source;','')
for _,n in fields:
    alias='x' if n=='r2' else n
    reuse=replace(reuse,f'f.{n}=p.{alias};','')
# Preserve the original conditions and agenda registration, without empty
# assignments; all independent lifecycle outputs still have separate storage.
# Remove the duplicated local assignment's lone conditional, which must not
# accidentally gate V6 (the original v5 block guards both independently).
reuse=replace(reuse,'if(local)if(v6)','if(v6)')
reuse=replace(reuse,'if(v11);','') if 'if(v11);' in reuse else reuse
# Removing assignment statements can leave empty if clauses at the end.
reuse=reuse.replace('if(v11)}}','}}')
nonreuse=z[b1:]
for _,n in fields:
    nonreuse=re.sub(r'\bf\.'+n+r'\b','built->'+n,nonreuse)
z=z[:a1]+reuse+nonreuse
x=x[:a]+z+x[b:]
# New Probe constructed with one fresh immutable basis; only the builder
# holds a mutable handle before publication. The post-publication copy now
# copies only the independent lifecycle record and shared pointer, not arrays.
a=x.index('auto add_probe=[&](int kind)');b=x.index('\n  if(evbucket',a)
z=x[a:b]
z=replace(z,'Probe p;p.decision=j;','auto built=std::make_shared<DecisionBasis>();++basis_issued;Probe p(built);p.decision=j;')
for _,n in fields:
    a2='x' if n=='r2' else n
    z=re.sub(r'\bp\.'+a2+r'\b','built->'+n,z)
z=replace(z,'probes.push_back(p);','probes.push_back(std::move(p));')
x=x[:a]+z+x[b:]
x=replace(x,'size_t seen=0;int64_t received=-1;', 'uint64_t basis_reused=0,basis_issued=0;size_t seen=0;int64_t received=-1;')
x=replace(x,'profiling.report();source_sequence.report();','profiling.report();source_sequence.report();fprintf(stderr,"SOURCE_BASIS_OWNER issued=%llu shared=%llu basis_bytes=%zu frame_lifecycle_bytes=%zu probe_lifecycle_bytes=%zu\\n",(unsigned long long)basis_issued,(unsigned long long)basis_reused,sizeof(DecisionBasis),sizeof(Frame),sizeof(Probe));')
write(p,x)
