"""Install a received-only, bounded V11 event view, preserving the inherited feature arithmetic."""
from pathlib import Path
import sys
src,dst=map(Path,sys.argv[1:3]);s=src.read_text()
def replace(a,b):
 global s
 if s.count(a)!=1:raise RuntimeError(f"V11 source mismatch: {a}")
 s=s.replace(a,b)
replace('using namespace std;','''using namespace std;
// Only the shared received source is referenced. Month-local ordinals preserve
// the inherited warmup and feature widths; the lower frontier is enforced.
// The 16-quote lag is separate from the time windows, and retains no raw copy.
struct EventView {
 const Q* source=nullptr;int origin=-1,front=0,count=0;
 void clear(){source=nullptr;origin=-1;front=count=0;}
 void receive(const Q*all,int j){if(origin<0)origin=j;if(j!=origin+count)throw logic_error("V11 received frontier");source=all+origin;++count;}
 int size()const{return count;}
 const Q& operator[](int i)const{if(i<front||i>=count)throw logic_error("V11 read outside active event view");return source[i];}
 void expire(int i){if(i<front||i>=count)throw logic_error("V11 event retirement frontier");front=i;}
};''')
# Avoid allocation of a raw quote vector and disallow reads outside the
# active prior window during the next advancement.
if s.count('const vector<Q>&q')!=2:raise RuntimeError('window API mismatch')
s=s.replace('const vector<Q>&q','const EventView&q')
replace('vector<Q> q;array<Window,4>', 'EventView q;uint64_t peak_live=0;array<Window,4>')
replace('ordinal=j;q.push_back(all[j]);int i=int(q.size())-1;',
        'ordinal=j;q.receive(all,j);int i=int(q.size())-1;')
replace('if(reason)last=q[i].t;return nat?0:reason;',
        'if(reason)last=q[i].t;q.expire(min(w[3].l,max(0,i-16)));peak_live=max(peak_live,uint64_t(q.size()-q.front));return nat?0:reason;')
# Month reset behavior, adaptive quantities and both trigger flags unchanged.
if dst.is_symlink():dst.unlink()
dst.write_text(s)
