"""Share a single causal virtual path per matching lane identity.
A consumer at a decision frontier receives a detached prior state before
the producer advances. Every public access has a visibility guard."""
from pathlib import Path
import sys
r=Path(sys.argv[1])
def edit(p,changes):
 s=p.read_text()
 for a,b in changes:
  if s.count(a)!=1:raise RuntimeError((p,a[:160],s.count(a)))
  s=s.replace(a,b)
 if p.is_symlink():p.unlink()
 p.write_text(s)
p=r/'parent/dual/dual_ledger.hpp'
s=p.read_text();a=s.index('struct PairVirtualDelivery {');b=s.index('using Row=',a)
s=s[:a]+'''// Only the deterministic received market path is shared; Actual, Max Profit
// and Max Loss economic authority still own independent ledger entries.
struct VirtualArena;
struct VirtualCell {Virtual v;int64_t received=-1;uint32_t refs=0;VirtualCell*next=nullptr;VirtualArena*arena=nullptr;};
// One thread-confined pool for virtual trajectory states, shared across books.
// Slabs are allocated only up to a fixed bound and recycled, never per event.
struct VirtualArena {
 static constexpr size_t Slab=64,Limit=8*tl_rolling::quote_limit;
 std::vector<std::unique_ptr<VirtualCell[]>> slabs;
 VirtualCell*free=nullptr;size_t live=0,peak=0;
 uint64_t allocations=0,recycles=0;
 VirtualCell* acquire(const Virtual&v,int64_t recv){
  if(!free){
   if(slabs.size()*Slab>=Limit)throw std::logic_error("virtual slot capacity");
   auto block=std::make_unique<VirtualCell[]>(Slab);
   for(size_t i=0;i<Slab;i++){block[i].arena=this;block[i].next=free;free=&block[i];}
   slabs.emplace_back(std::move(block));++allocations;
  }
  auto*c=free;free=c->next;c->v=v;c->received=recv;c->refs=1;c->next=nullptr;
  ++live;peak=std::max(peak,live);++recycles;return c;
 }
 void release(VirtualCell*c)noexcept{--live;c->next=free;free=c;}
};
inline thread_local VirtualArena virtual_arena;
class VirtualHandle {
 VirtualCell*p=nullptr;
 explicit VirtualHandle(VirtualCell*c):p(c){}
 void reset()noexcept{if(p&&!--p->refs)p->arena->release(p);p=nullptr;}
public:
 VirtualHandle()=default;
 static VirtualHandle make(const Virtual&v,int64_t recv){return VirtualHandle(virtual_arena.acquire(v,recv));}
 VirtualHandle(const VirtualHandle&o):p(o.p){if(p)++p->refs;}
 VirtualHandle&operator=(const VirtualHandle&o){if(p!=o.p){auto*c=o.p;if(c)++c->refs;reset();p=c;}return *this;}
 VirtualHandle(VirtualHandle&&o)noexcept:p(std::exchange(o.p,nullptr)){}
 VirtualHandle&operator=(VirtualHandle&&o)noexcept{if(this!=&o){reset();p=std::exchange(o.p,nullptr);}return *this;}
 ~VirtualHandle(){reset();}
 VirtualCell*operator->()const{return p;}VirtualCell&operator*()const{return *p;}
 uint32_t use_count()const{return p?p->refs:0;}
};
class VirtualBook {
 // One bounded ordinal ring; no deque allocation or erased-history pointer.
 static constexpr size_t Cap=tl_rolling::quote_limit+8;
 std::array<VirtualHandle,Cap> rows{};size_t first_=0,next_=0;int64_t visible=-1;
public:
 VirtualBook()=default;
 VirtualBook(const VirtualBook&o):first_(o.first_),next_(o.next_),visible(o.visible){for(size_t i=first_;i<next_;++i){auto&c=o.cell(i);rows[i%Cap]=VirtualHandle::make(c->v,c->received);}}
 VirtualBook& operator=(const VirtualBook&o){if(this!=&o){VirtualBook tmp(o);*this=std::move(tmp);}return *this;}
 VirtualBook(VirtualBook&&)=default;VirtualBook& operator=(VirtualBook&&)=default;
 size_t first_index()const{return first_;}size_t size()const{return next_;}size_t resident()const{return next_-first_;}
 void frontier(int j){visible=j;}
 VirtualHandle& cell(size_t i){if(i<first_||i>=next_)throw std::out_of_range("expired virtual ordinal");return rows[i%Cap];}
 const VirtualHandle& cell(size_t i)const{if(i<first_||i>=next_)throw std::out_of_range("expired virtual ordinal");return rows[i%Cap];}
 Virtual& at(size_t i){auto&x=*cell(i);if(x.received>visible)throw std::logic_error("future virtual path access");return x.v;}
 const Virtual& at(size_t i)const{auto&x=*cell(i);if(x.received>visible)throw std::logic_error("future virtual path access");return x.v;}
 Virtual& operator[](size_t i){return at(i);}const Virtual& operator[](size_t i)const{return at(i);}
 void push_back(const Virtual&v){if(resident()>=Cap)throw std::logic_error("virtual book capacity");rows[next_%Cap]=VirtualHandle::make(v,visible);++next_;}
 void pop_front(){if(!resident())throw std::logic_error("empty virtual book");rows[first_%Cap]=VirtualHandle{};++first_;}
 bool detach(size_t i){auto&x=cell(i);if(x.use_count()==1)return false;x=VirtualHandle::make(x->v,x->received);return true;}
};
struct PairVirtualDelivery {
 std::array<const VirtualHandle*,tl_rolling::quote_limit+8> packets{};size_t n=0;
 int j=-1;size_t cursor=0,peak=0;uint64_t evaluated=0,reused=0,branches=0,shared_steps=0,joins=0,prior_detaches=0;
 void begin(int at){if(at!=j+1&&j>=0)throw std::logic_error("pair virtual frontier");j=at;n=0;cursor=0;}
 void publish(const VirtualHandle&p,int64_t now){++evaluated;const auto&v=p->v;if(p->received!=j)throw std::logic_error("published path frontier");if(tl_rolling::retained(now,v.ms,j,v.fill)){if(n&&(*packets[n-1])->v.id>=v.id)throw std::logic_error("pair virtual identity order");if(n==packets.size())throw std::logic_error("pair packet capacity");packets[n++]=&p;peak=std::max(peak,n);}}
 bool receive(VirtualHandle&p,int at){
  if(at!=j)throw std::logic_error("pair virtual delivery frontier");
  // Matching cells are already advanced by the producer. The previous state
  // was visible only until the consumer's exact quote boundary.
  if(p->received==at){++reused;++shared_steps;return true;}
  const auto&v=p->v;
  while(cursor<n&&(*packets[cursor])->v.id<v.id)++cursor;
  if(cursor<n){
   const auto&x=(*packets[cursor])->v;
   if(x.id==v.id&&x.fill==v.fill&&x.ms==v.ms&&x.units==v.units&&x.bid==v.bid&&x.ask==v.ask){p=*packets[cursor];++reused;++joins;return true;}
  }
  ++branches;return false;
 }
};
'''+s[b:]
s=s.replace('#include <array>','#include <array>\n#include <memory>',1)
s=s.replace('tl_rolling::Book<Virtual> perfect;','VirtualBook perfect;')
s=s.replace('bool take_transition(Virtual&v,int j){return shared_transition&&shared_consumer&&shared_transition->receive(v,j);}','bool take_transition(size_t i,int j){return shared_transition&&shared_consumer&&shared_transition->receive(perfect.cell(i),j);}')
s=s.replace('void publish_transition(const Virtual&v,int64_t now){if(shared_transition&&!shared_consumer)shared_transition->publish(v,now);}','void publish_transition(size_t i,int64_t now){auto&c=perfect.cell(i);c->received=last;if(shared_transition&&!shared_consumer)shared_transition->publish(c,now);}\n void detach_prior_paths(){if(shared_transition&&shared_consumer)for(auto i:pending)shared_transition->prior_detaches+=perfect.detach(i);}')
s=s.replace('last=j;last_ms=t;++quote_count;','last=j;last_ms=t;++quote_count;perfect.frontier(j);')
s=s.replace('for(auto it=pending.begin();it!=pending.end();){auto&v=perfect[*it];\n   if(take_transition(v,j)){if(v.mature==j){it=pending.erase(it);continue;}++it;continue;}','for(auto it=pending.begin();it!=pending.end();){\n   if(take_transition(*it,j)){if(perfect[*it].mature==j){it=pending.erase(it);continue;}++it;continue;}auto&v=perfect[*it];')
s=s.replace('publish_transition(v,t)','publish_transition(*it,t)')
if 'take_transition(v,j)' in s or 'publish_transition(v,t)' in s:raise RuntimeError('unconverted dual transition')
if p.is_symlink():p.unlink()
p.write_text(s)
p=r/'parent/third_ledger/max_loss_ledger.hpp'
edit(p,[('using hg41::Ledger::bind_pair_transition;','using hg41::Ledger::bind_pair_transition;\n using hg41::Ledger::detach_prior_paths;'),
 ('last=j;last_ms=t;++quote_count;','last=j;last_ms=t;++quote_count;perfect.frontier(j);'),
 ('for(auto it=pending.begin();it!=pending.end();){auto&v=perfect[*it];\n   if(take_transition(v,j)){if(v.mature==j){it=pending.erase(it);continue;}++it;continue;}','for(auto it=pending.begin();it!=pending.end();){\n   if(take_transition(*it,j)){if(perfect[*it].mature==j){it=pending.erase(it);continue;}++it;continue;}auto&v=perfect[*it];')])
s=p.read_text().replace('publish_transition(v,t)','publish_transition(*it,t)')
p.write_text(s)
# Exact schedule-owned prefill boundary: the consumer can query its prior
# book only at an issued source opportunity. Protect it before producer
# transitions. The visibility guard detects any new unexpected consumer.
edit(r/'generated/engine.cpp',[
 ('lane(ctx,0);o.advance(limit);lane(ctx,1);a.advance(limit);','''if(a.cursor<a.N&&a.fill_at(a.cursor)==j){a.dl41.detach_prior_paths();a.loss_book.detach_prior_paths();}
  lane(ctx,0);o.advance(limit);lane(ctx,1);a.advance(limit);
  if(limit==a.n)fprintf(stderr,"VIRTUAL_SLOT_OWNER arena_peak=%zu arena_slabs=%llu arena_recycles=%llu\\n",hg41::virtual_arena.peak,(unsigned long long)hg41::virtual_arena.allocations,(unsigned long long)hg41::virtual_arena.recycles);
  if(limit==a.n)fprintf(stderr,"VIRTUAL_SHARED_OWNER profit_shared=%llu profit_joins=%llu profit_detaches=%llu loss_shared=%llu loss_joins=%llu loss_detaches=%llu virtual_bytes=%zu\\n",
   (unsigned long long)a.joint_profit.shared_steps,(unsigned long long)a.joint_profit.joins,(unsigned long long)a.joint_profit.prior_detaches,
   (unsigned long long)a.joint_loss.shared_steps,(unsigned long long)a.joint_loss.joins,(unsigned long long)a.joint_loss.prior_detaches,sizeof(hg41::Virtual));''')])
print('bounded slot virtual owner installed')
