"""Collect exact run data into a compact audit receipt; not a runtime diagnostic."""
from pathlib import Path
import hashlib,json,re,statistics,sys
w=Path(sys.argv[1]).resolve()
b=Path(__file__).resolve().parents[2]
def read(p):return json.loads(p.read_text())
def digest(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
parent=w/'parent'
prior=read(parent/'receipts/paired_learning_owner_receipt.json')
def run(tag):
 log=(w/(tag+'.log')).read_text()
 d=w/tag/'lineage/native_source_graph'
 native=read(d/(tag+'.json'));source=read(d/(tag+'.source.json'))
 storage={x:{'issued':int(i),'mature':int(m),'resident':int(r),'peak':int(p),'record_bytes':int(k)} for x,i,m,r,p,k in re.findall(r'COOPERATIVE_(V1[78]) issued=(\d+) mature=(\d+) resident=(\d+) peak=(\d+).*?row_bytes=(\d+)',log)}
 match=re.search(r'NATIVE_RETENTION V16 peak=(\d+) retired=(\d+) live=(\d+)',log)
 if match:storage['V16']=dict(zip(('peak','retired','resident'),map(int,match.groups())))
 profile={x:{'calls':int(c),'ns':int(n)} for x,c,n in re.findall(r'UPSTREAM_PROFILE (\S+) calls=(\d+) ns=(\d+)',log)}
 rss=[{'quote':int(q),'rss_mib':int(v)/1048576} for q,v in re.findall(r'EXECUTION_FRONTIER quote=(\d+).*?rss_bytes=(\d+)',log)]
 data={'native':native,'end_to_end_qps':native['quotes']/source['wall_s'],'ledger':read(d/(tag+'.ledger_window.json')),'storage':storage,'profile':profile,'frontier_rss':rss}
 memory=w/(tag+'.memory.json')
 if memory.exists():
  m=read(memory);s=m['samples'];tail=s[-20:]
  data['memory']={'elapsed_s':m['elapsed_s'],'sample_count':len(s),'peak_process_rss_mib':m['max_process_rss']/1048576,'late_process_rss_median_mib':statistics.median(x['max_process_rss']/1048576 for x in tail),'late_anon_pss_median_mib':statistics.median(x['memory'].get('Pss_Anon',0)/1048576 for x in tail)}
  if len(s)>=40:
   first=s[10:30];keys=('Rss','Pss_Anon','Pss_File','Anonymous','Private_Dirty','Shared_Clean')
   def med(seq):return {k:statistics.median(x['memory'].get(k,0)/1048576 for x in seq) for k in keys}
   data['memory']['early_attribution_median_mib']=med(first);data['memory']['late_attribution_median_mib']=med(tail)
   data['memory']['attribution_delta_mib']={k:data['memory']['late_attribution_median_mib'][k]-data['memory']['early_attribution_median_mib'][k] for k in keys}
  mp=re.search(r"SINGLE_SOURCE_MAPPING \{'mappings': (\d+), 'replay_pages_released_bytes': (\d+), 'release_calls': (\d+)\}",log)
  if mp:data['memory']['owner_mapping_release']=dict(zip(('mappings','released_bytes','calls'),map(int,mp.groups())))
 if len(rss)>=12:
  first=statistics.median(s['rss_mib'] for s in rss[4:9]);last=statistics.median(s['rss_mib'] for s in rss[-5:])
  increase=last-first;span=(rss[-3]['quote']-rss[6]['quote'])/1e6
  data['limited_plateau']={'first_postwarmup_median_mib':first,'final_median_mib':last,'increase_mib':increase,'slope_mib_per_million':increase/span,'allowance_mib':16,'pass':increase<=16,'qualification':'limited observed interval; no indefinite or full-population guarantee'}
 return data
tags=('ref90','cand90a','cand90b','cand90train','ref900','cand900','cand900b','cand1800')
runs={tag:run(tag) for tag in tags if (w/tag/'lineage/native_source_graph'/f'{tag}.json').exists()}
checks={k:read(w/(k+'.json')) for k in ('compare90a','compare90b','comparetrain','compare900a','compare900b')}
assert all(c['pass_all'] for c in checks.values())
training=read(w/'cand90train/mature_stream_receipt.json')
assert training==prior['qc']['external_mature_stream']
assert sum(training['counts'].values())==91519
weights='lineage/native_source_graph/source_graph.bin';paired='execution/engine_native_trailing_owner.so'
assert digest(b/weights)==digest(parent/weights)
assert digest(b/paired)==digest(parent/paired)
assert all(x['ledger']['peak']<=1200 for x in runs.values())
projection=(w/'projection_qc.log').read_text().strip();assert 'bit_identical=true' in projection
a=runs['ref900'];c=runs['cand900b'];old=prior['runs']['direct900']['end_to_end_replay_qps']
before=a['storage'];after=c['storage']
logical=sum((before[k]['record_bytes']-after[k]['record_bytes'])*after[k]['issued'] for k in ('V17','V18'))
out={'checkpoint':'late_cooperative_owner_20261224','parent_commit':'b0474e5fd61b086324f6fb98e76eafcac3d5e572','parent_archive_sha256':digest(w/'parent.zip'),
 'mission':'Full inherited Triple Ledger system redesign; faster genuine trading intelligence through additive, highly advanced cooperative adaptive intelligence; genuine walk-forward survivability as objective.',
 'source_plane':'full-pretraining','model_family':9,'source_tape':'Coinexx real month09.bin','tape_offset':5015135,'target_qps':300000,'intermediate_qps':30000,'trade_ledger_ttl_ms':120000,'quote_cap':1200,'normal_benchmark_count':550,
 'preserved':{'paired_execution_sha256':digest(b/paired),'frozen_graph_sha256':digest(b/weights),'three_ledger_roles':True,'individual_buy_sell_and_economic_authorities':True,'model_fit':False,'no_quote_skipping':True},
 'runs':runs,'comparisons':checks,'training':{'packets':91519,'exact_parent_receipt':True,'full_receipt':training},'projection_oracle':projection,
 'rejected_split_experiment':{'real_frames':8883,'total_frames':42143,'bit_exact':True,'reference_ms':76.288,'candidate_ms':125.795,'selected':False,'reason':'Too many threshold crossings; retain existing independent exact native forest.'},
 'logical_record_payload_bytes_avoided_900k':logical,'logical_payload_qualification':'Record width difference times source issues; not process RSS, allocator traffic measurement or bytes simultaneously resident.',
 'previous_checkpoint_qps':old,'same_host_gain_percent':100*(c['end_to_end_qps']/a['end_to_end_qps']-1),'previous_checkpoint_gain_percent':100*(c['end_to_end_qps']/old-1),
 'promotion':{'passed_30k':c['end_to_end_qps']>=30000,'passed_300k':c['end_to_end_qps']>=300000,'matched_parent_5pct_speed_gate':c['end_to_end_qps']/a['end_to_end_qps']>=1.05,'promoted':False},
 'limitations':['No fresh fitting, accuracy/profit training, full population, live/MT5 qualification or independent walk-forward survivability.','The 90k profiled and 900k unprofiled runs have different timing scopes; compare only matched pairs. The longer test uses a different interval length, not a speed comparison.','The tested frozen inherited economics remain negative.','One hour finite specialist context and inherited 125s counterfactual teacher authorization are not trade ledger records; V16 retains compact source evidence with 127s offer guard. These are not proof that all historical dependence is removed.','Operational historical full-feature read ABI fails closed for V16-18; use external maturity-stream artifact for full frames.','The normal library uses AVX1 when supported, scalar fallback otherwise; actual final MT5/MQL5 CPU performance has not been measured.','Limited process memory sample is not an indefinite memory plateau. The 1.8M total RSS gate failed; anonymous PSS stayed approximately flat while file-backed PSS grew. Exact mapping attribution and remediation remain open.']}
p=b/'receipts/late_cooperative_owner_receipt.json';p.write_text(json.dumps(out,indent=2)+'\n')
print('receipt',p,'matched gain',out['same_host_gain_percent'],'logical bytes',logical)
