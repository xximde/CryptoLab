"""Per-operation TOTAL stack consumption analysis (OQ-8 variant C+).

GCC's -fstack-usage emits one .su record per function. The kinds mean, per
gcc/final.cc get_stack_usage_info():

  static           the number is the exact frame size;
  dynamic          the frame grows dynamically and the compiler cannot bound
                   it - the number is only the static part;
  dynamic,bounded  the frame is dynamic but the compiler established an upper
                   bound - the number is the bound on the TOTAL frame, so it
                   must never be added on top of the static part;
  none             the function was not analysed.

This script builds the intra-library call graph from objdump disassembly of
the compiled objects and reports, for each library root (declared adapter
entry points plus every library function nothing else calls), the maximum
path sum of frame sizes and an evidentiary status:

  STATIC_BOUNDED    every frame on every path is static;
  COMPILER_BOUNDED  the sums are bounded through a dynamic,bounded record,
                    i.e. through the compiler's own bound (number used once);
  CONTRACT_BOUNDED  a dynamic frame was bounded through a conditional proof
                    in STACK_BOUND_PROOFS.json whose premises (source hashes,
                    macro values, guard sites, caller closure, machine
                    profile) were all re-checked in this run;
  INCOMPLETE        some path reaches a frame that is not bounded by any of
                    the above, or a proof premise failed or cannot be
                    evaluated - the printed sum is NOT an upper bound;
  UNBOUNDED         reserved for a positively evidenced absence of a finite
                    bound (unbounded_claims in the proof file matched against
                    a cycle on the path); never inferred from mere inability
                    to compute.

Each bounded root also carries a boundary scope: `internal-chain` means the
sum covers library frames only - external calls (libc, system APIs, compiler
helpers) are classified in the proof file and listed per root, and unknown
external frames keep the scope internal (the sum is never an absolute ceiling
of the operation); `full-examined-path` is printed only when every external
reached from the root has a pinned known bound, which is then included in the
sum.

Limitations (documented in STACK-BOUND-PROOF-MODEL.md):
- call edges come from disassembled call instructions of the library objects;
- address-taken references are detected in disassembled code; data-section
  pointer tables (the algorithm registry) are outside the graph, which is why
  registry-dispatched functions enter as derived roots;
- frame sizes of inline-expanded code are attributed to the enclosing
  function by the compiler;
- shared suffixes of the call graph are counted per path (no memoization of
  worst-case branches), totals are upper bounds per operation.

Usage: stack_analysis.py <build-dir> [objdump] [--proofs PATH]
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gate_artifacts  # noqa: E402
import stack_bound  # noqa: E402
from check_noalloc import library_object_files  # noqa: E402

ROOTS = [
    "crypto_mlkem1024_keygen", "crypto_mlkem1024_encaps",
    "crypto_mlkem1024_decaps", "crypto_mldsa87_keygen", "crypto_mldsa87_sign",
    "crypto_mldsa87_verify", "crypto_sntrup1277_keygen",
    "crypto_sntrup1277_encaps", "crypto_sntrup1277_decaps",
    "crypto_slh256f_keygen", "crypto_slh256f_sign", "crypto_slh256f_verify",
]

SU_RE = re.compile(r"^(.*?):(\d+):(\d+):([^\t]+)\t(\d+)\t([\w,]+)\s*$")
HDR_RE = re.compile(r"^[0-9a-fA-F]+ <([^>+]+)>:$")
INSN_RE = re.compile(r"^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2} )+)\s*\t?(\S+)")
RELOC_INLINE_RE = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:IMAGE_REL_\S+|R_\S+)\s+(\S+)\s*$")
ANNOT_RE = re.compile(r"<([^>+]+)(?:\+[^>]*)?>\s*$")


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
    unparsed = 0
    for path in find_files(build_dir, ".su"):
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                m = SU_RE.match(line)
                if not m:
                    unparsed += 1
                    continue
                func = normalize(m.group(4).strip())
                nbytes = int(m.group(5))
                kind = m.group(6)
                if func not in frames or frames[func][0] < nbytes:
                    frames[func] = (nbytes, os.path.basename(path), kind)
    return frames, unparsed


def parse_call_graph(objdump, objects):
    """Returns (dict caller -> set(callee), unreadable, diagnostics).

    Disassembly of PE COFF objects annotates calls to symbols defined in the
    same object with the target name, but calls to external symbols carry the
    enclosing function as annotation and a zero displacement. For those, the
    operand relocation (E8 rel32: operand at addr+1) is printed on the line
    below the instruction and names the real target.

    Diagnostics carry what the graph cannot resolve: `indirect` is the set of
    functions containing an unresolved call/jmp through a pointer, `addrtaken`
    the set of symbols referenced from disassembled code by anything other
    than a direct call/jmp (a materialized function address). The proof
    mechanism treats either touching a proof's caller closure as a refused
    premise, because then the paths to the frame are not enumerable."""
    graph = {}
    unreadable = []
    diags = {"indirect": set(), "addrtaken": set()}
    for obj in objects:
        try:
            p = subprocess.run([objdump, "-dr", obj], capture_output=True,
                               text=True, timeout=120)
            if p.returncode != 0:
                unreadable.append("%s (exit %d)" % (obj, p.returncode))
                continue
        except (OSError, subprocess.SubprocessError) as e:
            print("WARN objdump failed on %s: %s" % (obj, e))
            unreadable.append("%s (%s)" % (obj, e))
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
                    # Compare after normalisation: a call to the function's own
                    # clone (`.isra.0` from inside `.isra`) is not an edge, and
                    # comparing the raw name against the normalised current made
                    # every such call a self-loop, i.e. fake recursion.
                    target = normalize(base)
                    if base and not base.startswith(".") and target != current:
                        graph[current].add(target)
                elif pending_call is None:
                    base = re.split(r"[+-]", rm.group(2))[0]
                    if base and not base.startswith(".") and \
                            normalize(base) != current:
                        diags["addrtaken"].add(normalize(base))
                pending_call = None
                continue
            im = INSN_RE.match(line)
            if not im:
                continue
            if im.group(3) in ("call", "jmp"):
                tail = line[line.find(im.group(3)):]
                operand = tail.split(None, 1)
                if len(operand) > 1 and "*" in operand[1]:
                    diags["indirect"].add(current)
                    pending_call = None
                    continue
                pending_call = int(im.group(1), 16)
                am = ANNOT_RE.search(tail)
                if am and normalize(am.group(1)) != current:
                    graph[current].add(normalize(am.group(1)))
                    pending_call = None
            else:
                pending_call = None
                tail = line[line.find(im.group(3)):]
                am = ANNOT_RE.search(tail)
                # a conditional jump annotated with <this-function+off> is a
                # label reference, not a materialized address of another
                # function; recording it made every branch a fake addrtaken hit
                if am and normalize(am.group(1)) != current:
                    diags["addrtaken"].add(normalize(am.group(1)))
    return graph, unreadable, diags


def max_stack(root, graph, frames):
    """Max path sum of frame sizes from root; each function counted once per
    path.

    Returns (total, missing, uncertain, recursive). `missing` names the symbols
    reached with no .su record at all, `uncertain` those whose record is not a
    static frame, and `recursive` those that appear twice on one path. A path
    through any of the three is not a measured quantity, so the caller must not
    print the sum as the stack cost of the operation.
    """
    best = 0
    missing = set()
    uncertain = set()
    recursive = set()

    def dfs(node, stack, acc):
        nonlocal best
        if node in stack:
            recursive.add(node)
            best = max(best, acc)
            return
        if node not in frames:
            missing.add(node)
        else:
            acc += frames[node][0]
            if frames[node][2] != "static":
                uncertain.add((node, frames[node][2]))
        best = max(best, acc)
        stack.add(node)
        for callee in graph.get(node, ()):
            dfs(callee, stack, acc)
        stack.remove(node)

    dfs(root, set(), 0)
    return best, missing, uncertain, recursive


def classify_root(root, graph, frames, proofres, doc, unbounded_cycles):
    """Walk every path from root; return a result dict.

    Sum model: each function's frame counted once per path (recursion ends the
    path). For a dynamic frame an active proof adds max_dynamic_bytes on top
    of the .su static part; a dynamic,bounded frame adds its number once.
    Externals never enter the internal sum; those with a pinned constant are
    reported as an addend and decide the boundary scope.
    """
    best = 0
    best_proven = 0
    best_bounded = 0
    missing = set()
    uncertain = set()
    recursive = set()
    any_proven = 0
    any_compiler = 0

    def dfs(node, stack, acc, proven_ct, bounded_ct):
        nonlocal best, best_proven, best_bounded
        if node in stack:
            recursive.add(node)
            if acc > best:
                best, best_proven, best_bounded = acc, proven_ct, bounded_ct
            return
        if node not in frames:
            missing.add(node)
            acc_here = acc
        else:
            rec = frames[node]
            kind = rec[2] if len(rec) > 2 else "static"
            acc_here = acc + rec[0]
            if kind == "dynamic":
                pr = proofres.get(node)
                if pr and pr.get("state") == "active" and pr.get("bound"):
                    acc_here += pr["bound"]
                    proven_ct += 1
                else:
                    uncertain.add((node, kind))
            elif kind == "dynamic,bounded":
                bounded_ct += 1
            elif kind != "static":
                uncertain.add((node, kind))
        if acc_here > best:
            best, best_proven, best_bounded = acc_here, proven_ct, bounded_ct
        stack.add(node)
        for callee in graph.get(node, ()):
            dfs(callee, stack, acc_here, proven_ct, bounded_ct)
        stack.remove(node)

    dfs(root, set(), 0, 0, 0)
    internal_missing = sorted(m for m in missing if m in graph)
    externals = sorted(m for m in missing if m not in graph)
    any_proven = best_proven
    any_compiler = best_bounded

    ext_known, ext_unknown, ext_addend = [], [], 0
    for name in externals:
        klass, bkind, nbytes = stack_bound.external_class(doc, name)
        if bkind in ("constant", "pinned_function"):
            ext_addend += nbytes
            ext_known.append("%s(%s,+%d)" % (name, klass, nbytes))
        else:
            ext_unknown.append("%s(%s)" % (name, klass))
    scope = "full-examined-path" if not ext_unknown else "internal-chain"

    status = "STATIC_BOUNDED"
    if uncertain or internal_missing or recursive:
        if recursive and unbounded_cycles and \
                set(recursive) <= unbounded_cycles:
            status = "UNBOUNDED"
        else:
            status = "INCOMPLETE"
    elif any_proven:
        status = "CONTRACT_BOUNDED"
    elif any_compiler:
        status = "COMPILER_BOUNDED"
    return {
        "total": best + (ext_addend if scope == "full-examined-path" else 0),
        "internal_total": best,
        "external_addend": ext_addend,
        "status": status,
        "scope": scope,
        "missing": missing,
        "internal_missing": internal_missing,
        "uncertain": sorted(uncertain),
        "recursive": sorted(recursive),
        "ext_known": ext_known,
        "ext_unknown": ext_unknown,
        "proven_ct": any_proven,
        "compiler_ct": any_compiler,
    }


def main():
    if len(sys.argv) < 2:
        print("usage: stack_analysis.py <build-dir> [objdump] [--proofs PATH]")
        return 2
    build_dir = sys.argv[1]
    objdump = "objdump"
    proofs_path = stack_bound.DEFAULT_PROOFS
    args = sys.argv[2:]
    i = 0
    while i < len(args):
        if args[i] == "--proofs":
            i += 1
            if i >= len(args):
                print("usage error: --proofs needs a path")
                return 2
            proofs_path = args[i]
        else:
            objdump = args[i]
        i += 1
    if gate_artifacts.fail_stale([build_dir], "STACK_ANALYSIS"):
        # A stack figure is a property of the build that produced it; reading
        # .su records left by an earlier configuration would report numbers that
        # no longer describe any source in the tree.
        return 1

    repo_root = os.path.dirname(HERE)
    try:
        proofs_doc = stack_bound.load_proofs(proofs_path)
    except stack_bound.ProofError as e:
        print("STACK_ANALYSIS_PROBLEM the proof file is unusable: %s - a "
              "malformed proof set is a hard fail, the dynamic frames it "
              "should bound stay unproven" % e)
        print("STACK_ANALYSIS_FAIL at least one total is not an upper bound")
        return 1

    frames, unparsed = parse_su_files(build_dir)
    # The budget is a property of the shipped library, so the call graph is built
    # from the library objects only. Test-target objects include third-party
    # oracles that are recursive on their own (Monocypher's HMAC), and reading
    # them as library code turned a bounded root into "no finite bound".
    all_objs = library_object_files(build_dir)
    objects = [p for p, kind in all_objs
               if kind in ("kernel", "own")
               and ".scratch" not in os.path.relpath(p, build_dir).split(os.sep)]
    harness_skipped = len(all_objs) - len(objects)
    graph, unreadable, diags = parse_call_graph(objdump, objects)
    machine = derive_machine_safe(build_dir, objdump, objects)
    proofres, proof_problems, proof_notes = stack_bound.verify_proofs(
        proofs_doc, frames, graph, machine, repo_root, diags)

    print(".su records: %d functions, objects: %d" % (len(frames), len(objects)))
    print("proofs: file %s, %d entr(ies), %d active" %
          (os.path.basename(proofs_path), len(proofs_doc.get("proofs", [])),
           sum(1 for v in proofres.values() if v and
               v.get("state") == "active")))
    for n in proof_notes:
        print("PROOF NOTE %s" % n)
    if harness_skipped:
        print("NOTE %d test/harness object(s) are not part of the library call "
              "graph; the budget describes shipped code only" % harness_skipped)
    problems = []
    if not frames:
        problems.append("no -fstack-usage data at all")
    if unparsed:
        problems.append("%d .su line(s) did not parse, so their frames are not in "
                        "any total" % unparsed)
    if unreadable:
        problems.append("%d object(s) could not be disassembled, so their call "
                        "edges are missing (first: %s)"
                        % (len(unreadable), unreadable[0]))
    problems += proof_problems

    # The declared roots are the PQ adapters the report names; the derived ones
    # are every library function that nothing else calls, which is how a
    # Foundation adapter reached only through the registry table shows up. Both
    # sets must be covered, or "TOTAL" describes a subset of the API.
    called = {c for callees in graph.values() for c in callees}
    derived = sorted(f for f in graph
                     if f not in called and f not in ROOTS and
                     (f.startswith("crypto") or f.startswith("cf_")))
    roots = [(r, "declared") for r in ROOTS] + [(r, "derived") for r in derived]

    unbounded_cycles = set()
    for c in proofs_doc.get("unbounded_claims", []):
        unbounded_cycles |= set(c.get("cycle_members", []))

    exit_code = 0
    counts = {}
    for root, kind in roots:
        if root not in frames:
            print("INCOMPLETE root %s not found in .su data" % root)
            exit_code = 1
            counts["MISSING_ROOT"] = counts.get("MISSING_ROOT", 0) + 1
            continue
        if root not in graph:
            print("INCOMPLETE root %s not found in call graph" % root)
            exit_code = 1
            counts["MISSING_ROOT"] = counts.get("MISSING_ROOT", 0) + 1
            continue
        res = classify_root(root, graph, frames, proofres, proofs_doc,
                            unbounded_cycles)
        counts[res["status"]] = counts.get(res["status"], 0) + 1
        if res["status"] in ("INCOMPLETE", "UNBOUNDED"):
            exit_code = 1
        max_single = frames[root][0]
        print("%-16s %-28s %7d bytes (max single frame %d, %s root, scope %s)" %
              (res["status"], root, res["total"], max_single, kind,
               res["scope"]))
        if res["internal_missing"]:
            print("           library function(s) without a .su record: %s"
                  % ", ".join(res["internal_missing"][:8]))
        if res["uncertain"]:
            print("           unproven non-static frame(s) on the path: %s"
                  % ", ".join("%s(%s)" % (n, k)
                              for n, k in res["uncertain"][:5]))
        if res["recursive"]:
            print("           recursive path through: %s (bound not proven;"
                  " see unbounded_claims)" % ", ".join(res["recursive"][:5]))
        active_proof_nodes = []
        if res["proven_ct"]:
            reach = _reachable(root, graph)
            active_proof_nodes = sorted(
                n for n in reach
                if proofres.get(n) and proofres[n].get("state") == "active"
                and proofres[n].get("bound"))
            print("           proven dynamic frame(s): %s"
                  % ", ".join("%s(+%d via %s)" % (n, proofres[n]["bound"],
                                                  proofres[n]["id"])
                              for n in active_proof_nodes[:4]))
        if res["compiler_ct"]:
            print("           compiler-bounded frame(s): dynamic,bounded "
                  "record used as the whole-frame bound (no static part "
                  "added on top)")
        if res["ext_unknown"]:
            print("           external frames, not counted (scope internal): %s"
                  % ", ".join(res["ext_unknown"][:12]))
        if res["ext_known"]:
            print("           external frames, known bound: %s"
                  % ", ".join(res["ext_known"][:8]))
    for p in problems:
        print("STACK_ANALYSIS_PROBLEM %s" % p)
        exit_code = 1
    summary = ", ".join("%s=%d" % kv for kv in sorted(counts.items()))
    if exit_code == 0:
        print("STACK_ANALYSIS_OK %d root(s) bounded (%s); dynamic frames "
              "counted once each, no static+dynamic double-count"
              % (len(roots), summary))
    else:
        print("STACK_ANALYSIS_FAIL at least one total is not an upper bound (%s)"
              % summary)
    return exit_code


def _reachable(root, graph):
    seen = set()
    stack = [root]
    while stack:
        n = stack.pop()
        if n in seen:
            continue
        seen.add(n)
        stack.extend(graph.get(n, ()))
    return seen


def derive_machine_safe(build_dir, objdump, objects):
    m = stack_bound.derive_machine(build_dir, objdump,
                                   objects[0] if objects else None)
    for n in m.get("notes", []):
        print("MACHINE NOTE %s" % n)
    print("MACHINE os=%s arch=%s compiler=%s %s format=%s" %
          (m["os"], m["arch"], m["compiler_id"], m["compiler_version"],
           m["object_format"]))
    return m


if __name__ == "__main__":
    sys.exit(main())
