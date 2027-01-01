from pathlib import Path
import sys,hashlib,shutil
stage=Path(sys.argv[1]);p=stage/'parent/dual/sensing.hpp';src=Path(__file__).resolve().parent/'sensing.hpp'
if not p.exists():raise RuntimeError("missing pinned sensing header")
old=hashlib.file_digest(p.open('rb'),'sha256').hexdigest()
if old!='c4acecdce19b0b64b431766ffaf15ebc5684de0cb0392d60e2f602d44833c4f3':raise RuntimeError("sensing lineage mismatch: "+old)
if p.is_symlink():p.unlink()
shutil.copy2(src,p)
print("Bound source-only sensing: two raw buffers and current scratch removed")
