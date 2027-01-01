from pathlib import Path
import sys,subprocess,shutil
bundle=Path(__file__).resolve().parents[2];runtime=Path(sys.argv[1]).resolve();stage=Path(sys.argv[2]).resolve()
if stage.exists() or runtime in stage.parents or stage==runtime or bundle in stage.parents:raise RuntimeError('fresh isolated stage required')
stage.mkdir();subprocess.run(['cp','-as',str(runtime)+'/.',str(stage)],check=True)
overlay=bundle/'lineage/frontier_constraints/recovery_source'
for f in overlay.rglob('*'):
 if f.is_file():
  dst=stage/f.relative_to(overlay);dst.parent.mkdir(parents=True,exist_ok=True)
  if dst.is_symlink():dst.unlink()
  shutil.copy2(f,dst)
for f in (bundle/'candidate').glob('*_view.so'):
 dst=stage/f.name
 if dst.is_symlink():dst.unlink()
 shutil.copy2(f,dst)
for f in ('finite_routes.so','engine_aovl_native_retention.so'):
 dst=stage/f
 if dst.is_symlink():dst.unlink()
 if f=='finite_routes.so':shutil.copy2(bundle/'candidate'/f,dst)
build=stage/'.build_native_retention.sh';text=build.read_text();assert text.count('-DTL_MATURE_STREAM')==1
build.write_text(text.replace('-DTL_MATURE_STREAM ','').replace('g++ -O2 -ffp-contract=off -std=c++17','g++ -O3 -ffp-contract=off -std=c++17'));subprocess.run(['bash',str(build)],check=True)
shutil.copy2(stage/'engine_aovl_native_retention.so',bundle/'candidate/engine_aovl_historical_independence.so')
# Operational-only research candidate; no mismatched teacher artifacts.
