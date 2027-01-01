"""Resolve every inherited bank reference by C++ declaration identity.

Use clang's AST, not textual identifier matching: mode, source, cache, records,
and other names are reused by independent specialists. The generated program
keeps original ambient configuration variables; only the active instance's
uses are redirected. No runtime compiler/clang dependency.
"""
import argparse, collections, json, re, subprocess
from pathlib import Path
from clang import cindex as c

p=argparse.ArgumentParser()
p.add_argument('stage',type=Path)
p.add_argument('--clang-library',default='/usr/lib/llvm-19/lib/libclang-19.so.1')
a=p.parse_args(); c.Config.set_library_file(a.clang_library)
root=a.stage.absolute(); src=root/'generated/engine.cpp'
P=root/'parent'; A=root/'addenda/advanced_sources/advisers'
incs=[root,P/'dual',P/'third_ledger',P/'c43/native_headers',P/'cooperative_learning',P/'route_connection',P/'advanced_sources',A/'native_passage_structural_policy_connection',A/'received_lifecycle_connection_20261210']
s=subprocess.run(['g++','-E','-x','c++','-','-v'],input='',text=True,capture_output=True,check=True).stderr
std=s.split('#include <...> search starts here:\n')[1].split('End of search list.')[0].splitlines()
args=['-std=c++17','-DHGAOVL_PRETRAINING_TEACHER','-DHGAOVL_PRETRAINING_LIFECYCLE']+['-I'+str(x) for x in incs]+['-isystem'+x.strip() for x in std]
u=c.Index.create().parse(str(src),args=args)
errors=[str(d) for d in u.diagnostics if d.severity>=3]
if errors:raise RuntimeError(errors)
kind=c.CursorKind
def walk(x):
 for y in x.get_children():
  loc=y.location.file
  if loc and str(loc).startswith(str(root)+'/'):
   yield y
   yield from walk(y)
original=src.read_bytes()
start=original.index(b'struct GlobalBank {'); finish=original.index(b'\n};',start)+3
body=original[start:finish]
slots={int(i):name.decode() for i,name in re.findall(rb'swap\(v(\d+),([\w:]+)\);',body)}
assert sorted(slots)==list(range(83)),slots
exchange=original.index(b' void exchange(){',start)
usr={}
# A reference in the swap body identifies the exact original global variable.
for x in walk(u.cursor):
 if x.kind!=kind.DECL_REF_EXPR or str(x.location.file)!=str(src):continue
 lo=x.extent.start.offset; hi=x.extent.end.offset
 if not exchange<=lo<finish:continue
 token=original[lo:hi].decode()
 for i,name in slots.items():
  if token==name:
   assert x.referenced.kind==kind.VAR_DECL,(i,token,x.referenced.kind)
   usr[x.referenced.get_usr()]=i
assert len(usr)==len(slots),(len(usr),slots)
edits=collections.defaultdict(dict); counts=collections.Counter()
files={src:original}
for x in walk(u.cursor):
 if x.kind!=kind.DECL_REF_EXPR or not x.referenced:continue
 i=usr.get(x.referenced.get_usr())
 if i is None:continue
 path=Path(str(x.extent.start.file)); lo=x.extent.start.offset;hi=x.extent.end.offset
 if path==src and start<=lo<finish:continue
 if str(x.extent.end.file)!=str(path) or not path.is_relative_to(root):
  raise RuntimeError(('nonlocal global reference',i,path,lo,hi))
 if path not in files:files[path]=path.read_bytes()
 token=files[path][lo:hi]
 # Qualified or unqualified reference; macro expansion and partial ranges
 # are rejected rather than silently letting ambient globals leak.
 if not re.fullmatch(rb'(?:::)?(?:[A-Za-z_]\w*::)*'+slots[i].split('::')[-1].encode(),token):
  raise RuntimeError(('unrecognized reference',i,path,x.location.line,token))
 # get() returns the original lvalue including true array type. Preserve
 # unparenthesized decltype rules if any non-bank type expression requires it.
 prefix=files[path][max(0,lo-30):lo]
 if re.search(rb'decltype\s*\(\s*$',prefix):
  continue
 val=b'tl_context::get<'+str(i).encode()+b'>('+token+b')'
 if (lo,hi) not in edits[path]:counts[i]+=1
 edits[path][lo,hi]=val
# One scope pointer, not an 83-field exchange. Offsets are enforced standard
# layout and computed by the C++ compiler (including array member alignment).
header=b'''#include <cstddef>
namespace tl_context {
// One pointer fits the small static TLS envelope. Direct C++ TLS access
// avoids hundreds of dynamic TLS resolver calls in the quote hot path.
#if defined(__ELF__) && defined(__GNUC__)
static thread_local __attribute__((tls_model("initial-exec"))) void* active=nullptr;
#else
static thread_local void* active=nullptr;
#endif
extern const std::size_t offsets[83];
template<std::size_t I,class T> inline T& get(T& ambient) noexcept {
 return active ? *reinterpret_cast<T*>(static_cast<char*>(active)+offsets[I]) : ambient;
}
}
'''
edits[src][0,0]=header
offsets=b',\n'.join(b'offsetof(GlobalBank,v'+str(i).encode()+b')' for i in slots)
edits[src][exchange,finish]=b'''};
static_assert(std::is_standard_layout_v<GlobalBank>,"context offsets require standard layout");
namespace tl_context {const std::size_t offsets[83]={'''+offsets+b'''};}
'''
# Replace scope after the reference edits to keep source offsets valid.
for path,items in edits.items():
 data=files[path]
 last=len(data)
 for (lo,hi),v in sorted(items.items(),reverse=True):
  if hi>last:raise RuntimeError(('overlap',path,lo,hi,last))
  data=data[:lo]+v+data[hi:];last=lo
 if path==src:
  data=data.replace(b'int64_t* oldrt;hgsource::Scope source_scope;',b'int64_t* oldrt;void* oldctx;decltype(hgtrail::incremental_sink) oldsink;hgsource::Scope source_scope;')
  data=data.replace(b'oldrt(rt_results),source_scope',b'oldrt(rt_results),oldctx(tl_context::active),oldsink(hgtrail::incremental_sink),source_scope')
  assert data.count(b'a.bank.exchange();')==2
  data=data.replace(b'a.bank.exchange();',b'tl_context::active=&a.bank;',1)
  data=data.replace(b'hgtrail::incremental_sink=nullptr;rt_results=oldrt;a.bank.exchange();',b'hgtrail::incremental_sink=oldsink;rt_results=oldrt;tl_context::active=oldctx;')
  assert b'bank.exchange()' not in data
 if path.is_symlink():path.unlink()
 path.write_bytes(data)
print(json.dumps({'slots':slots,'rewritten_references':sum(counts.values()),'references_per_slot':dict(counts),'files':[str(p.relative_to(root)) for p in edits]},indent=2))
