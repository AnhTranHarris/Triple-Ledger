import json,sys
from pathlib import Path
r,rt,c,ct=sys.argv[1:5]
r=Path(r)/'lineage/native_source_graph';c=Path(c)/'lineage/native_source_graph'
def read(path,tag,suffix):return json.loads((path/(tag+suffix)).read_text())
checks={}
removed=['.peer.witness','.r61.witness','.h06.witness']
for p in sorted(r.glob(rt+'.*')):
 suffix=p.name[len(rt):]
 if suffix in removed:
  checks['removed'+suffix]=not (c/(ct+suffix)).exists();continue
 if suffix.endswith('.witness') or suffix in ('.account','.corrective.account','.rolling.json','.ledger_window.json','.market.json','.hftshare.json','.protection.json','.paired.json'):
  q=c/(ct+suffix);checks[suffix]=q.exists() and p.read_bytes()==q.read_bytes()
a=read(r,rt,'.json');b=read(c,ct,'.json')
for k in ['quotes','candidates','issued','entries','settled','end_balance_cents','virtual_censored','virtual_pending','h7_native_events','h9_native_events','h9_authority_requests','h7_menu_actions','h9_menu_actions']:
 checks['native.'+k]=a[k]==b[k]
checks['mature_parent_virtual']=a['maturity'][1]==b['parent_virtual_maturities']
x=read(r,rt,'.source.json');y=read(c,ct,'.source.json')
for k in ['quotes','offers','coverage','entries','original_source_callbacks','external_offer_rows_supplied','fit_called','retrospective_direction','month','final_month','route_bank']:
 checks['source.'+k]=x[k]==y[k]
checks['source.recipient_queries_removed']=x['recipient_queries']>0 and y['recipient_queries']==0
checks['serving_only']=b['production_only'] and not b['disconnected_reciprocal_observer'] and not b['research_h06_and_basis_hash'] and b['r61_packets']==0
d=dict(checks=checks,matched=sum(checks.values()),expected=len(checks),pass_all=all(checks.values()),parent_end_to_end_qps=a['quotes']/x['wall_s'],candidate_end_to_end_qps=b['quotes']/y['wall_s'],parent_native_qps=a['qps'],candidate_native_qps=b['qps'],removed_recipient_query_addresses=x['recipient_queries'])
print(json.dumps(d,indent=2));sys.exit(not d['pass_all'])
