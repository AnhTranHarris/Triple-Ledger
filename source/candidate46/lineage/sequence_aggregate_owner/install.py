"""Overlay exact bounded sequence aggregate on the generated source owner."""
import sys
from pathlib import Path
s=Path(sys.argv[1]);d=Path(__file__).resolve().parent
p=s/'sequence_owner.hpp';x=p.read_text()
def replace(a,b):
 global x
 if x.count(a)!=1:raise RuntimeError((a,x.count(a)))
 x=x.replace(a,b)
replace('#include "range_path.hpp"','#include "range_path.hpp"\n#include "sequence_aggregate.hpp"')
replace('array<Clock,2> clocks{};','array<Clock,2> clocks{};tl_seq_aggregate::Owner aggregate;')
replace('feat(q,j,l,out);feature_visits+=j-l;','{auto before=aggregate.raw_visits;aggregate.feature(q,j,l,out,feat<Q>);feature_visits+=aggregate.raw_visits-before;}')
replace('void report()const{fprintf(stderr,"SOURCE_SEQUENCE_OWNER','void report()const{aggregate.report();fprintf(stderr,"SOURCE_SEQUENCE_OWNER')
if p.is_symlink():p.unlink()
p.write_text(x)
p=s/'sequence_aggregate.hpp'
if p.is_symlink():p.unlink()
p.write_bytes((d/p.name).read_bytes())
