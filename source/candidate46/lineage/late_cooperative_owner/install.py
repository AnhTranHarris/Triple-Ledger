"""Compact operational V16–V18 frame ownership and ordered policy arbitration.

Run after source_path_owner/install_basis.py. The separate training build
keeps complete frames only for the authorized external mature-event sink.
"""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def edit(name, changes):
    p=root/name;s=p.read_text()
    for a,b in changes:
        if s.count(a)!=1:raise RuntimeError((name,a,s.count(a)))
        s=s.replace(a,b)
    if p.is_symlink():p.unlink()
    p.write_text(s)
edit('v16_received.hpp',[
 ('array<double,WIDTH>x{};', '''
#ifdef TL_MATURE_STREAM
 static constexpr size_t retained_width=WIDTH;
#else
 static constexpr size_t retained_width=0;
#endif
 array<double,retained_width>x{};array<float,478> r99{};'''),
 ('int final=it->second.counter;if(final>=0&&q[final].t>=retention_frontier-120000)break;', ''),
 ('if(!stat(r.m,x.data(),r.mask.data(),r.p.data(),r.x.data()))', 'array<double,WIDTH> current; if(!stat(r.m,x.data(),r.mask.data(),r.p.data(),current.data()))'),
 ('r.p.data(),r.x.data(),r.o.data()))throw logic_error("V16 policy");', '''r.p.data(),current.data(),r.o.data()))throw logic_error("V16 policy");
 if constexpr(Record::retained_width==WIDTH)copy(current.begin(),current.end(),r.x.begin());
 copy_n(current.data()+140,478,r.r99.data());'''),
 ('auto&x=i->second.x;copy_n(x.data()+140+239*side,239,out);','copy_n(i->second.r99.data()+239*side,239,out);'),
 ('auto&r=it->second;if(!maturity','auto&r=it->second;if constexpr(Record::retained_width!=WIDTH)return false;if(!maturity'),
])
# V16 pending final branches retain their compact state. A matured R99
# receiver may consume a basis up to 120s after a fill; preserve 127s from
# the offer (authorized fill latency 2s plus counterfactual grace).
p=root/'v16_received.hpp';s=p.read_text();a='it->second.dt>=retention_frontier-120000||pending.count(it->first)'
assert s.count(a)==1;p.write_text(s.replace(a,'it->second.dt>=retention_frontier-127000||pending.count(it->first)'))
edit('v17_received.hpp',[
 ('array<double,WIDTH>x{};', '''
#ifdef TL_MATURE_STREAM
 static constexpr size_t retained_width=WIDTH;
#else
 static constexpr size_t retained_width=0;
#endif
 array<double,retained_width>x{};array<float,84> regime{};'''),
 ('const Record* issued=nullptr;', 'array<double,WIDTH> current{};const Record* issued=nullptr;'),
 ('r.x.data()))throw logic_error("V17 static");','current.data()))throw logic_error("V17 static");'),
 ('r.p.data(),r.x.data(),r.o.data()))throw logic_error("V17 policy");',
 '''r.p.data(),current.data(),r.o.data()))throw logic_error("V17 policy");
 if constexpr(Record::retained_width==WIDTH)copy(current.begin(),current.end(),r.x.begin());
 copy_n(current.data()+156,84,r.regime.data());'''),
 ('const Record* issued_now()const{return issued;}','const Record* issued_now()const{return issued;}\n const double* current_features()const{if(!issued)throw logic_error("V17 expired current frame");return current.data();}'),
 ('const auto&r=it->second;if(r.f>c','const auto&r=it->second;if constexpr(Record::retained_width!=WIDTH)return false;if(r.f>c'),
])
edit('v18_received.hpp',[
 ('array<double,WIDTH>x{};', '''
#ifdef TL_MATURE_STREAM
 static constexpr size_t retained_width=WIDTH;
#else
 static constexpr size_t retained_width=0;
#endif
 array<double,retained_width>x{};'''),
 ('if(!frame(r.m,r.d,q[j-1].t,q[j].t,r.pop,r.p.data(),r0->x.data(),x.data(),r.x.data(),r.o.data()))throw logic_error("V18 frame");',
 '''array<double,WIDTH> current;
 if(!frame(r.m,r.d,q[j-1].t,q[j].t,r.pop,r.p.data(),parent.current_features(),x.data(),Record::retained_width==WIDTH?current.data():nullptr,r.o.data()))throw logic_error("V18 frame");
 if constexpr(Record::retained_width==WIDTH)copy(current.begin(),current.end(),r.x.begin());'''),
 ('const auto&r=it->second;if(r.f>c','const auto&r=it->second;if constexpr(Record::retained_width!=WIDTH)return false;if(r.f>c'),
])
edit('v20_received.hpp',[('array<float,84>reg{};for(int k=0;k<84;k++)reg[k]=g->x[156+k];','const auto&reg=g->regime;')])
edit('v21_received.hpp',[('for(int k=0;k<84;k++)reg[k]=p->x[156+k];','reg=p->regime;')])
# Busy policy lanes cannot admit any candidate, regardless of its score.
# Admission ordering for available lanes remains exactly the original
# ascending row traversal, strict priority, first minimum slot rule.
for k,t in [(19,'q[d].t'),(20,'q[j-1].t'),(21,'q[j-1].t')]:
    edit(f'v{k}_received.hpp',[
        ('for(int v=0;v<POLICIES;v++){int best=-1;',f'for(int v=0;v<POLICIES;v++){{auto&s=slots[v];auto it=min_element(s.begin(),s.end());if(*it>={t})continue;int best=-1;'),
        (f'if(best<0)continue;auto&s=slots[v];auto it=min_element(s.begin(),s.end());if(*it>={t})continue;', 'if(best<0)continue;'),
    ])
print('Late cooperative frame and availability owner installed')
