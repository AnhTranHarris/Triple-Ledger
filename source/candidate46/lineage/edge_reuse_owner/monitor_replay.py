import json,os,subprocess,sys,time
from pathlib import Path
label=sys.argv[1];out=Path(label+'.log')
def descendants(pid):
 by_parent={}
 for q in Path('/proc').iterdir():
  if not q.name.isdigit():continue
  try:
   parent=int((q/'stat').read_text().rsplit(')',1)[1].split()[1])
   by_parent.setdefault(parent,[]).append(int(q.name))
  except (OSError,ValueError,IndexError):pass
 def walk(k):return [k]+[v for c in by_parent.get(k,[]) for v in walk(c)]
 return walk(pid)
def mem(pid):
 try:
  d={}
  for line in Path(f'/proc/{pid}/smaps_rollup').read_text().splitlines():
   k,_,v=line.partition(':')
   if k in ('Rss','Pss','Pss_Anon','Pss_File','Pss_Shmem'):d[k]=int(v.split()[0])*1024
  return d
 except (FileNotFoundError,ProcessLookupError,PermissionError,OSError):return {}
with out.open('wb') as f:
 p=subprocess.Popen(sys.argv[2:],stdout=f,stderr=subprocess.STDOUT);start=time.monotonic();samples=[]
 while p.poll() is None:
  family=[(i,mem(i)) for i in descendants(p.pid)]
  pid,m=max(family,key=lambda o:o[1].get('Rss',0))
  if m:samples.append(dict(seconds=time.monotonic()-start,pid=pid,**m))
  time.sleep(1)
 status=p.wait()
Path(label+'.memory.json').write_text(json.dumps(dict(status=status,samples=samples),indent=2))
sys.exit(status)
