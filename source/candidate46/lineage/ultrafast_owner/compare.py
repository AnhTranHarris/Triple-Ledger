"""Exact streaming and aggregate parity comparison. No historical event output copied."""
import json,sys
from pathlib import Path
r,rt,c,ct=sys.argv[1:5]
r=Path(r)/'lineage/native_source_graph';c=Path(c)/'lineage/native_source_graph'
def read(p,t,s):return json.loads((p/(t+s)).read_text())
checks={}
for p in sorted(r.glob(rt+'.*')):
 s=p.name[len(rt):]
 if s.endswith('.witness') or s in ('.account','.corrective.account','.rolling.json','.ledger_window.json','.market.json','.hftshare.json','.protection.json','.paired.json'):
  q=c/(ct+s);checks[s]=q.exists() and p.read_bytes()==q.read_bytes()
a,b=read(r,rt,'.json'),read(c,ct,'.json')
for k in a:
 if k not in ('setup_s','execution_s','qps','resident_qps','qps_including_setup'):checks['native.'+k]=a[k]==b[k]
x,y=read(r,rt,'.source.json'),read(c,ct,'.source.json')
for k in ('quotes','chunk','offers','coverage','entries','original_source_callbacks','recipient_queries','prior_matured_records','external_offer_rows_supplied','original_fallback_used','month','route_bank','fit_called','retrospective_direction','fold_transitions','final_month','storage_growth','initial_offer_capacity','final_offer_capacity','source_plane'):
 checks['source.'+k]=x[k]==y[k]
d=dict(checks=checks,matched=sum(checks.values()),expected=len(checks),pass_all=all(checks.values()),parent_end_to_end_qps=a['quotes']/x['wall_s'],candidate_end_to_end_qps=b['quotes']/y['wall_s'],parent_native_qps=a['qps'],candidate_native_qps=b['qps'])
print(json.dumps(d,indent=2));sys.exit(not d['pass_all'])
