"""Negative control for the test_aes.c descriptor-shape assertion.

Mutation is a scratch copy of src/crypto.c: the aes-256-gcm max_tag_size grows
by one. No AES behaviour changes, so only a check bound to the live registry can
see it. Production tree is untouched; the archive is patched in a copy.
"""
import json, os, re, subprocess

ROOT = "H:/code/Projects/CryptoLab"
B = ROOT + "/build-matrix-win/gcc-release"
S = ROOT + "/.scratch/c11"
LIB = "static/libcryptolab.a"
os.makedirs(S + "/stage", exist_ok=True)
db = json.load(open(B + "/compile_commands.json"))


def entry(frag):
    for e in db:
        if e["file"].replace("\\", "/").endswith(frag):
            return e
    raise SystemExit("no compile command for " + frag)


def sh(cmd):
    try:
        r = subprocess.run(cmd, cwd=B, shell=True, capture_output=True, text=True)
    except Exception as exc:  # noqa: BLE001
        raise SystemExit("spawn failed for %r: %s" % (cmd[:300], exc))
    if r.returncode != 0:
        print(r.stdout[-2500:], r.stderr[-2500:])
        raise SystemExit("failed: " + cmd[:220])
    return r.stdout


def compile_one(frag, src, out_base):
    e = entry(frag)
    cmd = re.sub(r"-o \S+\.obj", "-o " + out_base, e["command"], count=1)
    # the source is the last token: a bare "-c " search also hits include
    # paths that end in "...-c", which would leave two inputs for gcc.
    assert re.search(r"-c \S+\s*$", cmd), cmd[-80:]
    cmd = re.sub(r"-c \S+\s*$", "-c " + src, cmd)
    sh(cmd)
    return out_base


def compile_test(src, out):
    obj = compile_one("tests/foundation/test_aes.c", src, out + ".obj")
    sh("gcc -O3 -DNDEBUG -o %s.exe %s %s -lbcrypt -lkernel32 -luser32 -lgdi32 "
       "-lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32"
       % (out, obj, LIB))


def build_lib(dst, mutate):
    sh("rm -f " + dst)
    sh("cp -f " + LIB + " " + dst)
    if not mutate:
        return
    path = ROOT + "/src/crypto.c"
    body = open(path, encoding="utf-8").read()
    at = body.index('.name = "aes-256-gcm",')
    line = "            .max_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,\n"
    cut = body.index(line, at)
    src = S + "/crypto_mut.c"
    open(src, "w", encoding="utf-8").write(
        body[:cut] + "            .max_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE + 1u,\n"
        + body[cut + len(line):])
    obj = compile_one("src/crypto.c", src, S + "/stage/crypto.c.obj")
    names = sh("ar t " + dst).split()
    assert names.count("crypto.c.obj") == 1, names
    sh("ar d " + dst + " crypto.c.obj")
    sh("ar r " + dst + " " + obj)
    assert sh("ar t " + dst).split().count("crypto.c.obj") == 1


def run(exe):
    r = subprocess.run([exe.replace("/", os.sep) + ".exe"], cwd=B,
                       capture_output=True, text=True)
    lines = [l for l in r.stdout.splitlines() if l.strip()]
    tail = lines[-1] if lines else r.stderr.strip()
    fails = [l for l in lines if l.startswith("FAIL")]
    return r.returncode, tail, fails


build_lib(S + "/lib_clean.a", False)
build_lib(S + "/lib_mut.a", True)
sh("mv -f " + LIB + " " + LIB + ".orig")
try:
    head_src = S + "/test_aes_head.c"
    open(head_src, "w", encoding="utf-8").write(subprocess.run(
        ["git", "-C", ROOT, "show", "HEAD:tests/foundation/test_aes.c"],
        capture_output=True, text=True).stdout)
    assert "desc_mirror[i].cipher.block_encrypt == NULL" in open(head_src).read()
    rows = []
    for tag in ("clean", "mut"):
        sh("cp -f %s/lib_%s.a %s" % (S, tag, LIB))
        for src, sname in ((head_src, "head"),
                           (ROOT + "/tests/foundation/test_aes.c", "fixed")):
            out = S + "/t_" + sname + "_" + tag
            compile_test(src, out)
            rc, tail, fails = run(out)
            rows.append((sname, tag, rc, tail, fails))
finally:
    sh("mv -f " + LIB + ".orig " + LIB)

with open(S + "/negctl_result.txt", "w") as f:
    for sname, tag, rc, tail, fails in rows:
        f.write("%-5s test + %-5s lib : rc=%d  %s\n" % (sname, tag, rc, tail))
        for l in fails[:10]:
            f.write("      " + l + "\n")
print(open(S + "/negctl_result.txt").read())
