from pathlib import Path
import sys, shutil
d=Path(sys.argv[1])/'lineage/native_source_graph';p=d/'graph.cpp';x=p.read_text()
def one(a,b):
 global x
 assert x.count(a)==1,(a,x.count(a));x=x.replace(a,b)
shutil.copy2(Path(__file__).resolve().parent/'staged_origin.hpp',d/'staged_origin.hpp')
one('static unordered_map<int,Origin19> origin19;static unordered_map<int,array<int,2>> state20;static unordered_map<int,array<bool,2>> state21;','#include "staged_origin.hpp"\nstatic StagedOrigin<Origin19> origin19;static StagedOrigin<array<int,2>> state20;static StagedOrigin<array<bool,2>> state21;')
one('auto&prepared=prepared19[m];prepared.bind(m);','origin19.bind(m,k);auto&prepared=prepared19[m];prepared.bind(m);')
one('auto&prepared=prepared20[m];prepared.bind(m);','state20.bind(m,k);auto&prepared=prepared20[m];prepared.bind(m);')
one('auto&prepared=prepared21[m];prepared.bind(m);','state21.bind(m,k);auto&prepared=prepared21[m];prepared.bind(m);')
# External readback only; not per-quote diagnostics.
x+='\nextern "C" uint64_t staged_origin_stat(int k){switch(k){case 0:return origin19.resident();case 1:return state20.resident();case 2:return state21.resident();case 3:return origin19.high_water();case 4:return state20.high_water();case 5:return state21.high_water();default:return 0;}}\n'
p.write_text(x)
