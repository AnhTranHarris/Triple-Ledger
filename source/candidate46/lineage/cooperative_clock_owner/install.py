from pathlib import Path
import sys, shutil
s=Path(sys.argv[1]).resolve(); d=Path(__file__).resolve().parent
def modify(name,fn):
 p=s/name;old=p.read_text();new=fn(old)
 if old==new: raise RuntimeError(name+' unchanged')
 if p.is_symlink():p.unlink()
 p.write_text(new)
def replace(s,a,b):
 if s.count(a)!=1:raise RuntimeError('anchor '+a[:120])
 return s.replace(a,b)
def v17(s):
 init='array<W,6>w{W(30000),W(180000),W(900000),W(1800000),W(3600000),W(std::getenv("TL_GEOMETRY_CAP")&&std::string(std::getenv("TL_GEOMETRY_CAP"))=="1"?3600000:14400000)}'
 cond='std::getenv("TL_GEOMETRY_CAP")&&std::string(std::getenv("TL_GEOMETRY_CAP"))=="1"?3600000:14400000'
 s=replace(s,init,'WindowOwner w{'+cond+'}')
 s=replace(s,'w={W(30000),W(180000),W(900000),W(1800000),W(3600000),W('+cond+')};','w=WindowOwner('+cond+');')
 s=replace(s,'for(size_t k=0;k<w.size();++k){if(k==5&&w[4].ms==w[5].ms){copy_n(rp-14,14,rp);rp+=14;}else w[k].feat(qmonth,d,rp);}','w.feat(qmonth,d,rp);')
 return replace(s,'for(size_t k=0;k<w.size();++k){if(k!=5||w[4].ms!=w[5].ms)w[k].add(after,int(after.size())-1);}','w.add(after,int(after.size())-1);')
def month(s):
 s=replace(s,'auto it=std::upper_bound(c.begin(),c.end(),ms,[](int64_t t,const Bundle& b){return t<b.available_ms;});','if(c.size()==1){if(ms<c[0].available_ms)throw std::runtime_error("no causally available source bundle");return c[0].id;}\n auto it=std::upper_bound(c.begin(),c.end(),ms,[](int64_t t,const Bundle& b){return t<b.available_ms;});')
 return replace(s,'std::time_t s=std::time_t(ms/1000);std::tm v{};if(!gmtime_r(&s,&v))throw std::runtime_error("source month");return (v.tm_year+1900)*12+v.tm_mon;', '''std::time_t s=std::time_t(ms/1000);
 struct CachedMonth{std::time_t begin=0,end=0;int id=0;};
 static thread_local CachedMonth cache;
 if(s>=cache.begin&&s<cache.end)return cache.id;
 std::tm v{};if(!gmtime_r(&s,&v))throw std::runtime_error("source month");
 int y=v.tm_year+1900;int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 if(y%4==0&&(y%100!=0||y%400==0))days[1]=29;
 cache.begin=s-((v.tm_mday-1)*86400+v.tm_hour*3600+v.tm_min*60+v.tm_sec);
 cache.end=cache.begin+days[v.tm_mon]*86400;cache.id=y*12+v.tm_mon;return cache.id;''')
def rolling(s):
 # Matrix sums retain original scalar order. Independent columns are exposed
 # to the compiler as four parallel lanes; contraction remains disabled.
 return replace(s,'for(int j=0;j<4;j++){double s=0;for(int i=0;i<4;i++)s+=current[4*i+j];for(int i=0;i<4;i++)current[4*i+j]=likelihood[i]*(.97*current[4*i+j]+.0075*s);}', '''std::array<double,4> col{};
  for(int i=0;i<4;i++)for(int j=0;j<4;j++)col[j]+=current[4*i+j];
  for(int i=0;i<4;i++)for(int j=0;j<4;j++)current[4*i+j]=likelihood[i]*(.97*current[4*i+j]+.0075*col[j]);''')
p=s/'v17_regime_received.hpp'
if p.is_symlink():p.unlink()
shutil.copy2(d/p.name,p)
modify('v17_received.hpp',v17);modify('source_month.hpp',month);modify('rolling_market.hpp',rolling)

# Build directly into the chronological resident row. No temporary 6–11 KiB
# packet followed by by-value Sequence parameter and deque copy. Existing
# maturity/retirement ordering and ordinals are unchanged.
def sequence(s):
 return replace(s,'void push_back(T z){live.push_back(std::move(z));peak=std::max(peak,live.size());}', '''void push_back(const T&z){live.push_back(z);peak=std::max(peak,live.size());}
 void push_back(T&&z){live.push_back(std::move(z));peak=std::max(peak,live.size());}
 T& emplace_back(){live.emplace_back();peak=std::max(peak,live.size());return live.back();}''')
def v17_row(s):
 s=replace(s,'Record r;r.d=j-1;', 'auto [it,fresh]=rows.try_emplace(j-1);if(!fresh)throw logic_error("V17 duplicate row");Record&r=it->second;r.d=j-1;')
 return replace(s,'issued=&rows.emplace(r.d,std::move(r)).first->second;','issued=&r;')
def v18_row(s):
 s=replace(s,'Record r;r.d=j-1;', 'auto [it,fresh]=rows.try_emplace(j-1);if(!fresh)throw logic_error("V18 duplicate row");Record&r=it->second;r.d=j-1;')
 return replace(s,'rows.emplace(r.d,std::move(r));','')
def v19_row(s):
 s=replace(s,'Record r;r.origin=a.d;', 'size_t id=rows.size();Record&r=rows.emplace_back();r.origin=a.d;')
 return replace(s,'pending.insert(rows.size());rows.push_back(move(r));','pending.insert(id);')
def v20_row(s):
 s=replace(s,'Record r;r.origin=a.origin;', 'size_t id=rows.size();Record&r=rows.emplace_back();r.origin=a.origin;')
 s=replace(s,'px=passage(qmonth,a.d-start,rows.size());','px=passage(qmonth,a.d-start,id);')
 return replace(s,'r.admit.fill(-1);rows.push_back(move(r));','r.admit.fill(-1);')
def v21_row(s):
 s=replace(s,'Record r;r.origin=a.origin;', 'size_t id=rows.size();Record&r=rows.emplace_back();r.origin=a.origin;')
 return replace(s,'record_by_prior[index]=rows.size();if(r.k==0)record_by_origin[r.origin]=rows.size();rows.push_back(move(r));','record_by_prior[index]=id;if(r.k==0)record_by_origin[r.origin]=id;')
for name,fn in [('source_records.hpp',sequence),('v17_received.hpp',v17_row),('v18_received.hpp',v18_row),('v19_received.hpp',v19_row),('v20_received.hpp',v20_row),('v21_received.hpp',v21_row)]:modify(name,fn)

# Full feature frames are external teacher material, not trade-memory data.
# V19/V20 only pass identity, policy, priority and matured labels downstream.
# V21's authenticated Actual learning consumer still requires its 166-field
# basis; retain exactly those fields, never the unused full diagnostic vector.
def compact19_20(s):
 s=replace(s,'array<double,WIDTH>x{};', '''#ifdef TL_MATURE_STREAM
 static constexpr size_t retained_width=WIDTH;
#else
 static constexpr size_t retained_width=0;
#endif
 array<double,retained_width>x{};
 double* feature_output(){if constexpr(retained_width==WIDTH)return x.data();else return nullptr;}'''.replace('#ifdef','\n#ifdef',1))
 s=replace(s,'r.x.data(),r.offer.data()','r.feature_output(),r.offer.data()')
 return replace(s,'const auto&r=rows[id];if(r.f>c','const auto&r=rows[id];if constexpr(Record::retained_width!=WIDTH)return false;if(r.f>c')
def compact21(s):
 s=replace(s,'array<double,WIDTH>x{};', '''\n#ifdef TL_MATURE_STREAM
 static constexpr size_t retained_width=WIDTH,basis_offset=240;
#else
 static constexpr size_t retained_width=166,basis_offset=0;
#endif
 array<double,retained_width>x{};''')
 # A full-width scratch buffer is one current inference only. Frame ABI is
 # unchanged, including native graph/legacy standalone binding contracts.
 s=replace(s,'size_t first=rows.size();while(processed<prior.count(false))','size_t first=rows.size();array<double,WIDTH> current_frame;while(processed<prior.count(false))')
 s=replace(s,'r.x.data(),r.offer.data()','current_frame.data(),r.offer.data()')
 s=replace(s,'throw logic_error("V21 frame");r.admit.fill(-1);','throw logic_error("V21 frame");if constexpr(Record::retained_width==WIDTH)copy(current_frame.begin(),current_frame.end(),r.x.begin());else copy_n(current_frame.begin()+240,166,r.x.begin());r.admit.fill(-1);')
 s=replace(s,'r.x[240+k]','r.x[Record::basis_offset+k]')
 return replace(s,'const auto&r=rows[id];if(r.f>c','const auto&r=rows[id];if constexpr(Record::retained_width!=WIDTH)return false;if(r.f>c')
for name,fn in [('v19_received.hpp',compact19_20),('v20_received.hpp',compact19_20),('v21_received.hpp',compact21)]:modify(name,fn)
