import json,sys,hashlib
from pathlib import Path
ra,rt,ca,ct=sys.argv[1:5]
r=Path(ra)/'lineage/native_source_graph';c=Path(ca)/'lineage/native_source_graph'
checks={}
for p in sorted(r.glob(rt+'*')):
 if not p.is_file() or p.is_symlink():continue
 suffix=p.name[len(rt):]
 if suffix.endswith('.witness') or suffix in ('.account','.corrective.account','.rolling.json','.paired.json','.ledger_window.json','.market.json','.hftshare.json','.protection.json'):
  q=c/(ct+suffix);checks[suffix]=q.exists() and p.read_bytes()==q.read_bytes()
x=json.loads((r/(rt+'.json')).read_text());y=json.loads((c/(ct+'.json')).read_text())
for k in ['quotes','candidates','issued','entries','settled','end_balance_cents','maturity','expired_evidence','virtual_censored','edge_deliveries','edge_available']:
 checks['summary.'+k]=x.get(k)==y.get(k)
d=dict(checks=checks,matched=sum(checks.values()),expected=len(checks),pass_all=bool(checks) and all(checks.values()),reference_qps=x['qps'],candidate_qps=y['qps'])
print(json.dumps(d,indent=2))
sys.exit(not d['pass_all'])
