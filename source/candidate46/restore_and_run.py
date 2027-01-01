#!/usr/bin/env python3
"""Relocate a hash-pinned causally authorized research runtime without touching the inherited root."""
import argparse, errno, hashlib, json, os, pathlib, shutil, subprocess, sys, time
from importlib.metadata import version
P=pathlib.Path
def digest(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def verify(base, pins):
    for rel,sha in pins.items():
        path=base/rel
        if not path.is_file() or digest(path)!=sha:
            raise RuntimeError(f"Missing or changed pinned input: {path}")
def copy(src,dst):
    if dst.is_symlink():dst.unlink()
    dst.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(src,dst)
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--runtime",type=P,required=True,help="Original protected triple_ledger_cumulative")
    ap.add_argument("--work",type=P,required=True,help="Fresh directory for runtime and outputs")
    ap.add_argument("--tape",type=P,help="Authentic bid/ask quote tape (16-byte records). Default is the inherited September QC tape.")
    ap.add_argument("--session-calendar",type=P,help="Verified broker session windows CSV, independent of model selection")
    ap.add_argument("--session-calendar-sha256",help="Expected SHA256 of the supplied broker schedule")
    v18=ap.add_mutually_exclusive_group()
    v18.add_argument("--finite-v18",action="store_true",help="Explicitly request the default finite V18 research owner.")
    v18.add_argument("--legacy-v18",action="store_true",help="Compatibility audit only: use the inherited infinite-adaptive-memory V18 reference.")
    ap.add_argument("--check",action="store_true",help="Run per-decision reference comparison: slower diagnostic.")
    ap.add_argument("--early-check",action="store_true",help="Compare V1/V4/V11 native packets against legacy formulas; keep finite V18.")

    ap.add_argument("--offset",type=int,default=5015135)
    ap.add_argument("--n",type=int,default=90000)
    ap.add_argument("--chunk",type=int,default=317)
    ap.add_argument("--tag",default="restored90k")
    ap.add_argument("--verify-only",action="store_true")
    ap.add_argument("--lean-replay",action="store_true",help="Omit research-only H06 shadow scans, broad basis checksum and disconnected broad R61 receipt inference; active R61 specialists and all trading authorities remain")
    ap.add_argument("--operational-replay",action="store_true",default=True,help="Mandatory production-only mode; historical research remains in the prior reference checkpoint.")
    ap.add_argument("--source-plane",choices=("full-pretraining","serving"),default="full-pretraining",help="Full inherited specialist replay (default); serving excludes the currently unconsumed V17–V21 pretraining branch, not active order authorities.")
    ap.add_argument("--operational-witness",action="store_true",help="Record bounded stream checksums for QC without retaining historical rows.")
    ap.add_argument("--training-stream",action="store_true",help="Separate research-only native artifacts; stream causal mature events to an external bounded consumer without fitting.")
    ap.add_argument("--research-stress-capital-cents",type=int,choices=[95000],help="Research only: fixed $950 single-slot stress fixture; never the standard benchmark or training.")
    ap.add_argument("--joint-capital-cents",type=int,required=True,help="Research episode starting account cents; initial 10000000, later settled balance only")
    ap.add_argument("--joint-qc-only",action="store_true",help="Record transport and teacher evidence without fitting")
    ap.add_argument("--joint-entry-in",type=P)
    ap.add_argument("--winner-entry-in",type=P)
    ap.add_argument("--winner-path-in",type=P)
    ap.add_argument("--joint-lifecycle-in",type=P)
    ap.add_argument("--joint-source-in",type=P)
    a=ap.parse_args()
    if a.joint_entry_in or a.joint_source_in or a.joint_lifecycle_in:ap.error("use unique winner-bank inputs; preserve protected parent")
    if not a.training_stream or a.joint_capital_cents<=0 or a.research_stress_capital_cents:
        ap.error("dedicated fixed-lot joint training stream only")
    if a.research_stress_capital_cents and a.training_stream:ap.error("stress is evaluation only")
    if a.training_stream and a.source_plane!="full-pretraining":ap.error("training stream requires full inherited pretraining plane")
    if a.operational_witness and not a.operational_replay:ap.error("witness requires operational mode")
    if a.check or a.early_check or a.legacy_v18:ap.error("This checkpoint is a production owner. Use the archived parent for research/reference comparisons.")
    if a.finite_v18 and a.check:ap.error("--finite-v18 cannot be compared to the infinite-memory reference with --check")
    bundle=P(__file__).resolve().parent; root=a.runtime.resolve(); work=a.work.resolve()
    if not root.is_dir() or work.exists() or work==root or root in work.parents or bundle in work.parents:
        raise RuntimeError("Use the protected inherited runtime and a fresh external work directory")
    if a.offset<0 or a.n<2 or a.chunk<1 or not a.tag.replace("_","").isalnum():raise ValueError("invalid replay arguments")
    m=json.loads((bundle/"manifest.json").read_text())
    if sys.version_info[:2]!=(3,12):raise RuntimeError("Python 3.12 required by the validated ABI")
    for name,v in m["python_versions"].items():
        if version(name)!=v:raise RuntimeError(f"Dependency version mismatch: {name} requires {v}")
    verify(bundle,m["files"])
    verify(root,m["base_pins"])
    verify(root.parent,m["sibling_pins"])
    tape=a.tape.resolve(strict=True) if a.tape else root.parent/"tl_range05_scratch/raw/month09.bin"
    if tape.stat().st_size%16 or (a.offset+a.n)*16>tape.stat().st_size:raise RuntimeError("Quote range exceeds tape")
    work.mkdir(parents=True)
    private=work/"runtime/triple_ledger_cumulative";private.mkdir(parents=True)
    subprocess.run(["cp","-as",str(root)+"/.",str(private)],check=True)
    for name in ("tl_range05_scratch","tl_run_results","V5R03_PROTECTED"):
        (private.parent/name).symlink_to(root.parent/name,target_is_directory=True)
    lineage=work/"lineage";shutil.copytree(bundle/"lineage",lineage)
    sys.path.insert(0,str(lineage/"v11_compact_analog"))
    from install_private import install as install_r46
    install_r46(private)
    stage=work/"candidate";stage.mkdir()
    subprocess.run(["cp","-as",str(private)+"/.",str(stage)],check=True)
    for f in (bundle/"candidate").iterdir():copy(f,stage/f.name)
    copy(bundle/"execution/engine_native_trailing_owner.so",private/"engine_native_trailing_owner.so")
    if a.training_stream:
        # Both alternate artifacts are covered by the sealed manifest above.
        copy(bundle/"training/engine_aovl_mature_training.so",stage/"engine_aovl_historical_independence.so")
        copy(bundle/"training/owner_training.so",lineage/"single_execution_owner/owner.so")
        catalog=lineage/"upstream_redesign/owner_catalog.json"
        d=json.loads(catalog.read_text())
        for bank in d["bundles"]:
            k="single_execution_owner/owner.so"
            if k in bank["lineage_pins"]:bank["lineage_pins"][k]=digest(lineage/k)
        catalog.write_text(json.dumps(d,indent=2)+"\n")

    for binary in [private/"engine_native_trailing_owner.so",*stage.glob("engine_aovl_historical_independence.so"),*(lineage.rglob("*.so"))]:
        r=subprocess.run(["ldd",str(binary)],capture_output=True,text=True,check=True)
        if "not found" in r.stdout:raise RuntimeError(f"Unresolved native library: {binary}\n{r.stdout}")
    print("PASS: bundle hashes, inherited inputs, Python versions, native library linkage",flush=True)
    if a.verify_only:return
    env=dict(os.environ,TL_EVIDENCE_LINEAGE=str(lineage),TL_HISTORICAL_STAGE=str(stage),
        TL_INHERITED_RUNTIME=str(private),TL_QUOTE_TAPE=str(tape),TL_NATIVE_RETENTION_REPORT="1",TL_MEMORY_LANE_QC="1" if a.check else "0",TL_UPSTREAM_CHECK="1" if a.check else "0",TL_FUSION_CHECK="1" if a.check else "0",TL_R03_GOVERNOR="1",TL_EVENT_UNION_NATIVE="1",TL_GEOMETRY_CAP="1",
        OPENBLAS_NUM_THREADS="1",OMP_NUM_THREADS="1",MKL_NUM_THREADS="1")
    env["TL_V18_FINITE"]="0" if a.check or a.legacy_v18 else "1"
    env["TL_LEAN_REPLAY"]="1" if a.lean_replay or a.operational_replay else "0"
    env["TL_OPERATIONAL_REPLAY"]="1" if a.operational_replay else "0"
    env["TL_OPERATIONAL_WITNESS"]="1" if a.operational_witness else "0"
    env["TL_SOURCE_PLANE"]=a.source_plane
    env["TL_EARLY_PACKET_CHECK"]="1" if a.check or a.early_check else "0"
    # Single-row resident models already use one thread. Avoid OpenMP workers
    # spinning on the sequential source clock.
    env.update(OMP_THREAD_LIMIT="1",NUMBA_NUM_THREADS="1",OMP_WAIT_POLICY="PASSIVE",GOMP_SPINCOUNT="0")

    # Clear optional experiment switches rather than inadvertently enabling stress or calibration.
    for k in ("TL_CALIBRATED","TL_STRESS_CAPITAL_CENTS","TL_RESIDENT_CHECK","TL_PLANE_ROUTE_CHECK","TL_EVIDENCE_CHECK","TL_COPY_SOURCE_REFERENCE"):env.pop(k,None)
    env["TL_STRESS_CAPITAL_CENTS"]=str(a.joint_capital_cents)
    env.pop("TL_SETTLEMENT_TRACE",None)
    env["TL_SETTLEMENT_MODEL"]=str(lineage/"single_execution_owner/settlement_conditioned.bin")
    env.pop("TL_MARKET_DIRECTION_MODEL",None)
    market=lineage/"single_execution_owner/market_direction.bin"
    if market.is_file():env["TL_MARKET_DIRECTION_MODEL"]=str(market)
    env["TL_SHADOW20_JOINT"]="1"
    env["TL_SHADOW20_FROZEN_CURRENT"]="1"
    if a.joint_entry_in:env["TL_SHADOW20_ENTRY_IN"]=str(a.joint_entry_in.resolve(strict=True))
    else:env.pop("TL_SHADOW20_ENTRY_IN",None)
    env.pop("TL_WINNER_ENTRY",None);env.pop("TL_WINNER_PATH",None)
    if a.winner_entry_in:env["TL_WINNER_ENTRY"]=str(a.winner_entry_in.resolve(strict=True))
    if a.winner_path_in:env["TL_WINNER_PATH"]=str(a.winner_path_in.resolve(strict=True))
    env["TL_SHADOW20_QC_ONLY"]="1" if a.joint_qc_only else "0"
    env.pop("TL_SHADOW20_SOURCE_IN",None)
    if a.joint_source_in:env["TL_SHADOW20_SOURCE_IN"]=str(a.joint_source_in.resolve(strict=True))
    env.pop("TL_SHADOW20_LIFECYCLE_RAW",None)
    env.pop("TL_SHADOW20_HOLD_VALUE_RAW",None)
    if a.joint_lifecycle_in:
        import numpy as np
        with np.load(a.joint_lifecycle_in.resolve(strict=True),allow_pickle=False) as z:
            w=np.asarray(z["w"],dtype="<f4");counts=np.asarray(z["n"],dtype="<u8")
            if w.shape!=(2,3,2,65) or counts.shape!=(2,3,2) or not np.isfinite(w).all():raise ValueError("lifecycle coefficient format")
            raw=work/"matured_lifecycle_parameters.bin";raw.write_bytes(w.tobytes()+counts.tobytes())
        env["TL_SHADOW20_LIFECYCLE_RAW"]=str(raw)
        with np.load(a.joint_lifecycle_in.resolve(strict=True),allow_pickle=False) as z:
            if "hold_value" in z:
                w=np.asarray(z["hold_value"],dtype="<f4");counts=np.asarray(z["hold_value_n"],dtype="<u8")
                if w.shape!=(2,3,65) or counts.shape!=(2,3) or not np.isfinite(w).all():raise ValueError("hold value format")
                if counts.any():
                    raw=work/"matured_hold_value_parameters.bin";raw.write_bytes(w.tobytes()+counts.tobytes())
                    env["TL_SHADOW20_HOLD_VALUE_RAW"]=str(raw)
    if bool(a.session_calendar)!=bool(a.session_calendar_sha256):raise ValueError("session calendar requires path and SHA256")
    env.pop("TL_VERIFIED_SESSION_CALENDAR",None);env.pop("TL_VERIFIED_SESSION_SHA256",None)
    if a.session_calendar:
        # Freeze a private copy before either native consumer opens the file.
        path=a.session_calendar.resolve(strict=True);dst=work/"authorized_session_windows.csv"
        copy(path,dst)
        if digest(dst)!=a.session_calendar_sha256.lower():raise ValueError("session calendar hash mismatch")
        env["TL_VERIFIED_SESSION_CALENDAR"]=str(dst)
        env["TL_VERIFIED_SESSION_SHA256"]=a.session_calendar_sha256.lower()
    env["PYTHONPATH"]=os.pathsep.join([os.environ.get("PYTHONPATH",""),str(private),str(lineage/"v11_compact_analog")]).strip(os.pathsep)
    env.pop("TL_MATURE_FIFO",None)
    env["TL_TERMINAL_TEACHERS"]="1"
    command=[sys.executable,"-u",str(lineage/"bounded_memory/run.py"),"--offset",str(a.offset),"--n",str(a.n),"--chunk",str(a.chunk),"--tag",a.tag]
    if not a.training_stream:
        subprocess.run(command,env=env,check=True)
    else:
        fifo=work/"mature_evidence.fifo";os.mkfifo(fifo,0o600)
        # Hold an independent writer until the replay exits so the consumer
        # cannot observe an early EOF between the two native producers.
        env["TL_MATURE_FIFO"]=str(fifo)
        args=[sys.executable,"-u",str(lineage/"mature_training/native_consumer.py"),"--fifo",str(fifo),"--receipt",str(work/"mature_stream_receipt.json"),"--tape",str(tape),"--offset",str(a.offset),"--n",str(a.n),"--entry",str(a.joint_entry_in.resolve(strict=True) if a.joint_entry_in else lineage/"native_execution/tl_directional_native/four.bin"),"--entry-out",str(work/"trained_entry.bin"),"--lifecycle-out",str(work/"trained_lifecycle.npz"),"--source-out",str(work/"trained_source.npz")]
        if a.joint_source_in:args.extend(["--source-in",str(a.joint_source_in.resolve(strict=True))])
        if a.joint_lifecycle_in:args.extend(["--lifecycle-in",str(a.joint_lifecycle_in.resolve(strict=True))])
        if a.joint_qc_only:args.append("--qc")
        consumer=subprocess.Popen(args,env=env)
        # A write-only guard is essential: if the reader dies, the producer
        # gets EPIPE instead of blocking forever behind a phantom reader.
        deadline=time.monotonic()+10
        while True:
            try:guard=os.open(fifo,os.O_WRONLY|os.O_NONBLOCK);break
            except OSError as e:
                if e.errno!=errno.ENXIO or consumer.poll() is not None or time.monotonic()>deadline:
                    consumer.kill();consumer.wait();fifo.unlink(missing_ok=True);raise
                time.sleep(.01)
        try:
            subprocess.run(command,env=env,check=True)
        finally:
            os.close(guard)
            try:rc=consumer.wait(timeout=60)
            except subprocess.TimeoutExpired:consumer.kill();consumer.wait();raise
            finally:fifo.unlink(missing_ok=True)
        if rc:raise RuntimeError("external matured evidence validation failed")

    subprocess.run([sys.executable,str(lineage/"single_execution_owner/grade.py"),a.tag],env=env,check=True)
if __name__=="__main__":main()
