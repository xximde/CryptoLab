"""Per-operation TOTAL stack consumption analysis.

GCC's -fstack-usage emits one .su record per function (single-frame size).
This script builds the intra-library call graph from objdump disassembly of
the compiled objects and reports, for each adapter entry point (operation
root), the maximum path sum of frame sizes — the TOTAL stack a single
operation can touch, not just one frame.

Limitations (documented in the final report):
- call edges come from disassembled call instructions of the library objects;
  leaf calls into libc (memcpy etc.) have no .su record and count as 0;
- frame sizes of inline-expanded code are attributed to the enclosing
  function by the compiler, which is exactly what we want;
- shared suffixes of the call graph are counted per path (no memoization of
  worst-case branches), totals are upper bounds per operation.

Usage: stack_analysis.py <build-dir> [objdump]
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gate_artifacts  # noqa: E402

ROOTS = [
    "crypto_mlkem1024_keygen", "crypto_mlkem1024_encaps",
    "crypto_mlkem1024_decaps", "crypto_mldsa87_keygen", "crypto_mldsa87_sign",
    "crypto_mldsa87_verify", "crypto_sntrup1277_keygen",
    "crypto_sntrup1277_encaps", "crypto_sntrup1277_decaps",
    "crypto_slh256f_keygen", "crypto_slh256f_sign", "crypto_slh256f_verify",
]

SU_RE = re.compile(r"^(.*?):(\d+):(\d+):([^\t]+)\t(\d+)\t(\w+)\s*$")
HDR_RE = re.compile(r"^[0-9a-fA-F]+ <([^>+]+)>:$")
INSN_RE = re.compile(r"^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2} )+)\s*\t?(\S+)")
RELOC_INLINE_RE = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:IMAGE_REL_\S+|R_\S+)\s+(\S+)\s*$")


def normalize(name):
    """GCC clone disambiguators differ between -fstack-usage output
    (.isra) and object symbols (.isra.0); unify by dropping the numeric
    clone-number suffix."""
    return re.sub(r"\.(isra|constprop|part|cold|llvm|localalias)\.\d+$",
                  r".\1", name)


def find_files(root, suffixes):
    out = []
    for dirpath, _dirs, files in os.walk(root):
        for f in files:
            if f.endswith(suffixes):
                out.append(os.path.join(dirpath, f))
    return out


def parse_su_files(build_dir):
    frames = {}
    for path in find_files(build_dir, ".su"):
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                m = SU_RE.match(line.strip())
                if not m:
                    continue
                func = normalize(m.group(4).strip())
                nbytes = int(m.group(5))
                if func not in frames or frames[func][0] < nbytes:
                    frames[func] = (nbytes, os.path.basename(path))
    return frames


def parse_call_graph(objdump, objects):
    """Returns dict caller -> set(callee).

    Disassembly of PE COFF objects annotates calls to symbols defined in the
    same object with the target name, but calls to external symbols carry the
    enclosing function as annotation and a zero displacement. For those, the
    operand relocation (E8 rel32: operand at addr+1) is printed on the line
    below the instruction and names the real target."""
    graph = {}
    for obj in objects:
        try:
            p = subprocess.run([objdump, "-dr", obj], capture_output=True,
                               text=True, timeout=120)
        except (OSError, subprocess.SubprocessError) as e:
            print("WARN objdump failed on %s: %s" % (obj, e))
            continue
        current = None
        pending_call = None
        for line in p.stdout.splitlines():
            hm = HDR_RE.match(line.strip())
            if hm:
                current = normalize(hm.group(1))
                graph.setdefault(current, set())
                pending_call = None
                continue
            if not current:
                continue
            rm = RELOC_INLINE_RE.match(line)
            if rm:
                if pending_call is not None and \
                        int(rm.group(1), 16) == pending_call + 1:
                    base = re.split(r"[+-]", rm.group(2))[0]
                    if base and not base.startswith(".") and base != current:
                        graph[current].add(normalize(base))
                pending_call = None
                continue
            im = INSN_RE.match(line)
            if not im:
                continue
            if im.group(3) in ("call", "jmp"):
                pending_call = int(im.group(1), 16)
                tail = line[line.find(im.group(3)):]
                am = re.search(r"<([^>+]+)(?:\+[^>]*)?>$", tail)
                if am and am.group(1) != current:
                    graph[current].add(normalize(am.group(1)))
                    pending_call = None
            else:
                pending_call = None
    return graph


def max_stack(root, graph, frames):
    """Max path sum of frame sizes from root; each function counted once per
    path. Returns (total, missing_function_names)."""
    best = 0
    missing = set()

    def dfs(node, seen, acc):
        nonlocal best
        if node not in frames:
            missing.add(node)
        else:
            acc += frames[node][0]
        best = max(best, acc)
        for callee in graph.get(node, ()):  # noqa: B007
            if callee in seen:
                continue
            seen.add(callee)
            dfs(callee, seen, acc)
            seen.remove(callee)

    dfs(root, {root}, 0)
    return best, missing


def main():
    if len(sys.argv) < 2:
        print("usage: stack_analysis.py <build-dir> [objdump]")
        return 2
    build_dir = sys.argv[1]
    objdump = sys.argv[2] if len(sys.argv) > 2 else "objdump"
    if gate_artifacts.fail_stale([build_dir], "STACK_ANALYSIS"):
        # A stack figure is a property of the build that produced it; reading
        # .su records left by an earlier configuration would report numbers that
        # no longer describe any source in the tree.
        return 1

    frames = parse_su_files(build_dir)
    objects = find_files(build_dir, (".o", ".obj"))
    graph = parse_call_graph(objdump, objects)

    print(".su records: %d functions, objects: %d" % (len(frames), len(objects)))
    if not frames:
        print("STACK_ANALYSIS_FAIL no -fstack-usage data")
        return 1

    exit_code = 0
    for root in ROOTS:
        if root not in frames:
            print("FAIL root %s not found in .su data" % root)
            exit_code = 1
            continue
        if root not in graph:
            print("FAIL root %s not found in call graph" % root)
            exit_code = 1
            continue
        total, missing = max_stack(root, graph, frames)
        libc_missing = sorted(m for m in missing
                              # Own code and the imported kernels carry their
                              # upstream prefixes; anything else is a real
                              # external call the frame budget cannot see.
                              if not (m.startswith("crypto") or
                                      m.startswith("mlk") or
                                      m.startswith("mld") or
                                      m.startswith("sntrup") or
                                      m.startswith("slh") or
                                      m.startswith("sha2")))
        print("TOTAL %-28s %7d bytes (max single frame %d)" %
              (root, total, frames[root][0]))
        if libc_missing:
            print("       external calls (no .su record): %s" %
                  ", ".join(libc_missing[:12]))
    print("STACK_ANALYSIS_OK" if exit_code == 0 else "STACK_ANALYSIS_FAIL")
    return exit_code


if __name__ == "__main__":
    sys.exit(main())
