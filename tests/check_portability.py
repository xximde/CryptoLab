"""D-8 portability, evaluated on the configuration the build actually used.

Owner decision D-8 (revised 2026-12-05) separates three things the earlier
byte-level scan conflated:

  - imported upstream may keep its compiler extensions, its empty-operand-list
    assembler barriers and its platform headers;
  - a hardware-dependent *computational* backend and any runtime CPU dispatch
    must be absent from what the build compiles;
  - compiler auto-vectorisation inside the target architecture is allowed, so
    "no vector instruction in the objects" is not a valid claim.

Reading files as bytes cannot express any of that, because an inert
`#if defined(__AVX2__)` branch and a live one are the same bytes. This gate
therefore works on the active configuration:

1. Every source below an imported root - the same path classification
   tests/check_noalloc.py uses, imported rather than duplicated - is
   preprocessed with the exact flags recorded for it in compile_commands.json.
   Only the text the preprocessor attributes to files inside this repository is
   scanned, so an intrinsics header reached through a platform include
   contributes its declarations but not hardware code, while a branch of the
   imported file itself that survives preprocessing is caught. An imported
   source with no attributable compile command is a failure: it means something
   entered the tree that the gate cannot see.
2. The library objects get a secondary check for the dispatch question and for
   instruction sets beyond the x86-64 baseline, which is exactly the part
   auto-vectorisation is allowed to produce inside the baseline.

A manifest can never relax either check: the file list comes from the build
system, not from FOUNDATION_MANIFEST.json, and a component cannot declare
itself portable. --selftest proves this by handing the gate an object the
recorded compile commands do not explain and requiring it to report
UNATTRIBUTABLE instead of passing.

Usage: check_portability.py <build-dir> [--objdump <path>]
       check_portability.py --selftest [<build-dir>] [--objdump <path>]
"""
import bisect
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from check_noalloc import UPSTREAM_ROOTS, library_object_files  # noqa: E402
from check_kernel_integrity import BASELINE_COMMIT as KERNEL_BASELINE  # noqa: E402
import gate_artifacts  # noqa: E402

IMPORTED = UPSTREAM_ROOTS


def to_rel(path):
    p = os.path.normpath(os.path.abspath(path)).replace(os.sep, "/")
    root = REPO.replace(os.sep, "/")
    return p[len(root) + 1:] if p.startswith(root + "/") else None


# Evidence of hardware-dependent computation in the code the build compiles.
LIVE = [
    (re.compile(r'(?<![A-Za-z0-9_$])(?:__)?asm__?\s*(?:_{0,2}volatile_{0,2}\s*)?'
                r'\(\s*"[^"]*[A-Za-z0-9{}%\[][^"]*"'), "live inline assembler"),
    # A width in the name (AVX/AVX2/AVX-512) is optional-ISA on its own. Bare
    # `_mm_` names are not: SSE2 is part of the x86-64 baseline, so an unprefixed
    # SSE2 intrinsic is treated like baseline assembler text and left to the
    # object layer, which is where an instruction beyond the baseline shows up.
    (re.compile(r'\b(__m(?:128|256|512)(?:d?int|float|u?8x?16|u?16x?8|u?32x?4|u?64x?2|i|d|f)?'
                r'|_mm(?:512|256|128)_[A-Za-z0-9_]+|_arm_[A-Za-z0-9_]+|__builtin_ia32_[A-Za-z0-9_]+'
                r'|__builtin_aarch64[A-Za-z0-9_]*|__builtin_neon[A-Za-z0-9_]*'
                r'|__builtin_arm_[A-Za-z0-9_]+|__vector_size|__attribute__\s*\(\s*\(\s*vector_size'
                r'|u?int(8|16|32|64)x(2|4|8|16)_t|poly(8|16|64)x(2|4|8|16)_t'
                r'|float(32|64)x(2|4|8)_t)\b'), "hardware intrinsic in the active code"),
    (re.compile(r'__attribute__\s*\(\s*\(\s*target\b', re.I), "function target attribute"),
    (re.compile(r'#\s*pragma\s+(?:GCC|clang)\s+target\b', re.I), "pragma target"),
    (re.compile(r'\b__builtin_cpu_(?:supports|init|is)\b', re.I), "runtime CPU dispatch"),
    (re.compile(r'\b__ifunc\b|__CPU_(?:INDICATOR|MODEL)\b', re.I), "ifunc/cpu-model dispatch"),
    (re.compile(r'\bcpuid\s*\(', re.I), "cpuid query"),
    (re.compile(r'\b(?:dlopen|LoadLibrary[AW]?)\s*\(', re.I), "dynamic loading"),
]
# Allowed by D-8, and counted so the report shows the gate saw them.
BARRIER = re.compile(r'(?<![A-Za-z0-9_$])(?:__)?asm__?\s*'
                     r'(?:_{0,2}volatile_{0,2}\s*)?\(\s*""')

# ---------------------------------------------------------------------------
# PQ kernel assembler policy (owner decision of 2026-12-06, refinement of D-5
# and D-8).
#
# The imported kernels are not to be modified, and the original scalar inline
# assembler of sntrup1277/cryptoint is part of what was imported, so it is
# permitted rather than eliminated: replacing it with C would change the code
# under audit, and forcing the portable fallback through __FILC__ would make the
# shipped build differ from the reviewed reference. What remains forbidden is
# anything the refinement did not lift - a hardware computational backend, a
# runtime CPU query, an instruction outside the baseline of the target
# architecture, and any edit of a kernel file.
#
# So the exemption is a classification of individual regions, not a directory
# waiver: a region is permitted only while (a) it lives under src/kernels/,
# (b) its file still hashes to the digest the allowance pinned, (c) its own
# digest is one the allowance lists, with the listed multiplicity, and (d) its
# template is scalar assembler by the shape rules below. Drop the kernel patch
# manifest's protection and (b) fails; add an assembler statement anywhere and
# (c) fails; turn one into a SIMD form and (d) fails.
KERNEL = "src/kernels/"
ASM_WHY = "live inline assembler"
ALLOWANCE_FILE = os.path.join(HERE, "PQ_KERNEL_ASM_ALLOWANCE.json")
# One assembler statement, from `asm` through the balanced closing parenthesis.
# The preprocessed text is scanned rather than the raw source because a region
# inside a branch the configuration disabled is not active code.
ASM_STMT = re.compile(r'(?<![A-Za-z0-9_$])(?:__)?asm__?\s*'
                     r'(?:_{0,2}volatile_{0,2}|volatile|_{0,2}const_{0,2})?\s*\(', re.I)
# A vector register, in any operand position, is not scalar assembler.
VECTOR_REG = re.compile(r'%(?:[xyz]mm\d*|mm\d|k[1-7])\b|\b(?:[xyz]mm\d+|mm\d)\b', re.I)
# Assembler directives: the kernels use none, and `.arch`/`.cpu`/`.cpu_aux` are
# exactly how a source asks for an optional instruction set.
ASM_DIRECTIVE = re.compile(r'\.\w+')
# The instruction set the policy calls scalar: integer data movement, integer
# arithmetic, logic, shifts, compares, branches, stack and function plumbing.
# Anything absent from this list - including every packed mnemonic, however
# baseline it is - makes the region unclassified, and then a problem.
#
# Order carries meaning here: Python's alternation stops at the first branch that
# matches, and every branch below is anchored by the closing `)$`, so a shorter
# prefix listed first would swallow the longer forms after it (`cmp` hiding
# `cmovb`, `j[a-z]{2,3}` hiding `jz`). The general spellings come last for that
# reason; the shape controls in selftest keep both directions honest.
# The condition codes x86 defines, so `setb` and `cmovb` are recognised without
# opening a wildcard that would also accept `setall` or `cmovez`.
COND = r'(?:o|no|b|nae|c|nb|ae|nc|e|z|ne|nz|be|na|a|nbe|g|nge|ge|l|nle|le|ng|p|np|pe|mpo|s)'
SCALAR_MNEMONIC = re.compile(
    r'^(?:mov(?:[bwlq]|sx|zx)?|movabs[bwlq]?|lea[bwlq]?|push[bwlqf]?|pop[bwlqf]?'
    r'|add[bdwlq]?|adc[bdwlq]?|sub[bdwlq]?|sbb[bdwlq]?|neg[bdwlq]?'
    r'|imul[bdlqw]?|mul[bdlqw]?|idiv[bdlqw]?|div[bdlqw]?'
    r'|not[bwlq]?|test[bwlq]?|cmp[bwlq]?|and[bwlq]?|or[bwlq]?|xor[bwlq]?'
    r'|set' + COND + r'|cmov' + COND + r'[bdwql]?'
    r'|(?:shl|shr|sar)[bdw]?|(?:shl|shr|sar|rol|ror)d[bdlwq]?'
    r'|(?:shl|shr|sar|rol|ror)c?[bdlwq]?|(?:shl|shr|rol|ror)[cbdlwq]?'
    r'|xchg[bwlq]?|stos[bdlqw]?|lod[bdlqw]?|scas[bdlqw]?'
    r'|jrcxz|loope|loopne|loop|j' + COND + r'|j[a-z]{2,3}'
    r'|call|ret|leave|nop|int|into|iret|ud2|hlt'
    r'|(?:cl|cd|cw|cq)to?|(?:cbw|cwtl|cwde|cwd|cltd|cqo)'
    r'|bt[cso]?|bs[f|r][bwdlq]?|bswap|inc[bwlq]?|dec[bwlq]?'
    r'|(?:rep|repe|repne|repz|repnz))$', re.I)


def balanced_asm(text, open_at):
    """(statement, end) for the asm(...) whose '(' is at `open_at`."""
    depth = 0
    in_str = False
    i = open_at
    while i < len(text):
        ch = text[i]
        if in_str:
            if ch == "\\":
                i += 2
                continue
            if ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return text[open_at:i + 1], i + 1
        i += 1
    return text[open_at:], len(text)


def asm_template(stmt):
    """The format string of one asm statement, normalised.

    Only the part before the first top-level colon: everything after it is the
    operand list, whose constraint strings ("+r", "=r", "cc", "memory") are the
    compiler's vocabulary, not instructions, and must not reach the digest.
    Concatenated literals are joined, which is how the kernels write a
    multi-line template.
    """
    body = stmt[stmt.find("(") + 1:stmt.rfind(")")]
    depth = 0
    in_str = False
    cut = len(body)
    i = 0
    while i < len(body):
        ch = body[i]
        if in_str:
            if ch == "\\":
                i += 2
                continue
            if ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True
        elif ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == ":" and depth == 0:
            cut = i
            break
        i += 1
    parts = re.findall(r'"((?:[^"\\]|\\.)*)"', body[:cut])
    # The kernels write multi-instruction templates as one literal with \n
    # escapes, and a template is one instruction per line for the shape rule, so
    # the escapes are resolved before the whitespace of each line is normalised.
    raw = "".join(parts).replace("\\n", "\n").replace("\\t", "\t")
    return "\n".join(" ".join(line.split())
                     for line in raw.split("\n")).strip()


def region_shape(template):
    """(mnemonics, reason) - reason is None when the text is scalar assembler."""
    if VECTOR_REG.search(template):
        return [], "names a vector register"
    if ASM_DIRECTIVE.search(template):
        return [], "contains an assembler directive"
    mnemonics = []
    for piece in re.split(r"[;\n]+", template):
        # AT&T comments, and the `\#` spelling a template uses to survive cpp.
        piece = re.split(r"(?<!\\)#", piece, maxsplit=1)[0]
        words = piece.split()
        if not words:
            continue
        head = words[0]
        if head.startswith("{") or head.startswith("$") or head.startswith("%"):
            continue          # an operand, not an instruction, in this spelling
        if not re.match(r"^[A-Za-z][A-Za-z0-9]*$", head):
            return mnemonics, f"unreadable instruction token {head!r}"
        if not SCALAR_MNEMONIC.match(head):
            return mnemonics, f"{head!r} is not a scalar baseline mnemonic"
        mnemonics.append(head.lower())
    return mnemonics, None


def digest(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()[:24]


def load_allowance():
    """The pinned regions, or None when the allowance cannot be used at all."""
    try:
        with open(ALLOWANCE_FILE, encoding="utf-8") as f:
            data = json.load(f)
    except OSError as e:
        return None, f"{os.path.basename(ALLOWANCE_FILE)} is unreadable: {e}"
    files = data.get("files")
    if not isinstance(files, dict) or not files:
        return None, f"{os.path.basename(ALLOWANCE_FILE)} lists no kernel regions"
    return data, None


def kernel_asm_sites(rows):
    """[(rel, line, template)] for every active asm statement under src/kernels/.

    Attributed through the preprocessor line markers, so a region in a branch the
    configuration disabled is absent, and a region in a kernel header reached
    through a glue include is attributed to the header it was written in.
    """
    sites = []
    by_file = {}
    for rel, lineno, text in rows:
        if rel and rel.startswith(KERNEL):
            by_file.setdefault(rel, []).append((lineno, text))
    for rel, chunks in sorted(by_file.items()):
        starts = []
        pos = 0
        for _lineno, ln in chunks:
            starts.append(pos)
            pos += len(ln) + 1
        text = "\n".join(ln for _lineno, ln in chunks)
        for m in ASM_STMT.finditer(text):
            open_at = m.end() - 1              # the regex ends on the '('
            stmt, _ = balanced_asm(text, open_at)
            template = asm_template(stmt)
            if not template:
                continue            # the empty-template barrier, counted separately
            lo = bisect.bisect_right(starts, m.start()) - 1
            sites.append((rel, chunks[lo][0], template))
    return sites


def kernel_policy(rel, sites, allow, problems):
    """Classify the kernel assembler regions of one file against the pin.

    Returns the number of sites permitted. Every site that is not permitted is
    appended to `problems` with the reason, and nothing here exempts a file: an
    unlisted region, a changed digest, or a non-scalar shape stays a problem.
    """
    entry = allow["files"].get(rel)
    if entry is None:
        problems.append(f"KERNEL ASM WITHOUT ALLOWANCE {rel}: {len(sites)} "
                        f"assembler region(s) are active in an imported kernel "
                        f"but the allowance lists no entry for this file, so "
                        f"they are not covered by the D-8 refinement")
        return 0
    full = os.path.join(REPO, rel.replace("/", os.sep))
    try:
        with open(full, "rb") as f:
            live = hashlib.sha256(f.read()).hexdigest()
    except OSError as e:
        problems.append(f"KERNEL ASM UNVERIFIABLE {rel}: {e}")
        return 0
    if live != entry["sha256"]:
        problems.append(f"KERNEL ALLOWANCE REVOKED {rel}: the file hashes to "
                        f"{live}, the allowance pinned {entry['sha256']}, so the "
                        f"kernel source changed and none of its regions are "
                        f"permitted any more")
        return 0
    pinned = {}
    for r in entry["regions"]:
        pinned[r["digest"]] = r
    seen = {}
    permitted = 0
    for _rel, lineno, template in sites:
        d = digest(template)
        seen[d] = seen.get(d, 0) + 1
        if d not in pinned:
            problems.append(f"KERNEL ASM REGION NOT PINNED {rel}:{lineno} :: "
                            f"{template[:60]} :: digest {d} is not in the "
                            f"allowance for this file")
            continue
        _mn, why = region_shape(template)
        if why:
            problems.append(f"KERNEL ASM NOT SCALAR {rel}:{lineno} :: "
                            f"{template[:60]} :: {why}")
            continue
        permitted += 1
    for d, r in sorted(pinned.items()):
        if seen.get(d, 0) > r["count"]:
            problems.append(f"KERNEL ASM REGION COUNT {rel}: the allowance pins "
                            f"{r['count']} occurrence(s) of digest {d}, this "
                            f"configuration produced {seen.get(d, 0)}")
    return permitted


# An include whose name says "this is the version for one instruction set".
# The gate counts these against the imported file set rather than trusting a
# sentence in a review; see closure_report().
ISA_INCLUDE = re.compile(
    r'^\s*#\s*include\s*[<"]([^>"]*'
    r'(?:dolbeau|avx|avx2|avx512|sse2|sse3|ssse3|sse4|neon|sve|vsx|altivec'
    r'|mips|mmt|gem|vector)[^>"]*)[>"]', re.I | re.M)

# x86-64 ships SSE2, so SSE2 mnemonics are the baseline auto-vectorisation is
# allowed to produce; everything below needs an optional CPU feature, which the
# active configuration must not require.
NON_BASELINE = (
    r'v[a-z][a-z0-9]+'                      # every AVX / AVX2 / AVX-512 mnemonic
    r'|k[a-z][a-z0-9]+'                     # AVX-512 mask operations
    r'|sha[0-9a-z_]+'                       # SHA extensions
    r'|pshufb|palignr|phadd[a-z]+|phsub[a-z]+|psign[bwd]'
    r'|pmov[su][a-z0-9]{2,3}|pmulhrsw|pmuldq|pmulld|packusdw'
    r'|pmin(sd|sq|ud|uq)|pmax(sd|sq|ud|uq)|pcmpeqq|pcmpgtq|ptest'
    r'|p?blend[a-z0-9]+|dpp[ds]|mpsadbw|roundps|roundpd|roundss|roundsd'
    r'|pextr[dq]|pinsr[dq]|insertps|extractps|cvtph2ps|lddqu|movntdqa'
    r'|pcmpistr[im]|lzcnt|tzcnt|popcnt|movbe|crc32|pclmulqdq|clmul'
    r'|aes[a-z]+|gf2p8[a-z]+|bextr|bzhi|pdep|pext|blsr|blsi[a-z]*'
    r'|andn|mulx|shlx|shrx|sarx|rorx|rolx|rdrnd|rdseed')
ISA = re.compile(r'^\s*(?:[0-9a-f]{1,16}:\s+)?(?:[0-9a-f]{2}\s+)*('
                 + NON_BASELINE + r')[lwqbd]?\b', re.I | re.M)
# The optional single letter is the operand-size suffix llvm-objdump writes and
# GNU objdump does not: `crc32l %eax, %ecx` for the same bytes binutils prints as
# `crc32 %eax,%ecx`. Without it the object layer is blind to exactly the
# instructions it exists to catch whenever the tree is built with clang. The
# suffix is restricted to the sizes x86 encodes (b, w, l, q, d) and no baseline
# mnemonic is a flagged mnemonic plus one of those letters, so it cannot widen
# the false-positive side.
DISPATCH_SYMS = re.compile(r'\b__cpu_(?:indicator_init|model|supports)\b|\.symver\b'
                           r'|\b__builtin_cpu_\w+\b|\bifunc\b', re.I)


def read_commands(build_dir):
    path = os.path.join(build_dir, "compile_commands.json")
    if not os.path.isfile(path):
        return None
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def compile_argv(entry):
    """The recorded command as an argv list, Windows paths intact.

    Ninja writes a single `command` string. POSIX shlex eating backslashes would
    turn C:\\msys64\\... into C:msys64..., so when the resulting program cannot
    be found the line is re-split without escape handling.
    """
    if entry.get("arguments"):
        return list(entry["arguments"])
    cmd = entry.get("command") or ""
    argv = shlex.split(cmd, posix=True)
    if argv and not os.path.exists(argv[0].strip('"')):
        alt = [a.strip('"') for a in shlex.split(cmd, posix=False)]
        if alt and os.path.exists(alt[0]):
            argv = alt
    return [a.strip('"') for a in argv]


def preprocess_flags(argv):
    """The recorded compile command, turned into the same preprocessor run.

    Only the output, dependency and input switches are removed. Every -D, -I and
    -std the build used is kept, because those are what decide which branch of
    an imported file is active. The input is re-added from the database entry by
    the caller: a Windows source path written with backslashes inside the
    `command` string does not survive POSIX shell splitting.
    """
    out = []
    skip = False
    for tok in argv:
        if skip:
            skip = False
            continue
        if tok in ("-o", "-MF", "-MT", "-Xclang"):
            skip = True
            continue
        if tok in ("-c", "-MD", "-MMD", "-MP", "--dependency-info"):
            continue
        if tok.lower().endswith(".c"):
            continue
        out.append(tok)
    return out + ["-E"]


def run(cmd, cwd=None):
    """Run a tool, turning a missing executable into a failed result.

    A gate must report what it could not do rather than crash: the caller
    decides whether an unrunnable compiler or objdump makes the verdict
    inconclusive. LC_ALL=C forces machine-readable output regardless of the
    host locale, so pattern-based parsing does not silently miss findings.
    """
    env = os.environ.copy()
    env["LC_ALL"] = "C"
    try:
        return subprocess.run(cmd, capture_output=True, text=True,
                              encoding="utf-8", errors="replace", cwd=cwd,
                              env=env)
    except OSError as exc:
        return subprocess.CompletedProcess(cmd, 127, "", f"{type(exc).__name__}: {exc}")


def under_any(path, roots):
    p = os.path.normpath(os.path.abspath(path)).replace(os.sep, "/")
    for root in roots:
        r = root.replace(os.sep, "/").rstrip("/")
        if p.startswith(r + "/"):
            return p[len(r) + 1:]
    return None


def active_lines(out, source, roots):
    """[(rel, line, text)] for output lines attributed to files under `roots`.

    The `# N "file"` markers decide attribution and carry the source line
    number, which is what makes an inert platform branch invisible to the scan
    while a live branch of the imported file itself stays visible: an intrinsics
    header reached through a platform include contributes its declarations, not
    hardware code, and a finding points at a line a reader can open.
    """
    rows = []
    seen = set()
    current = under_any(source, roots)
    lineno = 0
    for raw in out.splitlines():
        if raw.startswith("# "):
            parts = raw.split('"')
            if len(parts) > 1:
                rel = under_any(parts[1], roots)
                head = parts[0].split()
                try:
                    lineno = int(head[1])
                except (IndexError, ValueError):
                    lineno = 0
                current = rel
                if rel:
                    seen.add(rel)
            continue
        if current:
            rows.append((current, lineno, raw))
            lineno += 1
    return rows, seen


def scan_active(rows, findings, prefix=None):
    """Scan the active text of one unit, reporting attributed source lines."""
    sel = [r for r in rows if prefix is None or r[0].startswith(prefix)]
    if not sel:
        return 0
    text = "\n".join(r[2] for r in sel)
    barriers = len(BARRIER.findall(text))
    for pat, why in LIVE:
        for m in pat.finditer(text):
            ordinal = text.count("\n", 0, m.start())
            rel, lineno, _ = sel[ordinal]
            findings.append((rel, why, lineno, m.group(0)[:48]))
    return barriers


def object_problems(objects, objdump, findings):
    """Secondary layer: the dispatch question and non-baseline instructions."""
    if not objects:
        return 0
    for i in range(0, len(objects), 40):
        chunk = objects[i:i + 40]
        res = run([objdump, "-d", "--no-show-raw-insn"] + chunk)
        if res.returncode != 0:
            findings.append(("<objects>", "objdump failed on a chunk",
                             0, res.stderr.strip()[:120]))
            continue
        current = None
        identified = 0
        for line in res.stdout.splitlines():
            if "file format" in line:
                current = line.split("file format")[0].rstrip().rstrip(":")
                current = current.replace(os.sep, "/")
                identified += 1
                continue
            m = ISA.match(line)
            if m and current:
                findings.append((current, f"non-baseline instruction {m.group(1)}",
                                 0, line.strip()[:80]))
        if identified == 0:
            findings.append(("<objects>",
                             "objdump produced output for %d object(s) but none "
                             "matched the expected 'file format' header — the "
                             "output format may have changed or the tool may not "
                             "be responding as expected" % len(chunk),
                             0, res.stdout[:120]))
            continue
        sym = run([objdump, "-t"] + chunk)
        owner = None
        for line in sym.stdout.splitlines():
            stripped = line.rstrip()
            if stripped.endswith(":") and " " not in stripped.strip()[:-1]:
                owner = stripped[:-1].replace(os.sep, "/")
            if DISPATCH_SYMS.search(line):
                findings.append((owner or "<symbols>", "dispatch symbol reference",
                                 0, line.strip()[:120]))
    return len(objects)


def imported_sources():
    out = []
    for root in IMPORTED:
        base = os.path.join(REPO, *root.split("/"))
        for dirpath, dirs, names in os.walk(base):
            dirs[:] = sorted(d for d in dirs if d != "__pycache__")
            for name in sorted(names):
                if name.endswith((".c", ".h")):
                    rel = under_any(os.path.join(dirpath, name), [REPO])
                    if rel:
                        out.append(rel)
    return set(out)


def closure_report(claims, problems):
    """Turn closure_claims() output into the gate's numbers and findings.

    "This component has no hardware backend because the SIMD implementation
    units were never imported" is an assertion about files. As prose it decays
    into an exemption nobody re-runs, so the gate states it as a count and
    checks both directions of it: a referenced header that is absent keeps the
    branch unreachable (NOTE), and one that is present means the basis no longer
    covers the file, which is a finding unless a real-build control for that
    source proves a flag keeps the path off.
    """
    absent = [c for c in claims if not c[2]]
    present = [c for c in claims if c[2]]
    controlled = {rel for rel, _incs, _flag in REAL_BUILD_CONTROLS}
    for rel, hdr, _ in sorted(absent):
        print(f"NOTE closure: {rel} references {hdr}, which is not in the "
              f"imported tree; that branch cannot run - an active configuration "
              f"would stop on the missing include, not select a vector path")
    for rel, hdr, _ in sorted(present):
        if rel in controlled:
            continue
        problems.append(f"CLOSURE BASIS CHANGED {rel}: {hdr} is in the tree, so "
                        f"\"not imported\" no longer describes this path; add a "
                        f"real-build control that proves the build flag keeps "
                        f"it off")
    return len(absent), len(present)


def closure_claims(entries, roots=None):
    """[(source, header, present)] for hardware units an imported file mentions.

    Every include is taken from the source text, including the ones inside
    branches the preprocessor discarded, because the question is what the
    upstream tree reaches for, not what this build compiles. `present` is
    resolved against the directories the recorded command actually searched.
    """
    claims = []
    roots = roots or [REPO]
    for entry in entries:
        src = entry.get("file") or ""
        rel = under_any(src, roots)
        if not rel or not rel.startswith(IMPORTED) or not src.endswith(".c"):
            continue
        try:
            with open(src, encoding="utf-8", errors="replace") as f:
                text = f.read()
        except OSError:
            continue
        dirs = [os.path.dirname(os.path.abspath(src))]
        argv = compile_argv(entry) or []
        for i, t in enumerate(argv):
            if t.startswith("-I") and len(t) > 2:
                dirs.append(t[2:])
            elif t in ("-I", "--include-dir") and i + 1 < len(argv):
                dirs.append(argv[i + 1])
        for m in ISA_INCLUDE.finditer(text):
            hdr = m.group(1)
            found = any(os.path.isfile(os.path.join(d, hdr)) for d in dirs)
            claims.append((rel, hdr, found))
    return sorted(set(claims))


def run_gate(build_dir, objdump):
    """Returns ((units, barriers, objects, permitted_regions, kernel_files,
    imported_units), problems, files_reached).

    `units == None` means the active configuration could not be evaluated, which
    is reported as inconclusive rather than as a pass.

    `imported_units` is the count of translation units this configuration
    *compiles* from an imported root, taken from the build's own records. It is
    what separates a composition with nothing for D-8 to bind from a
    composition whose imported code the gate failed to reach.
    """
    entries = read_commands(build_dir)
    if entries is None:
        return None, ["compile_commands.json absent: configure with "
                      "CMAKE_EXPORT_COMPILE_COMMANDS=ON so the gate can see the "
                      "flags the build really used"], 0
    problems = []
    # IA-012. The database is the list of what the gate is promised to audit, so
    # it is validated before it is trusted: a record without a source cannot be
    # audited, and a run whose audit set is empty has examined nothing. Both are
    # reported as problems rather than skipped, because skipping is what let a
    # syntactically valid but empty configuration return 0.
    if not isinstance(entries, list):
        return None, ["compile_commands.json is not a JSON list, so the active "
                      "configuration cannot be read from it"], 0
    usable = [e for e in entries if isinstance(e, dict) and e.get("file")]
    if len(usable) != len(entries):
        problems.append(
            f"UNATTRIBUTED BUILD RECORDS: {len(entries) - len(usable)} of "
            f"{len(entries)} compile_commands entries name no source file, so "
            f"they are not part of what this gate can certify")
    entries = usable
    barriers = 0
    units = 0
    reached = set()
    compiled = set()
    # Kernel assembler regions are collected across every unit and classified
    # once, deduplicated by source line and text: the same cryptoint region
    # reached through eleven glue includes is one region of one file, not eleven
    # exemptions.
    kernel_sites = {}
    allow, allow_err = load_allowance()
    # The tree the gate is pointed at is the tree it audits: sources normally sit
    # under the repository, but a control tree passed as the build directory has
    # to be attributed the same way, or a violation in it would read as clean.
    roots = [REPO, build_dir]
    work = tempfile.mkdtemp(prefix="cryptolab-port-")
    try:
        for entry in entries:
            src = entry["file"]
            cmd = preprocess_flags(compile_argv(entry))
            out_path = os.path.join(work, f"e{units}.i")
            res = run(cmd + [src, "-o", out_path],
                      cwd=entry.get("directory") or REPO)
            rel = under_any(src, roots)
            if rel and rel.startswith(IMPORTED):
                compiled.add(rel)
            if res.returncode != 0 or not os.path.isfile(out_path):
                if rel:
                    problems.append(f"{rel}: preprocess failed under the recorded "
                                    f"flags: {res.stderr.strip()[:200]}")
                continue
            with open(out_path, encoding="utf-8", errors="replace") as f:
                rows, seen = active_lines(f.read(), src, roots)
            units += 1
            reached |= seen
            found = []
            # Only the imported part of a unit is scanned: own code is strict
            # C17 under -pedantic-errors, so the compiler already gates it, and
            # the imported roots are where an upstream platform branch lives.
            barriers += scan_active(rows, found, IMPORTED)
            for f_, why, ln, snip in found:
                if why == ASM_WHY and f_.startswith(KERNEL):
                    continue     # classified per region, never waived by prefix
                problems.append(f"NON-PORTABLE ({why}) {f_}:{ln} :: {snip}")
            for rel, ln, template in kernel_asm_sites(rows):
                kernel_sites.setdefault(rel, set()).add((ln, template))
        # The hard coverage rule runs the other way round than a source walk:
        # every object the build produced must be explainable by a recorded
        # compile command. That is what stops a build change from slipping a
        # source past the gate, and it holds however upstream groups its
        # translation units - mlkem-native, for example, is one unity file that
        # #includes eleven others, so those eleven are reached through the
        # preprocessor rather than having commands of their own.
        db_outputs = set()
        for e in entries:
            out = e.get("output") or ""
            if out:
                key = out if os.path.isabs(out) else os.path.join(
                    e.get("directory") or build_dir, out)
                db_outputs.add(os.path.normcase(os.path.normpath(key)))
        objects = [p for p, kind in library_object_files(build_dir)
                   if kind in ("kernel", "own")
                   and ".scratch" not in os.path.relpath(p, build_dir).split(os.sep)]
        for p in objects:
            if os.path.normcase(os.path.normpath(p)) not in db_outputs:
                problems.append(f"UNATTRIBUTABLE object built without a recorded "
                                f"compile command: {p}")
        # An imported source the build neither compiles nor includes contributes
        # nothing to this configuration; it is reported, not failed.
        visible = compiled | reached
        permitted = 0
        if kernel_sites:
            if allow is None:
                # Without a pin there is no permission: the regions are reported
                # as problems, exactly as they were before the refinement, so a
                # missing or corrupt allowance cannot widen the exemption.
                for rel in sorted(kernel_sites):
                    problems.append(
                        f"KERNEL ALLOWANCE UNUSABLE {rel}: {allow_err}, so the "
                        f"{len(kernel_sites[rel])} active assembler region(s) of "
                        f"this kernel file are not permitted")
            else:
                for rel in sorted(kernel_sites):
                    sites = [(rel, ln, tmpl) for ln, tmpl in sorted(kernel_sites[rel])]
                    permitted += kernel_policy(rel, sites, allow, problems)
                stale = [rel for rel in allow["files"] if rel not in kernel_sites]
                for rel in sorted(stale):
                    print(f"NOTE allowance entry {rel} produced no active "
                          f"assembler region in this configuration")
        dormant = sorted(i for i in imported_sources()
                         if i.endswith(".c") and i not in visible)
        unreached = sorted(i for i in imported_sources()
                           if i.endswith(".h") and i not in reached)
        obj_found = []
        if objdump:
            object_problems(objects, objdump, obj_found)
        else:
            print("NOTE object layer skipped: no objdump available")
        for path, why, ln, snip in obj_found:
            problems.append(f"OBJECT ({why}) {path} :: {snip}")
        # The closure claim, measured from the imported file set: how many
        # hardware-named units a dispatcher reaches for, and how many of those
        # files are actually here.
        claims = closure_claims(entries, roots)
        if claims:
            n_absent, n_present = closure_report(claims, problems)
            print(f"CLOSURE {len(claims)} hardware-named include(s) in imported "
                  f"sources: {n_absent} absent from the tree (unreachable), "
                  f"{n_present} present")
        if dormant:
            print(f"NOTE {len(dormant)} imported source(s) not part of this "
                  f"configuration (first: {dormant[0]})")
        if unreached:
            print(f"NOTE {len(unreached)} imported header(s) not reached by this "
                  f"configuration (first: {unreached[0]})")
        # IA-012. The verdict needs something behind it. A build with the
        # Foundation off legitimately reports fewer units, but it still compiles
        # the PQ kernels and still produces library objects, so an empty set in
        # any of the three dimensions means the configuration was never
        # evaluated rather than evaluated and found clean.
        if units == 0 or not reached or not objects:
            problems.append(
                f"EMPTY COVERAGE: this run examined {units} translation unit(s), "
                f"{len(reached)} project source file(s) and {len(objects)} library "
                f"object(s) under {build_dir}; a portability verdict needs at "
                f"least one of each, so an unexplored configuration is reported "
                f"as a problem instead of a pass")
        return (units, barriers, len(objects), permitted,
                len(kernel_sites), len(compiled)), problems, reached
    finally:
        shutil.rmtree(work, ignore_errors=True)


SYNTH = {
    "clean.c": '''int cf_synth(int x) { return x + 1; }
''',
    "barrier.c": '''int cf_synth(int x) { __asm__("" : "+r"(x)); return x; }
''',
    # The spellings the imported kernels actually use. A gate that only knows the
    # bare spelling reports the same silence for a barrier it failed to parse, so
    # each of these has to be *counted*, not merely left unflagged.
    "barrier_kw.c": '''int cf_synth(int x) { __asm__ volatile("" : "+r"(x)); return x; }
''',
    "barrier_mem.c": '''void cf_synth(void) { __asm__ __volatile__("" ::: "memory"); }
''',
    "real_asm_kw.c": '''int cf_synth(int x) { __asm__ volatile("nop" : "+r"(x)); return x; }
''',
    "live_vector.c": '''#if defined(CL_CAN_VECTOR)
int cf_synth(int x) { __m256i v = _mm256_set1_epi32(x); return _mm256_extract_epi32(v, 0); }
#else
int cf_synth(int x) { return x; }
#endif
''',
    "inert_platform.c": '''#if defined(__AVX512F__) && !defined(CL_FORCE_SCALAR)
__m512i cf_secret(void) { return _mm512_set1_epi32(1); }
#else
int cf_synth(int x) { return x; }
#endif
''',
    # The shape of the libsodium stream dispatch (owner decision 1 of
    # 2026-12-06): the width test is a conjunction, so the fixture proves the
    # scanner does not treat the closure's "disabled by configure" argument as a
    # standing exemption. With only -DHAVE_EMMINTRIN_H the conjunct is unmet and
    # the scalar arm is what survives; with both, the vector arm is live and has
    # to be reported.
    "libsodium_shape.c": '''#if defined(HAVE_AVX2INTRIN_H) && defined(HAVE_EMMINTRIN_H)
static int cf_shape(void) { return (int) _mm256_or_si256; }
#else
static int cf_shape(void) { return 0; }
#endif
''',
    "target_attr.c": '''__attribute__((target("avx2"))) int cf_synth(int x) { return x; }
''',
    # The two sides of the baseline decision, pinned: an intrinsic whose name
    # carries an optional width fails even when nothing else looks like a vector
    # path, and an SSE2-named one does not, because x86-64 guarantees SSE2 and
    # the object layer is what catches a real instruction above it.
    "intrinsic_avx.c": '''extern int _mm256_noop(int);
int cf_synth(int x) { return _mm256_noop(x); }
''',
    "intrinsic_sse2.c": '''extern int _mm_add_epi32(int);
int cf_synth(int x) { return _mm_add_epi32(x); }
''',
    "dispatch.c": '''int cf_synth(int x) { return __builtin_cpu_supports("avx2") ? x : x + 1; }
''',
    "real_asm.c": '''int cf_synth(int x) { int y; __asm__("nop" : "=r"(y)); return x + y; }
''',
    # Object-layer fixtures. An instruction written out in assembler reaches the
    # disassembly whatever -m flags the compiler was given, so the secondary
    # layer is tested against the text it really parses.
    "obj_sse2.c": '''void cf_obj(void) { __asm__("movdqu (%rax),%xmm0"); }
''',
    "obj_sse2b.c": '''void cf_obj(void) { __asm__("paddd %xmm1,%xmm0"); }
''',
    "obj_sse2c.c": '''void cf_obj(void) { __asm__("psrldq $0x8,%xmm1"); }
''',
    "obj_sse2d.c": '''void cf_obj(void) { __asm__("pinsrw $0x1,-0x3a(%rdx),%xmm3"); }
''',
    "obj_pshufb.c": '''void cf_obj(void) { __asm__("pshufb %xmm1,%xmm0"); }
''',
    "obj_avx.c": '''void cf_obj(void) { __asm__("vmovdqu (%rax),%ymm0"); }
''',
    "obj_avx512.c": '''void cf_obj(void) { __asm__("vpternlogd $0xff,%zmm1,%zmm2,%zmm3"); }
''',
    "obj_crc32.c": '''void cf_obj(void) { __asm__("crc32 %eax,%ecx"); }
''',
    "obj_cpuid.c": '''extern int __cpu_indicator_init(void);
int cf_obj(void) { return __cpu_indicator_init(); }
''',
}
# (file, extra defines, must_be_clean) - the active-configuration controls.
# The pair for inert_platform.c is the point of the revised D-8: a branch
# disabled by the build passes, the same branch made live fails.
CONTROLS = [
    ("clean.c", [], True),
    ("barrier.c", [], True),
    ("barrier_kw.c", [], True),
    ("barrier_mem.c", [], True),
    ("real_asm_kw.c", [], False),
    ("inert_platform.c", ["-DCL_FORCE_SCALAR"], True),
    ("inert_platform.c", ["-D__AVX512F__"], False),
    ("live_vector.c", ["-DCL_CAN_VECTOR"], False),
    ("live_vector.c", [], True),
    ("libsodium_shape.c", ["-DHAVE_EMMINTRIN_H"], True),
    ("libsodium_shape.c", ["-DHAVE_AVX2INTRIN_H", "-DHAVE_EMMINTRIN_H"], False),
    ("target_attr.c", [], False),
    ("intrinsic_avx.c", [], False),
    ("intrinsic_sse2.c", [], True),
    ("dispatch.c", [], False),
    ("real_asm.c", [], False),
]
# A barrier fixture only passes if the gate counts it: silence from a pattern
# that never matched the spelling would otherwise look identical to a pass.
COUNTED_BARRIERS = {"barrier.c", "barrier_kw.c", "barrier_mem.c"}
# (source path, include dirs, define) for the same two-direction check against the
# real imported tree: the hardware path of this component is switched off by a
# build flag, so the gate has to prove that the flag is what keeps it off.
REAL_BUILD_CONTROLS = [
    ("src/foundation/upstream/aegis/src/aegis256.c",
     ["src/foundation/upstream/aegis",
      "src/foundation/upstream/aegis/src"],
     "AEGIS_NO_VECTOR_SBOX"),
]
# (source path, include dirs, defines, header that must be missing)
#
# The libsodium closure (RD-6) carries no hardware backend for a different
# reason than the AEGIS kernel above: its SIMD translation units were never
# imported, so no define can make a vector path live. "It was not imported" is
# an assertion about files, and an assertion nobody re-runs becomes an
# exemption, so each dispatcher is pinned in two directions instead:
#
#   1. under the flags this build uses, the file preprocesses and the active
#      view is clean by the rules above;
#   2. under the flags an autoconf build would set on a vector host, the file
#      does not preprocess at all, because the header that branch reaches is not
#      in the repository. The control requires that specific diagnostic, so a
#      failure for any other reason - a typo, a moved include path - does not
#      read as a pass.
#
# If someone later imports the missing header, direction 2 stops reporting it
# and starts reporting a hardware intrinsic instead, which is also a finding.
# Either way the gate keeps answering, and the answer never becomes "trusted".
LIBSODIUM_INCS = [
    "include", "src", "src/foundation/common",
    "src/foundation/upstream/libsodium",
    "src/foundation/wrappers/libsodium",
    "src/foundation/upstream/libsodium/src/libsodium/include",
    "src/foundation/upstream/libsodium/src/libsodium/include/sodium",
]
CLOSURE_CONTROLS = [
    ("src/foundation/upstream/libsodium/src/libsodium/crypto_stream/chacha20/stream_chacha20.c",
     LIBSODIUM_INCS,
     ["HAVE_AVX2INTRIN_H", "HAVE_EMMINTRIN_H", "HAVE_TMMINTRIN_H",
      "HAVE_SMMINTRIN_H"],
     "dolbeau/chacha20_dolbeau-avx2.h"),
    ("src/foundation/upstream/libsodium/src/libsodium/crypto_stream/chacha20/stream_chacha20.c",
     LIBSODIUM_INCS, ["HAVE_EMMINTRIN_H", "HAVE_TMMINTRIN_H"],
     "dolbeau/chacha20_dolbeau-ssse3.h"),
    ("src/foundation/upstream/libsodium/src/libsodium/crypto_onetimeauth/poly1305/onetimeauth_poly1305.c",
     LIBSODIUM_INCS, ["HAVE_TI_MODE", "HAVE_EMMINTRIN_H"],
     "sse2/poly1305_sse2.h"),
]
# (file, must_be_flagged) for the disassembly layer, proven by compiling.
OBJ_CONTROLS = [
    ("obj_sse2.c", False),
    ("obj_sse2b.c", False),
    ("clean.c", False),
    ("barrier.c", False),
    ("obj_pshufb.c", True),
    ("obj_avx.c", True),
    ("obj_avx512.c", True),
    ("obj_crc32.c", True),
    ("obj_cpuid.c", True),
]
# The same rules against synthetic objdump text, so the patterns are proven even
# where objdump is missing, including the .symver/ifunc spellings a COFF object
# cannot produce.
OBJ_TEXT_CONTROLS = [
    ("  401130:   movdqu (%rax),%xmm0", False),
    ("  401140:   paddd  %xmm1,%xmm0", False),
    # SSE2 is part of the x86-64 baseline, so these are the shift/word forms the
    # compiler is allowed to produce; the doubleword and quadword forms, which
    # need SSE4.1, are not.
    ("  401145:   psrldq $0x8,%xmm1", False),
    ("  401148:   pinsrw $0x1,-0x3a(%rdx),%xmm3", False),
    ("  40114c:   pextrw $0x0,%xmm1,%r9d", False),
    ("  40114e:   pinsrd $0x1,%eax,%xmm3", True),
    ("  401150:   vmovdqu (%rax),%ymm0", True),
    ("  401160:   vpslld $3,%ymm0,%ymm1", True),
    ("  401170:   vpternlogd $0xff,%zmm1,%zmm2,%zmm3", True),
    ("  401180:   pshufb %xmm1,%xmm0", True),
    ("  401190:   pblendw $0x3,%xmm1,%xmm0", True),
    ("  4011a0:   crc32  %eax,%ecx", True),
    # The same instructions as llvm-objdump writes them, which is what
    # ${CMAKE_OBJDUMP} resolves to in a clang tree: operand-size suffix on the
    # mnemonic, a space after the comma, tab before the mnemonic. Both spellings
    # must fire, and the baseline SSE2 form in LLVM spelling must not.
    ("       0:\tcrc32l\t%eax, %ecx", True),
    ("       5:\tretq", False),
    ("      10:\tpsrldq\t$0x8, %xmm1", False),
    ("00000000 a .symver KeccakP1600_version144,KeccakP1600OptimizeLane", True),
    ("00000000                 UNDEF   .text:__cpu_indicator_init", True),
]


def cache_setting(build_dir, key):
    cache = os.path.join(build_dir, "CMakeCache.txt") if build_dir else None
    if not cache or not os.path.isfile(cache):
        return None
    with open(cache, encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith(key + ":"):
                return line.split("=", 1)[1].strip()
    return None


def cache_compiler(build_dir):
    return cache_setting(build_dir, "CMAKE_C_COMPILER")


def cache_triple(build_dir):
    """The --target= triple this tree compiles for, if the cache states one.

    Needed because a reconstructed flag set must preprocess the same way the
    build does. On Windows, clang defaults to the MSVC target, which defines
    _MSC_VER, and libsodium's private/common.h switches its HAVE_*INTRIN_H
    block on under that macro alone. Trees that pass the triple in
    CMAKE_C_FLAGS rather than CMAKE_C_COMPILER_TARGET are read from there.
    """
    triple = cache_setting(build_dir, "CMAKE_C_COMPILER_TARGET")
    if triple:
        return triple
    flags = cache_setting(build_dir, "CMAKE_C_FLAGS") or ""
    toks = flags.split()
    for i, t in enumerate(toks):
        if t.startswith("--target="):
            return t.split("=", 1)[1]
        if t == "--target" and i + 1 < len(toks):
            return toks[i + 1]
    return None


def real_flags(build_dir, rel, compiler, repo, incs, std, drop=()):
    """Preprocessor arguments for a control that reads a real imported file.

    `drop` names defines to remove from whatever flag set is used. A
    two-direction control needs this: the recorded command already carries the
    component's own switch, so "without the flag" cannot mean "the recorded
    command as-is" - it means the recorded command with that one definition
    taken out, which is the edit that would actually break the build.

    The flags the build recorded for that translation unit are used whenever the
    file belongs to this configuration, because the flags - not the include paths
    this script guesses - are what decide which branch of an imported file is
    active. The distinction is not theoretical: a clang tree configured with
    `--target=x86_64-w64-mingw32` in CMAKE_C_FLAGS preprocesses libsodium's
    `private/common.h` differently from a bare clang invocation, which defaults
    to the MSVC target, defines `_MSC_VER`, and therefore turns that header's own
    `HAVE_*INTRIN_H` block on. Reconstructing the include path by hand would test
    a configuration the build never used, in one direction or the other.

    Returns (argv, how, recorded). `argv` includes -E; the caller appends
    the control's defines, the output path and the input file. `recorded` says
    whether these are the flags this configuration really used, which decides
    whether a clean active view is a fact about the build or only about a
    plausible reconstruction.
    """
    def strip(tokens):
        kept = []
        for t in tokens:
            if t.startswith("-D"):
                name = t[2:].split("=", 1)[0]
                if name in drop:
                    continue
            kept.append(t)
        return kept

    cmds = read_commands(build_dir) if build_dir else None
    if cmds:
        for e in cmds:
            src = e.get("file") or ""
            if not src or to_rel(src) != rel:
                continue
            argv = compile_argv(e)
            if not argv:
                continue
            cc = argv[0]
            if os.path.exists(cc) or os.path.exists(cc.replace("/", os.sep)):
                return strip(preprocess_flags(argv)), \
                    "the recorded compile command", True
    args = [compiler, "-E"]
    triple = cache_triple(build_dir)
    if triple:
        args.append("--target=" + triple)
    args.append(std)
    for i in incs:
        args += ["-I", os.path.join(repo, *i.split("/"))]
    return strip(args), ("flags reconstructed from the cache compiler, its "
                         "--target= triple and the component include dirs"
                         if triple else
                         "flags reconstructed from the cache compiler and the "
                         "component include dirs (no --target= in the cache)"), False


def selftest(build_dir, compiler=None, objdump=None):
    """Every rule needs a control that fails when it should and passes when it must."""
    bad = 0
    for line, must_fire in OBJ_TEXT_CONTROLS:
        fired = bool(ISA.match(line) or DISPATCH_SYMS.search(line))
        ok = fired == must_fire
        print(f"{'PASS' if ok else 'FAIL'} control: object layer "
              f"{'catches' if must_fire else 'ignores'} {line.strip()[:44]}")
        bad += 0 if ok else 1
    compiler = compiler or cache_compiler(build_dir) or shutil.which("cc") \
        or shutil.which("gcc")
    if not compiler:
        print("PORTABILITY_SELFTEST_INCONCLUSIVE: no attributable C compiler, "
              "the active-configuration controls were not run")
        return bad + 1
    objdump = objdump or shutil.which("objdump")
    if build_dir and gate_artifacts.fail_stale([build_dir], "PORTABILITY"):
        # The selftest is not a place to be lenient: a tree whose artifacts are
        # not reproducible cannot support the coverage control either.
        bad += 1
    if build_dir:
        stats, problems, reached = run_gate(build_dir, objdump)
        imported_seen = sum(1 for r in reached if r.startswith(IMPORTED))
        imported_built = 0 if stats is None else stats[5]
        if stats is None:
            print("FAIL control: the gate reports INCONCLUSIVE on a configured "
                  f"build tree: {problems[0][:120]}")
            bad += 1
        elif not stats[2]:
            print("FAIL control: the gate found no library object to inspect, so "
                  "any verdict here would be vacuous")
            bad += 1
        elif not imported_seen and imported_built:
            print("FAIL control: this configuration compiles "
                  f"{imported_built} imported source(s) but the gate reached none "
                  "of them, so it would have passed without seeing the code D-8 "
                  "binds")
            bad += 1
        elif not imported_seen:
            # A composition built only from CryptoLab's own components (the rng
            # and crc families are the ones that need no imported upstream) has
            # no imported translation unit to reach, so silence here is a fact
            # about the configuration, not a hole in the gate. The gate still
            # inspected the objects it has, which is what the checks above
            # certify, and the imported sources of the full tree are exercised
            # by every other configuration in the matrix.
            print(f"PASS control: coverage on a composition that compiles no "
                  f"imported source ({stats[0]} unit(s), "
                  f"{len(reached)} project file(s) reached, {stats[1]} barrier(s), "
                  f"{stats[2]} object(s)); D-8 binds no imported code here")
        else:
            print(f"PASS control: coverage on the configured tree "
                  f"({stats[0]} unit(s), {imported_seen} imported file(s) reached, "
                  f"{stats[1]} barrier(s), {stats[2]} object(s), "
                  f"{imported_built} imported unit(s) in the build records); "
                  f"{len(problems)} finding(s) reported by the gate itself")
    tmp = tempfile.mkdtemp(prefix="cryptolab-port-selftest-")
    try:
        def write(name):
            path = os.path.join(tmp, name)
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(SYNTH[name])
            return path

        for name, defines, expect_clean in CONTROLS:
            src = write(name)
            out = src + ".i"
            res = run([compiler] + defines + ["-E", src, "-o", out])
            if res.returncode != 0 or not os.path.isfile(out):
                print(f"FAIL control {name} {defines}: preprocess failed:"
                      f" {res.stderr.strip()[:160]}")
                bad += 1
                continue
            with open(out, encoding="utf-8", errors="replace") as f:
                rows, _seen = active_lines(f.read(), src, [tmp])
            found = []
            nbar = scan_active(rows, found)
            caught = bool(found)
            if name in COUNTED_BARRIERS:
                ok = not caught and nbar >= 1
            else:
                ok = caught != expect_clean
            tag = " ".join(defines) or "no defines"
            why = found[0][1] if found else (f"{nbar} barrier(s)" if nbar
                                             else "clean")
            print(f"{'PASS' if ok else 'FAIL'} control: {name} [{tag}] -> {why}"
                  f"{' (expected a violation)' if not ok else ''}"
                  f"{' (expected silence)' if not ok and expect_clean else ''}")
            bad += 0 if ok else 1
        # A backend that the build configuration disables has to be proven on the
        # real imported file, not only on a fixture: without this, deleting the
        # define from the component's CMake block would keep every synthetic
        # control green while the shipped object grew a host-ISA path.
        repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        for rel, incs, flag in REAL_BUILD_CONTROLS:
            src = os.path.join(repo, *rel.split("/"))
            if not os.path.isfile(src):
                print(f"NOTE control: {rel} is not in this tree, the "
                      f"{flag} direction was not exercised")
                continue
            args, how, _rec = real_flags(build_dir, rel, compiler, repo, incs,
                                         "-std=c11", drop=(flag,))
            for defines, expect_clean in (([], False), (["-D" + flag], True)):
                out = os.path.join(tmp, os.path.basename(rel) + ".i")
                res = run(args + defines + ["-o", out, src])
                if res.returncode != 0 or not os.path.isfile(out):
                    print(f"FAIL control: {rel} [{flag or 'no define'}] "
                          f"preprocess failed: {res.stderr.strip()[:160]}")
                    bad += 1
                    continue
                with open(out, encoding="utf-8", errors="replace") as f:
                    rows, _seen = active_lines(f.read(), src, [repo])
                found = []
                scan_active(rows, found)
                ok = bool(found) != expect_clean
                print(f"{'PASS' if ok else 'FAIL'} control: real source "
                      f"{rel} {'with' if defines else 'without'} -D{flag} "
                      f"({how}) -> "
                      f"{found[0][1] if found else 'clean'} (expected "
                      f"{'clean' if expect_clean else 'a violation'})")
                bad += 0 if ok else 1
        # The closure controls, on the real imported dispatchers. A missing
        # component file is a FAIL here, not a NOTE: unlike the AEGIS control,
        # this one asserts a property of the import set, so a tree that lost the
        # import has lost the property and must say so.
        for rel, incs, defines, missing in CLOSURE_CONTROLS:
            src = os.path.join(repo, *rel.split("/"))
            tag = " ".join("-D" + d for d in defines)
            if not os.path.isfile(src):
                print(f"FAIL control: closure source {rel} is absent, so the "
                      f"claim that {missing} was not imported cannot be checked")
                bad += 1
                continue
            args, how, recorded = real_flags(build_dir, rel, compiler, repo,
                                             incs, "-std=c17")
            out = os.path.join(tmp, "closure-" + os.path.basename(rel) + ".i")
            res = run(args + ["-o", out, src])
            if res.returncode != 0 or not os.path.isfile(out):
                # Only a configuration that really compiles this file can be
                # blamed for not being able to preprocess it. Where the file is
                # not part of the build, the flag set is a reconstruction, so the
                # direction is reported rather than counted; the clean-view and
                # missing-header checks below still run against it.
                level = "FAIL" if recorded else "NOTE"
                print(f"{level} control: closure {os.path.basename(rel)} "
                      f"without {tag} does not preprocess under {how} "
                      f"(this configuration does not compile the file, so the "
                      f"flag set is not the build's): "
                      f"{res.stderr.strip()[:150]}")
                bad += 1 if recorded else 0
            else:
                with open(out, encoding="utf-8", errors="replace") as f:
                    rows, _seen = active_lines(f.read(), src, [repo])
                found = []
                scan_active(rows, found)
                ok = not found
                print(f"{'PASS' if ok else 'FAIL'} control: closure "
                      f"{os.path.basename(rel)} without {tag} ({how}) -> "
                      f"{found[0][1] if found else 'clean active view'} "
                      f"(expected clean)")
                bad += 0 if ok else 1
            out2 = out + ".host"
            res = run(args + ["-D" + d for d in defines] + ["-o", out2, src])
            err = (res.stderr or "").replace("\\", "/")
            ok = res.returncode != 0 and missing in err
            print(f"{'PASS' if ok else 'FAIL'} control: closure "
                  f"{os.path.basename(rel)} with {tag} -> "
                  + (f"preprocess stops on the unimported {missing}" if ok else
                     f"NO missing-header error for {missing}; the vector branch "
                     f"is reachable ({err.strip()[:120] or 'preprocess succeeded'})"))
            bad += 0 if ok else 1
        # The closure counter needs both directions too: absent must stay a
        # NOTE, present must stop being one. A control that only proves the
        # passing side would let the whole check be satisfied by a regex that
        # matches nothing.
        missing = [("src/foundation/upstream/libsodium/x/d.c",
                    "dolbeau/x_dolbeau-avx2.h", False)]
        appeared = [("src/foundation/upstream/libsodium/x/d.c",
                    "sse2/x_sse2.h", True)]
        covered = [(REAL_BUILD_CONTROLS[0][0], "aes-neon.h", True)]
        out_p = []
        n_abs, n_pre = closure_report(missing, out_p)
        ok_abs = n_abs == 1 and n_pre == 0 and not out_p
        closure_report(appeared, out_p)
        ok_pre = any("CLOSURE BASIS CHANGED" in p for p in out_p)
        out_q = []
        closure_report(covered, out_q)
        ok_cov = not out_q
        for ok, text in ((ok_abs, "an unimported header stays a NOTE"),
                         (ok_pre, "a header that appeared is a finding"),
                         (ok_cov, "a source with a real-build control is "
                                  "not double-reported")):
            print(f"{'PASS' if ok else 'FAIL'} control: closure counter - {text}")
            bad += 0 if ok else 1
        # The accounting above is proven with hand-made claims; the scanner that
        # produces them from files needs its own pair, or a regex that matched
        # nothing would leave the whole closure check quietly vacuous.
        scan = os.path.join(tmp, "closure-scan")
        unit = os.path.join(scan, "src", "foundation", "upstream", "fka")
        os.makedirs(os.path.join(unit, "sse2"))
        with open(os.path.join(unit, "sse2", "here.h"), "w",
                  encoding="utf-8", newline="\n") as f:
            f.write("static int cf_here(void) { return 1; }\n")
        disp = os.path.join(unit, "disp.c")
        with open(disp, "w", encoding="utf-8", newline="\n") as f:
            f.write('#ifdef HAVE_SSE2\n#include "sse2/here.h"\n'
                    '#include "sse2/gone.h"\n#endif\n'
                    "static int cf_plain(void) { return 2; }\n")
        sentry = [{"file": disp.replace(os.sep, "/"),
                   "directory": scan.replace(os.sep, "/"),
                   "command": compiler.replace(os.sep, "/") + " -c "
                              + disp.replace(os.sep, "/")}]
        sclaims = closure_claims(sentry, roots=[scan])
        shead = [c for c in sclaims if c[1].endswith("here.h")]
        sgone = [c for c in sclaims if c[1].endswith("gone.h")]
        sprob = []
        closure_report(sclaims, sprob)
        ok = (len(sclaims) == 2 and shead and shead[0][2]
              and sgone and not sgone[0][2]
              and sum(1 for p in sprob if "CLOSURE BASIS CHANGED" in p) == 1)
        print(f"{'PASS' if ok else 'FAIL'} control: closure scanner reads "
              f"includes from the source text and resolves them against the "
              f"command's search path ({len(sclaims)} claim(s), "
              f"{len(sprob)} finding(s))")
        bad += 0 if ok else 1
        # An object the build produced but no recorded compile command explains
        # must be a failure: that is the shape a build change would use to slip a
        # source past the gate. FOUNDATION_MANIFEST.json has no field that can
        # waive it, and neither can an empty or partial compile_commands.json.
        fake = os.path.join(tmp, "fakebuild")
        fake_dir = os.path.join(fake, "CMakeFiles", "crypto_sneaky.dir",
                                "src", "kernels", "evil")
        os.makedirs(fake_dir)
        own_src = write("clean.c").replace(os.sep, "/")
        entry = {"directory": tmp.replace(os.sep, "/"),
                 "command": compiler.replace(os.sep, "/") + " -c -O2 " + own_src,
                 "file": own_src}
        with open(os.path.join(fake, "compile_commands.json"), "w",
                  encoding="utf-8") as f:
            json.dump([entry], f)
        staged_obj = os.path.join(fake_dir, "clean.c.obj")
        hidden = run([compiler, "-c", own_src, "-o", staged_obj])
        _st, fake_problems, _r = run_gate(fake, objdump)
        ok = (hidden.returncode == 0 and bool(fake_problems)
              and any("UNATTRIBUTABLE" in p for p in fake_problems))
        print(f"{'PASS' if ok else 'FAIL'} control: an object with no recorded "
              f"compile command reports "
              f"{'UNATTRIBUTABLE' if ok else fake_problems[:1]}")
        bad += 0 if ok else 1
        # The composition discriminator of the coverage control above: a tree
        # that records no imported unit must read as "D-8 binds nothing here",
        # and one identical tree whose only difference is that its source sits
        # under an imported root must read as imported coverage being due. Both
        # halves are needed, or the exemption becomes a switch someone can flip
        # by moving a file.
        own_only = _st
        imp_build = os.path.join(tmp, "importedbuild")
        imp_src_dir = os.path.join(imp_build, "src", "kernels", "synthetic")
        os.makedirs(imp_src_dir)
        imp_src = os.path.join(imp_src_dir, "up.c").replace(os.sep, "/")
        with open(imp_src, "w", encoding="utf-8", newline="\n") as f:
            f.write("int cf_synth(int x) { return x + 1; }\n")
        with open(os.path.join(imp_build, "compile_commands.json"), "w",
                  encoding="utf-8") as f:
            json.dump([{"directory": imp_build.replace(os.sep, "/"),
                        "command": compiler.replace(os.sep, "/") + " -c -O2 " + imp_src,
                        "file": imp_src}], f)
        _ist, _ip, _ir = run_gate(imp_build, objdump)
        ok = (own_only is not None and own_only[5] == 0
              and _ist is not None and _ist[5] >= 1)
        print(f"{'PASS' if ok else 'FAIL'} control: imported coverage is due only "
              f"when the build records an imported unit (own-only tree: "
              f"{'-' if own_only is None else own_only[5]}, imported-path tree: "
              f"{'-' if _ist is None else _ist[5]})")
        bad += 0 if ok else 1
        # The kernel-ASM allowance (the D-5/D-8 refinement) is a permission, so it
        # needs the strongest pair of controls in this file: the pinned region must
        # stay permitted, and every route that could widen the permission must be
        # caught. A blanket waiver cannot be built this way because the entry is
        # keyed by file digest, the permission by region digest, and the shape rule
        # rejects a region no matter how it was pinned.
        allow, allow_err = load_allowance()
        if allow is None:
            print(f"FAIL control: the shipped kernel allowance is unusable, so the "
                  f"policy it carries cannot be exercised: {allow_err}")
            bad += 1
        else:
            rel0 = sorted(allow["files"])[0]
            ent0 = allow["files"][rel0]
            reg0 = ent0["regions"][0]
            tpl0 = reg0["template"]
            d0 = digest(tpl0)

            def kprobe(label, want, **kw):
                nonlocal bad
                d = {rel0: {"sha256": ent0["sha256"], "regions": [
                    {"digest": d0, "count": kw.get("count", 1)}]}}
                for r in kw.get("regions", ()):
                    d[rel0]["regions"].append(r)
                allow2 = {"files": d}
                if kw.get("drop_entry"):
                    del d[rel0]
                if kw.get("wrong_sha"):
                    d[rel0]["sha256"] = "0" * 64
                probs = []
                got = kernel_policy(kw.get("rel", rel0),
                                    kw.get("sites", [(rel0, 1, tpl0)]),
                                    allow2, probs)
                hit = [p for p in probs if want and want in p]
                ok = bool(hit) if want else (got == kw.get("permitted", 1)
                                             and not probs)
                print(f"{'PASS' if ok else 'FAIL'} control: kernel policy - "
                      f"{label} -> {probs[0][:78] if probs else f'permitted {got}'}")
                bad += 0 if ok else 1

            kprobe("a pinned scalar region stays permitted", "", permitted=1)
            kprobe("a region the allowance does not list is a finding",
                   "NOT PINNED", permitted=0,
                   sites=[(rel0, 1, "movq {0}(,%rdi,8), %rax")])
            kprobe("a kernel file with no entry is a finding",
                   "WITHOUT ALLOWANCE", permitted=0, drop_entry=True)
            kprobe("an edited kernel file revokes every region of that file",
                   "ALLOWANCE REVOKED", permitted=0, wrong_sha=True)
            kprobe("one pinned region used more often than pinned is a finding",
                   "REGION COUNT", permitted=2, count=1,
                   sites=[(rel0, 1, tpl0), (rel0, 9, tpl0)])
            simd = "movdqa %xmm0, %xmm1"
            kprobe("a SIMD region pinned by hand is still not scalar",
                   "NOT SCALAR", permitted=0, count=1,
                   regions=[{"digest": digest(simd), "count": 1}],
                   sites=[(rel0, 1, simd)])
            # The shape rule on its own, in both directions. The accepting side is
            # the pinned inventory itself: every mnemonic and template the
            # allowance really lists has to classify as scalar, or the pin and the
            # rule disagree and a future run of the gate would report regions the
            # owner permitted. The rejecting side is the spellings that must never
            # pass however ordinary they look, including a baseline-width packed op.
            pinned_mn = sorted({m for e in allow["files"].values()
                                for r in e["regions"] for m in r["mnemonics"]})
            missed = [m for m in pinned_mn if not SCALAR_MNEMONIC.match(m)]
            ok = not missed and bool(pinned_mn)
            print(f"{'PASS' if ok else 'FAIL'} control: shape rule accepts all "
                  f"{len(pinned_mn)} pinned kernel mnemonic(s)"
                  f"{'' if ok else ' -> rejects ' + ', '.join(missed[:6])}")
            bad += 0 if ok else 1
            for tpl in (ent0["regions"][0]["template"],
                        *[e["regions"][0]["template"] for e in
                          list(allow["files"].values())[1:4]]):
                _mn, why = region_shape(tpl)
                ok = why is None and bool(_mn)
                print(f"{'PASS' if ok else 'FAIL'} control: shape rule accepts "
                      f"pinned template {tpl[:38]!r}"
                      f"{'' if ok else ' -> ' + str(why)}")
                bad += 0 if ok else 1
            for tpl, scalar in (("movq {0}(,%rdi,8), %rax", True),
                                ("cmovb %r8w, %r9w", True),
                                ("movl $0x1234, %eax ; ret", True),
                                ("movdqa %xmm0, %xmm1", False),
                                ("vpaddd (%rax), %ymm2, %ymm1", False),
                                ("kmovq %rdx, %k1", False),
                                (".arch haswell\nmovq %rax, %rbx", False),
                                ("vpclmulqdq $0, %xmm1, %xmm2, %xmm0", False),
                                ("lock cmpxchg %eax, (%rbx)", False)):
                _mn, why = region_shape(tpl)
                ok = (why is None) == scalar
                print(f"{'PASS' if ok else 'FAIL'} control: shape rule "
                      f"{'accepts' if scalar else 'rejects'} {tpl[:38]!r}"
                      f"{'' if ok else ' -> ' + (why or 'accepted')}")
                bad += 0 if ok else 1
            # The pin must describe the tree it is committed with, and agree with
            # the integrity anchor, otherwise the permission rests on nothing: a
            # region list generated from a different kernel state would license
            # assembler this repository does not contain.
            stale = {}
            mismatched = []
            for rel, ent in allow["files"].items():
                path = os.path.join(REPO, rel.replace("/", os.sep))
                try:
                    with open(path, "rb") as f:
                        live = hashlib.sha256(f.read()).hexdigest()
                except OSError:
                    mismatched.append(rel + " (absent)")
                    continue
                if live != ent["sha256"]:
                    mismatched.append(rel)
                bad_r = [r["digest"] for r in ent["regions"]
                         if digest(r["template"]) != r["digest"]
                         or region_shape(r["template"])[1] is not None
                         or r["count"] < 1]
                if bad_r:
                    stale[rel] = bad_r
            drift = allow.get("baseline_commit") != KERNEL_BASELINE
            ok = not stale and not mismatched and not drift and \
                allow["totals"]["regions"] == sum(e["count"] for f_ in
                                                  allow["files"].values()
                                                  for e in f_["regions"]) and \
                allow["totals"]["files"] == len(allow["files"])
            print(f"{'PASS' if ok else 'FAIL'} control: the shipped allowance is "
                  f"self-consistent ({len(allow['files'])} file(s), "
                  f"{allow['totals']['regions']} pinned region(s), "
                  f"{len(mismatched)} digest mismatch(es), {len(stale)} unusable "
                  f"region list(s), baseline "
                  f"{'matches' if not drift else 'DIFFERS FROM'} the integrity anchor)")
            bad += 0 if ok else 1
            # A gate without the pin fails closed; it does not fall back to
            # permitting the regions it can no longer classify.
            keep = ALLOWANCE_FILE
            try:
                for name, payload in (("missing.json", None),
                                      ("empty.json", '{"files": {}}')):
                    path = os.path.join(tmp, name)
                    if payload is not None:
                        with open(path, "w", encoding="utf-8") as f:
                            f.write(payload)
                    globals()["ALLOWANCE_FILE"] = path
                    data, err = load_allowance()
                    ok = data is None and bool(err)
                    print(f"{'PASS' if ok else 'FAIL'} control: an allowance that "
                          f"is {name} -> "
                          f"{err if err else 'loaded, so the gate would be blind'}")
                    bad += 0 if ok else 1
            finally:
                globals()["ALLOWANCE_FILE"] = keep
        if not objdump:
            print("NOTE object-layer compile controls skipped: no objdump")
        else:
            for name, must_fire in OBJ_CONTROLS:
                src = write(name)
                obj = os.path.join(tmp, name[:-2] + ".obj")
                res = run([compiler, "-c", src, "-o", obj])
                if res.returncode != 0 or not os.path.isfile(obj):
                    print(f"FAIL control {name}: compile failed:"
                          f" {res.stderr.strip()[:160]}")
                    bad += 1
                    continue
                found = []
                object_problems([obj], objdump, found)
                caught = bool(found)
                ok = caught == must_fire
                print(f"{'PASS' if ok else 'FAIL'} control: object layer "
                      f"{'flags' if must_fire else 'ignores'} {name}"
                      f"{'' if ok else ' -> ' + found[0][3][:60] if found else ' -> silent'}")
                bad += 0 if ok else 1
        if bad:
            print(f"PORTABILITY_SELFTEST_FAIL={bad}")
        else:
            print("PORTABILITY_SELFTEST_OK")
        return bad
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    args = sys.argv[1:]
    objdump = None
    if "--objdump" in args:
        i = args.index("--objdump")
        objdump = args[i + 1]
        del args[i:i + 2]
    if "--selftest" in args:
        i = args.index("--selftest")
        rest = [a for a in args[i + 1:] if not a.startswith("--")]
        build_dir = os.path.abspath(rest[0]) if rest else None
        return 1 if selftest(build_dir, objdump=objdump) else 0
    if not args:
        print("usage: check_portability.py <build-dir> [--objdump <path>]"
              " | --selftest [<build-dir>]")
        return 2
    build_dir = os.path.abspath(args[0])
    if gate_artifacts.fail_stale([build_dir], "PORTABILITY"):
        return 1
    if objdump is None:
        objdump = shutil.which("objdump")
    stats, problems, reached = run_gate(build_dir, objdump)
    for p in problems:
        print("PORTABILITY_PROBLEM", p)
    if stats is None:
        print("PORTABILITY_INCONCLUSIVE")
        return 1
    print(f"checked {stats[0]} translation unit(s) in the active configuration "
          f"({len(reached)} project source file(s) reached, {stats[5]} of them "
          f"imported unit(s) compiled), {stats[1]} permitted "
          f"assembler barrier(s), {stats[3]} permitted kernel assembler "
          f"region(s) across {stats[4]} kernel file(s), {stats[2]} library "
          f"object(s), problems: "
          f"{len(problems)}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
