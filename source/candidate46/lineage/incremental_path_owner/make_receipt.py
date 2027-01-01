"""Summarize actual completed QC runs, including performance non-promotion."""
import ast,json,re,hashlib,sys
from pathlib import Path
root=Path(sys.argv[1]).resolve();b=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(b/'lineage/execution_event_owner'))
from grade import plateau
def read(p):return json.loads((root/p).read_text())
def run(folder,tag):
 d=root/folder/'lineage/native_source_graph'
 return dict(metrics=json.loads((d/(tag+'.json')).read_text()),ledger=json.loads((d/(tag+'.ledger_window.json')).read_text()))
def perf(log):
 s=(root/log).read_text()
 raw=re.search(r'^ROLLING_BROAD_PATH (.*)$',s,re.M)[1]
 r={k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',raw)}
 m=re.search(r'^WHOLE_OWNER_PHASE_NS (.*)$',s,re.M)
 if m:r['owner_phase_ns']=ast.literal_eval(m[1])
 m=re.search(r'^SINGLE_SOURCE_MAPPING (.*)$',s,re.M)
 if m:r['shared_mapping']=ast.literal_eval(m[1])
 return r
a=run('reference90','ref90');c=run('final90','final90');long=run('final1200','final1200');stress=run('stress24000','stress24000')
old=read('previous_audit_receipt.json')
keys=[k for k in old['whole_replay'] if k not in ('setup_s','execution_s','qps','resident_qps','qps_including_setup')]
same={k:old['whole_replay'][k]==long['metrics'].get(k) for k in keys};same['ledger_window']=old['ledger_window']==long['ledger']
mem=read('final1200.memory.json');samples=[x for x in mem['samples'] if x['frontier'] and x['maps'] and x['tape_mapping_count']]
chosen=[]
for q in (50000,250000,450000,550000,1000000,1150000):
 z=min(samples,key=lambda a:abs(a['frontier']-q));m=z['maps']
 chosen.append(dict(frontier=z['frontier'],rss_mib=z['rss_bytes']/2**20,anonymous_mib=sum(k['anon_kib'] for k in m.values())/1024,tape_rss_mib=m.get('quote_tape',{}).get('rss_kib',0)/1024,tape_mappings=z['tape_mapping_count']))
pl=plateau(root/'final1200.log')
d=dict(checkpoint='incremental_path_owner_20261224',parent_commit='e57dd2afd4311a1e5b8d53fa9f7ecb132231f03f',parent_bundle_sha256='b809aead29dcde703a61f0b8c21bb00b3cd90b58b6e54df280a9ce2beb13c1ad',audit_sha256='57a2ab9d398e4b2e4926c8a5a4cdd2fd0d451ab2436714286c2dcc1ff0edbcf3',contract=dict(ledger_ttl_ms=120000,ledger_quote_cap=1200,informational_benchmark=550,source_mapping_count=1,R03_changed=False,models_changed=False,source_market_horizon_ms=3600000,raw_v11_quote_copy_bytes=0,original_model_family_epoch_preserved=True),
 component_v11=(root/'v11_qc.log').read_text().strip(),component_path=(root/'path_qc.log').read_text().strip(),
 matched_90k=dict(reference=a,candidate=c,parity=read('final90.parity.json'),reference_path=perf('reference90.log'),candidate_path=perf('final90.log')),
 sustained_1200k=dict(candidate=long,prior_summary_match=same,prior_qps=old['whole_replay']['qps'],candidate_path=perf('final1200.log'),previous_path_raw_increments=13421283,peak_RSS_mib=mem['peak_rss']/2**20,prior_peak_RSS_mib=old['peak_rss_mib'],memory_samples=chosen,prior_memory_samples=old['memory_summary'],full_wall_s=mem['total_wall_s'],plateau={k:v for k,v in pl.items() if k!='frontiers'}),
 overload_100qps=dict(synthetic_clock=True,run=stress,path=perf('stress24000.log')),
 limitations=['No 30k QPS or economic/walk-forward/MT5 promotion; 1.2M ending balance 713 cents, identical to failed prior outcome.','Matched 90k measured on same host sequentially, one trial per candidate, instrumented; prior 1.2M from previous audit/environment is not controlled speed comparison.','Fixed path cache 876448 B vs former 34072 B; still fixed, independent of replay duration.','Mapping advisory releases 18,587,648 bytes cumulatively; old file-backed pages can refault; tape RSS still increases. No claim all historical reads eliminated.','Other authorized source-market state and finite adaptive summaries use separate 1h contract, not the ledger cap. V11 retains no copy, references bounded age/16-quote lag; stress active view >1200 is market source, not ledger data.','V11 original source-family reset deliberately preserved; in authorized deployment family index may stay fixed across months. No arbitrary reset or new training.','Remaining per-quote specialist callbacks, raw V6/V7/V11 broad feature and model costs, rank and summary joins require measured follow-up.' ],
 promotion=False)
assert all(same.values()) and d['matched_90k']['parity']['pass_all'] and pl['rss_plateau_pass']
assert stress['ledger']['peak']==1200 and stress['ledger']['count_retired']==22800 and stress['metrics']['quotes']==24000
(b/'receipts/incremental_path_owner_receipt.json').write_text(json.dumps(d,indent=2)+'\n')
print('PASS matched90',d['matched_90k']['parity']['matched'],'long summary',sum(same.values()),'memory slope',pl['slope_mib_per_million_quotes'],'overload cap',stress['ledger']['peak'],'promotion',d['promotion'])
