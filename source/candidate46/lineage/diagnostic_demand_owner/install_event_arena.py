"""V19/V20 operate on one acknowledged current-received batch, not a deque.
A source quote can issue at most 1 immediate row plus the 4- and 12-quote
deferred queues (at most 17 rows). No heap work on the policy event path."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def edit(name,pairs):
 p=root/name;s=p.read_text()
 for a,b in pairs:
  if s.count(a)!=1:raise RuntimeError((name,a,s.count(a)))
  s=s.replace(a,b)
 if p.is_symlink():p.unlink()
 p.write_text(s)
edit("source_records.hpp",[
 ("#include <deque>","#include <deque>\n#include <array>"),
 ("template<class T>struct Sparse {", """// Current-only stage arena: ordinal size is monotonic even when the
// acknowledged batch becomes empty. No replay-sized allocation or deallocation.
template<class T,size_t N>struct CurrentBatch {
 std::array<T,N> storage{};size_t first=0,head=0,tail=0,peak=0;
 size_t size()const{return first+tail-head;}
 size_t first_index()const{return first;}
 size_t resident()const{return tail-head;}
 bool empty()const{return head==tail;}
 bool contains(size_t k)const{return k>=first&&k<size();}
 T& operator[](size_t k){if(!contains(k))throw std::out_of_range("expired current ordinal");return storage[head+k-first];}
 const T& operator[](size_t k)const{if(!contains(k))throw std::out_of_range("expired current ordinal");return storage[head+k-first];}
 T& at(size_t k){return (*this)[k];}const T& at(size_t k)const{return (*this)[k];}
 T& front(){return at(first);}const T& front()const{return at(first);}
 T& emplace_back(){if(tail==N)throw std::logic_error("current batch bound exceeded");auto&r=storage[tail++];r=T{};peak=std::max(peak,resident());return r;}
 void release(size_t end){if(end!=size())throw std::logic_error("unacknowledged event batch");first=end;head=tail=0;}
 void pop_front(){if(empty())throw std::logic_error("empty current batch");++head;++first;if(empty())head=tail=0;}
};
template<class T>struct Sparse {"""),
])
for k in (19,20):
 edit(f"v{k}_received.hpp",[
 ("tl_source_records::Sequence<Record> rows;", """
#ifdef TL_MATURE_STREAM
 tl_source_records::Sequence<Record> rows;
#else
 tl_source_records::CurrentBatch<Record,17> rows;
#endif
 """),
 (f'if(end!=rows.size())throw logic_error("V{k} undelivered source frame");while(!rows.empty())rows.pop_front();',f'if(end!=rows.size())throw logic_error("V{k} undelivered source frame");rows.release(end);'),
 ])
print("Fixed 17-frame policy delivery arena; no per-event deque allocation")
