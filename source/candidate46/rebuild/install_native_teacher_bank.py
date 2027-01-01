"""Install a trained research bank into an isolated copy, never into parent."""
from pathlib import Path
import sys,struct,hashlib,json,shutil
import numpy as np
src=Path(sys.argv[1]);b=Path(sys.argv[2]);legacy_layout='--bias-last-fit' in sys.argv
l=b/'lineage';w=l/'native_execution/tl_directional_native/four.bin'
raw=(src/'native_four.bin').read_bytes()
if legacy_layout:
    # The first fit used [features,1] in the design. The original native
    # CooperativeHead expects [1,features]. Rotate fitted coefficients once.
    z=bytearray(raw);off=4
    for i in range(15):
        n=struct.unpack_from('<i',raw,off)[0];off+=4
        old=np.frombuffer(raw,'<f4',16*(n+1),off).reshape(16,n+1)
        new=np.concatenate([old[:,-1:],old[:,:-1]],1)
        z[off:off+16*(n+1)*4]=new.astype('<f4').tobytes();off+=16*(n+1)*4
    assert off==len(raw);raw=bytes(z)
w.write_bytes(raw)
for p in (src/'native_r123').glob('*.txt'):
    # Keep the real LightGBM text format portable: adjust existing tree_sizes
    # after native terminal-leaf replacement without altering any split.
    data=p.read_bytes();start=data.index(b'Tree=0\n');end=data.index(b'end of trees',start)
    starts=[];ix=start
    while ix<end:
        starts.append(ix);ix=data.find(b'\nTree=',ix)
        if ix<0 or ix>=end:break
        ix+=1
    sizes=' '.join(str(j-i) for i,j in zip(starts,starts[1:]+[end])).encode()
    a=data.index(b'tree_sizes=');zz=data.index(b'\n',a)
    data=data[:a]+b'tree_sizes='+sizes+data[zz:]
    (w.parent/'original_models'/p.name).write_bytes(data)
shutil.copy2(src/'native_r99.bin',l/'tl_native_source_routes/compiled_bank.bin')
shutil.copy2(src/'native_hft.bin',l/'native_lifecycle/hft_9.bin')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
# Retain protected prior metadata as lineage, not as a claim about new weights.
receipt=json.loads((src/'mature_stream_receipt.json').read_text())
for path,entry in [
    (w.with_suffix('.bin.json'),dict(role_schema='side x [absolute 10–30s peak, P1.5, P3, P5, unique competing-side win, adverse depth before peak, unrecovered destructive path, robust latency peak]',rows=receipt['broad_head_counts'],sha256=sha(w))),
    (l/'native_lifecycle/hft_9.json',dict(sha256=sha(l/'native_lifecycle/hft_9.bin'),hft07_rows=receipt['hft07_native_rows'],hft09_rows=receipt['hft09_native_rows'])),
]:
    old=json.loads(path.read_text())
    path.write_text(json.dumps(dict(prior=old,fit='January actual-anchored native teacher; in-sample research only',**entry),indent=2)+'\n')
(l/'tl_native_source_routes/native_teacher_bank_receipt.json').write_text(json.dumps(dict(sha256=sha(l/'tl_native_source_routes/compiled_bank.bin'),r99_head_counts=receipt['r99_head_counts'],r99_tree_counts=receipt['r99_tree_counts'],actual_only=True),indent=2)+'\n')
(b/'rebuild/receipts/january_fit.json').write_text(json.dumps(receipt,indent=2)+'\n')

p=l/'upstream_redesign/owner_catalog.json';d=json.loads(p.read_text())
for v in d['bundles']:
    for k in v['lineage_pins']:v['lineage_pins'][k]=sha(l/k)
    if 'engine_native_trailing_owner.so' in v['runtime_pins']:v['runtime_pins']['engine_native_trailing_owner.so']=sha(b/'execution/engine_native_trailing_owner.so')
p.write_text(json.dumps(d,indent=2)+'\n')
p=b/'manifest.json';d=json.loads(p.read_text());d['files']={str(v.relative_to(b)):sha(v) for v in b.rglob('*') if v.is_file() and v!=p and '__pycache__' not in v.parts};d['native_teacher_frozen']='research only; native bank fitted from actual executed anchors; no promotion';p.write_text(json.dumps(d,indent=2)+'\n')
print('native banks sealed',sha(w),sha(l/'tl_native_source_routes/compiled_bank.bin'),sha(l/'native_lifecycle/hft_9.bin'))
