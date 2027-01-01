from pathlib import Path
import os, subprocess,sys,time,json
out=Path(sys.argv[1]);p=subprocess.Popen(sys.argv[2:]);samples=[];t0=time.monotonic()
def children(pid):
 # Some sandbox kernels do not expose /proc/PID/task/PID/children.
 by_parent={}
 for f in Path("/proc").glob("[0-9]*/status"):
  try:
   value=next(int(line.split()[1]) for line in f.read_text().splitlines() if line.startswith("PPid:"))
   by_parent.setdefault(value,[]).append(int(f.parent.name))
  except (OSError,StopIteration,ValueError):pass
 ids=[pid];i=0
 while i<len(ids):
  ids.extend(c for c in by_parent.get(ids[i],[]) if c not in ids);i+=1
 return ids
while p.poll() is None:
 candidates=[]
 for pid in children(p.pid):
  try:
   m={}
   for line in Path(f"/proc/{pid}/smaps_rollup").read_text().splitlines():
    k,sep,v=line.partition(":")
    if k in ("Rss","Pss","Pss_Anon","Pss_File","Pss_Shmem"):m[k]=int(v.strip().split()[0])*1024
   if m:candidates.append(dict(pid=pid,**m))
  except (OSError,ValueError):pass
 if candidates:samples.append(dict(elapsed_s=time.monotonic()-t0,**max(candidates,key=lambda x:x.get("Rss",0))))
 time.sleep(2)
out.write_text(json.dumps(samples,indent=2))
sys.exit(p.returncode)
