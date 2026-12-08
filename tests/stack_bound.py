"""Conditional stack-bound proofs for the stack analysis gate (OQ-8, variant C+).

The analyzer (stack_analysis.py) measures per-function frames from GCC
-fstack-usage records and the library call graph from disassembly. A frame of
kind `dynamic` has no compile-time bound: the .su number is only the static
part, and the dynamic part is limited by the wrapper's input validation, not
by anything the compiler can see. This module turns that argument into a
machine-checked premise set: STACK_BOUND_PROOFS.json pins, per dynamic frame,

  - the exact symbol and the expected .su kind,
  - a symbolic size formula over named inputs (evaluated by the restricted
    integer evaluator below - never by Python eval()),
  - the numeric maximum of the dynamic part under the pinned input bounds,
  - the alignment rule of the frame,
  - the closed set of callers allowed to reach the symbol in the call graph,
  - SHA-256 of every source the proof depends on (kernel, wrapper, header),
  - the limiting macro name, file and value,
  - guard patterns whose occurrence count in the pinned sources is part of the
    proof (removing or bypassing the validation check fails the premise),
  - a machine profile (OS, architecture, object format, compiler id/version,
    required flags) so a bound measured under one toolchain is never applied
    silently under another,
  - evidence references (disassembly studies, investigation sections).

Any premise that fails, cannot be evaluated, or cannot be attributed demotes
the dependent root to INCOMPLETE - the gate never converts a broken premise
into a number. A bound is a claim about the internal call chain; external
frames are classified separately (see external_frames in the proof file) and
an uncounted external frame keeps the root's scope at internal-chain, so a
CONTRACT_BOUNDED root is never printed as an absolute ceiling of the
operation. `UNBOUNDED` is reserved for positively evidenced absence of a
finite bound (unbounded_claims entries); mere inability to prove a bound
yields INCOMPLETE.
"""
import hashlib
import json
import os
import platform
import re
import subprocess
import sys

FORMAT_VERSION = 1
HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_PROOFS = os.path.join(HERE, "STACK_BOUND_PROOFS.json")

# GCC -fstack-usage kind taxonomy, per gcc/final.cc get_stack_usage_info():
#   static          SIZE is the exact frame size.
#   dynamic         SIZE is the static part only; the dynamic part is unknown.
#   dynamic,bounded SIZE is a compiler-established upper bound on the total
#                   frame (static part included - it must not be added again).
#   none            the function was not analysed.
KIND_STATIC = "static"
KIND_DYNAMIC = "dynamic"
KIND_DYNAMIC_BOUNDED = "dynamic,bounded"
KIND_NONE = "none"

STATUSES = ("STATIC_BOUNDED", "COMPILER_BOUNDED", "CONTRACT_BOUNDED",
            "INCOMPLETE", "UNBOUNDED")


class ProofError(Exception):
    """The proof file itself is malformed; the gate must refuse to run."""


# ---------------------------------------------------------------------------
# restricted integer expression evaluator (no eval)
# ---------------------------------------------------------------------------

_TOKEN_RE = re.compile(r"\s*(?:(\d+)|([A-Za-z_]\w*)|([()+\-*/<>,]))\s*")
_CAST_RE = re.compile(r"\(\s*(?:const\s+)?(?:unsigned\s+long\s+long|"
                      r"unsigned\s+long|uint\d+_t|size_t|uintptr_t|unsigned|"
                      r"long|int|short)\s*\)")
_FUNCS = {"align_up": 2, "min": None, "max": None}


class _Parser:
    def __init__(self, text, env, funcs):
        self.toks = []
        pos = 0
        while pos < len(text):
            m = _TOKEN_RE.match(text, pos)
            if not m:
                raise ValueError("bad token at %r in %r" % (text[pos:], text))
            if m.group(1) is not None:
                self.toks.append(("num", int(m.group(1))))
            elif m.group(2) is not None:
                self.toks.append(("id", m.group(2)))
            else:
                self.toks.append(("op", m.group(3)))
            pos = m.end()
        if len(self.toks) > 1000:
            raise ValueError("expression too long: %r" % text)
        self.i = 0
        self.env = env
        self.funcs = funcs

    def peek(self):
        return self.toks[self.i] if self.i < len(self.toks) else ("end", None)

    def eat(self, kind, val=None):
        k, v = self.peek()
        if k != kind or (val is not None and v != val):
            raise ValueError("expected %s %r, got %r in expression" %
                             (kind, val, (k, v)))
        self.i += 1

    def parse(self):
        value = self.expr()
        if self.i != len(self.toks):
            raise ValueError("trailing tokens in expression")
        return value

    def expr(self):
        left = self.term()
        while self.peek() == ("op", "+") or self.peek() == ("op", "-"):
            op = self.peek()[1]
            self.eat("op", op)
            right = self.term()
            left = left + right if op == "+" else left - right
        # comparison operators are accepted only inside the two-argument
        # condition-free forms below (the grammar has none); '+'/'-' suffice
        # for VLA size expressions and keeps the evaluator honest.
        return left

    def term(self):
        left = self.factor()
        while self.peek() == ("op", "*") or self.peek() == ("op", "/"):
            op = self.peek()[1]
            self.eat("op", op)
            right = self.factor()
            if op == "*":
                left = left * right
            else:
                if right == 0:
                    raise ValueError("division by zero in expression")
                left = left // right
        return left

    def factor(self):
        k, v = self.peek()
        if k == "op" and v == "-":
            self.eat("op", "-")
            return -self.factor()
        if k == "num":
            self.eat("num")
            return v
        if k == "id":
            self.eat("id")
            if self.peek() == ("op", "("):
                self.eat("op", "(")
                args = []
                if self.peek() != ("op", ")"):
                    args.append(self.expr())
                    while self.peek() == ("op", ","):
                        self.eat("op", ",")
                        args.append(self.expr())
                self.eat("op", ")")
                fn = self.funcs.get(v)
                if fn is None:
                    raise ValueError("unknown function %r" % v)
                return fn(*args)
            if v in self.env:
                return self.env[v]
            raise ValueError("unknown identifier %r" % v)
        if k == "op" and v == "(":
            self.eat("op", "(")
            val = self.expr()
            self.eat("op", ")")
            return val
        raise ValueError("unexpected token %r" % ((k, v),))


def _align_up(value, align):
    if align <= 0:
        raise ValueError("align_up requires a positive alignment")
    return (value + align - 1) // align * align


def eval_int_expr(text, env=None):
    """Evaluate an integer expression (literals, + - * /, parentheses,
    align_up/min/max) with named values from env. Any unknown identifier,
    malformed token or oversized expression is an error, not a fallback."""
    env = dict(env or {})
    funcs = {"align_up": _align_up,
             "min": lambda *a: min(a), "max": lambda *a: max(a)}
    return _Parser(_CAST_RE.sub("", text), env, funcs).parse()


# ---------------------------------------------------------------------------
# proof file schema
# ---------------------------------------------------------------------------

_TOP_KEYS = {"format_version", "generator", "updated", "profiles",
             "external_frames", "proofs", "unbounded_claims"}
_PROOF_KEYS = {"id", "symbol", "expected_kind", "formula", "variables",
               "max_dynamic_bytes", "alignment", "guards", "macro_values",
               "allowed_callers", "sources", "profile", "evidence"}
_SOURCE_KEYS = {"path", "sha256"}
_PROFILE_KEYS = {"os", "arch", "object_formats", "compiler_id",
                 "compiler_version_prefix", "required_flags"}


def _require(cond, msg):
    if not cond:
        raise ProofError(msg)


def load_proofs(path):
    try:
        with open(path, "r", encoding="utf-8") as f:
            doc = json.load(f)
    except ValueError as e:
        raise ProofError("proof file %s is not valid JSON: %s" % (path, e))
    except OSError as e:
        raise ProofError("proof file %s cannot be read: %s" % (path, e))
    _require(isinstance(doc, dict), "proof file must be a JSON object")
    _require(set(doc) <= _TOP_KEYS,
             "unknown top-level key(s) %s" % sorted(set(doc) - _TOP_KEYS))
    _require(doc.get("format_version") == FORMAT_VERSION,
             "unsupported format_version %r (expected %d)"
             % (doc.get("format_version"), FORMAT_VERSION))
    profiles = doc.get("profiles", {})
    _require(isinstance(profiles, dict), "profiles must be an object")
    for name, p in profiles.items():
        _require(isinstance(p, dict) and set(p) <= _PROFILE_KEYS,
                 "profile %r malformed" % name)
        for key in ("os", "arch", "compiler_id"):
            _require(isinstance(p.get(key), str),
                     "profile %r needs string %r" % (name, key))
        _require(isinstance(p.get("object_formats"), list),
                 "profile %r needs object_formats" % name)
        _require(isinstance(p.get("required_flags"), list),
                 "profile %r needs required_flags" % name)
    ext = doc.get("external_frames", {})
    _require(isinstance(ext, dict), "external_frames must be an object")
    for name, e in ext.items():
        _require(isinstance(e, dict) and "class" in e and "bound" in e,
                 "external_frames[%r] needs class and bound" % name)
        _require(e["bound"] in ("unknown", "constant", "pinned_function"),
                 "external_frames[%r] has unknown bound kind %r"
                 % (name, e["bound"]))
    proofs = doc.get("proofs", [])
    _require(isinstance(proofs, list), "proofs must be a list")
    seen_ids, seen_syms = set(), set()
    for pr in proofs:
        _require(isinstance(pr, dict), "proof entry must be an object")
        _require(set(pr) <= _PROOF_KEYS,
                 "proof %r has unknown keys %s"
                 % (pr.get("id"), sorted(set(pr) - _PROOF_KEYS)))
        pid = pr.get("id")
        _require(isinstance(pid, str) and pid, "proof needs a string id")
        _require(pid not in seen_ids, "duplicate proof id %r" % pid)
        seen_ids.add(pid)
        sym = pr.get("symbol")
        _require(isinstance(sym, str) and sym, "proof %r needs a symbol" % pid)
        _require(sym not in seen_syms, "duplicate proof for symbol %r" % sym)
        seen_syms.add(sym)
        _require(pr.get("expected_kind") in (KIND_DYNAMIC,
                                             KIND_DYNAMIC_BOUNDED),
                 "proof %r must target a dynamic frame kind" % pid)
        _require(isinstance(pr.get("formula"), str),
                 "proof %r needs a formula" % pid)
        _require(isinstance(pr.get("variables"), dict),
                 "proof %r needs variables" % pid)
        for var, spec in pr["variables"].items():
            _require(isinstance(spec, dict) and
                     (isinstance(spec.get("max"), int) or
                      isinstance(spec.get("macro"), str)),
                     "proof %r variable %r needs max or macro" % (pid, var))
        _require(isinstance(pr.get("max_dynamic_bytes"), int) and
                 pr["max_dynamic_bytes"] >= 0,
                 "proof %r needs integer max_dynamic_bytes" % pid)
        _require(isinstance(pr.get("alignment"), int) and pr["alignment"] > 0,
                 "proof %r needs positive alignment" % pid)
        _require(isinstance(pr.get("guards"), list),
                 "proof %r needs guards" % pid)
        for g in pr["guards"]:
            _require(isinstance(g, dict) and
                     {"file", "pattern", "count"} <= set(g),
                     "proof %r guard needs file/pattern/count" % pid)
            _require(isinstance(g["count"], int) and g["count"] >= 1,
                     "proof %r guard count must be >= 1" % pid)
            try:
                re.compile(g["pattern"])
            except re.error as e:
                raise ProofError("proof %r guard regex invalid: %s" % (pid, e))
        _require(isinstance(pr.get("macro_values"), dict),
                 "proof %r needs macro_values (may be empty)" % pid)
        for mname, ms in pr["macro_values"].items():
            _require(isinstance(ms, dict) and
                     {"file", "value"} <= set(ms) and
                     isinstance(ms["value"], int),
                     "proof %r macro %r needs file and int value" % (pid, mname))
        _require(isinstance(pr.get("allowed_callers"), list) and
                 pr["allowed_callers"],
                 "proof %r needs non-empty allowed_callers" % pid)
        _require(isinstance(pr.get("sources"), list) and pr["sources"],
                 "proof %r needs sources" % pid)
        for s in pr["sources"]:
            _require(isinstance(s, dict) and set(s) == _SOURCE_KEYS and
                     re.fullmatch(r"[0-9a-f]{64}", s["sha256"]),
                     "proof %r source needs path and sha256" % pid)
        _require(pr.get("profile") in profiles,
                 "proof %r references unknown profile %r"
                 % (pid, pr.get("profile")))
        _require(isinstance(pr.get("evidence"), list) and pr["evidence"],
                 "proof %r needs evidence references" % pid)
    claims = doc.get("unbounded_claims", [])
    _require(isinstance(claims, list), "unbounded_claims must be a list")
    for c in claims:
        _require(isinstance(c, dict) and
                 {"id", "cycle_members", "evidence"} <= set(c),
                 "unbounded claim needs id/cycle_members/evidence")
    return doc


# ---------------------------------------------------------------------------
# machine derivation
# ---------------------------------------------------------------------------

_CMAKE_COMP_RE = re.compile(
    r'set\(\s*CMAKE_C_COMPILER_(ID|VERSION)\s+"([^"]+)"\)')


def _compiler_from_cmake(build_dir):
    cid = cver = None
    root = os.path.join(build_dir, "CMakeFiles")
    for dirpath, _dirs, files in os.walk(root):
        if "CMakeCCompiler.cmake" not in files:
            continue
        try:
            with open(os.path.join(dirpath, "CMakeCCompiler.cmake"),
                      encoding="utf-8", errors="replace") as fh:
                for line in fh:
                    m = _CMAKE_COMP_RE.search(line)
                    if m:
                        if m.group(1) == "ID":
                            cid = m.group(2)
                        else:
                            cver = m.group(2)
        except OSError:
            pass
        if cid:
            break
    return cid, cver


def _object_format(objdump, obj):
    try:
        p = subprocess.run([objdump, "-f", obj], capture_output=True,
                           text=True, timeout=30)
    except (OSError, subprocess.SubprocessError):
        return None
    for line in (p.stdout or "").splitlines():
        m = re.match(r"^\S+:\s*file format (\S+)", line.strip())
        if m:
            return m.group(1)
    return None


def _arch_normalize(raw):
    raw = (raw or "").lower()
    if raw in ("amd64", "x86_64", "x64"):
        return "x86_64"
    if raw in ("arm64", "aarch64"):
        return "aarch64"
    return raw


def derive_machine(build_dir, objdump, any_object=None):
    """Describe the machine/toolchain the analyzed artifacts came from."""
    sysname = platform.system().lower()
    osname = "windows" if sysname == "windows" else sysname
    machine = {
        "os": osname,
        "arch": _arch_normalize(platform.machine()),
        "compiler_id": None,
        "compiler_version": None,
        "object_format": None,
        "flags_by_source": {},
        "notes": [],
    }
    cid, cver = _compiler_from_cmake(build_dir)
    machine["compiler_id"], machine["compiler_version"] = cid, cver
    if cid is None:
        machine["notes"].append(
            "no CMakeCCompiler.cmake under %s/CMakeFiles: the compiler identity "
            "of the analyzed artifacts cannot be attributed" % build_dir)
    if any_object and os.path.isfile(any_object):
        machine["object_format"] = _object_format(objdump, any_object)
        if machine["object_format"] is None:
            machine["notes"].append(
                "objdump -f produced no file-format line for %s" % any_object)
    db = os.path.join(build_dir, "compile_commands.json")
    if os.path.isfile(db):
        try:
            with open(db, encoding="utf-8") as f:
                entries = json.load(f)
            for e in entries:
                if isinstance(e, dict) and e.get("file") and e.get("command"):
                    machine["flags_by_source"][
                        os.path.normcase(os.path.abspath(e["file"]))] = \
                        e["command"]
        except (ValueError, OSError) as e:
            machine["notes"].append("compile_commands.json unreadable: %s" % e)
    else:
        machine["notes"].append(
            "no compile_commands.json in %s: no build flags can be attributed"
            % build_dir)
    return machine


def _source_flags(machine, relpath):
    """Compile command of a repo-relative source, or None."""
    key = os.path.normcase(os.path.abspath(relpath))
    cmd = machine["flags_by_source"].get(key)
    if cmd is None:
        # try suffix match: staged trees have different absolute prefixes
        suffix = key.replace("\\", "/")
        for k, v in machine["flags_by_source"].items():
            if k.replace("\\", "/").endswith(suffix):
                return v
    return cmd


def match_profile(profile, machine, proof, repo_root):
    """(ok, reasons) of a machine profile against the derived machine."""
    reasons = []
    if profile["os"] != machine["os"]:
        reasons.append("profile os %r, machine %r"
                       % (profile["os"], machine["os"]))
    if profile["arch"] != machine["arch"]:
        reasons.append("profile arch %r, machine %r"
                       % (profile["arch"], machine["arch"]))
    if machine["compiler_id"] != profile["compiler_id"]:
        reasons.append("profile compiler %r, build recorded %r"
                       % (profile["compiler_id"], machine["compiler_id"]))
    ver = machine["compiler_version"] or ""
    prefix = profile.get("compiler_version_prefix")
    if prefix and not ver.startswith(prefix):
        reasons.append("profile compiler version prefix %r, build %r"
                       % (prefix, ver))
    fmts = profile.get("object_formats") or []
    if fmts and machine["object_format"] and \
            machine["object_format"] not in fmts:
        reasons.append("object format %r not in profile %r"
                       % (machine["object_format"], fmts))
    for flag in profile.get("required_flags") or []:
        found = False
        for s in proof["sources"]:
            cmd = _source_flags(machine,
                                os.path.join(repo_root, s["path"]))
            if cmd and flag in cmd:
                found = True
                break
        if not found:
            reasons.append("required flag %r absent from the recorded compile "
                           "commands of the proof sources" % flag)
    return (not reasons), reasons


# ---------------------------------------------------------------------------
# premise verification
# ---------------------------------------------------------------------------

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 16), b""):
            h.update(chunk)
    return h.hexdigest()


_DEFINE_INT_RE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+%s\b[ \t]*(.+)$")
_MACRO_STRIP_RE = re.compile(r"\\[^\n]*")


def read_macro_value(path, macro):
    """Integer value of `#define macro ...` in a file, via the restricted
    evaluator after comment splicing and cast stripping. None if not found."""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            text = f.read()
    except OSError:
        return None
    rx = re.compile(_DEFINE_INT_RE.pattern.replace("%s", re.escape(macro)),
                    re.MULTILINE)
    values = []
    for m in rx.finditer(text):
        body = _MACRO_STRIP_RE.sub(" ", m.group(1)).rstrip()
        if "(" in body and ")" in body and \
                re.search(r"\b(?:if|defined)\b", body):
            return "CONDITIONAL"  # an #ifdef-shaped macro: not a plain int
        try:
            values.append(eval_int_expr(body))
        except (ValueError, ZeroDivisionError):
            return "UNEVALUABLE"
    if len(values) == 1:
        return values[0]
    if len(values) > 1:
        return "AMBIGUOUS"
    return None


def frame_kind(frames, symbol):
    rec = frames.get(symbol)
    if rec is None:
        return None
    return rec[2] if len(rec) > 2 else KIND_STATIC


def verify_proofs(doc, frames, graph, machine, repo_root, diags=None):
    """Evaluate every proof against the analyzed artifacts.

    Returns ({symbol: proof_result}, problems, notes) where proof_result is
    {"id", "bound": int|None, "state": "active"|"dormant"} for proofs that
    passed all premises, and never a bound for ones that did not. `problems`
    are hard reasons the dependent roots cannot be bounded; they do not raise.
    """
    diags = diags or {"indirect": set(), "addrtaken": set()}
    results = {}
    problems, notes = [], []
    profiles = doc.get("profiles", {})
    for pr in doc.get("proofs", []):
        pid, sym = pr["id"], pr["symbol"]
        fail = []
        kind = frame_kind(frames, sym)
        if kind is None:
            if sym in graph:
                fail.append("%s: symbol exists in the call graph but has no "
                            ".su record - the frame is unmeasured" % pid)
                problems += fail
                results[sym] = None
                continue
            else:
                notes.append("%s: dormant, symbol %s is in neither the .su "
                             "records nor the call graph" % (pid, sym))
                continue
        if kind == KIND_STATIC:
            notes.append("%s: proof not needed, %s now has a static frame "
                         "(record changed under the current build)" % (pid, sym))
            results[sym] = {"id": pid, "bound": None, "state": "dormant"}
            continue
        if kind == KIND_DYNAMIC_BOUNDED and pr["expected_kind"] == KIND_DYNAMIC:
            notes.append("%s: compiler now proves a bound for %s "
                         "(dynamic,bounded); the pinned formula is not used"
                         % (pid, sym))
            results[sym] = {"id": pid, "bound": None, "state": "dormant"}
            continue
        if kind != pr["expected_kind"]:
            if kind == KIND_DYNAMIC and \
                    pr["expected_kind"] == KIND_DYNAMIC_BOUNDED:
                fail.append("%s: %s lost its compiler-proved bound "
                            "(record kind %r, expected %r)"
                            % (pid, sym, kind, pr["expected_kind"]))
            else:
                fail.append("%s: record kind %r is outside the taxonomy the "
                            "proof was written for (%r)"
                            % (pid, sym, kind, pr["expected_kind"]))
            results[sym] = None
            continue

        profile = profiles[pr["profile"]]
        ok, reasons = match_profile(profile, machine, pr, repo_root)
        if not ok:
            fail.append("%s: machine profile %s does not describe this build "
                        "- %s; a bound measured elsewhere is never transferred"
                        % (pid, pr["profile"], "; ".join(reasons)))
        for s in pr["sources"]:
            p = os.path.join(repo_root, *s["path"].split("/"))
            if not os.path.isfile(p):
                fail.append("%s: source %s is missing" % (pid, s["path"]))
                continue
            digest = sha256_file(p)
            if digest != s["sha256"]:
                fail.append("%s: source %s changed (sha256 %s..., pinned %s...) "
                            "- the proof no longer describes this code"
                            % (pid, s["path"], digest[:12], s["sha256"][:12]))
        for mname, ms in pr["macro_values"].items():
            p = os.path.join(repo_root, *ms["file"].split("/"))
            got = read_macro_value(p, mname)
            if got != ms["value"]:
                fail.append("%s: macro %s in %s is %r, proof requires %r - "
                            "the bound input changed"
                            % (pid, mname, ms["file"], got, ms["value"]))
        for g in pr["guards"]:
            p = os.path.join(repo_root, *g["file"].split("/"))
            try:
                with open(p, encoding="utf-8", errors="replace") as f:
                    text = f.read()
            except OSError:
                fail.append("%s: guard file %s is missing" % (pid, g["file"]))
                continue
            n = len(re.findall(g["pattern"], text, re.MULTILINE))
            if n != g["count"]:
                fail.append("%s: guard %r occurs %d time(s) in %s, proof "
                            "requires %d - the validation is removed, "
                            "duplicated or moved"
                            % (pid, g["pattern"], n, g["file"], g["count"]))

        env = {}
        for var, spec in pr["variables"].items():
            if "macro" in spec:
                mv = None
                for mname, ms in pr["macro_values"].items():
                    if mname == spec["macro"]:
                        mv = read_macro_value(
                            os.path.join(repo_root, *ms["file"].split("/")),
                            mname)
                if mv is None or not isinstance(mv, int):
                    fail.append("%s: variable %s references macro %s whose "
                                "value could not be read"
                                % (pid, var, spec["macro"]))
                    break
                env[var] = mv
            else:
                env[var] = spec["max"]
            if "max" in spec and isinstance(spec["max"], int) \
                    and env[var] > spec["max"]:
                fail.append("%s: variable %s resolves to %d above pinned "
                            "ceiling %d" % (pid, var, env[var], spec["max"]))
        else:
            try:
                computed = eval_int_expr(pr["formula"], env)
            except (ValueError, ZeroDivisionError) as e:
                computed = None
                fail.append("%s: formula %r cannot be evaluated: %s"
                            % (pid, pr["formula"], e))
            if computed is not None:
                if computed < 0:
                    fail.append("%s: formula evaluates to %d, a frame cannot "
                                "be negative" % (pid, computed))
                elif computed != pr["max_dynamic_bytes"]:
                    fail.append("%s: claimed max_dynamic_bytes=%d but the "
                                "formula under the pinned bounds gives %d"
                                % (pid, pr["max_dynamic_bytes"], computed))

        incoming = {c for c, callees in graph.items() if sym in callees}
        allowed = set(pr["allowed_callers"])
        extra = sorted(incoming - allowed)
        gone = sorted(allowed - incoming)
        if extra:
            fail.append("%s: %s is now called by unlisted function(s) %s - the "
                        "caller closure no longer holds"
                        % (pid, sym, ", ".join(extra)))
        if gone:
            fail.append("%s: pinned caller(s) %s no longer call %s in the "
                        "graph - the proof describes a different structure"
                        % (", ".join(gone), sym, pid))
        if incoming & diags.get("indirect", set()) or sym in diags.get(
                "addrtaken", set()) or incoming & diags.get("addrtaken", set()):
            fail.append("%s: indirect call(s) or a materialized function "
                        "address touch %s or its callers - the set of paths "
                        "to the frame cannot be established, so the proof "
                        "is refused rather than trusted"
                        % (pid, sym))

        if fail:
            problems += fail
            results[sym] = None
        else:
            results[sym] = {"id": pid,
                            "bound": (pr["max_dynamic_bytes"]
                                      if pr["expected_kind"] == KIND_DYNAMIC
                                      else None),
                            "state": "active"}
    return results, problems, notes


def external_class(doc, name):
    """(class, bound_kind, bytes) for an external call target."""
    e = doc.get("external_frames", {}).get(name)
    if e is None:
        return ("unknown", "unknown", 0)
    return (e.get("class", "unknown"), e.get("bound", "unknown"),
            e.get("bytes", 0) if e.get("bound") == "constant" else 0)


def main(argv):
    if len(argv) < 2:
        print("usage: stack_bound.py <proofs.json> [--verify-only]")
        return 2
    doc = load_proofs(argv[1])
    print("STACK_BOUND_FILE_OK format_version=%d proofs=%d profiles=%d "
          "external_frames=%d" % (FORMAT_VERSION, len(doc["proofs"]),
                                  len(doc.get("profiles", {})),
                                  len(doc.get("external_frames", {}))))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
