"""Install checked demand-based account publication and V20 admission owner."""
from pathlib import Path
import sys
s=Path(sys.argv[1])
def edit(name, changes):
 p=s/name
 t=p.read_text()
 for a,b in changes:
  if t.count(a)!=1:raise RuntimeError((name,a,t.count(a)))
  t=t.replace(a,b)
 if p.is_symlink():p.unlink()
 p.write_text(t)
a=s/'owner_abi.hpp'
if 'OwnerSourceViews' not in a.read_text():
 if a.is_symlink():
  t=a.read_text();a.unlink();a.write_text(t)
 with a.open('a') as f:f.write('\nusing OwnerSourceViews=int(*)(void*,int,int64_t,int64_t*,int64_t*,OwnerSnapshot*);\n')
edit('engine_aovl.cpp',[
 ('OwnerViews owner_views=nullptr','OwnerSourceViews owner_views=nullptr'),
 ('OwnerStep step,OwnerViews views,void*ctx','OwnerStep step,OwnerSourceViews views,void*ctx'),
 ('loss_views.data()+packet_slot(k)*hg41::View{}.size()))throw std::logic_error("authoritative book view");','loss_views.data()+packet_slot(k)*hg41::View{}.size(),&owner_snapshot))throw std::logic_error("authoritative book view");\n     if(owner_snapshot.bal!=st.bal)throw std::logic_error("authoritative balance continuity");'),
 ('auto mark_equity=[&](int j){double eq=st.bal,margin=0;','bool source_mark_seen=false;double source_mark_balance=0.;\n auto mark_equity=[&](int j){if(operational_source){if(!open.empty())throw std::logic_error("source owns no positions");if(source_mark_seen&&source_mark_balance==st.bal)return std::pair<double,double>(st.bal,0.);source_mark_seen=true;source_mark_balance=st.bal;}double eq=st.bal,margin=0;')
])
edit('v20_received.hpp',[
 ('#include "passage_owner.hpp"','#include "passage_owner.hpp"\n#include <map>'),
 ('double surprise=0;','double surprise_probability=1.;bool surprise_valid=false;'),
 ('streak.clear();surprise=0;','streak.clear();surprise_probability=1.;surprise_valid=false;'),
 ('dt=dynamics.get(1,100);vol=dynamics.get(2,1);int b=', 'dt=dynamics.get(1,100);int b='),
 ('surprise=-log((u.m.get(k)+1)/(u.m.get(9)+9));','surprise_probability=(u.m.get(k)+1)/(u.m.get(9)+9);surprise_valid=true;'),
 ('sp=dynamics.get(0,1);dt=dynamics.get(1,100);vol=dynamics.get(2,1);if(b)', 'if(b)'),
 ('auxiliary.add(q.t,.03,v);for(int j=0;j<5;j++)aux[j]=auxiliary.get(j);','auxiliary.add(q.t,.03,v);'),
 ('array<Flow,3>&flow){global.emit','array<Flow,3>&flow){if(started){sp=dynamics.get(0,1);vol=dynamics.get(2,1);for(int i=0;i<5;i++)aux[i]=auxiliary.get(i);}const double surprise=surprise_valid?-log(surprise_probability):0.;global.emit'),
 ('array<set<int>,POLICIES>selected;','// One chronological origin identity; 40 independent admission authorities.\n static_assert(POLICIES<=64);map<int,uint64_t>selected;'),
 ('for(auto&s:selected)s.clear();','selected.clear();'),
 ('if(first<rows.size())for(int v=0;v<POLICIES;v++){auto&s=slots[v];auto it=min_element(s.begin(),s.end());if(*it>=q[j-1].t)continue;int best=-1;float val=-numeric_limits<float>::infinity();for(size_t i=first;i<rows.size();i++){auto&r=rows[i];if(r.eligible&&r.offer[v]>=0&&!selected[v].count(r.origin)&&r.priority[v]>val){best=i;val=r.priority[v];}}if(best<0)continue;auto&r=rows[best];r.admit[v]=r.offer[v];selected[v].insert(r.origin);*it=q[j].t+30000;}','''if(first<rows.size()){
  array<int,POLICIES>best,slot;best.fill(-1);array<float,POLICIES>val;val.fill(-numeric_limits<float>::infinity());
  uint64_t free_mask=0;
  for(int v=0;v<POLICIES;v++){auto&s=slots[v];auto it=min_element(s.begin(),s.end());if(*it<q[j-1].t){free_mask|=uint64_t(1)<<v;slot[v]=int(it-s.begin());}}
  if(free_mask)for(size_t i=first;i<rows.size();i++){auto&r=rows[i];if(!r.eligible)continue;
   const auto it=selected.find(r.origin);uint64_t active=free_mask&~(it==selected.end()?uint64_t(0):it->second);
   while(active){int v=__builtin_ctzll(active);active&=active-1;if(r.offer[v]>=0&&r.priority[v]>val[v]){best[v]=int(i);val[v]=r.priority[v];}}
  }
  for(int v=0;v<POLICIES;v++)if(best[v]>=0){auto&r=rows[best[v]];r.admit[v]=r.offer[v];selected[r.origin]|=uint64_t(1)<<v;slots[v][slot[v]]=q[j].t+30000;}
 }'''),
 ('for(auto&s:selected)while(!s.empty()&&stable-q[*s.begin()].t>120000)s.erase(s.begin());','while(!selected.empty()&&stable-q[selected.begin()->first].t>120000)selected.erase(selected.begin());'),
 ('for(const auto&s:selected)ids+=s.size();','for(const auto&entry:selected)ids+=__builtin_popcountll(entry.second);'),
])
