"""External RSS/PSS/anonymous memory sampler; never reads quote contents."""
import json,time,subprocess,sys,re,os
from pathlib import Path
import psutil
label=sys.argv[1];cmd=sys.argv[2:];samples=[];start=time.monotonic()
header=re.compile(r'^[0-9a-f]+-[0-9a-f]+\s')
def mapping(pid):
 data={};tape=[]
 try:
  for line in Path(f'/proc/{pid}/smaps').read_text().splitlines():
   if header.match(line):
    x=line.split(None,5);name=x[5] if len(x)>5 else ''
    cat='quote_tape' if 'month09.bin' in name else 'heap' if name=='[heap]' else 'anonymous' if not name or name.startswith('[anon') else 'shared_library' if '.so' in name else 'other'
    if cat=='quote_tape':tape.append(x[0])
    v=data.setdefault(cat,dict(rss_kib=0,anon_kib=0,pss_kib=0,virtual_kib=0))
   elif line.startswith(('Rss:','Anonymous:','Pss:','Size:')):
    k,val=line.split(':',1);v[dict(Rss='rss_kib',Anonymous='anon_kib',Pss='pss_kib',Size='virtual_kib')[k]]+=int(val.split()[0])
 except (OSError,ProcessLookupError):return {},0
 return data,len(tape)
def frontier(p):
 try:
  with p.open('rb') as f:f.seek(max(0,p.stat().st_size-262144));data=f.read().decode(errors='replace')
  a=re.findall(r'EXECUTION_FRONTIER quote=(\d+)',data);return int(a[-1]) if a else 0
 except OSError:return 0
log=Path(label+'.log')
with log.open('w') as out:
 p=subprocess.Popen(cmd,stdout=out,stderr=subprocess.STDOUT);parent=psutil.Process(p.pid)
 while p.poll() is None:
  try:
   rows=[]
   for k in [parent]+parent.children(recursive=True):
    try:rows.append((k,k.memory_info().rss))
    except psutil.Error:pass
   if rows:
    k,rss=max(rows,key=lambda r:r[1]);q=frontier(log)
    sm,num=mapping(k.pid)
    samples.append(dict(wall_s=round(time.monotonic()-start,3),frontier=q,rss_bytes=rss,maps=sm,tape_mapping_count=num,tree_rss_bytes=sum(x[1] for x in rows)))
  except (psutil.Error,OSError):pass
  time.sleep(3)
rc=p.wait()
s=dict(returncode=rc,total_wall_s=time.monotonic()-start,peak_rss=max((x['rss_bytes'] for x in samples),default=0),samples=samples)
Path(label+'.memory.json').write_text(json.dumps(s,indent=2)+'\n')
print(label,rc,s['total_wall_s'],s['peak_rss'],flush=True)
sys.exit(rc)
