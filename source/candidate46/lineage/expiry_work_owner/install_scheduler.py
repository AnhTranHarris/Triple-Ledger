from pathlib import Path
import sys
s=Path(sys.argv[1])
def edit(name,fn):
 p=s/name;x=p.read_text();y=fn(x)
 if y==x:raise RuntimeError(name)
 if p.is_symlink():p.unlink()
 p.write_text(y)
def one(x,a,b):
 if x.count(a)!=1:raise RuntimeError((a,x.count(a)))
 return x.replace(a,b)
def agenda(x):
 x=one(x,'#include <vector>','#include <vector>\n#include <array>')
 x=one(x,'namespace tl_chrono {','''namespace tl_chrono {
// One causal due-frontier owner. A quote advances the group once.
// Mutations publish the changed subscription, including those between phases;
// this preserves same-quote ordering without precomputing stale wake masks.
class Dispatch {
 static constexpr int64_t never=std::numeric_limits<int64_t>::max();
 std::array<int64_t,6> deadlines{never,never,never,never,never,never};
 int64_t earliest=never,now=-1;
 uint8_t always=0,gaps=0,mask=0;bool gap=false;
 void recompute(){earliest=*std::min_element(deadlines.begin(),deadlines.end());}
public:
 bool bound=false;uint64_t quotes=0,deliveries=0;
 void begin(int64_t t,bool g){now=t;gap=g;++quotes;mask=always|(gap?gaps:0);if(earliest<=t)for(unsigned k=0;k<6;++k)if(deadlines[k]<=t)mask|=uint8_t(1u<<k);}
 void update(unsigned k,int64_t t,uint8_t flags){
  auto bit=uint8_t(1u<<k);auto old=deadlines[k];deadlines[k]=t;
  always=uint8_t((always&~bit)|((flags&3)?bit:0));
  gaps=uint8_t((gaps&~bit)|((flags&4)?bit:0));
  if(t<earliest)earliest=t;else if(old==earliest&&t>old)recompute();
  mask=uint8_t((mask&~bit)|(((always&bit)||(gap&&(gaps&bit))||t<=now)?bit:0));
 }
 bool due(unsigned k)const{return (mask&(1u<<k))!=0;}
 void report()const{std::fprintf(stderr,"CHRONO_DISPATCH quotes=%llu delivered=%llu skipped=%llu\\n",(unsigned long long)quotes,(unsigned long long)deliveries,(unsigned long long)(6*quotes>=deliveries?6*quotes-deliveries:0));}
};
''')
 x=one(x,'uint8_t any=0;','uint8_t any=0;Dispatch* dispatch=nullptr;unsigned subscription=0;\n void publish(){if(dispatch)dispatch->update(subscription,earliest,any);}')
 x=one(x,'any|=s.flags;}}','any|=s.flags;}publish();}')
 x=one(x,'void clear(){slots.clear();earliest=never;any=0;}','void clear(){slots.clear();earliest=never;any=0;publish();}')
 x=one(x,'peak=std::max<uint64_t>(peak,size());}','peak=std::max<uint64_t>(peak,size());publish();}')
 x=one(x,'wakes+=due.size();return due;','wakes+=due.size();publish();return due;')
 x=one(x,'template<class Needs>void verify','''void bind(Dispatch&d,unsigned k){dispatch=&d;subscription=k;publish();}
 const std::vector<size_t>& deliver(int64_t t,bool gap=false,bool force=false){
  static const std::vector<size_t> empty;
  if(dispatch&&!force&&!dispatch->due(subscription))return empty;
  if(dispatch)++dispatch->deliveries;
  return ready(t,gap);
 }
 template<class Needs>void verify''')
 return x
edit('chronological_agenda.hpp',agenda)
def owner(x):
 x=one(x,'tl_chrono::Agenda v8_frames,v8_probes;','tl_chrono::Dispatch chrono_dispatch;tl_chrono::Agenda v8_frames,v8_probes;')
 x=one(x,'event_agenda.report("V11_events");','event_agenda.report("V11_events");chrono_dispatch.report();')
 x=one(x,'agenda.ready(q[j].t,gap)','agenda.deliver(q[j].t,gap,chronological_check)')
 x=one(x,'const auto&due=agenda.ready(q[j].t)','const auto&due=agenda.deliver(q[j].t,false,chronological_check)')
 x=one(x,'event_agenda.ready(q[j].t)','event_agenda.deliver(q[j].t,false,chronological_check)')
 x=one(x,'frame_path_agenda.ready(q[j].t)','frame_path_agenda.deliver(q[j].t,false,chronological_check)')
 x=one(x,'void observe_probes(const Q*q,int j){evidence.begin','''void observe_probes(const Q*q,int j){
 if(!chrono_dispatch.bound){transition_frames.bind(chrono_dispatch,0);transition_probes.bind(chrono_dispatch,1);v8_frames.bind(chrono_dispatch,2);v8_probes.bind(chrono_dispatch,3);frame_path_agenda.bind(chrono_dispatch,4);event_agenda.bind(chrono_dispatch,5);chrono_dispatch.bound=true;}
 chrono_dispatch.begin(q[j].t,j>0&&q[j].t-q[j-1].t>2000);
 evidence.begin''')
 return x
edit('aovl_native.hpp',owner)
