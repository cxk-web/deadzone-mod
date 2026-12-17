#!/usr/bin/env python3
"""Pack stub.exe + DeadZoneMod.dll into single-file dist/DeadZoneMod.exe and optionally sync ModHub."""
import os, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
stub_path = os.path.join(ROOT, "build", "stub.exe")
dll_path  = os.path.join(ROOT, "build", "DeadZoneMod.dll")
out_dir   = os.path.join(ROOT, "dist")
out_path  = os.path.join(out_dir, "DeadZoneMod.exe")
os.makedirs(out_dir, exist_ok=True)

stub = open(stub_path, "rb").read()
dll  = open(dll_path, "rb").read()
out  = stub + b"DEADZONEMOD_PAYLOAD_v1" + struct.pack("<Q", len(dll)) + dll
open(out_path, "wb").write(out)
print(f"[pack] DeadZoneMod.dll={len(dll):,} B + stub={len(stub):,} B -> {out_path} ({len(out):,} B)")

if os.environ.get("MODHUB_SKIP_SYNC") != "1":
    hub_build = os.path.normpath(os.path.join(ROOT, "..", "整合", "tools", "build.py"))
    if os.path.isfile(hub_build):
        print("[pack] Syncing ModHub bundle...")
        r = subprocess.run([sys.executable, hub_build, "--use-existing-dlls", "--auto-snapshot"], check=False)
        if r.returncode != 0:
            print(f"[pack][warn] ModHub sync returned rc={r.returncode}", file=sys.stderr)
