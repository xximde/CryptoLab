"""Static-link gate for the Foundation layer (owner decision D-9).

Linking everything into one archive makes three independent problems visible
that per-component builds hide, so this gate reads the defined global symbols of
every library object (own, kernel and imported upstream alike) and checks:

1. Conflicting definitions. The same strong global symbol defined by two
   different source files would break any link. Objects are de-duplicated by
   source path first, because the same source is legitimately compiled once per
   library target (static and shared).
2. Cross-upstream collisions and namespace discipline (D-7). A defined global
   must either carry a CryptoLab prefix (crypto_, cf_) or match a namespace
   recorded in static_link_baseline.json together with the component it comes
   from and the reason it is allowed. Upstream code that keeps its own prefixes
   is recorded, not renamed; the PQ kernels' pre-existing unprefixed symbols are
   baselined rather than mass-renamed. An upstream that offers no namespacing
   mechanism of its own is instead renamed by compile definitions (D-7 step b),
   so it needs no entry here; see
   src/foundation/wrappers/argon2/cf_argon2_namespace.h. A baseline pattern that
   matches nothing is a failure, so the file cannot be used to hide symbols that
   vanished. An entry may scope itself to a component that is only present in
   some configurations with "when_built": "<source path fragment>"; the staleness
   check then applies only when that directory is in the object set, which is
   what keeps this one baseline usable with CRYPTO_FOUNDATION both on and off.
3. Nothing unaccounted for: an empty object set or an unparseable object is a
   hard FAIL, exactly as in the other property checkers.
4. Test-only oracles stay in the test tree (owner decision D-3, RD-1). Every
   ``tests/oracle/*/ORACLE_MANIFEST.json`` names the public symbols of its
   upstream, and none of them may be defined by a library object. Those names
   start with ``crypto_``, so rule 2 alone would wave them through: the prefix
   that identifies CryptoLab's own surface is exactly what makes an imported
   oracle invisible to it. This rule is the only thing that separates the two.

Attribution is path-first and identical to check_noalloc.py / check_globals.py:
the build layout mirrors the source tree under <target>.dir.

Usage: check_static_link.py <build-object-root> [baseline.json]
       check_static_link.py --selftest
"""
import glob
import json
import os
import re
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import gate_artifacts  # noqa: E402
DEFAULT_BASELINE = os.path.join(HERE, "static_link_baseline.json")
IMG_SYM_CLASS_EXTERNAL = 2
SHT_SYMTAB = 2
STB_GLOBAL = 1
STB_WEAK = 2
STT_SECTION = 3
STT_FILE = 4
SHN_UNDEF = 0
SHN_COMMON = 0xFFF2
NON_LIBRARY_TARGETS = ("cmTC_", "CompilerId")
UPSTREAM_ROOTS = ("src/kernels/", "src/foundation/upstream/")
OWN_KERNEL_GLUE = ("adapter-nip.c",)
ALLOWED_PREFIXES = ("crypto_", "cf_")


def classify_object(target_dir, obj_path):
    """own / kernel / harness, exactly as in check_noalloc.py: the source path
    is what the contract binds, so attribution stays path-first."""
    rel = os.path.relpath(obj_path, target_dir).replace(os.sep, "/")
    stem = os.path.splitext(rel)[0]
    if rel.startswith(UPSTREAM_ROOTS) and not stem.endswith(OWN_KERNEL_GLUE):
        return "kernel"
    base = os.path.basename(target_dir)
    target = base[:-4] if base.endswith(".dir") else base
    if rel.startswith("tests/") or target.startswith("test_"):
        return "harness"
    return "own"


def library_object_files(root):
    """(path, class) for every object built below the given root, skipping
    CMake's housekeeping binaries and the harness (whose symbols never enter a
    library link)."""
    out = []
    for dirpath, _dirs, _files in os.walk(root):
        base = os.path.basename(dirpath)
        target = base[:-4] if base.endswith(".dir") else base
        if not base.endswith(".dir") or target.startswith(NON_LIBRARY_TARGETS):
            continue
        for sub, _subdirs, subfiles in os.walk(dirpath):
            for f in subfiles:
                if not f.endswith((".o", ".obj")):
                    continue
                p = os.path.join(sub, f)
                cls = classify_object(dirpath, p)
                if cls != "harness":
                    out.append((p, cls))
    return sorted(set(out))


def coff_defined_symbols(data):
    """[(name, strong)] for externally defined symbols in a COFF object.
    Returns None for unrecognized or truncated data."""
    if len(data) < 20 or data[:2] not in (b"\x4c\x01", b"\x64\x86"):
        return None
    (machine, n_sections, _ts, sym_ptr, n_syms, _opt, _chars) = struct.unpack(
        "<HHIIIHH", data[:20])
    if sym_ptr == 0 or n_syms == 0:
        return None
    str_start = sym_ptr + n_syms * 18
    if str_start + 4 > len(data):
        return None
    (str_size,) = struct.unpack("<I", data[str_start:str_start + 4])
    if str_start + str_size > len(data):
        return None
    strtab = data[str_start:str_start + str_size]
    hits = []
    i = 0
    while i < n_syms:
        off = sym_ptr + i * 18
        if off + 18 > len(data):
            return None
        name_raw = data[off:off + 8]
        if name_raw[:4] == b"\x00\x00\x00\x00":
            (stroff,) = struct.unpack("<I", name_raw[4:8])
            end = strtab.find(b"\x00", stroff)
            name = strtab[stroff:end].decode("ascii", "replace")
        else:
            name = name_raw.rstrip(b"\x00").decode("ascii", "replace")
        (value, sec, _typ, cls, aux) = struct.unpack(
            "<IhHBB", data[off + 8:off + 18])
        # sec > 0: defined in a section of this object (not UNDEF/-ABS/-DEBUG).
        if (sec > 0 and sec <= n_sections and cls == IMG_SYM_CLASS_EXTERNAL
                and name and not name.startswith(".")):
            hits.append((name, True))
        elif (sec == 0 and value != 0 and cls == IMG_SYM_CLASS_EXTERNAL
                and name and not name.startswith(".")):
            # COMMON definition (tentative definition). Legal to link, but it
            # is still a definition, so it participates in the duplicate check
            # as a weak symbol.
            hits.append((name, False))
        i += aux + 1
    return hits


def elf_defined_symbols(data):
    """[(name, strong)] for defined globals in an ELF object; None if
    unrecognized or truncated."""
    if data[:4] != b"\x7fELF":
        return None
    is64 = data[4] == 2
    little = data[5] == 1
    end = "<" if little else ">"
    if is64:
        e_shoff = struct.unpack_from(end + "Q", data, 0x28)[0]
        e_shentsize = struct.unpack_from(end + "H", data, 0x3A)[0]
        e_shnum = struct.unpack_from(end + "H", data, 0x3C)[0]
        e_shstrndx = struct.unpack_from(end + "H", data, 0x3E)[0]
    else:
        e_shoff = struct.unpack_from(end + "I", data, 0x20)[0]
        e_shentsize = struct.unpack_from(end + "H", data, 0x2E)[0]
        e_shnum = struct.unpack_from(end + "H", data, 0x30)[0]
        e_shstrndx = struct.unpack_from(end + "H", data, 0x32)[0]
    if e_shoff + e_shnum * e_shentsize > len(data):
        return None

    def shdr(i):
        off = e_shoff + i * e_shentsize
        if is64:
            return struct.unpack_from(end + "IIQQQQIIQQ", data, off)
        return struct.unpack_from(end + "IIIIIIIIII", data, off)

    def name_at(base, size, idx):
        """NUL-terminated name at idx inside the string table [base, base+size)."""
        if idx >= size or base + idx > len(data):
            return ""
        raw = data[base + idx:min(base + size, len(data))]
        n = raw.find(b"\x00")
        return raw[:n if n >= 0 else len(raw)].decode("ascii", "replace")

    hits = []
    for i in range(e_shnum):
        (sh_name, sh_type, _f, _a, sh_off, sh_size, sh_link, _info, _align,
         sh_entsize) = shdr(i)
        if sh_type != SHT_SYMTAB or not sh_entsize:
            continue
        if sh_link >= e_shnum:
            return None
        str_off, str_size = shdr(sh_link)[4], shdr(sh_link)[5]
        for j in range(sh_size // sh_entsize):
            off = sh_off + j * sh_entsize
            if is64:
                if off + 24 > len(data):
                    return None
                (st_name, st_info, _o, st_shndx, _v, _s) = \
                    struct.unpack_from(end + "IBBHQQ", data, off)
            else:
                if off + 16 > len(data):
                    return None
                (st_name, _v, _s, st_info, _o, st_shndx) = \
                    struct.unpack_from(end + "IIIBBH", data, off)
            bind, typ = st_info >> 4, st_info & 0xf
            if typ in (STT_SECTION, STT_FILE) or bind not in (STB_GLOBAL,
                                                             STB_WEAK):
                continue
            if st_shndx == SHN_UNDEF:
                continue
            nm = name_at(str_off, str_size, st_name)
            if not nm:
                continue
            # SHN_COMMON is a tentative definition: a definition, but weak for
            # duplicate-detection purposes.
            hits.append((nm, st_shndx != SHN_COMMON and bind == STB_GLOBAL))
    return hits


def object_symbols(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:2] in (b"\x4c\x01", b"\x64\x86"):
        return coff_defined_symbols(data), "coff"
    if data[:4] == b"\x7fELF":
        return elf_defined_symbols(data), "elf"
    return None, "unknown"


def source_of(obj_path):
    """Source-tree identity of a compiled object: everything below the
    ``<target>.dir`` level. The same source compiled once per library target
    (static and shared) must collapse to one key; two different sources must
    not."""
    parts = obj_path.replace(os.sep, "/").split("/")
    for i, p in enumerate(parts):
        if p.endswith(".dir"):
            return "/".join(parts[i + 1:])
    return parts[-1]


def oracle_symbols(repo_root=None):
    """{symbol: manifest path} for every test-only oracle import in the tree.

    The names come from the manifest the import pinned, so a new oracle is a
    data change rather than a new rule here; a manifest that declares itself
    something other than test-only contributes nothing, because then its
    symbols are expected to be part of the shipped surface."""
    out = {}
    root = repo_root or REPO
    pattern = os.path.join(root, "tests", "oracle", "*", "ORACLE_MANIFEST.json")
    for path in sorted(glob.glob(pattern)):
        with open(path, encoding="utf-8") as f:
            manifest = json.load(f)
        if manifest.get("scope") != "test-only":
            continue
        rel = os.path.relpath(path, root).replace(os.sep, "/")
        for sym in manifest.get("usage_constraints", {}).get("symbols", []):
            out.setdefault(sym, rel)
    return out


def check_oracle(defs, symbols):
    """defs: {symbol: {source: strong}} for the library objects only. Every
    oracle symbol found there is a violation, whichever class the object was
    attributed to."""
    problems = []
    for sym in sorted(symbols):
        srcs = defs.get(sym)
        if srcs:
            problems.append("ORACLE-SYMBOL %s defined by %s (test-only per %s)"
                            % (sym, ", ".join(sorted(srcs)), symbols[sym]))
    return problems


def check(defs, patterns):
    """defs: {symbol: {source: strong}}. Return (problems, notes, counts)."""
    problems = []
    notes = []
    outside = {}
    for sym in sorted(defs):
        sources = defs[sym]
        strong = [s for s, st in sources.items() if st]
        if len(strong) > 1:
            problems.append("CONFLICT %s defined by %s"
                            % (sym, ", ".join(sorted(strong))))
        elif len(sources) > 1:
            notes.append("weak/strong overlap %s in %s"
                         % (sym, ", ".join(sorted(sources))))
        if sym.startswith(ALLOWED_PREFIXES):
            continue
        outside[sym] = sources
    matched = set()
    built = "\n".join(sorted({src for hits in defs.values() for src in hits}))
    for entry in patterns:
        rx = re.compile(entry["pattern"])
        hits = {s for s in outside if rx.match(s)}
        scope = entry.get("when_built")
        if scope and scope not in built:
            # Conditionally compiled component (Foundation off): it contributes
            # no symbols here, so its allowance is not stale in this
            # configuration. The entry is still enforced in every build whose
            # object set contains that directory, and an out-of-scope symbol is
            # reported UNPATRIOTED, so skipping cannot hide anything.
            notes.append("baseline pattern %r scoped to %s: component absent"
                         % (entry["pattern"], scope))
            continue
        if not hits:
            problems.append("STALE BASELINE pattern %r (component %s) matches "
                            "no symbol" % (entry["pattern"],
                                           entry.get("component", "?")))
        matched |= hits
    for sym in sorted(set(outside) - matched):
        problems.append("UNPATRIOTED %s (%s)"
                        % (sym, ", ".join(sorted(outside[sym]))))
    return problems, notes, outside


def selftest_elf_parser():
    """The ELF branch cannot be exercised on this host's object sets (Windows
    build only), so it is checked against a hand-built ELF64 relocatable
    object: a silent zero-symbol read here would disable the gate on Linux.
    Returns True when the expected symbols are found."""
    names = b"\0cf_foo\0bar\0.text\0.symtab\0.strtab\0"
    syms = (struct.pack("<IBBHQQ", 0, 0, 0, 0, 0, 0)                       # 0
            + struct.pack("<IBBHQQ", 1, 0x11, 0, 1, 0, 0)                  # cf_foo GLOBAL .text
            + struct.pack("<IBBHQQ", 8, 0x10, 0, 0, 0, 0)                  # bar UNDEF
            + struct.pack("<IBBHQQ", 12, 0x03, 0, 65535, 0, 0))            # .text SECTION
    hdrsz = 64
    shsz = 64
    off_text = hdrsz
    off_symtab = off_text + 4
    off_strtab = off_symtab + len(syms)
    off_shstrtab = off_strtab + len(names)
    off_sh = off_shstrtab + len(names)
    assert off_sh % 8 == 0, "section table must be aligned in this fixture"

    def sh(name, stype, flags, addr, off, size, link, info, align, entsize):
        return struct.pack("<IIQQQQIIQQ", name, stype, flags, addr, off, size,
                           link, info, align, entsize)

    sections = (sh(0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
                + sh(29, 1, 6, 0, off_text, 4, 0, 0, 1, 0)          # .text
                + sh(35, 2, 0, 0, off_symtab, len(syms), 4, 2, 8, 24)  # .symtab -> .strtab
                + sh(43, 3, 0, 0, off_strtab, len(names), 0, 0, 1, 0)  # .strtab
                + sh(51, 3, 0, 0, off_shstrtab, len(names), 0, 0, 1, 0))  # .shstrtab
    hdr = (b"\x7fELF\x02\x01\x01\x00" + b"\0" * 8
           + struct.pack("<HHIQQQIHHHHHH", 1, 62, 1, 0, 0, off_sh, 0, hdrsz,
                         0, 0, shsz, 5, 4))
    data = (hdr + b"\xcc" * 4 + syms + names + names + sections)
    got = elf_defined_symbols(data)
    return got == [("cf_foo", True)]


def selftest():
    """Synthetic definition sets: each defect must be caught."""
    patterns = [{"pattern": "^Hacl_", "component": "hacl"},
                {"pattern": "^poly_", "component": "sntrup1277"}]
    cases = []
    cases.append(("ELF object reader", selftest_elf_parser()))
    d = {"cf_scrub": {"a.c": True}, "Hacl_sha256": {"b.c": True},
         "poly_R": {"src/kernels/sntrup1277/poly.c": True}}
    cases.append(("clean set passes", not check(d, patterns)[0]))
    d2 = dict(d, poly_R_={"c.c": True, "d.c": True})
    cases.append(("conflicting definitions caught",
                  any("CONFLICT" in p for p in check(d2, patterns)[0])))
    d3 = dict(d, sneakymalloc={"e.c": True})
    cases.append(("unprefixed symbol caught",
                  any("UNPATRIOTED" in p for p in check(d3, patterns)[0])))
    stale = patterns + [{"pattern": "^gone_", "component": "removed"}]
    cases.append(("stale baseline caught",
                  any("STALE" in p for p in check(d, stale)[0])))
    scoped = patterns + [{"pattern": "^gone_", "component": "optional",
                          "when_built": "src/foundation/upstream/bearssl/"}]
    cases.append(("absent component: scoped allowance not stale",
                  not any("STALE" in p for p in check(d, scoped)[0])))
    d7 = dict(d, br_x={"src/foundation/upstream/bearssl/gcm.c.obj [kernel]":
                        True})
    cases.append(("present component: scoped stale still caught",
                  any("STALE" in p for p in check(d7, scoped)[0])))
    d5 = dict(d, cf_weak={"f.c": False, "g.c": True})
    cases.append(("weak+strong tolerated", not check(d5, patterns)[0]))
    # Rule 4 (RD-1 / D-3). An oracle symbol starts with the permitted crypto_
    # prefix, so rule 2 alone tolerates it; the oracle rule is what makes the
    # manifest's symbol list load-bearing in both directions.
    oracle = {"crypto_blake2b": "tests/oracle/monocypher/ORACLE_MANIFEST.json",
              "crypto_argon2": "tests/oracle/monocypher/ORACLE_MANIFEST.json"}
    d6 = dict(d, crypto_blake2b={"monocypher.c [own]": True})
    cases.append(("prefix rule tolerates an oracle symbol",
                  not check(d6, patterns)[0]))
    cases.append(("oracle symbol in a library object caught",
                  any("ORACLE-SYMBOL" in p for p in check_oracle(d6, oracle))))
    cases.append(("oracle symbol absent passes", not check_oracle(d, oracle)))
    cases.append(("imported oracle manifest is parseable and not empty",
                  len(oracle_symbols()) > 0))
    bad = sum(0 if ok else 1 for _, ok in cases)
    for name, ok in cases:
        print(f"{'PASS' if ok else 'FAIL'} control: {name}")
    return 1 if bad else 0


def main():
    args = sys.argv[1:]
    if "--selftest" in args:
        return selftest()
    if not args:
        print("usage: check_static_link.py <build-object-root> [baseline.json]")
        return 2
    root = os.path.abspath(args[0])
    if gate_artifacts.fail_stale(args[:1], "CHECK_STATIC_LINK"):
        return 1
    bpath = args[1] if len(args) > 1 else DEFAULT_BASELINE
    objects = library_object_files(root)
    if not objects:
        print("CHECK_STATIC_LINK_FAIL no library objects found under", root)
        return 1
    baseline = {}
    if os.path.isfile(bpath):
        with open(bpath, encoding="utf-8") as f:
            baseline = json.load(f)
    patterns = baseline.get("namespaces", [])
    fmts = {"coff": 0, "elf": 0, "unknown": 0}
    defs = {}
    problems = []
    notes = []
    for path, cls in objects:
        syms, fmt = object_symbols(path)
        fmts[fmt] = fmts.get(fmt, 0) + 1
        if syms is None:
            problems.append("UNPARSEABLE object %s (%s)" % (path, fmt))
            continue
        src = "%s [%s]" % (source_of(path), cls)
        for name, strong in syms:
            defs.setdefault(name, {})[src] = strong
    if fmts.get("unknown"):
        problems.append("unknown object format in %d objects" % fmts["unknown"])
    if not defs:
        problems.append("no defined global symbols parsed: the object reader is "
                        "broken or the set is wrong (an empty result is never "
                        "a pass)")
    p, n, outside = check(defs, patterns)
    problems += p
    notes += n
    osyms = oracle_symbols()
    if not osyms:
        notes.append("no test-only ORACLE_MANIFEST.json below tests/oracle/: "
                     "rule 4 had nothing to match")
    else:
        problems += check_oracle(defs, osyms)
    for msg in problems:
        print("FAIL", msg)
    for msg in notes:
        print("NOTE", msg)
    print("checked %d objects (%s), %d defined globals, %d outside the "
          "CryptoLab prefixes, %d oracle symbols excluded, problems: %d"
          % (len(objects), ", ".join(f"{k} {v}" for k, v in sorted(fmts.items())),
             len(defs), len(outside), len(osyms), len(problems)))
    if problems:
        print("CHECK_STATIC_LINK_FAIL")
        return 1
    print("CHECK_STATIC_LINK_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
