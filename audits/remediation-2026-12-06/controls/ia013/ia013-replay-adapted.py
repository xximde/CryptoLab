"""Adapted replay of the auditor's main_stack_controls.py (IA-013).

The original script stopped working after the stage-1 hardening of
tests/stack_analysis.py: parse_su_files() and parse_call_graph() now return
(result, diagnostics) pairs, max_stack() returns a 4-tuple
(total, missing, uncertain, recursive), and the CLI enumerates objects via
check_noalloc.library_object_files(), which only walks CMake `<target>.dir`
directories. This adapted copy keeps the original untouched and proves the
same property on the same construction: a library object whose real frame is
8208 bytes is compiled with -fstack-usage OUTSIDE the tested tree, so its
.su record is missing; the pre-fix analyzer reports TOTAL=48 / OK for roots
that call it, the post-fix analyzer reports the missing frame and FAILs.

Minimal adaptations (all forced by the analyzer's API, none change the
experiment):
1. parse_su_files/parse_call_graph results unpacked from pairs.
2. max_stack unpacked from the 4-tuple; the synthetic cycle frame is a
   3-tuple (size, source, kind) as the current API expects.
3. Objects live under fixture/<target>.dir/ so the post-fix CLI sees them
   (pre-fix CLI used find_files and sees the same layout without change).
4. Output paths remapped to controls/ia013/; the audit directory and its
   main-stack-controls.json are not written.
5. The HEAD copy (stack_analysis_HEAD.py = git show HEAD:tests/stack_analysis.py,
   byte-identical, commit 070b3076) runs as a subprocess/module with
   PYTHONPATH pointing at <repo>/tests so its `import gate_artifacts`
   resolves against the repository copy; on a fixture without CMakeCache
   fail_stale() is a note, not a stop, in both generations.

Generated objects are not executed; no production file is touched.
"""
import importlib.util
import json
import os
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
TESTS = os.path.join(ROOT, "tests")
sys.path.insert(0, TESTS)

CC = "F:/System/mingw64/bin/gcc.exe"
OBJDUMP = "F:/System/mingw64/bin/objdump.exe"
REPRO = os.path.join(HERE, "repro")
FIXTURE = os.path.join(REPRO, "fixture")
LEAF_OUT = os.path.join(REPRO, "leaf-out-of-tree")

HEAD_PATH = os.path.join(HERE, "stack_analysis_HEAD.py")
HEAD_SHA = "see untracked-sha256 below"

import stack_analysis  # current (post-fix) analyzer


def sh(args):
    p = subprocess.run(args, capture_output=True, text=True)
    return {"args": args, "rc": p.returncode, "output": p.stdout + p.stderr}


def load_head():
    sys.path.insert(0, TESTS)
    spec = importlib.util.spec_from_file_location("stack_analysis_HEAD", HEAD_PATH)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def build_fixture():
    if os.path.isdir(REPRO):
        shutil.rmtree(REPRO)
    os.makedirs(os.path.join(FIXTURE, "roots.dir"))
    os.makedirs(os.path.join(FIXTURE, "leaf.dir"))
    os.makedirs(LEAF_OUT)
    roots_c = os.path.join(REPRO, "roots.c")
    with open(roots_c, "w", newline="\n") as f:
        f.write("extern int crypto_audit_leaf(int);\n")
        for r in stack_analysis.ROOTS:
            f.write("int %s(void) { return crypto_audit_leaf(1); }\n" % r)
    leaf_c = os.path.join(REPRO, "leaf.c")
    with open(leaf_c, "w", newline="\n") as f:
        f.write("int crypto_audit_leaf(int n) { volatile unsigned char buf[8192];"
                " buf[0]=(unsigned char)n; buf[8191]=7; return buf[0]+buf[8191]; }\n")
    cmds = []
    # roots: object and .su record INSIDE the tested tree
    cmds.append(sh([CC, "-O0", "-fstack-usage", "-fno-inline", "-c", roots_c,
                    "-o", os.path.join(FIXTURE, "roots.dir", "roots.o")]))
    # leaf: object compiled OUTSIDE the tree, so its .su never enters it;
    # only the object is copied in (the auditor's construction, unchanged)
    leaf_o_out = os.path.join(LEAF_OUT, "leaf.o")
    cmds.append(sh([CC, "-O0", "-fstack-usage", "-fno-inline", "-c", leaf_c,
                    "-o", leaf_o_out]))
    for c in cmds:
        if c["rc"]:
            raise RuntimeError(c)
    shutil.copyfile(leaf_o_out, os.path.join(FIXTURE, "leaf.dir", "leaf.o"))
    # dynamic,bounded record at the tree root (auditor's line, unchanged)
    with open(os.path.join(FIXTURE, "dynamic-format.su"), "w", newline="\n") as f:
        f.write("audit.c:1:1:crypto_audit_dynamic\t9000\tdynamic,bounded\n")
    return cmds


def probe(mod, label):
    """API-level probes; supports both the 2-tuple and 4-tuple max_stack."""
    out = {"version": label}
    su = mod.parse_su_files(FIXTURE)
    frames = su[0] if isinstance(su, tuple) else su
    out["su_functions"] = len(frames)
    out["su_unparsed"] = su[1] if isinstance(su, tuple) and len(su) > 1 else "not tracked"
    objs = [os.path.join(FIXTURE, "roots.dir", "roots.o"),
            os.path.join(FIXTURE, "leaf.dir", "leaf.o")]
    cg = mod.parse_call_graph(OBJDUMP, objs)
    graph = cg[0] if isinstance(cg, tuple) else cg
    root = mod.ROOTS[0]
    ms = mod.max_stack(root, graph, frames)
    out["root"] = root
    out["root_callees"] = sorted(graph.get(root, ()))
    out["max_stack"] = [sorted(x) if isinstance(x, (set, frozenset)) else x
                        for x in ms]
    out["max_stack_missing_includes_leaf"] = "crypto_audit_leaf" in ms[1]
    # dynamic,bounded parsing
    out["dynamic_bounded_parsed"] = "crypto_audit_dynamic" in frames
    if "crypto_audit_dynamic" in frames:
        out["dynamic_bounded_record"] = list(frames["crypto_audit_dynamic"])
    # non-static frame is flagged as uncertain when actually on a path
    ms_dyn = mod.max_stack("crypto_audit_dynamic",
                           {"crypto_audit_dynamic": set()}, frames)
    out["dynamic_on_path"] = [sorted(x) if isinstance(x, (set, frozenset)) else x
                              for x in ms_dyn]
    # self-recursion
    if label == "HEAD":
        cyc_frames = {"a": (64, "fixture")}
    else:
        cyc_frames = {"a": (64, "fixture", "static")}
    cyc = mod.max_stack("a", {"a": {"a"}}, cyc_frames)
    out["self_recursion"] = [sorted(x) if isinstance(x, (set, frozenset)) else x
                             for x in cyc]
    return out


def main():
    cmds = build_fixture()
    head = load_head()
    leaf_su = os.path.join(LEAF_OUT, "leaf.su")
    with open(leaf_su) as f:
        known_leaf = f.read().strip()

    env = os.environ.copy()
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["PYTHONPATH"] = TESTS
    cli_head = subprocess.run([sys.executable, "-B", HEAD_PATH, FIXTURE, OBJDUMP],
                              capture_output=True, text=True, env=env)
    cli_cur = subprocess.run([sys.executable, "-B",
                              os.path.join(TESTS, "stack_analysis.py"),
                              FIXTURE, OBJDUMP],
                             capture_output=True, text=True, env=env)

    result = {
        "adapted_from": "audits/independent-2026-12-06/reproductions/main_stack_controls.py",
        "head_copy": "controls/ia013/stack_analysis_HEAD.py (git show HEAD:tests/stack_analysis.py, 070b3076)",
        "head_copy_sha256": __import__("hashlib").sha256(
            open(HEAD_PATH, "rb").read()).hexdigest(),
        "adaptations": "see module docstring; audit directory untouched",
        "commands": cmds,
        "known_leaf_su_out_of_tree": known_leaf,
        "fixture_layout": {"in_tree": ["roots.dir/roots.o", "roots.dir/roots.su",
                                       "leaf.dir/leaf.o", "dynamic-format.su"],
                           "out_of_tree": ["leaf-out-of-tree/leaf.o",
                                           "leaf-out-of-tree/leaf.su"]},
        "head": probe(head, "HEAD"),
        "fixed": probe(stack_analysis, "FIXED"),
        "cli_head": {"rc": cli_head.returncode,
                     "output": cli_head.stdout + cli_head.stderr},
        "cli_fixed": {"rc": cli_cur.returncode,
                      "output": cli_cur.stdout + cli_cur.stderr},
        "verdicts": {},
    }

    head_ms = result["head"]["max_stack"]
    fixed_ms = result["fixed"]["max_stack"]
    checks = [
        ("same construction: leaf frame is 8208 and outside the tree",
         "8208" in known_leaf),
        ("same situation on both versions: root total stays 48 "
         "(the 8208-byte frame is invisible to both)",
         head_ms[0] == 48 and fixed_ms[0] == 48),
        ("HEAD: missing frame counted as zero and verdict OK (auditor's finding)",
         result["cli_head"]["rc"] == 0 and "STACK_ANALYSIS_OK" in result["cli_head"]["output"]),
        ("FIXED: missing internal frame is named",
         result["fixed"]["max_stack_missing_includes_leaf"]),
        ("FIXED: missing internal frame fails the verdict",
         result["cli_fixed"]["rc"] == 1 and "STACK_ANALYSIS_FAIL" in result["cli_fixed"]["output"]
         and "crypto_audit_leaf" in result["cli_fixed"]["output"]),
        ("HEAD: dynamic,bounded record not parsed (auditor's finding)",
         result["head"]["dynamic_bounded_parsed"] is False),
        ("FIXED: dynamic,bounded record parsed",
         result["fixed"]["dynamic_bounded_parsed"] is True
         and result["fixed"]["dynamic_bounded_record"][0] == 9000
         and result["fixed"]["dynamic_bounded_record"][2] == "dynamic,bounded"),
        ("FIXED: non-static frame on a path is flagged uncertain",
         any("crypto_audit_dynamic" in str(u) for u in result["fixed"]["dynamic_on_path"][2])),
        ("HEAD: self-recursion yields a finite number with no recursion marker",
         head_ms if False else result["head"]["self_recursion"][0] == 64
         and result["head"]["self_recursion"][1] == []),
        ("FIXED: self-recursion is flagged (no finite bound implied)",
         result["fixed"]["self_recursion"][0] == 64
         and result["fixed"]["self_recursion"][3] == ["a"]),
    ]
    failed = [name for name, ok in checks if not ok]
    result["verdicts"] = {"checks": [[n, bool(ok)] for n, ok in checks],
                          "failed": failed,
                          "property_preserved": not failed}
    out_json = os.path.join(HERE, "ia013-adapted-replay.json")
    with open(out_json, "w", newline="\n") as f:
        f.write(json.dumps(result, indent=2) + "\n")
    lines = []
    for name, ok in checks:
        lines.append("%s %s" % ("PASS" if ok else "FAIL", name))
    lines.append("cli HEAD rc=%d (STACK_ANALYSIS_OK expected)" % result["cli_head"]["rc"])
    lines.append("cli FIXED rc=%d (STACK_ANALYSIS_FAIL expected)" % result["cli_fixed"]["rc"])
    lines.append("PROPERTY PRESERVED" if not failed else "CHECKS FAILED: %s" % failed)
    out_txt = os.path.join(HERE, "ia013-adapted-replay.txt")
    with open(out_txt, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines))
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
