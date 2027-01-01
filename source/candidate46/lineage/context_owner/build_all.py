"""Reproduce the isolated native context and research-only transport. No write to protected inputs."""
import argparse, pathlib, shutil, subprocess, sys
P=pathlib.Path
p=argparse.ArgumentParser();p.add_argument('runtime',type=P);p.add_argument('work',type=P);p.add_argument('--clang-library',default='/usr/lib/llvm-19/lib/libclang-19.so.1');a=p.parse_args()
b=P(__file__).resolve().parents[2];l=b/'lineage';r=a.runtime.resolve();w=a.work.resolve()
if not r.is_dir() or w.exists() or r==w or r in w.parents or b==w or b in w.parents:raise RuntimeError('fresh isolated build work required')
w.mkdir();pair=w/'pair';pair.mkdir();over=w/'overlay';source=w/'source'
def run(*args,**kw):subprocess.run([str(x) for x in args],check=True,**kw)
run('cp','-as',str(r)+'/.',pair)
run(sys.executable,l/'single_execution_owner/install_owner.py',r,over)
run(sys.executable,l/'whole_engine_bounded/install_pair_memory.py',over)
for f in over.rglob('*'):
 if f.is_file():
  q=pair/f.relative_to(over);q.parent.mkdir(parents=True,exist_ok=True)
  if q.is_symlink():q.unlink()
  shutil.copy2(f,q)
run(sys.executable,l/'native_trailing/build.py',pair,'--prepare-only')
run(sys.executable,l/'context_owner/rewrite_context.py',pair,'--clang-library',a.clang_library)
run('bash',l/'context_owner/compile_generated.sh',pair,b/'execution/engine_native_trailing_owner.so')
run('g++','-O3','-ffp-contract=off','-std=c++17','-Wall','-Wextra','-Werror','-shared','-fPIC',l/'v11_compact_analog/compact.cpp','-o',l/'v11_compact_analog/compact.so')
run(sys.executable,l/'chronological_delivery/build.py',source,'--runtime',r,'--prepare-only')
run(sys.executable,l/'mature_training/install_source.py',source)
script=source/'.build_native_retention.sh';s=script.read_text();anchor='g++ -O2 -ffp-contract=off -std=c++17'
assert s.count(anchor)==1;script.write_text(s.replace(anchor,anchor+' -DTL_MATURE_STREAM'))
run('bash',script)
(b/'training').mkdir(exist_ok=True)
shutil.copy2(source/'engine_aovl_native_retention.so',b/'training/engine_aovl_mature_training.so')
run(sys.executable,l/'single_execution_owner/build_owner.py','--training-only')
run('g++','-O3','-ffp-contract=off','-std=c++17','-Wall','-Wextra','-Werror','-shared','-fPIC',l/'mature_training/teacher_owner.cpp','-o',l/'mature_training/teacher_owner.so')
run(sys.executable,l/'context_owner/seal.py')
print('Private native rebuild complete; behavioral revalidation required on this host.')
