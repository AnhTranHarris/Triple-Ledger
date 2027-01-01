from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2]
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
p=b/'manifest.json';m=json.loads(p.read_text());m['checkpoint']='structural_shared_query_owner_20261224'
receipt=b/'receipts/structural_query_owner_receipt.json'
# A rebuilt artifact must earn the same checks again; this receipt describes
# the sealed artifacts from the recorded run, not every future rebuild.
status='research_unpromoted_pending_qc'
gates={}
if receipt.is_file():
 r=json.loads(receipt.read_text());gates=r.get('gates',{})
 if r.get('artifact_hashes')=={k:sha(b/k) for k in r.get('artifact_hashes',{})}:
  status=r['status']
 else:gates={}
m['candidate_status']=status
m['validation']={'status':status,'promotion':False,'engineering_baseline':status=='research_accepted_speed_behavior_memory_training','walk_forward':'unproven','mt5':'unqualified','full_population':'pending','receipt':str(receipt.relative_to(b)) if receipt.is_file() else None,'gates':gates}
m['structural_owner_contract']={'parent_commit':'3b616d24dfdc19ce514bede65942f05dba04d53a','parent_archive_sha256':'269820010f471bdbf1b198e107e50fab997d836295b77f094c931cbcb80793a0','target_qps':300000,'intermediate_qps':30000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark':550,'weights_changed':False,'fit_called':False,'default_source_plane':'full-pretraining','no_live_promotion':True}
for sub in ('native_trailing','event_policy_plane','resident_inference'):
 q=b/'lineage'/sub/'MANIFEST.sha256';q.write_text(''.join(sha(q.parent/n)+'  '+n+'\n' for n in (line.split(maxsplit=1)[1] for line in q.read_text().splitlines()) if (q.parent/n).is_file()))
cat=b/'lineage/upstream_redesign/owner_catalog.json';c=json.loads(cat.read_text());
for bank in c['bundles']:
 for k in bank['lineage_pins']:
  if k in ('single_execution_owner/owner.so','event_policy_plane/geometry.so','resident_inference/bank.so'):bank['lineage_pins'][k]=sha(b/'lineage'/k)
cat.write_text(json.dumps(c,indent=2)+'\n')
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
