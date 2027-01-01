from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2];p=b/'manifest.json';m=json.loads(p.read_text())
def sha(x):return hashlib.file_digest(x.open('rb'),'sha256').hexdigest()
c=b/'lineage/upstream_redesign/owner_catalog.json';d=json.loads(c.read_text())
for bank in d['bundles']:
 for k in bank['lineage_pins']:
  if k=='single_execution_owner/owner.so':bank['lineage_pins'][k]=sha(b/'lineage'/k)
c.write_text(json.dumps(d,indent=2)+'\n')
m['checkpoint']='ultrafast_cooperative_inference_20261224'
r=b/'receipts/ultrafast_cooperative_inference_receipt.json'
m['candidate_status']='cooperative_inference_qc_pending' if not r.exists() else 'cooperative_inference_research_candidate_unpromoted'
m['validation']={'status':m['candidate_status'],'promotion':False,'walk_forward':'unproven','mt5':'unqualified','full_population':'pending'}
if r.exists():m['validation']['receipt']=str(r.relative_to(b))
m['ultrafast_contract']={'parent_commit':'533ea9d0526ec5f0ecf684a9bb0c5f5ac43eb628','target_qps':300000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark':550,'model_weights_changed':False,'default_source_plane':'full-pretraining','training_performed':False,'no_promotion':True}
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
