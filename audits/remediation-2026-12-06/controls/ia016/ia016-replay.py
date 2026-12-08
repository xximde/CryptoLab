"""IA-016 replay: TurboSHAKE domain byte, HEAD vs post-OQ-5, all 256 values.

Re-runs the IA-016 probe (controls/ia016/ia016-replay.c) against the HEAD
object (git show HEAD:src/foundation/wrappers/xkcp/cf_xkcp.c, swapped into a
copy of the release archive) and against the current tree, then asserts:

- HEAD (pre-fix): only D=0 is refused; 0x01..0xFF is accepted (the defect).
- fixed: exactly 0x01..0x7F is accepted on both the one-shot and streaming
  paths; 0x00 and 0x80..0xFF are CRYPTO_ERR_INVALID_ARG.
- every D the two versions both accept produces the same digest, i.e. the
  RFC range fix changed only the refusal set, not any accepted output.

The archive-swap technique is the one used by controls/cand/scripts/
ts_head_swap.py (member names are flat basenames in this archive).
"""
import json
import os
import shutil
import subprocess
import sys

ROOT = r"H:\code\Projects\CryptoLab"
TREE = os.path.join(ROOT, "build-matrix-win", "gcc-release")
HERE = os.path.dirname(os.path.abspath(__file__))
SCR = os.path.join(HERE, "work")
GCC = r"F:\System\mingw64\bin\gcc.exe"
AR = r"F:\System\mingw64\bin\ar.exe"

db = json.load(open(os.path.join(TREE, "compile_commands.json"), encoding="utf-8"))
entry = next(e for e in db
             if e["file"].replace("\\", "/").endswith("wrappers/xkcp/cf_xkcp.c"))
cmd = entry["command"].split()
src_token = cmd[-1]
obj_token = cmd[cmd.index("-o") + 1]

os.makedirs(SCR, exist_ok=True)
head_src = os.path.join(SCR, "cf_xkcp_head.c")
head_txt = subprocess.run(
    ["git", "-C", ROOT, "show", "HEAD:src/foundation/wrappers/xkcp/cf_xkcp.c"],
    capture_output=True, text=True, encoding="utf-8").stdout
open(head_src, "w", encoding="utf-8", newline="\n").write(head_txt)
head_obj = os.path.join(SCR, "cf_xkcp_head.obj")
c = [GCC] + [x for x in cmd[1:] if x not in ("-o", "-c", obj_token, src_token)]
c += ["-o", head_obj, "-c", head_src]
p = subprocess.run(c, cwd=entry["directory"], capture_output=True, text=True,
                   encoding="utf-8", errors="replace")
assert p.returncode == 0, p.stderr

lib = os.path.join(TREE, "static", "libcryptolab.a")
head_lib = os.path.join(SCR, "libcryptolab_head.a")
shutil.copyfile(lib, head_lib)
stage = os.path.join(SCR, "stage")
os.makedirs(stage, exist_ok=True)
staged = os.path.join(stage, "cf_xkcp.c.obj")
shutil.copyfile(head_obj, staged)
subprocess.run([AR, "d", head_lib, "cf_xkcp.c.obj"], check=True)
subprocess.run([AR, "r", head_lib, staged], check=True)
names = subprocess.run([AR, "t", head_lib], capture_output=True,
                       text=True).stdout.split()
assert names.count("cf_xkcp.c.obj") == 1

flags = [GCC, "-std=c17", "-O2", "-Wall", "-Wextra", "-pedantic-errors",
         "-I" + os.path.join(ROOT, "include"),
         "-I" + os.path.join(ROOT, "src"),
         "-I" + os.path.join(ROOT, "src", "foundation", "wrappers", "xkcp"),
         "-DCRYPTO_FOUNDATION=1"]

runs = {}
for tag, libpath in (("head", head_lib), ("fixed", lib)):
    exe = os.path.join(SCR, "ia016_%s.exe" % tag)
    p = subprocess.run(flags + [os.path.join(HERE, "ia016-replay.c"), libpath,
                                "-lbcrypt", "-o", exe],
                       capture_output=True, text=True, encoding="utf-8",
                       errors="replace")
    assert p.returncode == 0, "%s: %s" % (tag, p.stderr)
    r = subprocess.run([exe], capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    assert r.returncode == 0
    runs[tag] = r.stdout.splitlines()

assert len(runs["head"]) == 256 and len(runs["fixed"]) == 256

def parse(lines):
    out = {}
    for ln in lines:
        f = dict(x.split("=", 1) for x in ln.split())
        out[int(f["d"], 16)] = (int(f["oneshot"]), int(f["ctx"]), f["dg"])
    return out

head = parse(runs["head"])
fixed = parse(runs["fixed"])

head_accepted = sorted(d for d, (r1, r2, _dg) in head.items()
                       if r1 == 0 and r2 == 0)
fixed_accepted = sorted(d for d, (r1, r2, _dg) in fixed.items()
                        if r1 == 0 and r2 == 0)
checks = [
    ("HEAD refuses only D=0 (defect as recorded)",
     head_accepted == list(range(1, 256))),
    ("HEAD accepted the out-of-range domains 0x80..0xFF",
     all(head[d][0] == 0 and head[d][1] == 0 for d in range(0x80, 0x100))),
    ("fixed accepts exactly 0x01..0x7F on both paths",
     fixed_accepted == list(range(1, 0x80))
     and all(fixed[d][0] == 0 and fixed[d][1] == 0 for d in range(1, 0x80))),
    ("fixed refuses 0x00 and 0x80..0xFF on both paths with INVALID_ARG",
     all(fixed[d][0] == -1 and fixed[d][1] == -1
         for d in list(range(0x80, 0x100)) + [0])),
    ("digests of all in-range D unchanged by the fix",
     all(head[d][2] == fixed[d][2] and fixed[d][2] != ""
         for d in range(1, 0x80))),
]
result = {
    "head_archive": "HEAD cf_xkcp.c object swapped into a copy of the release archive",
    "head_accepted": [hex(d) for d in head_accepted],
    "fixed_accepted": [hex(d) for d in fixed_accepted],
    "checks": [[n, bool(ok)] for n, ok in checks],
    "failed": [n for n, ok in checks if not ok],
    "head_output": os.path.join(HERE, "ia016-replay-head.txt"),
    "fixed_output": os.path.join(HERE, "ia016-replay-fixed.txt"),
    "scope": "Probe compiled against the release archive; HEAD object built "
             "with the recorded gcc-release flags; no production file touched.",
}
open(os.path.join(HERE, "ia016-replay-head.txt"), "w", encoding="utf-8",
     newline="\n").write("\n".join(runs["head"]) + "\n")
open(os.path.join(HERE, "ia016-replay-fixed.txt"), "w", encoding="utf-8",
     newline="\n").write("\n".join(runs["fixed"]) + "\n")
ok_all = not result["failed"]
result["verdict"] = "REPLAY_OK" if ok_all else "REPLAY_FAILED"
with open(os.path.join(HERE, "ia016-replay.json"), "w", encoding="utf-8",
          newline="\n") as f:
    json.dump(result, f, indent=2)
    f.write("\n")
for n, ok in checks:
    print(("PASS" if ok else "FAIL"), n)
print(result["verdict"])
sys.exit(0 if ok_all else 1)
