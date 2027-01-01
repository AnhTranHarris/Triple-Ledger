"""Compile a live-only broad owner from the frozen driver.

The archived parent owns the disconnected research forecast and extraction
program. This build preserves order, source, policy and matured parent inputs;
no shadow reciprocal survey, R61 receipt inference or H06 diagnostic scans.
"""
def production(s):
 def exact(a,b):
  nonlocal s
  assert s.count(a)==1,(a,s.count(a))
  s=s.replace(a,b)
 # Driver body receives actual order events; the observer-only Recip sink
 # had no path to any execution or model decision.
 exact('struct Issue {int d=-1,side=-1,group=0,ordinal=-1;I issued=0;Pub pub;};',
       'struct Issue {int d=-1,side=-1,ordinal=-1;};')
 exact(' Recip& links;op_sink::ReceiptSink output;',' op_sink::ReceiptSink output;')
 exact('bool publish_actual=true;Owner* owner=nullptr;', 'Owner* owner=nullptr;')
 exact(' Receiver(Recip&r,const string&out,bool publish=true):links(r),publish_actual(publish),output(out+".lifecycle",ios::binary){}',
       ' Receiver(const string&out):output(out+".lifecycle",ios::binary){}')
 a=s.index('   EventEvidence x{');b=s.index('r.active=false;++r.settled;',a)
 s=s[:a]+'   '+s[b:]
 # Replace the full research prediction/receipt graph by one serving-only
 # projection; all additive heads and frozen legacy economics stay identical.
 a=s.index('struct R61Packet {');b=s.index('struct SessionWindowNative',a)
 s=s[:a]+'''#include "../production_owner/virtual.hpp"
struct Prediction {
 DataPlane p;InheritedBank heritage;Additive model;SharedDirection&books;
 int parent_group=0;double pred[2]{};
 Prediction(const Q*q,const string&models,const string&weights,SharedDirection&b):p(q),heritage(models),model(weights),books(b){}
 bool update(Q q,int&chosen){
  if(!p.next(q))return false;
  bool eligible=q.t>=1780272000000LL;auto f=p.make(&heritage,eligible);auto y=model.predict(f);double score[2];
  for(int s=0;s<2;s++){auto*z=y.data()+s*T;score[s]=z[0]+.7*z[1]+.6*z[2]+.5*z[3]+2.5*(z[4]-.5)+.20*z[7]-.12*z[6]*min(1.,max(0.,z[5])/3.);}
  double ld=eligible?.25*(f.legacy[5]-f.legacy[4])+.55*(f.legacy[11]-f.legacy[10])+.20*(f.legacy[17]-f.legacy[16]):0;
  int g=sourceGroup(f.sources,f.primary);double a=score[0]+books.profit(g,0),b=score[1]+.4*clip(ld,-3,3)+books.profit(g,1);chosen=better(a,b);parent_group=g;pred[0]=y[0];pred[1]=y[T];return true;
 }
};
'''+s[b:]
 exact('Recip links;SharedDirection parent;Receiver sink(links,out);sink.owner=&owner;FastVirtual virt(q);HoldFrames hold(q,out);\n R61Packet r61(argv[10],argv[11],stoi(argv[12]),out);Prediction predictor(q,argv[7],argv[5],argv[6],links,r61,parent);',
       'SharedDirection parent;Receiver sink(out);sink.owner=&owner;ProductionVirtual virt(q);Prediction predictor(q,argv[5],argv[6],parent);')
 exact('Receiver correction(links,out+".corrective",false);','Receiver correction(out+".corrective");')
 exact('sink.pending={i-1,src.chosen,0,ord,q[i-1].t,{}};','sink.pending={i-1,src.chosen,ord};')
 exact('mark(0);links.expire(q[i].t);','mark(0);')
 exact('virt.advance(i,links,&parent);mark(3);hold.advance(i,sink);mark(4);','virt.advance(i,parent);mark(3);mark(4);')
 exact('int side;uint64_t hash;Pub pub{};Peer peer{};\n  bool broad=predictor.update(q[i],side,hash,pub,peer);','int side;\n  bool broad=predictor.update(q[i],side);')
 exact('op_sink::ReceiptSink trace(out+".pred",ios::binary),peers(out+".peer",ios::binary);uint64_t candidates=0,edges[3][3]{};',
       'op_sink::ReceiptSink trace(out+".pred",ios::binary);uint64_t candidates=0;')
 a=s.index('   int64_t rec[]={i,q[i].t,side,');b=s.index('\n   }\n  if(i+1<n&&broad)',a)
 s=s[:a]+'''   // Bounded decision witness is only constructed when external QC requests it.
   if(op_sink::witness()){int64_t rec[]={i,q[i].t,side,predictor.p.prior.events,predictor.p.heritage.mask,0};trace.write((char*)rec,sizeof rec);}
   ++candidates;
   /* Actual-fill callback owns native virtual training anchors. */'''+s[b:]
 exact('sink.pending={i,side,predictor.geom.reason,ord,q[i].t,pub};','sink.pending={i,side,ord};')
 # Diagnostic graph statistics do not justify preserving that graph.
 a=s.index(' ofstream receipt(out+".json");');b=s.index('\n cerr<<n',a)
 orig=s[a:b]
 start=orig[:orig.index('<<",\\"maturity\\":')]
 start+='<<",\\"production_only\\":true,\\"disconnected_reciprocal_observer\\":false,\\"research_h06_and_basis_hash\\":false,\\"r61_packets\\":0,\\"parent_virtual_maturities\\":"<<parent.state.published<<",\\"virtual_censored\\":"<<virt.censored<<",\\"virtual_pending\\":"<<virt.pending.size()<<",\\"h7_native_events\\":"<<hft.h7<<",\\"h9_native_events\\":"<<hft.h9<<",\\"h9_authority_requests\\":"<<hft.h9requests<<",\\"h7_menu_actions\\":"<<hft.h7menus<<",\\"h9_menu_actions\\":"<<hft.h9menus<<"}\\n";'
 s=s[:a]+start+s[b:]
 # Production ABI cannot accidentally run in archive mode.
 exact('if(!source||n<2)return nullptr;','if(!source||n<2||!op_sink::operational())return nullptr;')
 # Do not link the offline H06 scan or legacy training extraction into the executable.
 return s
