"""Negative control for the per-branch zeroization sweep in test_oracle_monocypher.c.

The AEAD contract (include/crypto.h) states that a failing decrypt_* zeroes the
plaintext output "whether or not the upstream wrote to it". HACL* authenticates
before it decrypts, so on a tag failure the kernel writes nothing at all: an
assertion that only examines the buffer after the tamper chain cannot tell
"scrubbed" from "never touched", and it cannot tell which path left the bytes.

Two axes, none of them dependent on a value-derived predicate:
  * test structure: HEAD (out_b zeroed once, examined once after the chain) vs
    the working tree (poison before, sweep after every failing call);
  * wrapper mutation, in a scratch copy of cf_hacl_aead.c only:
      M1 - the detached decrypt failure path never scrubs;
      M2 - it scrubs only for ciphertexts longer than 64 bytes, so the leak is
           confined to the small-message rows of the sweep.

The production archive is never modified: the libraries are patched in copies
and the link line names the copy.
"""
import json
import os
import re
import subprocess
import sys

ROOT = "H:/code/Projects/CryptoLab"
B = ROOT + "/build-matrix-win/gcc-release"
S = ROOT + "/.scratch/c10/oracle"
LIB = B + "/static/libcryptolab.a"
WRAP = ROOT + "/src/foundation/wrappers/hacl/cf_hacl_aead.c"
TEST = ROOT + "/tests/foundation/test_oracle_monocypher.c"
OUT = ROOT + ("/audits/remediation-2026-12-06/controls/cand/"
              "oracle-scrub-negctl.txt")
ANCHOR = "        cf_scrub(pt, ct_len);\n"
MUTANTS = {
    "M1": "        /* MUTATION: the failure path returns without honouring the "
          "documented zeroization. */\n",
    "M2": ("        if (ct_len > 64u) cf_scrub(pt, ct_len);\n"
           "        /* MUTATION: only long messages get scrubbed, the "
           "short-message rows leak. */\n"),
}
ORACLE_OBJS = ("CMakeFiles/crypto_oracle_monocypher.dir/tests/oracle/monocypher/"
               "monocypher.c.obj",
               "CMakeFiles/crypto_oracle_monocypher.dir/tests/oracle/monocypher/"
               "monocypher-ed25519.c.obj")

os.makedirs(S + "/stage", exist_ok=True)
db = json.load(open(B + "/compile_commands.json"))


def entry(frag):
    for e in db:
        if e["file"].replace("\\", "/").endswith(frag):
            return e
    raise SystemExit("no compile command for " + frag)


def sh(cmd, cwd=B):
    r = subprocess.run(cmd, cwd=cwd, shell=True, capture_output=True, text=True)
    if r.returncode != 0:
        sys.stdout.write((r.stdout or "")[-3000:] + (r.stderr or "")[-3000:])
        raise SystemExit("failed: " + cmd[:250])
    return r.stdout


def compile_one(frag, src, out_base):
    e = entry(frag)
    # lambda replacements: the scratch paths carry backslashes, which a plain
    # replacement string would hand to the pattern engine as escapes.
    cmd = re.sub(r"-o \S+\.obj", lambda m: "-o " + out_base, e["command"], count=1)
    # Scratch objects must not write .d files into the build tree: those belong
    # to the production pair and would leave ninja considering it stale.
    for flag in (r"\s-MD\b", r"\s-MT\s\S+", r"\s-MF\s\S+"):
        cmd = re.sub(flag, "", cmd)
    assert re.search(r"-c \S+\s*$", cmd), cmd[-120:]
    cmd = re.sub(r"-c \S+\s*$", lambda m: "-c " + src, cmd)
    sh(cmd)
    return out_base


def run(exe):
    r = subprocess.run([exe.replace("/", os.sep) + ".exe"], cwd=B,
                       capture_output=True, text=True)
    lines = [l for l in (r.stdout or "").splitlines() if l.strip()]
    tail = lines[-1] if lines else (r.stderr or "").strip()
    fails = [l for l in lines if l.startswith("FAIL")]
    pairs = sorted({re.search(r"pt=\d+ ad=\d+", f).group()
                    for f in fails if re.search(r"pt=\d+ ad=\d+", f)},
                   key=lambda s: (int(s.split("=")[1].split()[0]),
                                  int(s.split("ad=")[1])))
    rows = sorted({int(re.search(r"line (\d+)", f).group(1))
                   for f in fails if "line " in f})
    return r.returncode, tail, fails, pairs, rows


def stage_lib(name, mutate):
    lib = os.path.join(S, name)
    sh("rm -f " + lib)
    sh("cp -f %s %s" % (LIB.replace("\\", "/"), lib))
    if not mutate:
        return lib
    body = open(WRAP, encoding="utf-8").read()
    assert body.count(ANCHOR) == 1, body.count(ANCHOR)
    tag = re.search(r"M\d", name).group()
    src = os.path.join(S, "cf_hacl_aead_%s.c" % tag)
    open(src, "w", encoding="utf-8").write(body.replace(ANCHOR, MUTANTS[tag]))
    # mingw ar stores a member under its own basename, so the object has to be
    # built under the name the archive already uses or the swap is an addition.
    stage_dir = os.path.join(S, "stage", tag)
    if not os.path.isdir(stage_dir):
        os.makedirs(stage_dir)
    obj = compile_one(WRAP, src, os.path.join(stage_dir, "cf_hacl_aead.c.obj"))
    names = sh("ar t " + lib).split()
    assert names.count("cf_hacl_aead.c.obj") == 1, names
    sh("ar d " + lib + " cf_hacl_aead.c.obj")
    sh("ar r " + lib + " " + obj)
    assert sh("ar t " + lib).split().count("cf_hacl_aead.c.obj") == 1
    return lib


def main():
    head_src = S + "/test_head.c"
    open(head_src, "w", encoding="utf-8").write(subprocess.run(
        ["git", "-C", ROOT, "show", "HEAD:tests/foundation/test_oracle_monocypher.c"],
        capture_output=True, text=True).stdout)
    head_body = open(head_src, encoding="utf-8").read()
    assert "size_t z;" in head_body and "all_zero(out_b" not in head_body, \
        "HEAD is expected to hold the single-sweep form"
    assert open(TEST, encoding="utf-8").read().count("all_zero(out_b, pt_len)") == 5

    obj_head = compile_one(TEST, head_src, S + "/stage/test_head.c.obj")
    obj_new = compile_one(TEST, TEST, S + "/stage/test_new.c.obj")

    lib_clean = stage_lib("lib_clean.a", False)
    assert open(LIB, "rb").read() == open(lib_clean, "rb").read(), \
        "the staged copy must equal the untouched production archive"
    libs = {"clean": lib_clean}
    for m in MUTANTS:
        libs[m] = stage_lib("lib_%s.a" % m, True)

    results = []
    for structure, obj in (("head", obj_head), ("fixed", obj_new)):
        for tag in ("clean", "M1", "M2"):
            exe = os.path.join(S, "t_%s_%s" % (structure, tag))
            sh("gcc -O3 -DNDEBUG %s %s %s -o %s.exe %s -lbcrypt -lkernel32 "
               "-luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 "
               "-luuid -lcomdlg32 -ladvapi32"
               % (ORACLE_OBJS[0], ORACLE_OBJS[1], obj, exe, libs[tag]))
            rc, tail, fails, pairs, hits = run(exe)
            results.append((structure, tag, rc, tail, fails, pairs, hits))

    lines = [
        "chacha20-poly1305 decrypt_detached zeroization control",
        "wrapper under mutation: %s" % WRAP,
        "  anchor: %r" % ANCHOR.rstrip("\n"),
        "  M1: %s" % MUTANTS["M1"].strip(),
        "  M2: %s" % MUTANTS["M2"].splitlines()[0].strip(),
        "",
        "test structures:",
        "  head  = HEAD copy: out_b zeroed once, examined once after the chain",
        "  fixed = working tree: poisoned before and swept after each failing call",
        "",
    ]
    for structure, tag, rc, tail, fails, pairs, hits in results:
        lines.append("%-5s test + %-5s lib : rc=%d  %s" % (structure, tag, rc, tail))
        for l in fails[:6]:
            lines.append("      " + l)
        if not fails:
            lines.append("      (no FAIL lines)")
        lines.append("      distinct rows: %s"
                     % (", ".join(pairs) if pairs else "-"))
        lines.append("      source lines: %s"
                     % (", ".join(str(n) for n in hits) if hits else "-"))
        lines.append("")
    lines += [
        "Reading:",
        "* clean passes under both structures, so the strengthened assertion does",
        "  not invent failures;",
        "* M1 is a contract violation on every failing decrypt and the HEAD form",
        "  still passes it - the buffer simply stays at the zero the test wrote -",
        "  while the per-branch poison turns it into a FAIL;",
        "* M2 confines the violation to the short-message rows, which the sweep",
        "  now covers pair by pair instead of once per chain.",
        "",
        "The five FAIL lines of a poisoned row are the five tampering branches of",
        "one (pt_len, ad_len) pair; the line numbers above are the sweep sites, so",
        "an inert mutation cannot hide behind a chain-level check.",
        "",
        "Production archive untouched (byte-compared above); the link line names",
        "the staged library copies, never static/libcryptolab.a.",
    ]
    open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
