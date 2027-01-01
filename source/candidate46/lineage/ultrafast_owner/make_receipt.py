"""Seal compact aggregate QA evidence, not quote/trade histories."""
from pathlib import Path
import ast,json,re,sys
base=Path(__file__).resolve().parents[2];w=Path(sys.argv[1])
def read(p):return json.loads(p.read_text())
def get(tag):
 p=w/tag/'lineage/native_source_graph';a=read(p/(tag+'.json'));s=read(p/(tag+'.source.json'));log=(w/(tag+'.log')).read_text()
 profile={k:dict(calls=int(n),seconds=int(t)/1e9) for k,n,t in re.findall(r'^UPSTREAM_PROFILE (\S+) calls=(\d+) ns=(\d+)',log,re.M)}
 own=ast.literal_eval(re.search(r'^WHOLE_OWNER_PHASE_NS (.+)$',log,re.M)[1]);own={k:v/1e9 for k,v in own.items()}
 rss=[list(map(int,x)) for x in re.findall(r'EXECUTION_FRONTIER quote=(\d+) .*?rss_bytes=(\d+)',log)]
 return dict(quotes=a['quotes'],replay_seconds=s['wall_s'],end_to_end_qps=a['quotes']/s['wall_s'],native_qps=a['qps'],entries=a['entries'],settled=a['settled'],end_balance_cents=a['end_balance_cents'],fit_called=s['fit_called'],source_plane=s['source_plane'],trade_ledger=read(p/(tag+'.ledger_window.json')),specialist_profile=profile,owner_phase_seconds=own,unattributed_time_if_disjoint=s['wall_s']-sum(own.values())-sum(x['seconds'] for x in profile.values()),frontier_rss_bytes=rss,late_plane=re.findall(r'^LATE_PRETRAINING_PLANE allocated=(\d+) bytes=(\d+)',log,re.M))
r={t:get(t) for t in ('ref90','final90','ref450','final450','finalstress','finalserve450')}
p90=read(w/'final90.parity.json');p450=read(w/'final450.parity.json');assert p90['pass_all'] and p450['pass_all']
a=r['finalstress']['trade_ledger'];assert a['peak']==a['resident']==1200 and a['count_retired']==22800
# Serving is a different explicitly requested scope. Compare only common
# active execution and source authority, not the inactive research graph.
p=w/'final450/lineage/native_source_graph';q=w/'finalserve450/lineage/native_source_graph'
common={}
for suffix in ('.account','.corrective.account','.rolling.json','.ledger_window.json','.market.json','.hftshare.json','.protection.json','.paired.json'):
 common[suffix]=(p/('final450'+suffix)).read_bytes()==(q/('finalserve450'+suffix)).read_bytes()
a=read(p/'final450.json');b=read(q/'finalserve450.json')
for k in a:
 if k not in ('setup_s','execution_s','qps','resident_qps','qps_including_setup'):common['native.'+k]=a[k]==b[k]
x=read(p/'final450.source.json');y=read(q/'finalserve450.source.json')
for k in ('quotes','offers','coverage','entries','original_source_callbacks','route_bank','fit_called','retrospective_direction'):common['source.'+k]=x[k]==y[k]
assert all(common.values()) and r['finalserve450']['late_plane']==[('0','0')]
v=dict(checkpoint='ultrafast_cooperative_inference_20261224',parent_commit='533ea9d0526ec5f0ecf684a9bb0c5f5ac43eb628',parent_archive_sha256='c1d726b91b3b7bf1298e6f68c1ef06590630996f6743c265f1be30cab647cb0f',status='unpromoted_research_candidate',target_qps=300000,intermediate_target=30000,trade_ledger_ttl_ms=120000,trade_ledger_quote_cap=1200,normal_benchmark=550,model_weights_changed=False,full_population=False,fit_performed=False,mt5_qualified=False,walk_forward_qualified=False,default_source_plane='full-pretraining',results=r,parity90=p90,parity450=p450,explicit_serving_common_parity=common,oracle={f:(w/f).read_text().strip() for f in ('oracle.log','broad_ref.log','broad_new.log','graph_oracle_final.log','v11_oracle.log','graph_portable.log','v11_portable.log','cells.log','routes.log','route_long.log')},limitations=[
'300k aspirational and 30k intermediate targets remain unmet; replay-stage wall excludes dependency setup. Timings are single matched runs on a shared host, not a hardware guarantee.',
'Full-pretraining retains all five late authorities; explicit serving excludes the currently unconsumed late training graph, not active execution authority. It is not a candidate for skipping development.',
'The 450k frozen replay ends at $7.13 from $500 and is not economic qualification. Exact matched sample behavior is not a future-data equivalence or profitable walk-forward certificate.',
'The 120s/1200 trade ledger cap remains separate from authorized market geometry, adaptive sufficient statistics and V17 125s research counterfactual maturity. Stress clips outside-window research evidence as inherited.',
'V11 active finite routes were retained; the older sliding-prefix policy prototype was tested, found inapplicable and excluded. V11 still uses Python feature preparation; V11 total real-tape time did not materially improve.',
'Whole-engine production is still not a single MT5 EA. No complete historical population or multi-month memory plateau qualification; remaining time between the measured phases must be audited.',
'No new training consumer or fit was completed. Accuracy and economic learning require an external direct matured-event consumer and explicit authorization of all intended model outputs.'
])
(base/'receipts/ultrafast_cooperative_inference_receipt.json').write_text(json.dumps(v,indent=2)+'\n')
print('Receipt created; no quote records retained.')
