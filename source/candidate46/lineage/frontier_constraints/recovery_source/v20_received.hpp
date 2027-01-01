#pragma once
#ifdef TL_MATURE_STREAM
#include "mature_sink.hpp"
#endif
#include "source_records.hpp"
#include "passage_owner.hpp"
#include <map>
namespace hgaovl20 {
using namespace std;
using hgaovl19::Flow;
struct MarkTable{tl_continuity::SparseCount<10> m;void upd(int k,double decay,int64_t now){m.add(now,now,decay,{{size_t(k),1},{9,1}});}void emit(float*&p,int64_t now,double decay,const MarkTable*prior=nullptr){m.expire(now);const double denom=m.get(9)+(prior?8:9), prior_mass=prior?prior->m.get(9)+9:1;for(int k=0;k<9;k++)*p++=(m.get(k)+(prior?8*(prior->m.get(k)+1)/prior_mass:1))/denom;}};
struct Hazard{MarkTable global;array<MarkTable,9> coarse;array<MarkTable,729> fast,slow;int last=4,prev=4,key=0;bool ready=false;double sp=1,dt=100,vol=1;int64_t bt=0,at=0;int run=0;double surprise_probability=1.;bool surprise_valid=false;int bdir=0,adir=0;array<double,5> aux{};int64_t sweep=-1;tl_continuity::EMA<3> dynamics;tl_continuity::EMA<5> auxiliary;bool started=false;tl_continuity::Streak streak;
void expire(int64_t now){if(now<sweep)return;sweep=tl_minute::next_cutoff(now);global.m.expire(now);for(auto&x:coarse)x.m.expire(now);for(auto&x:fast)x.m.expire(now);for(auto&x:slow)x.m.expire(now);}
void empty_gap(int64_t now){last=prev=4;key=0;ready=false;sp=1;dt=100;vol=1;bt=at=now;run=bdir=adir=0;streak.clear();surprise_probability=1.;surprise_valid=false;aux.fill(0);dynamics.expire(now,.01);auxiliary.expire(now,.03);started=false;}

void add(const Q&q,const Q&p){expire(q.t);if(q.t-p.t>tl_market::horizon){empty_gap(q.t);return;}if(!started){dynamics.seed(p.t,{1.,100.,1.});auxiliary.seed(p.t,{});started=true;}dynamics.expire(q.t,.01);sp=dynamics.get(0,1);dt=dynamics.get(1,100);int b=q.b-p.b,a=q.a-p.a;int bs=(b>0)-(b<0),as=(a>0)-(a<0),k=(bs+1)*3+as+1;double gap=q.t-p.t,s=q.a-q.b;if(ready){auto &u=fast[key];u.m.expire(q.t);surprise_probability=(u.m.get(k)+1)/(u.m.get(9)+9);surprise_valid=true;global.upd(k,.9995,q.t);coarse[last].upd(k,.995,q.t);u.upd(k,.97,q.t);slow[key].upd(k,.997,q.t);}prev=last;last=k;int sb=s<sp*.8?0:s>sp*1.25?2:1;int gb=gap<dt*.5?0:gap>dt*2?2:1;key=((prev*9+last)*3+sb)*3+gb;ready=true;dynamics.add(q.t,.01,{s,gap,double(abs(b)+abs(a))});if(b){bt=q.t;bdir=bs;}if(a){at=q.t;adir=as;}int sg=(b+a>0)-(b+a<0);run=int(std::clamp<int64_t>(streak.add(q.t,sg),-1000000,1000000));array<double,5> v={double(b!=0&&a==0)*bs,double(a!=0&&b==0)*as,double(abs(b)+abs(a)),double(sg*(b!=0||a!=0)),double(sg*(abs(b)+abs(a)))};auxiliary.add(q.t,.03,v);if(bt&&q.t-bt>tl_continuity::horizon){bt=q.t-tl_continuity::horizon;bdir=0;}if(at&&q.t-at>tl_continuity::horizon){at=q.t-tl_continuity::horizon;adir=0;}}
void emit(float*&p,const Q&q,array<Flow,3>&flow){if(started){sp=dynamics.get(0,1);vol=dynamics.get(2,1);for(int i=0;i<5;i++)aux[i]=auxiliary.get(i);}const double surprise=surprise_valid?-log(surprise_probability):0.;global.emit(p,q.t,.9995);coarse[last].emit(p,q.t,.995,&global);fast[key].emit(p,q.t,.97,&coarse[last]);slow[key].emit(p,q.t,.997,&coarse[last]);for(auto &f:flow)f.emit(p);*p++=log1p(max<int64_t>(0,q.t-bt))/12;*p++=log1p(max<int64_t>(0,q.t-at))/12;*p++=bdir;*p++=adir;*p++=tanh(run/8.);*p++=surprise/5;*p++=asinh((q.a-q.b-sp)/(1+sp));*p++=log1p(vol)/8;*p++=aux[0];*p++=aux[1];*p++=aux[3];*p++=aux[4]/(1+aux[2]);}
};

struct Stat{tl_continuity::SparseCount<5> m;void update(int y,double dt,double decay,int64_t now,int64_t anchor){m.add(now,anchor,decay,{{size_t(y),1},{3,1},{4,dt}});}void emit(float*&x,int64_t now,double decay,const Stat*prior=nullptr){m.expire(now);const double mass=m.get(3),denom=mass+(prior?6:3),prior_mass=prior?prior->m.get(3)+3:1;for(int y=0;y<3;y++)*x++=(m.get(y)+(prior?6*(prior->m.get(y)+1)/prior_mass:1))/denom;*x++=(m.get(4)+1)/(mass+1);}};
struct Horizon{Stat global;array<Stat,27> coarse;array<Stat,243> fine;int64_t sweep=-1;long long learned=0,firstB=0,firstS=0,none=0,expired=0;void expire(int64_t now){if(now<sweep)return;sweep=tl_minute::next_cutoff(now);global.m.expire(now);for(auto&v:coarse)v.m.expire(now);for(auto&v:fine)v.m.expire(now);}void learn(int c,int f,int y,double duration,int64_t now,int64_t anchor){if(y<0){expired++;return;}global.update(y,duration,.999,now,anchor);coarse[c].update(y,duration,.995,now,anchor);fine[f].update(y,duration,.98,now,anchor);learned++;none+=y==0;firstB+=y==1;firstS+=y==2;}void emit(float*&x,int c,int f,int64_t now){global.emit(x,now,.999);coarse[c].emit(x,now,.995,&global);fine[f].emit(x,now,.98,&coarse[c]);}};
constexpr int WIDTH=696,POLICIES=40,TARGETS=17;
using FrameFn=int(*)(int,int,int,int,int64_t,int64_t,int64_t,int,int,const int32_t*,const float*,const float*,const float*,double*,int32_t*,float*);
struct Record{int origin=-1,d=-1,f=-1,k=0,m=0,pop=-1,mask=0,eligible=0,mature=-1;array<int32_t,2>p{};
#ifdef TL_MATURE_STREAM
 static constexpr size_t retained_width=WIDTH;
#else
 static constexpr size_t retained_width=0;
#endif
 array<double,retained_width>x{};
 double* feature_output(){if constexpr(retained_width==WIDTH)return x.data();else return nullptr;}array<int32_t,POLICIES>offer{},admit{};array<float,POLICIES>priority{};array<float,TARGETS>y{};};

class Connection{
 array<float,72> hazard_market{};bool hazard_ready=false;tl_source_records::Sequence<int64_t> sg,ab,sp_sum;Hazard hz;array<Horizon,6>h;tl_passage::Owner live;int month=-1,start=0,received=-1;size_t processed=0,settled=0;FrameFn frame=nullptr;
#ifdef TL_MATURE_STREAM
 tl_source_records::Sequence<Record> rows;
#else
 tl_source_records::CurrentBatch<Record,17> rows;
#endif
 tl_source_records::Sequence<int> own;int64_t next_selected_prune=0;array<array<int64_t,3>,POLICIES>slots{};// One chronological origin identity; 40 independent admission authorities.
 static_assert(POLICIES<=64);map<int,uint64_t>selected;
 void reset_month(int j,int m){month=m;start=j;sg.clear();ab.clear();sp_sum.clear();hz=Hazard{};h={};live.clear();for(auto&s:slots)s.fill(-1);selected.clear();}
 array<float,104> passage(const SourceQuoteView&q,int d,int index){
auto now=q[d];int recent=int(lower_bound(q.begin()+max(0,d-1024),q.begin()+d+1,now.t-tl_market::horizon,[](const Q&v,int64_t t){return v.t<t;})-q.begin());auto past=q[max(recent,d-1)];int db=now.b-past.b,da=now.a-past.a,mark=((db>0)-(db<0)+1)*3+((da>0)-(da<0)+1);int lo=max(recent,d-16);double drift=now.b+now.a-q[lo].b-q[lo].a,activity=ab[d]-ab[lo],spread=now.a-now.b;int direction=(drift>0)-(drift<0)+1;int c=mark*3+direction;double mean_sp=(sp_sum[d]-sp_sum[lo])/double(max(1,d-lo));int sb=spread<mean_sp*.85?0:spread>mean_sp*1.2?2:1;double eff=abs(drift)/(activity+1);int vb=eff<.2?0:eff>.6?2:1;int fine=c*9+sb*3+vb;array<float,104> x{};float *p=x.data();for(auto &a:h){a.emit(p,c,fine,now.t);} // no current or future label enters emitted features
for(int w:{16,64,256,1024}){int j=max(recent,d-w);double m0=q[j].b+q[j].a,m=now.b+now.a;double aa=ab[d]-ab[j],s=sg[d]-sg[j],sp=(sp_sum[d]-sp_sum[j])/double(max(1,d-j));double hi=m,low=m,area=0,pm=m0;for(int k=1;k<=8;k++){auto &v=q[j+(d-j)*k/8];double z=v.b+v.a;hi=max(hi,z);low=min(low,z);area+=z-(m0+(m-m0)*k/8.);pm=z;}*p++=(m-m0)/(aa+1);*p++=s/max(1,d-j);*p++=(2*m-hi-low)/(hi-low+1);*p++=asinh((m-m0)/(sp+1));*p++=asinh((spread-sp)/(sp+1));*p++=log1p(aa/max(1,d-j))/6;*p++=log1p(double(now.t-q[j].t))/14;*p++=asinh(area/(hi-low+1));}if(p!=x.data()+104)throw runtime_error("feature width");live.issue(d,index,c,fine,now.t,now.b,now.a);return x;}
 void advance_passage(int j,const SourceQuoteView&q){int d=j-start;const auto&now=q[d];live.advance(d,now.t,now.b,now.a,now.t-q[d-1].t>2000,[&](int k,int record,int c,int f,int y,float duration,int64_t anchor){h[k].learn(c,f,y,duration,now.t,anchor);
#ifdef TL_MATURE_STREAM
 auto&r=rows[record];r.y[5+2*k]=y;r.y[6+2*k]=duration;
#endif
 });for(auto&a:h)a.expire(now.t);}
 void emit(const Q*q,int j,const hgaovl19::Record&a,const hgaovl17::Connection&parent,const SourceQuoteView&qmonth,array<Flow,3>&flow){size_t id=rows.size();Record&r=rows.emplace_back();r.origin=a.origin;r.d=a.d;r.f=a.f;r.k=a.k;r.m=a.m;r.pop=a.pop;r.mask=a.mask;r.p=a.p;r.eligible=a.eligible;r.y.fill(numeric_limits<float>::quiet_NaN());if(!hazard_ready){float*p=hazard_market.data();hz.emit(p,q[a.d],flow);if(p!=hazard_market.data()+72)throw logic_error("V20 hazard width");hazard_ready=true;}auto g=parent.source_frame(a.origin);if(!g)throw logic_error("V20 origin");const auto&reg=g->regime;array<float,104>px{};if(a.k==0)px=passage(qmonth,a.d-start,id);else px.fill(numeric_limits<float>::quiet_NaN());if(!frame(r.m,r.origin,r.d,r.k,q[r.origin].t,q[r.d].t,q[j].t,r.pop,r.eligible,r.p.data(),hazard_market.data(),reg.data(),px.data(),r.feature_output(),r.offer.data(),r.priority.data()))throw logic_error("V20 frame");r.admit.fill(-1);}
public:
 bool enabled()const{return frame!=nullptr;}void bind(FrameFn a){if(!a||frame||received>=0)throw logic_error("V20 bind");frame=a;}
 void observe(const Q*q,int j,hgaovl19::Connection&prior,const hgaovl17::Connection&parent,int m,const SourceQuoteView&qmonth,const SourceQuoteView&after){if(!frame)return;if(received>=0&&j!=received+1)throw logic_error("V20 frontier");received=j;hazard_ready=false;if(m!=month)reset_month(j,m);size_t first=rows.size();const size_t previous_processed=processed;while(processed<prior.count(false)){auto&a=prior.source_frame(processed);if(a.f!=j)throw logic_error("V20 stage frontier");emit(q,j,a,parent,qmonth,prior.market_flow());++processed;}
 if(processed!=previous_processed)prior.release_through(processed);
 if(first<rows.size()){
  array<int,POLICIES>best,slot;best.fill(-1);array<float,POLICIES>val;val.fill(-numeric_limits<float>::infinity());
  uint64_t free_mask=0;
  for(int v=0;v<POLICIES;v++){auto&s=slots[v];auto it=min_element(s.begin(),s.end());if(*it<q[j-1].t){free_mask|=uint64_t(1)<<v;slot[v]=int(it-s.begin());}}
  if(free_mask)for(size_t i=first;i<rows.size();i++){auto&r=rows[i];if(!r.eligible)continue;
   const auto it=selected.find(r.origin);uint64_t active=free_mask&~(it==selected.end()?uint64_t(0):it->second);
   while(active){int v=__builtin_ctzll(active);active&=active-1;if(r.offer[v]>=0&&r.priority[v]>val[v]){best[v]=int(i);val[v]=r.priority[v];}}
  }
  for(int v=0;v<POLICIES;v++)if(best[v]>=0){auto&r=rows[best[v]];r.admit[v]=r.offer[v];selected[r.origin]|=uint64_t(1)<<v;slots[v][slot[v]]=q[j].t+30000;}
 }
 auto v=q[j];if(!qmonth.empty()){auto p=qmonth.back();hz.add(v,p);int delta=v.b+v.a-p.b-p.a;sg.push_back(sg.back()+(delta>0)-(delta<0));ab.push_back(ab.back()+abs(delta));sp_sum.push_back(sp_sum.back()+v.a-v.b);}else{sg.push_back(0);ab.push_back(0);sp_sum.push_back(v.a-v.b);}if(sg.resident()>1025){sg.pop_front();ab.pop_front();sp_sum.pop_front();}if(after.size()>1)advance_passage(j,after);
#ifdef TL_MATURE_STREAM
 while(settled<prior.count(true)){int k=prior.source_mature(settled++);auto&a=prior.source_frame(k);auto&r=rows[k];if(a.mature!=j)throw logic_error("V20 maturity frontier");for(int i=0;i<5;i++)r.y[i]=a.y[i];r.mature=j;
#ifdef TL_MATURE_STREAM
tl_mature::send(20,0,r.origin,r.d,r.f,r.k,r.m,j,q[r.d].t,q[r.f].t,q[j].t,r.pop,r.x,r.p,r.offer,r.admit,r.priority,r.y,r.mask,r.eligible);
#endif
own.push_back(k);}
#endif
 }
 void release_through(size_t end){
#ifndef TL_MATURE_STREAM
 if(end!=rows.size())throw logic_error("V20 undelivered source frame");rows.release(end);
#endif
 }
 const Record& source_frame(size_t k)const{return rows.at(k);}
 int source_mature(size_t k)const{return own.at(k);}
 void retire(const Q*q,int64_t stable){while(!rows.empty()){const auto&r=rows.front();if(stable-q[r.f].t<=120000)break;rows.pop_front();}while(!own.empty()&&!rows.contains(own.front()))own.pop_front();if(stable>=next_selected_prune){next_selected_prune=stable+1000;while(!selected.empty()&&stable-q[selected.begin()->first].t>120000)selected.erase(selected.begin());}}
 void report()const{fprintf(stderr,"V20_PASSAGE_OWNER issued=%llu common_visits=%llu independent_visits_avoided=%llu mature=%llu peak=%llu\n",(unsigned long long)live.issued,(unsigned long long)live.visits,(unsigned long long)(live.independent_visits-live.visits),(unsigned long long)live.matured,(unsigned long long)live.peak);size_t ids=0;for(const auto&entry:selected)ids+=__builtin_popcountll(entry.second);fprintf(stderr,"COOPERATIVE_V20 issued=%zu mature=%zu resident=%zu peak=%zu teachers_resident=%zu selected_resident=%zu row_bytes=%zu\n",rows.size(),own.size(),rows.resident(),rows.peak,own.resident(),ids,sizeof(Record));}
 size_t count(bool m)const{return m?own.size():rows.size();}
 bool read(bool mat,int k,int64_t c,int64_t*m,double*x,int32_t*o,float*pr,float*y,int32_t*p)const{if(!frame||k<0||size_t(k)>=count(mat)||c>received||c<0||!m||!x||!o||!pr||!y||!p)return false;if(mat&&!own.contains(k))return false;size_t id=mat?size_t(own[k]):size_t(k);if(!rows.contains(id))return false;const auto&r=rows[id];if constexpr(Record::retained_width!=WIDTH)return false;if(r.f>c||(mat&&(r.mature<0||r.mature>=c)))return false;m[0]=r.origin;m[1]=r.d;m[2]=r.f;m[3]=r.k;m[4]=r.mature>=0&&r.mature<c?r.mature:-1;m[5]=r.pop;m[6]=r.mask;m[7]=r.m;m[8]=r.eligible;copy(r.x.begin(),r.x.end(),x);copy(r.offer.begin(),r.offer.end(),o);copy(r.admit.begin(),r.admit.end(),o+POLICIES);copy(r.priority.begin(),r.priority.end(),pr);copy(r.p.begin(),r.p.end(),p);if(m[4]>=0)copy(r.y.begin(),r.y.end(),y);else fill(y,y+TARGETS,numeric_limits<float>::quiet_NaN());return true;}
};
}
