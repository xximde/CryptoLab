import json, os, shutil, subprocess

ROOT = r"H:\code\Projects\CryptoLab"
TREE = os.path.join(ROOT, "build-matrix-win", "gcc-release")
SCR = os.path.join(ROOT, ".scratch", "c9")
GCC = r"F:\System\mingw64\bin\gcc.exe"

db = json.load(open(os.path.join(TREE, "compile_commands.json"), encoding="utf-8"))
entry = next(e for e in db if e["file"].replace("\\", "/").endswith("wrappers/xkcp/cf_xkcp.c"))
cmd = entry["command"].split()
src_token = cmd[-1]
obj_token = cmd[cmd.index("-o") + 1]
assert src_token.replace("\\", "/").endswith("cf_xkcp.c"), src_token

head_src = os.path.join(SCR, "cf_xkcp_head.c")
head_txt = subprocess.run(["git", "-C", ROOT, "show", "HEAD:src/foundation/wrappers/xkcp/cf_xkcp.c"],
                          capture_output=True, text=True, encoding="utf-8").stdout
open(head_src, "w", encoding="utf-8").write(head_txt)
head_obj = os.path.join(SCR, "cf_xkcp_head.obj")
c = [GCC] + [x for x in cmd[1:] if x not in ("-o", "-c", obj_token, src_token)]
c += ["-o", head_obj, "-c", head_src]
p = subprocess.run(c, cwd=entry["directory"], capture_output=True, text=True,
                   encoding="utf-8", errors="replace")
print("head obj rc=", p.returncode, p.stderr[:400])

lib = os.path.join(TREE, "static", "libcryptolab.a")
head_lib = os.path.join(SCR, "libcryptolab_xkcphead.a")
shutil.copyfile(lib, head_lib)
# member names in this archive are flat basenames, and so is the name ar r
# records; stage the object under the name it must replace.
stage = os.path.join(SCR, "stage")
os.makedirs(stage, exist_ok=True)
staged_obj = os.path.join(stage, "cf_xkcp.c.obj")
shutil.copyfile(head_obj, staged_obj)
subprocess.run(["ar", "d", head_lib, "cf_xkcp.c.obj"], check=True)
subprocess.run(["ar", "r", head_lib, staged_obj], check=True)
names = subprocess.run(["ar", "t", head_lib], capture_output=True, text=True).stdout.split()
assert names.count("cf_xkcp.c.obj") == 1, names
assert "cf_xkcp_head.obj" not in names, names
print("archive members:", len(names))

flags = [GCC, "-std=c17", "-O2", "-Wall", "-Wextra", "-pedantic-errors",
         "-I" + os.path.join(ROOT, "include"), "-I" + os.path.join(ROOT, "src"),
         "-I" + os.path.join(ROOT, "src", "foundation", "wrappers", "xkcp"),
         "-DCRYPTO_FOUNDATION=1"]
res = {}
for tag, libpath in (("head", head_lib), ("fixed", lib)):
    exe = os.path.join(SCR, "ts_dump_%s.exe" % tag)
    p = subprocess.run(flags + [os.path.join(SCR, "ts_dump.c"), libpath,
                                "-lbcrypt", "-o", exe],
                       capture_output=True, text=True, encoding="utf-8", errors="replace")
    if p.returncode:
        print(tag, "compile/link failed:", p.stderr[:1500])
        res[tag] = None
        continue
    r = subprocess.run([exe], capture_output=True, text=True, encoding="utf-8",
                       errors="replace", cwd=SCR)
    res[tag] = r.stdout
    print(tag, "lines:", len(r.stdout.splitlines()))

hp = os.path.join(SCR, "ts-dump-head.txt")
fp = os.path.join(SCR, "ts-dump-fixed.txt")
open(hp, "w", encoding="utf-8", newline="\n").write(res["head"] or "")
open(fp, "w", encoding="utf-8", newline="\n").write(res["fixed"] or "")
print("identical:", (res["head"] or "") == (res["fixed"] or ""))
if res["head"] != res["fixed"]:
    a = (res["head"] or "").splitlines()
    b = (res["fixed"] or "").splitlines()
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            print("first diff line", i, "\n  HEAD ", x[:120], "\n  FIXED", y[:120])
            break
