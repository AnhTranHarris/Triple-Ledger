import hashlib,json,re,statistics
from pathlib import Path
b=Path('edge_candidate')
def load(p):return json.loads(Path(p).read_text())
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def src(tag):return load(Path(tag)/'lineage/native_source_graph'/(tag+'.source.json'))
def qps(tag,n):return n/src(tag)['wall_s']
def counters(tag,key):
 return [dict((k,int(v)) for k,v in re.findall(r'(\w+)=(\d+)',l)) for l in re.findall(r'^'+key+r' (.+)$',Path(tag+'.log').read_text(),re.M)]
def memory(tag):
 s=load(tag+'.memory.json')['samples'];valid=[x for x in s if x.get('Rss',0)>128*2**20];warm=[x for x in valid if x['seconds']>=30]
 if len(warm)<10:return {'pass':False,'reason':'replay worker not sampled sufficiently'}
 rss=[x['Rss']/2**20 for x in warm];anon=[x['Pss_Anon']/2**20 for x in warm];file=[x['Pss_File']/2**20 for x in warm]
 return {'pass':max(rss)-min(rss)<=16 and max(anon)-min(anon)<=16,'warm_samples':len(warm),'peak_worker_rss_mib':max(x['Rss']/2**20 for x in valid),'post_warmup_rss_mib':[min(rss),max(rss)],'post_warmup_anon_pss_mib':[min(anon),max(anon)],'post_warmup_file_pss_mib':[min(file),max(file)],'rss_first_to_last_5_sample_mean_delta_mib':statistics.mean(rss[-5:])-statistics.mean(rss[:5]),'threshold_mib':16}
tags={'protected1800':1800000,'prior1800':1800000,'edge1800a':1800000,'edge1800b':1800000,'prior90':90000,'edge90':90000,'priorstress':90000,'edgestress':90000,'priortrain':90000,'edgetrain':90000}
q={t:qps(t,n) for t,n in tags.items()}
pairs=[('edge90','prior90'),('edge1800a','prior1800'),('edge1800b','prior1800'),('edgestress','priorstress'),('edgetrain','priortrain')]
comp={t:load('compare_'+t+'.json') for t,a in pairs}
wit={}
for t,a in pairs:
 p=Path(a)/'lineage/native_source_graph';z=Path(t)/'lineage/native_source_graph'
 wit[t]={f.name[len(a):]:f.read_bytes()==(z/(t+f.name[len(a):])).read_bytes() for f in p.glob(a+'*.witness')}
train=load('edgetrain/mature_stream_receipt.json');train_eq=train==load('priortrain/mature_stream_receipt.json')
m={t:memory(t) for t in ('edge1800a','edge1800b')}
window={t:load(Path(t)/'lineage/native_source_graph'/(t+'.ledger_window.json')) for t in ('edge90','edge1800a','edge1800b')}
seq={t:counters(t,'SOURCE_SEQUENCE_AGGREGATE') for t in ('prior90','edge90','prior1800','edge1800a','edge1800b')}
paths={t:counters(t,'SOURCE_RANGE_OWNER') for t in ('prior90','edge90','prior1800','edge1800a','edge1800b')}
gates={'repeat_speed_exceeds_historical_and_same_host':min(q['edge1800a'],q['edge1800b'])>max(24553.25988000886,q['prior1800'],q['protected1800']),'all_57_operational_checks':all(x['pass_all'] and x['matched']==57 for x in comp.values()),'all_14_witnesses':all(len(x)==14 and all(x.values()) for x in wit.values()),'training_packet_exact':train_eq,'memory_plateau':all(x['pass'] for x in m.values()),'ledger_cap':all(x['peak']<=1200 and x['resident']<=1200 for x in window.values()),'shared_feature_visit_reduction':all(seq[t][0]['raw_visits']<seq['prior1800'][0]['raw_visits'] and paths[t][0]['raw_visits']<paths['prior1800'][0]['raw_visits'] for t in ('edge1800a','edge1800b')),'exact_unit_tests':'PASS exact chronological aggregates' in Path('seq_new.log').read_text() and 'PASS sequence and transition fields' in Path('path_test.log').read_text()}
status='research_accepted_speed_behavior_memory_training' if all(gates.values()) else 'research_unpromoted_regression_gate'
artifact_names=['candidate/engine_aovl_historical_independence.so','candidate/finite_routes.so','training/engine_aovl_mature_training.so','lineage/native_source_graph/source_graph.so','lineage/native_late_source/owner.so','lineage/event_policy_plane/geometry.so','execution/engine_native_trailing_owner.so','lineage/single_execution_owner/owner.so']
r=dict(checkpoint='exact_edge_reuse_20261225',status=status,protected_parent_commit='30b8354ee9a53bb385b023925f5d789052146e22',research_parent_commit='98763d637b80f92cfe94fef60086f46cf258b565',source_patch_commit='367cbf373ec145390d36d0972e3833948a1a7571',rejected_experiment_commit='ed52e7c28a24d443b3c185ac114b22e7f50515e1',historical_qps={'protected':23844.55,'research_candidate':24553.25988000886},qps=q,gates=gates,operational=comp,witnesses=wit,training=train,training_equal=train_eq,training_events=sum(train['counts'].values()),memory=m,ledger=window,sequence=seq,range=paths,unit_logs={t:Path(t).read_text() for t in ('seq_old.log','seq_new.log','path_test.log')},weights_changed=False,fit_called=False,walk_forward_validated=False,mt5_qualified=False,limitations=['Full inherited pretraining plane, one September tape interval; not entire 71.8M population or walk-forward profitability.','Inherited compact longer-horizon market state and training-only evidence beyond 120s are not eliminated by this pass.','No allocator changes from rejected broad redesign carried into this alternate. Its allocation reduction is not credited to this build.','Paired native execution artifacts unchanged; remaining independent agenda checks require measured CPU investigation.','The $950 single-slot stress fixture is artificial and separate.','Protected and prior research archives untouched. Engineering gate is not live trading promotion.'],artifact_hashes={k:sha(b/k) for k in artifact_names})
p=b/'receipts/exact_edge_reuse_receipt.json';p.write_text(json.dumps(r,indent=2)+'\n')
print(status,json.dumps(gates),json.dumps(q))
