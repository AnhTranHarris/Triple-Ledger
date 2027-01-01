"""Create an isolated audit copy; never modify the accepted or candidate bundle."""
import sys,shutil,hashlib,json
from pathlib import Path
src=Path(sys.argv[1]).resolve();dst=Path(sys.argv[2]).resolve();shutil.copytree(src,dst,ignore=shutil.ignore_patterns('__pycache__'))
p=dst/'lineage/native_source_graph/run_graph.py';s=p.read_text()
anchor='import os,sys,argparse,subprocess,struct,time,json'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+'''
import ctypes as _allocation_ctypes,atexit as _allocation_atexit
_allocation_lib=_allocation_ctypes.CDLL(None)
for _name in ('tl_audit_begin','tl_audit_end','tl_audit_report'):
 _fn=getattr(_allocation_lib,_name);_fn.argtypes=[];_fn.restype=None
_allocation_atexit.register(_allocation_lib.tl_audit_report)
''')
anchor='start=time.perf_counter();status=f(h,end);advance_time+=time.perf_counter()-start'
assert s.count(anchor)==1
s=s.replace(anchor,'''start=time.perf_counter();_allocation_lib.tl_audit_begin()
  try:status=f(h,end)
  finally:_allocation_lib.tl_audit_end()
  advance_time+=time.perf_counter()-start''')
p.write_text(s)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
g=p.parent/'MANIFEST.sha256';lines=[]
for l in g.read_text().splitlines():
 k=l.split(None,1)[1]
 if k=='run_graph.py':l=f'{sha(p)}  {k}'
 lines.append(l)
g.write_text('\n'.join(lines)+'\n')
m=dst/'manifest.json';z=json.loads(m.read_text())
for f in (p,g):z['files'][str(f.relative_to(dst))]=sha(f)
m.write_text(json.dumps(z,indent=2)+'\n')
