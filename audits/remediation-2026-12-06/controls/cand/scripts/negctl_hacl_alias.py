"""Negative control for the test_hacl_hash.c overlap assertion (S9 candidate).

The mutation lives only in a scratch copy of the wrapper: the overlap guard
keeps returning CRYPTO_ERR_INVALID_ARG but writes through the alias first. The
old tautology (msg[8] == msg[8]) cannot see that; the snapshot/memcmp can.
"""
import json, os, re, subprocess

ROOT = "H:/code/Projects/CryptoLab"
B = ROOT + "/build-matrix-win/gcc-release"
S = ROOT + "/.scratch/c10"
LIB = "static/libcryptolab.a"
os.makedirs(S, exist_ok=True)
db = json.load(open(B + "/compile_commands.json"))


def entry(frag):
    for e in db:
        if e["file"].replace("\\", "/").endswith(frag):
            return e
    raise SystemExit("no compile command for " + frag)


def sh(cmd):
    try:
        r = subprocess.run(cmd, cwd=B, shell=True, capture_output=True, text=True)
    except Exception as exc:  # noqa: BLE001 - surface the failing command
        raise SystemExit("spawn failed for %r: %s" % (cmd[:300], exc))
    if r.returncode != 0:
        print(r.stdout[-3000:], r.stderr[-3000:])
        raise SystemExit("failed: " + cmd[:200])
    return r.stdout


def compile_test(src, out):
    e = entry("tests/foundation/test_hacl_hash.c")
    cmd = re.sub(r"-o \S+", "-o " + out + ".obj", e["command"], count=1)
    cmd = re.sub(r"-c \S+", "-c " + src, cmd, count=1)
    sh(cmd)
    sh("gcc -O3 -DNDEBUG -o %s.exe %s.obj %s -lbcrypt -lkernel32 -luser32 "
       "-lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 "
       "-ladvapi32" % (out, out, LIB))


def build_lib(dst, mutate):
    sh("rm -f " + dst)
    sh("cp -f " + LIB + " " + dst)
    if not mutate:
        return
    # the member must keep the basename it has inside the archive, otherwise
    # ar adds a second definition next to the original one.
    obj = S + "/stage/cf_hacl_hash.c.obj"
    os.makedirs(S + "/stage", exist_ok=True)
    path = ROOT + "/src/foundation/wrappers/hacl/cf_hacl_hash.c"
    body = open(path).read()
    guard = ("if (cf_spans_overlap(out, out_len, in, in_len))\n"
             "        return CRYPTO_ERR_INVALID_ARG;")
    assert body.count(guard) == 1, body.count(guard)
    body = body.replace(
        guard,
        "if (cf_spans_overlap(out, out_len, in, in_len)) {\n"
        "        out[0] = 0x00u; /* MUTATION: damaged before refusing */\n"
        "        return CRYPTO_ERR_INVALID_ARG;\n    }")
    src = S + "/cf_hacl_hash_mut.c"
    open(src, "w").write(body)
    e = entry("wrappers/hacl/cf_hacl_hash.c")
    cmd = re.sub(r"-o \S+", "-o " + obj, e["command"], count=1)
    cmd = re.sub(r"-c \S+", "-c " + src, cmd, count=1)
    sh(cmd)
    names = sh("ar t " + dst).split()
    assert names.count("cf_hacl_hash.c.obj") == 1, names
    sh("ar d " + dst + " cf_hacl_hash.c.obj")
    sh("ar r " + dst + " " + obj)
    assert sh("ar t " + dst).split().count("cf_hacl_hash.c.obj") == 1


def run(exe):
    r = subprocess.run([exe.replace("/", os.sep) + ".exe"], cwd=B,
                       capture_output=True, text=True)
    tail = [l for l in r.stdout.splitlines() if l.strip()][-1] if r.stdout.strip() else r.stderr
    fails = [l for l in r.stdout.splitlines() if "FAIL" in l]
    return r.returncode, tail, fails


build_lib(S + "/lib_clean.a", False)
build_lib(S + "/lib_mut.a", True)
sh("mv -f " + LIB + " " + LIB + ".orig")
try:
    head_src = S + "/test_hacl_hash_head.c"
    open(head_src, "w").write(subprocess.run(
        ["git", "-C", ROOT, "show", "HEAD:tests/foundation/test_hacl_hash.c"],
        capture_output=True, text=True).stdout)
    assert "msg[8] == msg[8]" in open(head_src).read()
    rows = []
    for lib, tag in (("clean", "clean"), ("mut", "mut")):
        sh("cp -f %s/lib_%s.a %s" % (S, tag, LIB))
        for src, sname in ((head_src, "head"),
                           (ROOT + "/tests/foundation/test_hacl_hash.c", "fixed")):
            out = S + "/t_" + sname + "_" + tag
            compile_test(src, out)
            rc, tail, fails = run(out)
            rows.append((sname, tag, rc, tail, fails))
finally:
    sh("mv -f " + LIB + ".orig " + LIB)

with open(S + "/negctl_result.txt", "w") as f:
    for sname, tag, rc, tail, fails in rows:
        f.write("%-5s test + %-5s lib : rc=%d  %s\n" % (sname, tag, rc, tail))
        for l in fails[:12]:
            f.write("      " + l + "\n")
print(open(S + "/negctl_result.txt").read())
