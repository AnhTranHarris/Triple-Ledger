from pathlib import Path
import re,sys,subprocess
r,b=map(lambda x:Path(x).resolve(),sys.argv[1:3]);h=Path(__file__).resolve().parent
# Generate source from exact original scanner + sealed view builder.
s=(r/'v10_scan.cpp').read_text()
s=s.replace('#include "v8_scan_original.cpp"',(r/'v8_scan_original.cpp').read_text())
a=re.search(r'struct Q\s*\{[^}]*\};',s);assert a
s=s[:a.end()]+'\n#include "source_quote_view.hpp"\n'+s[a.end():]
s=re.sub(r'const vector<Q>\s*&',r'const SourceQuoteView&',s).replace('vector<Q>v(q,q+n)','SourceQuoteView v(q,n)')
parent=(h.parent/'event_policy_plane/build_views.py').read_text()
a=parent.index('static ContinuityState continuity_state;');e=parent.index("\n''' +s[b:]",a)
body=parent[a:e]
body=body.replace('auto&a=s.at(d+1);auto&b=s.at(l+1);','auto a=s.at(q,d+1);auto b=s.at(q,l+1);')
body=body.replace('s.at(l).spread','(b.spread-(q[l].a-q[l].b))').replace('s.at(d+1).last','s.at(q,d+1).last')
# Same integer numerator and identical floating evaluation order.
a=s.index('static void continuity10(');e=s.index('\nextern "C"',a)
s=s[:a]+'#include "continuity.hpp"\n'+body+s[e:]
s=s.replace('extern "C" int aovl','extern "C" __attribute__((visibility("default"))) int aovl')
# Export continuity independently for a reference fixture, only in test build.
s+='\n#ifdef TL_CONTINUITY_ORACLE\nextern "C" __attribute__((visibility("default"))) int check_continuity(const Q*q,int n,float*out){try{continuity10(SourceQuoteView(q,n),n-1,out);return 1;}catch(...){return 0;}}\n#endif\n'
out=b/'v10_frontier.cpp';out.write_text(s)
flags=['g++','-O3','-ffp-contract=off','-std=c++17','-shared','-fPIC','-Wl,-Bsymbolic','-fvisibility=hidden','-fvisibility-inlines-hidden','-I'+str(r),'-I'+str(h),'-I'+str(h.parent/'shared_source_plane'),str(out)]
subprocess.run(flags+['-o',str(b/'v10_scan_view.so')],check=True)
subprocess.run(flags+['-DTL_CONTINUITY_ORACLE','-o',str(b/'v10_continuity_oracle.so')],check=True)
