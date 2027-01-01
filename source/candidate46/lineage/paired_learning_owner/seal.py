from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2];p=b/'manifest.json';m=json.loads(p.read_text())
def sha(x):
 with x.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
# Refresh only changed build artifact pins. The original runtime, source tape
# and frozen fitted banks remain independently pinned by the parent.
c=b/'lineage/upstream_redesign/owner_catalog.json';d=json.loads(c.read_text())
for bank in d['bundles']:
 for k in list(bank['lineage_pins']):
  if k in ('single_execution_owner/owner.so','native_source_graph/source_graph.so'):bank['lineage_pins'][k]=sha(b/'lineage'/k)
 for k in list(bank.get('runtime_pins',{})):
  if k=='engine_native_trailing_owner.so':bank['runtime_pins'][k]=sha(b/'execution'/k)
c.write_text(json.dumps(d,indent=2)+'\n')
g=b/'lineage/native_trailing/MANIFEST.sha256'
# The parent intentionally omits historical research output files.
g.write_text(''.join(sha(g.parent/line.split(maxsplit=1)[1])+'  '+line.split(maxsplit=1)[1]+'\n' for line in g.read_text().splitlines() if (g.parent/line.split(maxsplit=1)[1]).is_file()))
g=b/'lineage/native_source_graph/MANIFEST.sha256'
g.write_text(''.join(sha(g.parent/line.split(maxsplit=1)[1])+'  '+line.split(maxsplit=1)[1]+'\n' for line in g.read_text().splitlines()))
g=b/'lineage/resident_inference/MANIFEST.sha256'
g.write_text(''.join(sha(g.parent/line.split(maxsplit=1)[1])+'  '+line.split(maxsplit=1)[1]+'\n' for line in g.read_text().splitlines()))
m['checkpoint']='paired_learning_owner_20261224'
r=b/'receipts/paired_learning_owner_receipt.json'
m['candidate_status']='paired_learning_qc_pending' if not r.exists() else 'research_candidate_unpromoted'
m['validation']={'status':m['candidate_status'],'promotion':False,'walk_forward':'unproven','mt5':'unqualified','full_population':'pending'}
if r.exists():m['validation']['receipt']=str(r.relative_to(b))
m['paired_learning_contract']={'parent_commit':'0e77de4ba6e25b3e6b8703b3f9cca6b305c10772','parent_archive_sha256':'370d7e81ac49b8e1278990ad1d02b28d4917a1fab85e62d177fa70e475247d3c','target_qps':300000,'intermediate_qps':30000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark':550,'model_weights_changed':False,'training_performed':False,'default_source_plane':'full-pretraining','no_promotion':True}
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
