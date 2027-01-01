from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2]
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
p=b/'manifest.json';m=json.loads(p.read_text());m['checkpoint']='demand_execution_projection_owner_20261224'
receipt=b/'receipts/demand_execution_projection_receipt.json'
status='research_unpromoted_pending_qc';gates={}
if receipt.is_file():
 r=json.loads(receipt.read_text())
 if r.get('artifact_hashes') and r['artifact_hashes']=={k:sha(b/k) for k in r['artifact_hashes']}:
  status=r['status'];gates=r['gates']
m['candidate_status']=status
m['validation']={'status':status,'promotion':False,'engineering_baseline':status=='research_accepted_speed_behavior_memory_training','walk_forward':'unproven','mt5':'unqualified','full_population':'pending','receipt':str(receipt.relative_to(b)) if receipt.is_file() else None,'gates':gates}
m['demand_execution_contract']={'parent_commit':'935ac7e3c7bab2be0248b40bf28d125f361d133c','parent_archive_sha256':'9c6829d9a4f4ee2087abff84c486dbbdb6fc99b525b16987cc16fcc7fff8a22b','target_qps':300000,'intermediate_qps':30000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark':550,'weights_changed':False,'fit_called':False,'default_source_plane':'full-pretraining','no_live_promotion':True}
q=b/'lineage/tl_native_source_routes/MANIFEST.json';v=json.loads(q.read_text())
v['sha256']['source_packet.cpp']=sha(q.parent/'source_packet.cpp')
v['sha256']['source_packet.so']=sha(q.parent/'source_packet.so')
q.write_text(json.dumps(v,indent=2)+'\n')
cat=b/'lineage/upstream_redesign/owner_catalog.json';c=json.loads(cat.read_text())
for bank in c['bundles']:
 for k in bank['lineage_pins']:
  if k in ('single_execution_owner/owner.so','tl_native_source_routes/source_packet.so'):bank['lineage_pins'][k]=sha(b/'lineage'/k)
cat.write_text(json.dumps(c,indent=2)+'\n')
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
