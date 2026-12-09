"""Artifact-freshness preflight for the gates that read a build tree.

Four gates (check_noalloc.py, check_globals.py, check_static_link.py,
check_portability.py) and stack_analysis.py answer questions about the objects
a build produced. Every one of those answers describes whatever was on disk when
the gate ran, and nothing in the object format records which source produced it.
A cleanup that failed under a locked file, an interrupted configuration, a build
stopped by a compiler error, or a tree carried over from another checkout all
leave a build directory that is complete enough to inspect and wrong enough to
mislead, and the inspection reports it as a pass.

Owner decision 6 of 2026-12-06 closes that: before a gate looks at an artifact it
proves the tree is the product of the sources in this checkout, and a failed
proof stops the check instead of falling back to the previous artifacts. The
gate has no "analyse anyway" mode, so a stale tree is a FAIL like any other,
never a NOTE next to a green result.

Three signals, from cheapest to strongest:

1. structure - the directory must sit inside a configured CMake tree whose cache
   names this repository as its source directory, and that tree must have
   recorded the compile commands (CMAKE_EXPORT_COMPILE_COMMANDS is ON in every
   configuration precisely so this attribution always exists). A directory with
   no cache above it is not a build tree at all, so no freshness verdict is
   claimed for it - which is the shape the object-level negative controls use;
   the gates still fail on their own rules when an object set is empty or cannot
   be attributed;
2. per-translation-unit age - every object named by a recorded compile command
   must be at least as new as the source file that command compiled;
3. build plan - the recorded build tool is asked, in dry-run mode, whether it
   still has work to do. This is what catches a flag change: an edited
   CMakeLists.txt leaves every object newer than its own source, and only the
   build system knows that all of them have to be produced again.

Known limit, stated rather than papered over: signal 2 compares an object with
its own source, not with the headers it includes. Ninja keeps that dependency
graph in .ninja_deps, and signal 3 reads it indirectly, which is why the dry run
is attempted whenever the build tool is present.
"""
import json
import os
import re
import subprocess
import sys

MAX_WALK_UP = 8


def _cache_value(cache_path, key):
    """Read KEY:TYPE=VALUE from a CMakeCache.txt (the cache never writes a
    bare KEY=VALUE line, so matching on "KEY=" alone finds nothing)."""
    prefix = key + ":"
    with open(cache_path, encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith(prefix):
                head, _, value = line.rstrip("\r\n").partition("=")
                if ":" in head:
                    return value
    return None


def find_build_dir(path):
    """Walk up from a directory argument to the tree holding CMakeCache.txt.

    The argument itself is tested first: gates are pointed at both shapes, the
    object root (<build>/CMakeFiles) that CTest passes and the build directory a
    person types. Skipping the first shape would hand the second one a "not a
    build tree" note instead of a verdict, which is how a stale tree gets read.
    """
    cur = os.path.abspath(path)
    if os.path.isfile(os.path.join(cur, "CMakeCache.txt")):
        return cur
    for _ in range(MAX_WALK_UP):
        parent = os.path.dirname(cur)
        if parent == cur:
            return None
        cur = parent
        if os.path.isfile(os.path.join(cur, "CMakeCache.txt")):
            return cur
    return None


def _object_of(command):
    m = re.search(r'(?:^|\s)-o\s+"?([^\s"]+)"?', command)
    if not m:
        return None
    out = m.group(1)
    return out if out.endswith((".o", ".obj", ".obj.o")) else None


def _compile_commands(build_dir):
    db = os.path.join(build_dir, "compile_commands.json")
    if not os.path.isfile(db):
        return None, db
    try:
        with open(db, encoding="utf-8") as f:
            return json.load(f), db
    except (ValueError, OSError) as e:
        return "ERROR", "%s (%s)" % (db, e)


def preflight(directory):
    """Return (build_dir, problems, notes) for one directory argument.

    `problems` is never empty when the artifacts cannot be trusted; the caller
    must stop. `notes` carries conditions that do not weaken the verdict.
    """
    problems, notes = [], []
    build_dir = find_build_dir(directory)
    if not build_dir:
        # Not a build tree. Every gate call from the build system names a
        # directory under a CMake cache, so an argument with no cache above it is
        # a staged object directory (the shape the negative controls use) or a
        # hand-picked folder, and there is no build record to contradict. What
        # such an argument must never get is a clean bill of freshness: the
        # absence of a verdict is recorded as a note, and the gates keep their
        # own rule that an object set which cannot be attributed or is empty is a
        # hard FAIL.
        return None, [], ["%s has no CMakeCache.txt above it, so it is not a "
                          "build tree: no freshness verdict was possible, and none "
                          "was claimed" % directory]
    cache = os.path.join(build_dir, "CMakeCache.txt")
    home = _cache_value(cache, "CMAKE_HOME_DIRECTORY")
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if home and os.path.normcase(os.path.abspath(home)) != os.path.normcase(repo):
        problems.append("STALE TREE: %s was configured from %s, this checkout is "
                        "%s; the objects describe a different source tree"
                        % (build_dir, home, repo))
    entries, db_path = _compile_commands(build_dir)
    if entries is None:
        problems.append("NO COMPILE DATABASE: %s has no compile_commands.json, so "
                        "no object in it can be attributed to a source file "
                        "(CMAKE_EXPORT_COMPILE_COMMANDS must stay ON)" % db_path)
    elif entries == "ERROR":
        problems.append("STALE TREE: the compile database %s cannot be read, so "
                        "the artifacts below %s are unverifiable"
                        % (db_path, build_dir))
    else:
        stale = 0
        first = None
        checked = 0
        unattributed = []
        for e in entries:
            if not isinstance(e, dict):
                unattributed.append("a record that is not an object")
                continue
            src = e.get("file")
            cmd = e.get("command")
            if not src or not cmd:
                unattributed.append("%s: no source or command recorded" % (e.get("output") or e))
                continue
            out = _object_of(cmd)
            if not out:
                unattributed.append("%s: the command names no output object" % src)
                continue
            if not os.path.isabs(out):
                out = os.path.join(e.get("directory") or build_dir, out)
            if not os.path.isfile(src) or not os.path.isfile(out):
                unattributed.append("%s -> %s: %s is not in this tree"
                                    % (src, out,
                                       "source" if not os.path.isfile(src) else "object"))
                continue
            checked += 1
            if os.path.getmtime(out) + 1e-6 < os.path.getmtime(src):
                stale += 1
                if first is None:
                    first = (out, src)
        if not entries:
            problems.append(
                "EMPTY COMPILE DATABASE: %s parses as a valid, empty JSON list, so "
                "no object below %s has a recorded source; a build tree that "
                "compiled nothing cannot be certified fresh" % (db_path, build_dir))
        elif unattributed:
            problems.append(
                "UNATTRIBUTED BUILD RECORDS: %d of %d entries in %s have no usable "
                "source/object pair (first: %s); skipping them would certify the "
                "rest of the tree on incomplete evidence"
                % (len(unattributed), len(entries), db_path, unattributed[0]))
        if stale:
            problems.append(
                "STALE OBJECTS: %d object(s) in %s are older than the source "
                "file recorded for them (first: %s vs %s) - the build did not "
                "produce these artifacts from the current sources"
                % (stale, build_dir, first[0], first[1]))
        notes.append("freshness basis: %d source/object pair(s) checked in %s"
                     % (checked, build_dir))
        gen = _cache_value(cache, "CMAKE_GENERATOR") or ""
        tool = _cache_value(cache, "CMAKE_MAKE_PROGRAM")
        verdict, detail = _pending_work(build_dir, gen, tool)
        if verdict == "unknown":
            if checked == 0:
                problems.append(
                    "NO FRESHNESS EVIDENCE: the build plan of %s could not be "
                    "queried (%s) and the compile database contributed no "
                    "source/object pair, so nothing here ties these artifacts to "
                    "the current sources" % (build_dir, detail))
            else:
                notes.append("build-plan check not run: %s; the per-unit age check "
                             "above still applied to %d pair(s), so a source edited "
                             "after its object was built is still caught"
                             % (detail, checked))
        elif verdict == "pending":
            problems.append("STALE BUILD PLAN: %s still has work to do (%s), so "
                            "the artifacts below it do not match the current "
                            "sources and flags" % (build_dir, detail))
    return build_dir, problems, notes


_MAKEFILE_BOOKKEEPING = re.compile(
    r"^(?:"
    r"(?:/.*?/)?cmake\s"
    r"|(?:/.*?/)?g?make\s"
    r"|cd\s+.*&&\s+(?:/.*?/)?cmake\s"
    r"|:\s*&&\s*$"
    r")"
)


def _pending_work(build_dir, generator, tool):
    """Ask the recorded build tool whether the tree is up to date.

    Returns ("clean", None), ("pending", description) or ("unknown", reason).
    The distinction matters: "pending" is a stale tree and must stop the gate,
    while "unknown" only says this host could not ask the question.
    """
    if not tool or not os.path.isfile(tool.replace("/", os.sep)):
        return ("unknown", "the build tool %r recorded in the cache is not "
                           "available" % tool)
    if "Ninja" in generator:
        cmd = [tool, "-C", build_dir, "-n"]
        try:
            res = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
        except (OSError, subprocess.TimeoutExpired) as e:
            return ("unknown", "the dry run could not be executed (%s)" % e)
        lines = [ln for ln in (res.stdout or "").splitlines() if ln.strip()
                 and not ln.startswith("ninja: Entering directory")]
        if res.returncode == 0 and not lines:
            return ("clean", None)
        if res.returncode == 0 and all("no work to do" in ln for ln in lines):
            return ("clean", None)
        if res.returncode != 0 and not lines:
            return ("pending", "dry run exited %d without output" % res.returncode)
        return ("pending", "; ".join(lines[:2]))
    elif "Makefiles" in generator:
        cmd = [tool, "-C", build_dir, "-n", "--no-print-directory"]
        try:
            res = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
        except (OSError, subprocess.TimeoutExpired) as e:
            return ("unknown", "the dry run could not be executed (%s)" % e)
        if res.returncode != 0 and not (res.stdout or "").strip():
            return ("unknown", "make -n exited %d without output" % res.returncode)
        work = [ln for ln in (res.stdout or "").splitlines()
                if ln.strip() and not _MAKEFILE_BOOKKEEPING.match(ln.strip())]
        if not work:
            return ("clean", None)
        return ("pending", "; ".join(work[:2]))
    else:
        return ("unknown", "generator %r has no dry-run form here" % generator)


def preflight_all(args):
    """(problems, notes) across every directory argument of a gate."""
    problems, notes = [], []
    seen = set()
    for arg in args:
        if not os.path.isdir(arg):
            continue  # an explicitly named object file: no tree to prove
        key = os.path.normcase(os.path.abspath(arg))
        if key in seen:
            continue
        seen.add(key)
        _bd, p, n = preflight(arg)
        problems += p
        notes += n
    return problems, notes


def fail_stale(args, label, stream=None):
    """Print the preflight result and say whether the caller must stop.

    Notes are printed in both outcomes: a tree whose build plan could not be
    queried is a coverage gap the reader of the gate result is entitled to see.
    """
    out = stream or sys.stdout
    problems, notes = preflight_all(args)
    for n in notes:
        print("PREFLIGHT NOTE %s" % n, file=out)
    if not problems:
        return False
    print("%s_STALE_ARTIFACTS: refusing to analyse a build tree that cannot be "
          "tied to the current sources" % label, file=out)
    for p in problems:
        print("STALE PROBLEM %s" % p, file=out)
    print("Rebuild the tree (or prepare a clean one) and run the gate again; "
          "this gate has no mode that inspects unverified artifacts.", file=out)
    return True


def main(argv):
    if len(argv) < 2:
        print("usage: gate_artifacts.py <build-tree-directory>...")
        return 2
    problems, notes = preflight_all(argv[1:])
    for note in notes:
        print("PREFLIGHT NOTE %s" % note)
    for problem in problems:
        print("STALE PROBLEM %s" % problem)
    if problems:
        # Same shape the gates print, so a runner can grep one marker.
        print("PREFLIGHT_FAIL=%d" % len(problems))
        return 1
    print("PREFLIGHT_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
