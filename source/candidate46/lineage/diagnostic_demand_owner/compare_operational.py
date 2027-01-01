"""Require exact economic, route and source behavior, allow only demand-scoped diagnostics."""
import json,sys
from pathlib import Path
r,rt,c,ct=sys.argv[1:5]
r=Path(r)/'lineage/native_source_graph';c=Path(c)/'lineage/native_source_graph'
def load(p,t,s):return json.loads((p/(t+s)).read_text())
checks={};removed={}
for s in ('.account','.corrective.account','.rolling.json','.ledger_window.json','.market.json','.protection.json','.paired.json'):
 checks[s]=(r/(rt+s)).read_bytes()==(c/(ct+s)).read_bytes()
a,b=load(r,rt,'.hftshare.json'),load(c,ct,'.hftshare.json')
for k in a:
 if k=='shared_hft9_geometry':removed[k]=[a[k],b[k]];checks['demand.'+k]=0<=b[k]<=a[k]
 else:checks['hftshare.'+k]=a[k]==b[k]
a,b=load(r,rt,'.json'),load(c,ct,'.json')
for k in a:
 if k=='h9_menu_actions':removed[k]=[a[k],b[k]];checks['demand.'+k]=0<=b[k]<=a[k]
 elif k not in ('setup_s','execution_s','qps','resident_qps','qps_including_setup'):checks['native.'+k]=a[k]==b[k]
x,y=load(r,rt,'.source.json'),load(c,ct,'.source.json')
for k in x:
 if k=='graph':
  g,h=x[k],y[k];checks['source.graph.policy_calls']=g['native_calls'][:3]==h['native_calls'][:3];checks['demand.V21_target_calls']=0<=h['native_calls'][3]<=g['native_calls'][3];removed['V21_target_calls']=[g['native_calls'][3],h['native_calls'][3]];checks['source.graph.other']=all(g[z]==h[z] for z in g if z!='native_calls')
 elif k not in ('wall_s','callback_initialization_s','advance_s','advance_qps'):
  checks['source.'+k]=x[k]==y[k]
out=dict(checks=checks,matched=sum(checks.values()),expected=len(checks),pass_all=all(checks.values()),demand_diagnostics=removed,parent_end_to_end_qps=a['quotes']/x['wall_s'],candidate_end_to_end_qps=b['quotes']/y['wall_s'],parent_native_qps=a['qps'],candidate_native_qps=b['qps'])
print(json.dumps(out,indent=2));sys.exit(not out['pass_all'])
