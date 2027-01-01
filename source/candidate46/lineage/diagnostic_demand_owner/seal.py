"""Hash only the changed native artifacts and their source. Preserve parent frozen pins."""
from pathlib import Path
import json,hashlib
b=Path(__file__).resolve().parents[2]
def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
for sub in ("native_trailing","native_source_graph"):
 p=b/"lineage"/sub/"MANIFEST.sha256"
 p.write_text("".join(sha(p.parent/n)+"  "+n+"\n" for n in (line.split(maxsplit=1)[1] for line in p.read_text().splitlines()) if (p.parent/n).is_file()))
p=b/"manifest.json";m=json.loads(p.read_text())
m["checkpoint"]="diagnostic_demand_owner_20261224"
receipt=b/"receipts/diagnostic_demand_owner_receipt.json"
m["candidate_status"]="research_candidate_unpromoted" if receipt.exists() else "diagnostic_demand_qc_pending"
m["validation"]={"status":m["candidate_status"],"promotion":False,"walk_forward":"unproven","mt5":"unqualified","full_population":"pending"}
if receipt.exists():m["validation"]["receipt"]=str(receipt.relative_to(b))
m["diagnostic_demand_contract"]={"parent_commit":"200a4aca40a141f3274d4e06b333ef0b4818f462","parent_archive_sha256":"8dc410b98e9c7dd9c9264296d58f830224c98c0c8e8d3a6bc81498f6c3709e63","target_qps":300000,"intermediate_qps":30000,"trade_ledger_ttl_ms":120000,"quote_cap":1200,"normal_benchmark":550,"terminal_teachers":"explicit research only","late_terminal_labels":"V19–V21 research only; operational V20 learning and V21 actual settlement preserved","v19_v20_frame_lifetime":"acknowledged next-stage delivery; reusable fixed 17-frame arena","v17_early_evidence":"unconditionally retained for operational V18–V21","hft7":"received path, demand frame","hft9":"received tier crossings, demand forecast","weights_changed":False,"fit_called":False}
m["files"]={str(f.relative_to(b)):sha(f) for f in sorted(b.rglob("*")) if f.is_file() and f!=p and "__pycache__" not in f.parts}
p.write_text(json.dumps(m,indent=2)+"\n")
