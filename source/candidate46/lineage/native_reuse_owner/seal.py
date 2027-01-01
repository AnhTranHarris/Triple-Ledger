from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2]
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
p=b/'manifest.json';m=json.loads(p.read_text());m['checkpoint']='native_reuse_cooperative_inference_20261225'
receipt=b/'receipts/native_reuse_cooperative_inference_receipt.json'
status='research_unpromoted_pending_qc';gates={}
if receipt.is_file():
 r=json.loads(receipt.read_text())
 if r.get('artifact_hashes') and r['artifact_hashes']=={k:sha(b/k) for k in r['artifact_hashes']}:
  status=r['status'];gates=r['gates']
m['candidate_status']=status
m['validation']={'status':status,'promotion':False,'engineering_baseline':status=='research_accepted_speed_behavior_memory_training','walk_forward':'unproven','mt5':'unqualified','full_population':'pending','receipt':str(receipt.relative_to(b)) if receipt.is_file() else None,'gates':gates}
m['native_reuse_owner_contract']={'parent_commit':'30b8354ee9a53bb385b023925f5d789052146e22','parent_archive_sha256':'a7efc15a1961f92dc34e2c00e43d7c17aa4921003471fc1085ab0afbb3615da8','target_qps':300000,'intermediate_qps':30000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark':550,'weights_changed':False,'fit_called':False,'default_source_plane':'full-pretraining','no_live_promotion':True}
q=b/'lineage/tl_native_source_routes/MANIFEST.json';v=json.loads(q.read_text())
for k in ('source_packet.cpp','source_packet.so','bridge.py'):v['sha256'][k]=sha(q.parent/k)
q.write_text(json.dumps(v,indent=2)+'\n')
cat=b/'lineage/upstream_redesign/owner_catalog.json';c=json.loads(cat.read_text())
for bank in c['bundles']:
 if 'engine_native_trailing_owner.so' in bank['runtime_pins']:bank['runtime_pins']['engine_native_trailing_owner.so']=sha(b/'execution/engine_native_trailing_owner.so')
 for k in bank['lineage_pins']:
  if k in ('single_execution_owner/owner.so','tl_native_source_routes/source_packet.so','native_source_graph/source_graph.so','native_score_graph/owner.so','v11_compact_analog/compact.so'):bank['lineage_pins'][k]=sha(b/'lineage'/k)
cat.write_text(json.dumps(c,indent=2)+'\n')
# Nested manifests are only refreshed for files physically present in the
# candidate and changed from their already pinned accepted versions.
for gm in [b/'lineage/native_source_graph/MANIFEST.sha256',b/'lineage/native_trailing/MANIFEST.sha256']:
 lines=[]
 for line in gm.read_text().splitlines():
  k=line.split(None,1)[1];target=gm.parent/k
  if target.is_file() and k in ('graph.cpp','source_graph.so','run_graph.py','driver.cpp'):line=f'{sha(target)}  {k}'
  lines.append(line)
 gm.write_text('\n'.join(lines)+'\n')
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts and not f.name.endswith('.orig')}
p.write_text(json.dumps(m,indent=2)+'\n')
