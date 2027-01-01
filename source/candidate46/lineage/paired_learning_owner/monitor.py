"""External process memory attribution; no runtime histories or trading logic."""
import sys,time,subprocess,psutil,json,statistics
from pathlib import Path
label=sys.argv[1];cmd=sys.argv[2:];samples=[];start=time.monotonic()
with open(label+'.log','w') as out:
 p=subprocess.Popen(cmd,stdout=out,stderr=subprocess.STDOUT);proc=psutil.Process(p.pid)
 while p.poll() is None:
  try:
   children=[proc]+proc.children(recursive=True); best=None;size=0
   for c in children:
    try:
     rss=c.memory_info().rss;size+=rss
     if best is None or rss>best[0]:best=(rss,c)
    except psutil.Error:pass
   if best:
    m={}
    try:
     for line in Path(f'/proc/{best[1].pid}/smaps_rollup').read_text().splitlines():
      k,_,v=line.partition(':')
      if k in ('Rss','Pss','Pss_Anon','Pss_File','Anonymous','Private_Dirty','Shared_Clean'):m[k]=int(v.split()[0])*1024
    except (OSError,ValueError):pass
    samples.append({'time_s':round(time.monotonic()-start,2),'tree_rss':size,'max_process_rss':best[0],'memory':m})
  except psutil.Error:pass
  time.sleep(1)
 rc=p.wait()
d={'returncode':rc,'elapsed_s':time.monotonic()-start,'samples':samples,'max_process_rss':max((s['max_process_rss'] for s in samples),default=0)}
Path(label+'.memory.json').write_text(json.dumps(d,indent=2))
print(f'{label}: exit {rc}, {d["elapsed_s"]:.2f}s, peak process RSS {d["max_process_rss"]/1048576:.2f} MiB',flush=True)
sys.exit(rc)
