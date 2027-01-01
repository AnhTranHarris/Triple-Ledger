from pathlib import Path
import hashlib,json
b=Path(__file__).resolve().parents[2];p=b/'manifest.json';m=json.loads(p.read_text())
def sha(x):return hashlib.file_digest(x.open('rb'),'sha256').hexdigest()
c=b/'lineage/upstream_redesign/owner_catalog.json';d=json.loads(c.read_text())
for bank in d['bundles']:
 for k in bank['lineage_pins']:
  if k=='single_execution_owner/owner.so':bank['lineage_pins'][k]=sha(b/'lineage'/k)
c.write_text(json.dumps(d,indent=2)+'\n')
m['checkpoint']='production_authority_separation_20261224'
m['candidate_status']='production_architecture_research_candidate_qc_pending'
m['validation']={'status':m['candidate_status'],'promotion':False}
r=b/'receipts/production_authority_receipt.json'
if r.exists():
 v=json.loads(r.read_text());assert all(v[k]['pass_all'] for k in ('parity_90k','parity_450k','serving_parity_90k','serving_parity_450k'))
 m['candidate_status']='production_architecture_exact_trading_parity_absolute_speed_and_economics_unmet'
 m['validation']={'status':m['candidate_status'],'receipt':str(r.relative_to(b)),'promotion':False,'walk_forward':'unproven','mt5':'unqualified','full_population':'pending'}
m['production_authority_contract']={'parent_commit':'4e26d17cbbf1bf8bf0476fb66f6d32e38f187565','trade_ledger_ttl_ms':120000,'trade_ledger_quote_cap':1200,'normal_benchmark':550,'archival_reference_separate':True,'active_source_native_reciprocal_unchanged':True,'broad_disconnected_reciprocal_survey_removed':True,'source_python_shadow_query_port_removed':True,'R03_changed':False,'model_pins_changed':False,'default_source_plane':'full-pretraining','explicit_serving_allocates_late_graph':False,'V17_V21_concepts_retained':True,'training_performed':False}
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
