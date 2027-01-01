"""Generate aggregate receipt from external, matched replay workspaces; no event history copied."""
import ast,json,re,sys
from pathlib import Path
w=Path(sys.argv[1]).resolve()
b=Path(__file__).resolve().parents[2]
def read(name):return json.loads((w/name).read_text())
def result(tag):
 p=w/tag/'lineage/native_source_graph'
 x=json.loads((p/(tag+'.json')).read_text());s=json.loads((p/(tag+'.source.json')).read_text())
 log=(w/(tag+'.log')).read_text()
 mem=w/(tag+'.memory.json')
 return dict(quotes=x['quotes'],end_to_end_qps=x['quotes']/s['wall_s'],native_qps=x['qps'],elapsed_s=s['wall_s'],entries=x['entries'],settled=x['settled'],end_balance_cents=x['end_balance_cents'],fit_called=s['fit_called'],source_plane=s.get('source_plane','inherited'),window=json.loads((p/(tag+'.ledger_window.json')).read_text()),
  late_allocation=re.findall(r'^LATE_PRETRAINING_PLANE allocated=(\d+) bytes=(\d+)',log,re.M),
  specialist_profile={k:dict(calls=int(n),seconds=int(ns)/1e9) for k,n,ns in re.findall(r'^UPSTREAM_PROFILE (\S+) calls=(\d+) ns=(\d+)',log,re.M)},
  owner_phase_ns=ast.literal_eval(re.search(r'^WHOLE_OWNER_PHASE_NS (.+)$',log,re.M)[1]) if re.search(r'^WHOLE_OWNER_PHASE_NS (.+)$',log,re.M) else {},
  peak_process_rss_bytes=json.loads(mem.read_text())['peak_rss'] if mem.exists() else None,
  late_report=[line for line in log.splitlines() if re.match(r'^(?:V17|V18|V19|V20|V21)[_ ]',line)][:40])
v=dict(checkpoint='production_authority_separation_20261224',parent_commit='4e26d17cbbf1bf8bf0476fb66f6d32e38f187565',parent_sha256='a32cc6bd3470b574dd866eeca38be11b8498e487dd179e68cd88c9380e849b85',status='unpromoted_research_candidate',default_source_plane='full-pretraining',serving_explicit=True,full_population=False,fit_performed=False,mt5_qualified=False,walk_forward_qualified=False,absolute_qps_target=30000,trade_ledger_ttl_ms=120000,trade_ledger_quote_cap=1200,normal_benchmark=550,results={t:result(t) for t in ('ref90','ref450','finalfull90','finalfull450','finalserve90','finalserve450','finalstress')},
 parity_90k=read('finalfull90.parity.json'),parity_450k=read('finalfull450.parity.json'),serving_parity_90k=read('finalserve90.parity.json'),serving_parity_450k=read('finalserve450.parity.json'),virtual_oracle=(w/'virtual_test.log').read_text().strip(),removed_debug_output=['peer','r61','h06'],limitations=['Matched frozen replay does not establish behavioral equivalence on all future data or profitability.','Serving excludes V17–V21 not authorized for active order decisions: preserved full-pretraining plane, not a trained replacement.','R132/R145 need causal model binding and an external streaming matured-event training path.','No full-population run or MT5 build. Absolute QPS and inherited account survival fail.','Source wrapper and legacy research symbols remain outside the dedicated downstream serving binary; a fully stripped single EA is not yet built. Full sustained multi-month memory plateau remains unverified.','External QC monitors and logging overhead included in measured stage profile; measured end-to-end QPS is replay-stage wall, excluding bundle setup.'])
for k in ('parity_90k','parity_450k','serving_parity_90k','serving_parity_450k'):assert v[k]['pass_all'],k
for tag in ('finalserve90','finalserve450'):
 a=v['results'][tag];assert a['late_allocation']==[('0','0')] and not any(k in a['specialist_profile'] for k in ('V17','V18','V19','V20','V21'))
for tag in ('finalfull90','finalfull450'):assert v['results'][tag]['late_allocation'][0][0]=='1'
assert v['results']['finalstress']['window']['peak']==1200 and v['results']['finalstress']['window']['count_retired']==22800
(b/'receipts/production_authority_receipt.json').write_text(json.dumps(v,indent=2)+'\n')
