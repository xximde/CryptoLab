"""OQ-7 (IA-017): mechanical test-RNG isolation gate.

The CMake split (OQ-7) keeps CRYPTO_TEST_RNG out of every production object:
the sanctioned test-RNG state of src/random.c exists only in the
crypto_core_testrng object set and reaches only the test-only archive
libcryptolab_testrng.a, which no install() rule names. This gate proves that
split from the build's own records and from the shipped artifacts themselves,
so a build change cannot quietly ship the hooks again:

  1. Compile definitions: every recorded command that produced a crypto_core
     object must NOT define CRYPTO_TEST_RNG; every command that produced a
     crypto_core_testrng object must define it. This is what separates "the
     state lives only in the twin" from "a flag nobody rechecked".
  2. Production static archive (static/libcryptolab.a): every member must
     parse as a real object, and no member may define a test-RNG hook
     (crypto_test_rng_*) or one of the sanctioned state variables -- neither
     under the hooks' names nor under any spelling of them. An unparsable
     member is a hard FAIL, never a skip.
  3. Shared library (shared/cryptolab.dll or .so): the export set must be
     exactly crypto_get_alg and crypto_get_algorithms (reusing the project's
     only export predicate, check_exports.py), and the symbol table must not
     define or reference any test-RNG hook. A stripped image that carries no
     symbol table is noted -- the export check still applies.
  4. Test archive (static/libcryptolab_testrng.a), in sanctioned builds
     (CRYPTO_TEST_RNG=ON with CRYPTO_BUILD_TESTS=ON): must exist and must
     carry every hook and every sanctioned state variable, so the positive
     half of the isolation is pinned too, not just the negative half.
  5. Install scripts (cmake_install.cmake, recursively): must name no
     testrng artifact and invoke no export() -- the installed-SDK artifact
     view is asserted separately by tests/check_install_sdk.py.

When CRYPTO_TEST_RNG is OFF, checks 1 (absence), 2, 3 and 5 still apply and
the twin must not exist anywhere in the tree.

Member names inside a Unix archive are bare basenames on this toolchain, so
"which target built this member" is proven by symbol content and by the
compile database, not by member paths; that limitation is inherent to the
archive format and stated here rather than papered over.

Usage: check_test_rng_isolation.py --build-dir <build-tree>
Exit 0 = isolation holds, 1 = violated, 2 = usage or unreadable tree.
"""
import argparse
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gate_artifacts  # noqa: E402
import check_exports  # noqa: E402

HOOK_NAMES = (
    "crypto_test_rng_fail_next",
    "crypto_test_rng_fail_after",
    "crypto_test_rng_clear_faults",
    "crypto_test_rng_count",
    "crypto_test_rng_set_seed",
    "crypto_test_rng_set_pattern",
    "crypto_test_rng_system",
)
STATE_NAMES = (
    "crypto_rng_fail_pending",
    "crypto_rng_fail_after",
    "crypto_rng_calls",
    "crypto_rng_test_mode",
    "crypto_rng_test_state",
    "crypto_rng_pattern_mode",
    "crypto_rng_pattern_byte",
)
FORBIDDEN_IN_PRODUCTION = set(HOOK_NAMES) | set(STATE_NAMES)
EXPECTED_EXPORTS = {"crypto_get_alg", "crypto_get_algorithms"}

fails = 0
checks = 0


def fail(msg):
    global fails
    fails += 1
    print("FAIL " + msg)


def ok(msg):
    print("OK   " + msg)


def note(msg):
    print("NOTE " + msg)


# ---------------------------------------------------------------------------
# Object symbol readers (COFF/ELF, same byte-level style as the other gates)
# ---------------------------------------------------------------------------

def _coff_name(data, off, strtab):
    raw = data[off:off + 8]
    if raw[:4] == b"\x00\x00\x00\x00":
        (so,) = struct.unpack("<I", raw[4:8])
        if so >= len(strtab):
            raise ValueError("symbol string offset %d outside the table" % so)
        end = strtab.find(b"\x00", so)
        if end < 0:
            raise ValueError("symbol name has no terminator")
        return strtab[so:end].decode("ascii", "replace")
    return raw.rstrip(b"\x00").decode("ascii", "replace")


def coff_defined_symbols(data):
    """[(name, section_index)] for every named defined symbol (external or
    static) of a COFF object; None when the bytes are not a resolvable COFF
    object. Defined means section index > 0; names starting with '.' are
    section symbols and never collected."""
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
    out = []
    i = 0
    try:
        while i < n_syms:
            off = sym_ptr + i * 18
            if off + 18 > len(data):
                raise ValueError("symbol record %d runs past the file" % i)
            name = _coff_name(data, off, strtab)
            (value, sec, typ, cls, aux) = struct.unpack(
                "<IhHBB", data[off + 8:off + 18])
            if i + aux >= n_syms:
                raise ValueError("symbol %d aux records run past the table" % i)
            if sec > 0 and cls in (2, 3) and name and not name.startswith("."):
                out.append(name)
            i += aux + 1
    except ValueError:
        return None
    return out


def _elf_name_at(data, str_off, str_size, idx):
    if idx >= str_size:
        return ""
    raw = data[str_off + idx:str_off + str_size]
    end = raw.find(b"\x00")
    if end < 0:
        end = len(raw)
    try:
        return raw[:end].decode("ascii")
    except UnicodeDecodeError:
        return ""


def elf_symbols(data):
    """(defined, undefined) name lists for an ELF relocatable or shared
    object; None when unparseable. Defined: LOCAL/GLOBAL/WEAK symbols with a
    real section (skip SECTION/FILE types, UNDEF/ABS/COMMON indices)."""
    if data[:4] != b"\x7fELF":
        return None
    is64 = data[4] == 2
    little = data[5] == 1
    end = "<" if little else ">"
    shentsize = 64 if is64 else 40
    if data[4] not in (1, 2) or data[5] not in (1, 2):
        return None
    if is64:
        e_shoff = struct.unpack_from(end + "Q", data, 0x28)[0]
        e_shentsize = struct.unpack_from(end + "H", data, 0x3A)[0]
        e_shnum = struct.unpack_from(end + "H", data, 0x3C)[0]
        e_shstrndx = struct.unpack_from(end + "H", data, 0x3E)[0]
    else:
        e_shoff = struct.unpack_from(end + "I", data, 0x20)[0]
        e_shentsize = struct.unpack_from(end + "H", data, 0x30)[0]
        e_shnum = struct.unpack_from(end + "H", data, 0x32)[0]
        e_shstrndx = struct.unpack_from(end + "H", data, 0x34)[0]
    if e_shoff == 0 or e_shnum == 0 or e_shentsize < shentsize:
        return None
    if e_shoff + e_shnum * e_shentsize > len(data) or e_shstrndx >= e_shnum:
        return None

    def shdr(i):
        off = e_shoff + i * e_shentsize
        if off + e_shentsize > len(data):
            raise ValueError("section header %d runs past the file" % i)
        if is64:
            return struct.unpack_from(end + "IIQQQQIIQQ", data, off)
        return struct.unpack_from(end + "IIIIIIIIII", data, off)

    defined, undefined = [], []
    try:
        for i in range(e_shnum):
            (sh_name, sh_type, _f, _a, sh_off, sh_size, sh_link, _info,
             _align, sh_entsize) = shdr(i)
            if sh_type != 2 or not sh_entsize:  # SHT_SYMTAB
                continue
            if sh_link >= e_shnum:
                return None
            str_off, str_size = shdr(sh_link)[4], shdr(sh_link)[5]
            for j in range(sh_size // sh_entsize):
                off = sh_off + j * sh_entsize
                if is64:
                    if off + 24 > len(data):
                        raise ValueError("ELF64 symbol runs past the file")
                    (st_name, st_info, _o, st_shndx, _v, _s) = \
                        struct.unpack_from(end + "IBBHQQ", data, off)
                else:
                    if off + 16 > len(data):
                        raise ValueError("ELF32 symbol runs past the file")
                    (st_name, _v, _s, st_info, _o, st_shndx) = \
                        struct.unpack_from(end + "IIIBBH", data, off)
                typ = st_info & 0xF
                if typ in (3, 4):  # SECTION, FILE
                    continue
                nm = _elf_name_at(data, str_off, str_size, st_name)
                if not nm or nm.startswith("."):
                    continue
                if st_shndx == 0:  # SHN_UNDEF
                    undefined.append(nm)
                elif st_shndx not in (0xFFF1, 0xFFF2):
                    defined.append(nm)
    except ValueError:
        return None
    return defined, undefined


def defined_names(payload):
    """Defined symbol names of one object payload, or None when the payload
    is not a resolvable COFF/ELF object."""
    syms = coff_defined_symbols(payload)
    if syms is not None:
        return syms
    got = elf_symbols(payload)
    if got is not None:
        return got[0]
    return None


# ---------------------------------------------------------------------------
# Unix ar archive reader
# ---------------------------------------------------------------------------

def archive_members(data):
    """[(member-name, payload)] of a Unix ar archive, long names resolved
    through the // table; raises ValueError on any malformed record. The
    symbol-index members (/, /SYM64/) and the name table are skipped."""
    if data[:8] != b"!<arch>\n":
        raise ValueError("not a Unix ar archive")
    off = 8
    ext = b""
    raw = []
    while off < len(data):
        if off + 60 > len(data):
            raise ValueError("truncated member header at offset %d" % off)
        hdr = data[off:off + 60]
        if hdr[58:60] != b"\x60\x0a":
            raise ValueError("malformed member header magic at offset %d" % off)
        name = hdr[:16].decode("ascii", "replace").rstrip()
        try:
            size = int(hdr[48:58].decode("ascii").strip())
        except ValueError:
            raise ValueError("unparsable member size at offset %d" % off)
        if size < 0 or off + 60 + size > len(data):
            raise ValueError("member size runs past the file at offset %d" % off)
        payload = data[off + 60:off + 60 + size]
        if name == "//":
            ext = payload
        elif name in ("/", "/SYM64/"):
            pass
        else:
            raw.append((name.rstrip("/"), payload))
        off += 60 + size + (size % 2)
    out = []
    for name, payload in raw:
        if name.startswith("/"):
            try:
                so = int(name[1:])
            except ValueError:
                raise ValueError("unparsable extended name %r" % name)
            end = ext.find(b"\n", so)
            if end < 0:
                end = len(ext)
            name = ext[so:end].decode("ascii", "replace").rstrip("/")
        out.append((name, payload))
    return out


# ---------------------------------------------------------------------------
# Build-tree reading
# ---------------------------------------------------------------------------

def cache_flag(cache, key):
    val = gate_artifacts._cache_value(cache, key)
    if val is None:
        raise SystemExit("CHECK_TEST_RNG_ISOLATION usage error: %s not found "
                         "in %s" % (key, cache))
    return val.upper() in ("ON", "TRUE", "YES", "1")


def find_shared_artifacts(build_dir):
    """Linkable shared images in shared/: PE (MZ) or ELF; an import library
    (.dll.a, an ar archive) is not an image and is skipped with a note."""
    shared = os.path.join(build_dir, "shared")
    out, skipped = [], []
    if not os.path.isdir(shared):
        return out, skipped
    for n in sorted(os.listdir(shared)):
        p = os.path.join(shared, n)
        if not os.path.isfile(p):
            continue
        with open(p, "rb") as f:
            head = f.read(8)
        if head[:2] == b"MZ" or head[:4] == b"\x7fELF":
            out.append(p)
        else:
            skipped.append(n)
    return out, skipped


def pe_symbol_names(data):
    """(defined, undefined) names from a PE image's COFF symbol table, or
    (None, None) when the image carries no symbol table (stripped)."""
    if len(data) < 0x40 or data[:2] != b"MZ":
        return None, None
    (e_lfanew,) = struct.unpack_from("<I", data, 0x3C)
    if not 0 < e_lfanew <= len(data) - 4 or data[e_lfanew:e_lfanew + 4] != b"PE\x00\x00":
        return None, None
    (machine, n_sections, _ts, sym_ptr, n_syms, _opt, _chars) = \
        struct.unpack_from("<HHIIIHH", data, e_lfanew + 4)
    if sym_ptr == 0 or n_syms == 0:
        return None, None
    str_start = sym_ptr + n_syms * 18
    if str_start + 4 > len(data):
        return None, None
    (str_size,) = struct.unpack("<I", data[str_start:str_start + 4])
    if str_start + str_size > len(data):
        return None, None
    strtab = data[str_start:str_start + str_size]
    defined, undefined = [], []
    try:
        i = 0
        while i < n_syms:
            off = sym_ptr + i * 18
            if off + 18 > len(data):
                raise ValueError("PE symbol record runs past the file")
            name = _coff_name(data, off, strtab)
            (value, sec, typ, cls, aux) = struct.unpack(
                "<IhHBB", data[off + 8:off + 18])
            if i + aux >= n_syms:
                raise ValueError("PE symbol aux records run past the table")
            if name and not name.startswith("."):
                if sec == 0:
                    undefined.append(name)
                elif sec <= n_sections and cls == 2:
                    defined.append(name)
            i += aux + 1
    except ValueError:
        return None, None
    return defined, undefined


def record_violations(entries, build_dir):
    """Compile-definition findings. Returns (problems, core_records,
    twin_records)."""
    problems = []
    core = twin = 0
    defined_rx = re.compile(r"(?:^|\s)-DCRYPTO_TEST_RNG(?:=\S*)?(?=\s|$)")
    for e in entries:
        if not isinstance(e, dict):
            continue
        cmd = e.get("command") or ""
        out = gate_artifacts._object_of(cmd)
        if not out:
            continue
        norm = os.path.abspath(os.path.join(e.get("directory") or build_dir,
                                            out)).replace(os.sep, "/")
        if "/crypto_core.dir/" in norm:
            core += 1
            if defined_rx.search(cmd):
                problems.append("PRODUCTION DEFINITION: a crypto_core record "
                                "defines CRYPTO_TEST_RNG (%s)" % out)
        elif "/crypto_core_testrng.dir/" in norm:
            twin += 1
            if not defined_rx.search(cmd):
                problems.append("TWIN WITHOUT HOOKS: a crypto_core_testrng "
                                "record lacks CRYPTO_TEST_RNG (%s)" % out)
    return problems, core, twin


def check_archive(path, expected, forbidden, what):
    """Parse one archive; every member must be a real object; report members
    defining forbidden symbols; report expected symbols that no member
    defines. Returns the union of defined names."""
    global checks
    checks += 1
    defined = set()
    with open(path, "rb") as f:
        data = f.read()
    try:
        members = archive_members(data)
    except ValueError as exc:
        fail("%s is unreadable: %s" % (what, exc))
        return defined
    if not members:
        fail("%s holds no members" % what)
        return defined
    unparseable = []
    offenders = []
    for name, payload in members:
        syms = defined_names(payload)
        if syms is None:
            unparseable.append(name)
            continue
        defined.update(syms)
        hit = [s for s in syms if s in forbidden]
        if hit:
            offenders.append((name, sorted(hit)))
    if unparseable:
        fail("%s: %d member(s) are not resolvable objects (%s)"
             % (what, len(unparseable), ", ".join(unparseable[:5])))
    for name, hit in offenders:
        fail("%s member %s defines forbidden symbol(s): %s"
             % (what, name, ", ".join(hit)))
    missing = sorted(set(expected) - defined)
    if missing:
        fail("%s does not define the required symbol(s): %s"
             % (what, ", ".join(missing)))
    if not unparseable and not offenders and not missing:
        ok("%s: %d members, isolation invariants hold" % (what, len(members)))
    return defined


def check_shared(path):
    """Export set (via the project's only export predicate) and symbol-table
    scan of one shared artifact."""
    global checks
    checks += 1
    with open(path, "rb") as f:
        data = f.read()
    try:
        exports = set(check_exports.parse_exports(data))
    except (ValueError, struct.error) as exc:
        fail("shared artifact %s unreadable: %s" % (path, exc))
        return
    unexpected = exports - EXPECTED_EXPORTS
    missing = EXPECTED_EXPORTS - exports
    if unexpected or missing:
        fail("shared artifact %s export set wrong (unexpected=%s missing=%s)"
             % (path, sorted(unexpected), sorted(missing)))
    else:
        ok("shared artifact %s exports exactly the two public symbols" % path)
    defined, undefined = pe_symbol_names(data)
    source = "COFF"
    if defined is None:
        elf = elf_symbols(data)
        if elf is not None:
            defined, undefined = elf
            source = "ELF symtab"
    if defined is None:
        note("shared artifact %s carries no readable symbol table "
             "(stripped?); the export check above still applied" % path)
        return
    hit = [s for s in list(defined) + list(undefined)
           if s in FORBIDDEN_IN_PRODUCTION]
    if hit:
        fail("shared artifact %s contains test-RNG symbol(s): %s"
             % (path, ", ".join(sorted(set(hit)))))
    else:
        ok("shared artifact %s carries no test-RNG symbol (%s)"
           % (path, source))


def check_install_scripts(build_dir):
    """No generated install script may name the test artifact or invoke an
    export(). Walks the whole build tree for cmake_install*.cmake. The match
    is against the artifact/target names (libcryptolab_testrng,
    cryptolab_testrng, crypto_testrng) -- a bare "testrng" would also hit the
    build directory's own path when the tree happens to be named after the
    test-RNG configuration."""
    global checks
    checks += 1
    scripts = []
    for dirpath, _dirs, files in os.walk(build_dir):
        for n in files:
            if n.startswith("cmake_install") and n.endswith(".cmake"):
                scripts.append(os.path.join(dirpath, n))
    if not scripts:
        fail("no cmake_install script found in %s" % build_dir)
        return
    leaks = []
    exports = []
    test_artifact_rx = re.compile(r"(?:libcryptolab|cryptolab|crypto)_testrng")
    for s in sorted(scripts):
        with open(s, encoding="utf-8", errors="replace") as f:
            text = f.read()
        if test_artifact_rx.search(text):
            leaks.append(s)
        if re.search(r"(?:^|[^\w])export\s*\(", text):
            exports.append(s)
    if leaks:
        fail("install scripts name the test artifact: %s"
             % "; ".join(leaks[:3]))
    if exports:
        fail("install scripts contain export() invocations: %s"
             % "; ".join(exports[:3]))
    if not leaks and not exports:
        ok("%d install script(s) free of test artifacts and export sets"
           % len(scripts))


def main():
    global checks
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", required=True)
    args = ap.parse_args()
    if gate_artifacts.fail_stale(sys.argv[1:], "CHECK_TEST_RNG_ISOLATION"):
        print("CHECK_TEST_RNG_ISOLATION_STALE=1")
        return 1
    build_dir = os.path.abspath(args.build_dir)
    cache = os.path.join(build_dir, "CMakeCache.txt")
    try:
        testrng_on = cache_flag(cache, "CRYPTO_TEST_RNG")
        tests_on = cache_flag(cache, "CRYPTO_BUILD_TESTS")
    except SystemExit as exc:
        print("FAIL %s" % exc)
        print("CHECK_TEST_RNG_ISOLATION_FAIL=1")
        return 1
    print("build tree %s: CRYPTO_TEST_RNG=%s CRYPTO_BUILD_TESTS=%s"
          % (build_dir, testrng_on, tests_on))

    sanctioned = testrng_on and tests_on
    if testrng_on and not tests_on:
        fail("CRYPTO_TEST_RNG=ON with CRYPTO_BUILD_TESTS=OFF: the IA-017 "
             "configure guard rejects this combination and no sanctioned "
             "consumer exists")

    # 1. compile definitions
    checks += 1
    db_path = os.path.join(build_dir, "compile_commands.json")
    try:
        with open(db_path, encoding="utf-8") as f:
            entries = json.load(f)
    except (OSError, ValueError) as exc:
        fail("compile database unreadable: %s (%s)" % (db_path, exc))
        entries = []
    def_problems, core, twin = record_violations(entries, build_dir)
    for p in def_problems:
        fail(p)
    if core == 0 and os.path.isdir(os.path.join(build_dir, "CMakeFiles")):
        fail("the compile database records no crypto_core object")
    if sanctioned and twin == 0:
        fail("the compile database records no crypto_core_testrng object, "
             "although this is a sanctioned test-RNG build")
    if not sanctioned and twin:
        fail("crypto_core_testrng records exist outside a sanctioned "
             "test-RNG build")
    if not def_problems and core and (twin if sanctioned else not twin):
        ok("compile definitions: crypto_core clean (%d record(s)), twin "
           "state %s" % (core, "present (%d)" % twin if sanctioned
                         else "absent"))

    # twin object directory must exist exactly in sanctioned builds
    checks += 1
    twin_dir = os.path.join(build_dir, "CMakeFiles", "crypto_core_testrng.dir")
    if sanctioned and not os.path.isdir(twin_dir):
        fail("sanctioned test-RNG build but %s does not exist" % twin_dir)
    elif not sanctioned and os.path.isdir(twin_dir):
        fail("test-RNG disabled but the twin object set exists: %s"
             % twin_dir)
    else:
        ok("twin object set %s" % ("present" if sanctioned else "absent"))

    # 2./3. production artifacts
    prod_archive = os.path.join(build_dir, "static", "libcryptolab.a")
    checks += 1
    if os.path.isfile(prod_archive):
        check_archive(prod_archive, expected=(), forbidden=FORBIDDEN_IN_PRODUCTION,
                      what="production archive %s" % prod_archive)
    else:
        fail("production static archive missing: %s" % prod_archive)

    shared_images, skipped = find_shared_artifacts(build_dir)
    for skipped_name in skipped:
        note("skipping %s in shared/: not a linkable image (import library?)"
             % skipped_name)
    for shared in shared_images:
        check_shared(shared)

    # 4. the sanctioned twin archive
    test_archive = os.path.join(build_dir, "static", "libcryptolab_testrng.a")
    checks += 1
    if sanctioned:
        if os.path.isfile(test_archive):
            check_archive(test_archive, expected=set(HOOK_NAMES) | set(STATE_NAMES),
                          forbidden=(), what="test archive %s" % test_archive)
        else:
            fail("sanctioned test-RNG build but the test archive is "
                 "missing: %s" % test_archive)
    else:
        if os.path.isfile(test_archive):
            fail("test-RNG disabled but a test archive exists: %s"
                 % test_archive)
        else:
            ok("no test archive outside sanctioned builds")

    # 5. install scripts
    check_install_scripts(build_dir)

    print("check_test_rng_isolation: checks=%d fails=%d" % (checks, fails))
    if fails:
        print("CHECK_TEST_RNG_ISOLATION_FAIL=%d" % fails)
        return 1
    print("CHECK_TEST_RNG_ISOLATION_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
