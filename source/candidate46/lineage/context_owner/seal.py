from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2];p=b/'manifest.json';m=json.loads(p.read_text())
def sha(x):return hashlib.file_digest(x.open('rb'),'sha256').hexdigest()
c=b/'lineage/upstream_redesign/owner_catalog.json';d=json.loads(c.read_text())
for bank in d['bundles']:
 for k in list(bank.get('runtime_pins',{})):
  if k=='engine_native_trailing_owner.so':bank['runtime_pins'][k]=sha(b/'execution'/k)
 for k in list(bank['lineage_pins']):
  if k in ('single_execution_owner/owner.so','v11_compact_analog/compact.so'):bank['lineage_pins'][k]=sha(b/'lineage'/k)
c.write_text(json.dumps(d,indent=2)+'\n')
m['checkpoint']='context_native_training_20261224'
r=b/'receipts/context_native_training_receipt.json'
m['candidate_status']='context_native_training_qc_pending' if not r.exists() else 'research_candidate_unpromoted'
m['validation']={'status':m['candidate_status'],'promotion':False,'walk_forward':'unproven','mt5':'unqualified','full_population':'pending'}
if r.exists():m['validation']['receipt']=str(r.relative_to(b))
m['context_native_contract']={'parent_commit':'6d4e179dd8ec6817ba2782ee9c54ec6d67e365af','target_qps':300000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark':550,'model_weights_changed':False,'training_performed':False,'default_source_plane':'full-pretraining','no_promotion':True}
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
