from pathlib import Path
import hashlib,json,runpy
b=Path(__file__).resolve().parents[2]
runpy.run_path(str(b/'lineage/native_reuse_owner/seal.py'))
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
p=b/'manifest.json';m=json.loads(p.read_text());m['checkpoint']='exact_edge_reuse_20261225'
rp=b/'receipts/exact_edge_reuse_receipt.json';r=json.loads(rp.read_text()) if rp.exists() else {}
valid=bool(r.get('artifact_hashes')) and all(sha(b/k)==v for k,v in r['artifact_hashes'].items())
status=r['status'] if valid else 'research_unpromoted_pending_qc'
m['candidate_status']=status
m['validation']={'status':status,'promotion':False,'engineering_baseline':status=='research_accepted_speed_behavior_memory_training','walk_forward':'unproven','mt5':'unqualified','full_population':'pending','receipt':str(rp.relative_to(b)) if valid else None,'gates':r.get('gates',{}) if valid else {}}
m['edge_reuse_contract']={'parent_commit':'98763d637b80f92cfe94fef60086f46cf258b565','parent_archive_sha256':'3bb8d8cb5f8c79199ff5898292fba9f015f8ae5fb043cab1a1aeab148efe9c47','protected_commit':'30b8354ee9a53bb385b023925f5d789052146e22','quote_cap':1200,'trade_ledger_ttl_ms':120000,'target_qps':300000,'weights_changed':False,'fit_called':False,'default_source_plane':'full-pretraining','excluded':'cooperative_hotpath allocation pool, geometry ring, finite context directory and graph changes'}
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts and not f.name.endswith('.orig')}
p.write_text(json.dumps(m,indent=2)+'\n')
