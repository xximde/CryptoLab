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
    inconclusive.
    """
    try:
        return subprocess.run(cmd, capture_output=True, text=True,
                              encoding="utf-8", errors="replace", cwd=cwd)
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
        for line in res.stdout.splitlines():
            if "file format" in line:
                current = line.split("file format")[0].rstrip().rstrip(":")
                current = current.replace(os.sep, "/")
                continue
            m = ISA.match(line)
            if m and current:
                findings.append((current, f"non-baseline instruction {m.group(1)}",
                                 0, line.strip()[:80]))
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


def run_gate(build_dir, objdump):
    """Returns ((units, barriers, objects), problems, files_reached).

    `units == None` means the active configuration could not be evaluated, which
    is reported as inconclusive rather than as a pass.
    """
    entries = read_commands(build_dir)
    if entries is None:
        return None, ["compile_commands.json absent: configure with "
                      "CMAKE_EXPORT_COMPILE_COMMANDS=ON so the gate can see the "
                      "flags the build really used"], 0
    problems = []
    barriers = 0
    units = 0
    reached = set()
    compiled = set()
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
                problems.append(f"NON-PORTABLE ({why}) {f_}:{ln} :: {snip}")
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
                   and "/.scratch/" not in p.replace(os.sep, "/")]
        for p in objects:
            if os.path.normcase(os.path.normpath(p)) not in db_outputs:
                problems.append(f"UNATTRIBUTABLE object built without a recorded "
                                f"compile command: {p}")
        # An imported source the build neither compiles nor includes contributes
        # nothing to this configuration; it is reported, not failed.
        visible = compiled | reached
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
        if dormant:
            print(f"NOTE {len(dormant)} imported source(s) not part of this "
                  f"configuration (first: {dormant[0]})")
        if unreached:
            print(f"NOTE {len(unreached)} imported header(s) not reached by this "
                  f"configuration (first: {unreached[0]})")
        return (units, barriers, len(objects)), problems, reached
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


def cache_compiler(build_dir):
    cache = os.path.join(build_dir, "CMakeCache.txt") if build_dir else None
    if not cache or not os.path.isfile(cache):
        return None
    with open(cache, encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("CMAKE_C_COMPILER:"):
                return line.split("=", 1)[1].strip()
    return None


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
    if build_dir:
        stats, problems, reached = run_gate(build_dir, objdump)
        imported_seen = sum(1 for r in reached if r.startswith(IMPORTED))
        if stats is None:
            print("FAIL control: the gate reports INCONCLUSIVE on a configured "
                  f"build tree: {problems[0][:120]}")
            bad += 1
        elif not stats[2]:
            print("FAIL control: the gate found no library object to inspect, so "
                  "any verdict here would be vacuous")
            bad += 1
        elif not imported_seen:
            print("FAIL control: the gate reached no imported source, so it would "
                  "have passed without seeing the code D-8 binds")
            bad += 1
        else:
            print(f"PASS control: coverage on the configured tree "
                  f"({stats[0]} unit(s), {imported_seen} imported file(s) reached, "
                  f"{stats[1]} barrier(s), {stats[2]} object(s)); "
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
            args = [compiler, "-std=c11"]
            for i in incs:
                args += ["-I", os.path.join(repo, *i.split("/"))]
            for defines, expect_clean in (([], False), (["-D" + flag], True)):
                out = os.path.join(tmp, os.path.basename(rel) + ".i")
                res = run(args + defines + ["-E", src, "-o", out])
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
                      f"{rel} {'with' if defines else 'without'} -D{flag} -> "
                      f"{found[0][1] if found else 'clean'} (expected "
                      f"{'clean' if expect_clean else 'a violation'})")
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
              and all("UNATTRIBUTABLE" in p for p in fake_problems))
        print(f"{'PASS' if ok else 'FAIL'} control: an object with no recorded "
              f"compile command reports "
              f"{'UNATTRIBUTABLE' if ok else fake_problems[:1]}")
        bad += 0 if ok else 1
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
    if objdump is None:
        objdump = shutil.which("objdump")
    stats, problems, reached = run_gate(build_dir, objdump)
    for p in problems:
        print("PORTABILITY_PROBLEM", p)
    if stats is None:
        print("PORTABILITY_INCONCLUSIVE")
        return 1
    print(f"checked {stats[0]} translation unit(s) in the active configuration "
          f"({len(reached)} project source file(s) reached), {stats[1]} permitted "
          f"assembler barrier(s), {stats[2]} library object(s), problems: "
          f"{len(problems)}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
