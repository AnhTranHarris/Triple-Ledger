"""Reseal revised candidate with unchanged protected inputs and immutable model pins."""
from pathlib import Path
import json,hashlib
b=Path(__file__).resolve().parents[2];p=b/'manifest.json';m=json.loads(p.read_text())
m['checkpoint']='incremental_path_owner_20261224'
r=b/'receipts/incremental_path_owner_receipt.json'
m['candidate_status']='research_candidate_qc_pending'
if r.is_file():
    v=json.loads(r.read_text())
    assert v['matched_90k']['parity']['pass_all'] and all(v['sustained_1200k']['prior_summary_match'].values()) and v['sustained_1200k']['plateau']['rss_plateau_pass']
    m['candidate_status']='research_candidate_exact_parity_memory_gate_pass_absolute_speed_and_economics_unmet'
    m['validation']={'status':m['candidate_status'],'receipt':'receipts/incremental_path_owner_receipt.json','matched_90k_checks':36,'sustained_real_trading_quotes':1200000,'prior_1200k_nontiming_and_ledger_checks':24,'memory_plateau_pass':True,'candidate_qps':v['sustained_1200k']['candidate']['metrics']['qps'],'absolute_30k_pass':False,'full_trading_population':'pending','walk_forward':'unproven','mt5':'unqualified','promotion':False}
m['incremental_path_contract']={'parent_commit':'e57dd2afd4311a1e5b8d53fa9f7ecb132231f03f','trade_ledger_ttl_ms':120000,'trade_ledger_quote_cap':1200,'normal_benchmark':550,'v11':'received chronological view; 4 original time windows and 16 quote lag; zero raw copy, original bound-family transitions unchanged','broad_path':'fixed 1024 increment dyadic composable geometry with exact conditional bid/ask ranks','single_source_mapping':'shared borrowed read-only mapped input; owner ABI and Python binding coupled; operational page residency advisory','model_pins_changed':False,'R03_changed':False}
# Only executable-owner pins change. Frozen bank and source data pins unchanged.
c=b/'lineage/upstream_redesign/owner_catalog.json';d=json.loads(c.read_text())
def sha(x):return hashlib.file_digest(x.open('rb'),'sha256').hexdigest()
for bank in d['bundles']:
 for k in bank['lineage_pins']:
  if k=='single_execution_owner/owner.so':bank['lineage_pins'][k]=sha(b/'lineage'/k)
c.write_text(json.dumps(d,indent=2)+'\n')
m['files']={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob('*')) if f.is_file() and f!=p and '__pycache__' not in f.parts}
p.write_text(json.dumps(m,indent=2)+'\n')
