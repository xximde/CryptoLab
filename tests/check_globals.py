"""Static check: the library must carry no mutable global state. Scans every
library object file (PE COFF x86/x64 or ELF 32/64, either endianness) for
defined symbols (external or static) that live in writable data sections
(.data/.bss/.tls on COFF; SHF_WRITE SHT_PROGBITS/SHT_NOBITS sections, COMMON
and TLS symbols on ELF).

Const tables land in .rdata/.rodata and are fine; on ELF, .data.rel.ro*
(RELRO-protected const tables with relocations) is treated as const. Debug
metadata sections, directives, and the section symbols themselves are
ignored.

Clang ASan instrumentation (only meaningful for ELF objects here) adds, to
every instrumented translation unit, a common-linkage i8 flag
___asan_globals_registered (module-ctor registration marker) plus undefined
__asan_* runtime references. That flag is linker/runtime machinery, not
library state. It is excused only when the same object carries direct ASan
instrumentation evidence (an undefined __asan_-prefixed symbol) and only by
its exact name; every other symbol - ASan-prefixed or not, COMMON or not -
is still a violation. Production objects reference no ASan runtime, so in a
normal build the very same symbol is reported.

An object of unrecognized format, a truncated file, or an empty object set
is a hard FAIL: a silently unchecked object must never pass the audit.

Allowlist (OQ-7): ``--allowlist <file>`` excuses exact symbol names in exact
target directories. A test-RNG build compiles the sanctioned mutable state of
src/random.c into the crypto_core_testrng object set; that state is excused
only by name and only in that target -- never by a prefix, never for a whole
translation unit, never in any other target. The production surface is
checked in every configuration with or without the flag. Every rule whose
target contributed at least one scanned object must have matched at least one
hit (a pin that stopped matching is a stale pin and fails the gate), and a
rule whose target was absent from the scan is reported as dormant. A missing
or malformed allowlist file is a hard FAIL, not a silent no-exemption run.

Usage: check_globals.py <CMakeFiles-root or object files...> [--allowlist <file>]
"""
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gate_artifacts  # noqa: E402

IMG_SYM_CLASS_EXTERNAL = 2
IMG_SYM_CLASS_STATIC = 3
IMAGE_SCN_MEM_WRITE = 0x80000000

IGNORED_SECTIONS = (
    ".debug", ".drectve", ".reloc", ".rdata", ".rodata", ".text", ".xdata",
    ".pdata", ".idata", ".edata", ".CRT", ".eh_fram", ".note", ".comment",
    ".llvm", ".stab", ".symtab", ".strtab", ".line", ".vsdata",
)

SHT_PROGBITS = 1
SHT_STRTAB = 3
SHT_NOBITS = 8
SHT_SYMTAB = 2
SHF_WRITE = 0x1
SHN_UNDEF = 0
SHN_ABS = 0xFFF1
SHN_COMMON = 0xFFF2
STT_SECTION = 3
STT_FILE = 4

# Exact symbol names emitted by Clang ASan instrumentation (common-linkage
# registration flags; the single-vs-double underscore spellings differ
# across LLVM versions/targets). Never a prefix match, never a section-wide
# exemption.
ASAN_SERVICE_SYMBOLS = ("__asan_globals_registered",
                        "___asan_globals_registered")


def writable_section(name):
    if not name:
        return False
    if name.startswith(".tls"):
        return True
    return (name.startswith(".data") or name.startswith(".bss"))


def ignored_section(name):
    return any(name.startswith(p) for p in IGNORED_SECTIONS)


class CoffError(Exception):
    """A COFF record cannot be followed to the end.

    A symbol or section the scanner could not resolve is not evidence of an
    empty result: the caller reports it as an unchecked object, never as a pass.
    """


def coff_c_string(strtab, off, what):
    """The NUL-terminated string at `off` in a PE/COFF string table."""
    if not 0 <= off < len(strtab):
        raise CoffError(f"{what} points at offset {off}, outside the "
                        f"{len(strtab)}-byte string table")
    end = strtab.find(b"\x00", off)
    if end < 0:
        raise CoffError(f"{what} has no terminator inside the string table")
    return strtab[off:end].decode("ascii", "replace")


def coff_writable_symbols(data):
    """Return ("coff", hits, 0) or (None, None, None) for unrecognized,
    truncated or unresolvable data. hits: list of (name, section_name) for
    defined symbols in writable sections. No ASan exemption here: Clang ASan
    instrumentation in this project only concerns ELF objects.

    A section is writable when the file says so (IMAGE_SCN_MEM_WRITE) or when
    its name is one of the writable data section families; the name alone would
    miss a section renamed by -fdata or a toolchain, and the flag alone would
    drop the MinGW convention of a plain ".data" name.
    """
    try:
        if len(data) < 20 or data[:2] not in (b"\x4c\x01", b"\x64\x86"):
            return None, None, None
        (machine, n_sections, _ts, sym_ptr, n_syms, _opt, _chars) = struct.unpack(
            "<HHIIIHH", data[:20])
        if sym_ptr == 0 or n_syms == 0:
            raise CoffError("no symbol table")
        str_start = sym_ptr + n_syms * 18
        if str_start + 4 > len(data):
            raise CoffError("the symbol table runs past the end of the file")
        (str_size,) = struct.unpack("<I", data[str_start:str_start + 4])
        if str_size < 4 or str_start + str_size > len(data):
            raise CoffError(f"string table size {str_size} does not fit the file")
        # PE string table: offsets in symbol/section records are relative to the
        # table start, i.e. the leading 4-byte size field is part of it.
        strtab = data[str_start:str_start + str_size]

        # Section table
        secs = []
        table_off = 20
        for i in range(n_sections):
            off = table_off + i * 40
            if off + 40 > len(data):
                raise CoffError(f"section header {i} runs past the end of the file")
            raw_name = data[off:off + 8].rstrip(b"\x00")
            (chars,) = struct.unpack("<I", data[off + 36:off + 40])
            if raw_name.startswith(b"/"):
                # long section name: "/nnn" is the *decimal* byte offset of the
                # name in the string table. Reading those four bytes as a
                # little-endian integer yields an address in no table at all,
                # which is how a mutable global in a long-named section used to
                # disappear instead of being checked.
                digits = raw_name[1:]
                if not digits.isdigit():
                    raise CoffError(f"section {i} has an unparsable long name "
                                    f"{raw_name!r}")
                name = coff_c_string(strtab, int(digits), f"section {i} name")
            else:
                name = raw_name.decode("ascii", "replace")
            secs.append((name, bool(chars & IMAGE_SCN_MEM_WRITE)))

        hits = []
        i = 0
        while i < n_syms:
            off = sym_ptr + i * 18
            if off + 18 > len(data):
                raise CoffError(f"symbol record {i} runs past the end of the file")
            name_raw = data[off:off + 8]
            if name_raw[:4] == b"\x00\x00\x00\x00":
                (stroff,) = struct.unpack("<I", name_raw[4:8])
                name = coff_c_string(strtab, stroff, f"symbol {i} name")
            else:
                name = name_raw.rstrip(b"\x00").decode("ascii", "replace")
            (value, sec, typ, cls, aux) = struct.unpack(
                "<IhHBB", data[off + 8:off + 18])
            if i + aux >= n_syms:
                raise CoffError(f"symbol {i} claims {aux} auxiliary records, "
                                f"which run past the {n_syms}-entry table")
            if sec > n_sections:
                raise CoffError(f"symbol {name} refers to section {sec}, of "
                                f"which the file has {n_sections}")
            if sec > 0 and name and not name.startswith("."):
                secname, writable = secs[sec - 1]
                if (not ignored_section(secname)) and (writable
                                                      or writable_section(secname)):
                    if cls in (IMG_SYM_CLASS_EXTERNAL, IMG_SYM_CLASS_STATIC):
                        hits.append((name, secname))
            i += aux + 1
    except CoffError as exc:
        print("note: COFF parse stopped: %s" % exc)
        return None, None, None
    return "coff", hits, 0


def elf_sections(data):
    """Parse the ELF section header table. Returns (endianness_fmt, sections)
    where sections is a list of (name, sh_type, sh_flags, sh_offset, sh_size,
    sh_link, sh_entsize), or (None, None) for unrecognized data."""
    if len(data) < 52 or data[:4] != b"\x7fELF":
        return None, None
    ei_class, ei_data = data[4], data[5]
    if ei_class not in (1, 2) or ei_data not in (1, 2):
        return None, None
    end = "<" if ei_data == 1 else ">"
    if ei_class == 2:
        (e_shoff,) = struct.unpack_from(end + "Q", data, 0x28)
        (e_shentsize, e_shnum, e_shstrndx) = struct.unpack_from(
            end + "HHH", data, 0x3A)
        sh_fmt, sh_size = end + "IIQQQQIIQQ", 64
    else:
        (e_shoff,) = struct.unpack_from(end + "I", data, 0x20)
        (e_shentsize, e_shnum, e_shstrndx) = struct.unpack_from(
            end + "HHH", data, 0x2E)
        sh_fmt, sh_size = end + "IIIIIIIIII", 40
    if e_shoff == 0 or e_shentsize < sh_size:
        return None, None
    if e_shstrndx >= e_shnum:
        return None, None
    if e_shoff + e_shnum * e_shentsize > len(data):
        return None, None

    hdrs = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        hdrs.append(struct.unpack_from(sh_fmt, data, off))
    str_hdr = hdrs[e_shstrndx]
    strtab = data[str_hdr[4]:str_hdr[4] + str_hdr[5]]
    secs = []
    for hdr in hdrs:
        stroff = hdr[0]
        endn = strtab.find(b"\x00", stroff)
        name = strtab[stroff:endn].decode("ascii", "replace")
        # (name, type, flags, addr, off, size, link, info, align, entsize)
        secs.append((name,) + hdr[1:])
    return end, secs


def elf_symbol_name(data, str_off, str_size, st_name):
    if st_name >= str_size:
        return ""
    raw = data[str_off + st_name:str_off + str_size]
    endn = raw.find(b"\x00")
    if endn < 0:
        endn = len(raw)
    try:
        return raw[:endn].decode("ascii")
    except UnicodeDecodeError:
        return ""


def elf_writable_symbols(data):
    """Return ("elf", hits, excused) with hits = (name, section_name) for
    defined symbols in writable sections (incl. COMMON and TLS); excused =
    number of skipped Clang ASan service symbols (0 otherwise), or
    (None, None, None) for unrecognized/truncated data.

    The ASan service flag is excused only when the same object carries
    direct instrumentation evidence (an undefined __asan_-prefixed runtime
    reference) and only by its exact name. No prefix-based or
    section-based blanket exemptions exist."""
    end, secs = elf_sections(data)
    if secs is None:
        return None, None, None
    ei_class = data[4]

    writable = set()
    symtabs = []
    for (name, typ, flags, _addr, off, size, link, _info, _align,
         entsize) in secs:
        if typ == SHT_SYMTAB:
            symtabs.append((off, size, entsize, link))
        if (typ in (SHT_PROGBITS, SHT_NOBITS) and (flags & SHF_WRITE)
                and not name.startswith(".data.rel.ro")):
            writable.add(name)

    def sym_at(tab_off, entsize, str_off, str_size, i):
        """Unpack symbol i; returns (name, st_info, st_shndx) or None on
        truncation."""
        off = tab_off + i * entsize
        if ei_class == 2:
            if off + 24 > len(data):
                return None
            (st_name, st_info, _st_other, st_shndx, _st_value,
             _st_size) = struct.unpack_from(end + "IBBHQQ", data, off)
        else:
            if off + 16 > len(data):
                return None
            (st_name, _st_value, _st_size, st_info, _st_other,
             st_shndx) = struct.unpack_from(end + "IIIBBH", data, off)
        return elf_symbol_name(data, str_off, str_size, st_name), st_info, \
            st_shndx

    # Pass 1: ASan instrumentation evidence from undefined runtime
    # references (every instrumented TU calls __asan_* runtime entry
    # points; production objects reference none).
    asan_ok = ()
    for (tab_off, tab_size, entsize, link) in symtabs:
        if entsize == 0 or link >= len(secs):
            continue
        str_hdr = secs[link]
        str_off, str_size = str_hdr[4], str_hdr[5]
        for i in range(tab_size // entsize):
            sym = sym_at(tab_off, entsize, str_off, str_size, i)
            if sym is None:
                return None, None, None
            name, _st_info, st_shndx = sym
            if st_shndx == SHN_UNDEF and name.startswith("__asan_"):
                asan_ok = ASAN_SERVICE_SYMBOLS
                break
        if asan_ok:
            break

    excused = 0
    hits = []
    for (tab_off, tab_size, entsize, link) in symtabs:
        if entsize == 0 or link >= len(secs):
            continue
        str_hdr = secs[link]
        str_off, str_size = str_hdr[4], str_hdr[5]
        n_syms = tab_size // entsize
        for i in range(n_syms):
            sym = sym_at(tab_off, entsize, str_off, str_size, i)
            if sym is None:
                return None, None, None
            name, st_info, st_shndx = sym
            stt = st_info & 0xF
            if stt in (STT_SECTION, STT_FILE):
                continue
            if asan_ok and name in asan_ok:
                excused += 1
                continue
            if st_shndx == SHN_COMMON:
                if name:
                    hits.append((name, "(COMMON)"))
                continue
            if st_shndx in (SHN_UNDEF, SHN_ABS) or st_shndx >= len(secs):
                continue
            secname = secs[st_shndx][0]
            if secname not in writable:
                continue
            if name and not name.startswith("."):
                hits.append((name, secname))
    return "elf", hits, excused


UPSTREAM_ROOTS = ("src/kernels/", "src/foundation/upstream/")
OWN_KERNEL_GLUE = ("adapter-nip.c",)
NON_LIBRARY_TARGETS = ("cmTC_", "CompilerId")


def is_library_object(target_dir, obj_path):
    """Whether the object belongs to the shipped library surface. The test
    harness is not shipped, so harness objects stay outside this ban; own code
    and imported upstream code are checked. Attribution is by source path, so a
    renamed or newly added target cannot quietly drop out of the audit.
    """
    rel = os.path.relpath(obj_path, target_dir).replace(os.sep, "/")
    stem = os.path.splitext(rel)[0]
    if rel.startswith(UPSTREAM_ROOTS) and not stem.endswith(OWN_KERNEL_GLUE):
        return True
    if rel.startswith("tests/"):
        return False
    base = os.path.basename(target_dir)
    target = base[:-4] if base.endswith(".dir") else base
    return not target.startswith("test_")


def library_object_files(root):
    """(path, target-dir-name) for every library object below the given root.
    The binding name is the raw <target>.dir directory the object was built
    into (None for objects found outside one); the allowlist binds to it
    exactly, .dir suffix included, so a pin can never blur into a target
    whose name merely starts with the same characters."""
    out = []
    for dirpath, _dirs, _files in os.walk(root):
        base = os.path.basename(dirpath)
        target = base[:-4] if base.endswith(".dir") else base
        if not base.endswith(".dir") or target.startswith(NON_LIBRARY_TARGETS):
            continue
        # Objects live anywhere below the target directory (Ninja mirrors
        # the source-tree layout), not necessarily at its top level.
        for sub, _subdirs, subfiles in os.walk(dirpath):
            for f in subfiles:
                if not f.endswith((".o", ".obj")):
                    continue
                p = os.path.join(sub, f)
                if is_library_object(dirpath, p):
                    out.append((p, base))
    return sorted(set(out))


def load_allowlist(path):
    """Parse the OQ-7 allowlist file into {target: {symbol, ...}}.

    The schema is pinned: a JSON object with a ``rules`` list, each rule
    naming one target directory and an exact, non-empty symbol list. Anything
    else is a hard error -- a malformed pin must never degrade into "no
    exemptions" silently."""
    with open(path, encoding="utf-8") as f:
        doc = json.load(f)
    if not isinstance(doc, dict) or not isinstance(doc.get("rules"), list):
        raise ValueError("allowlist must be an object with a 'rules' list")
    table = {}
    for rule in doc["rules"]:
        if not isinstance(rule, dict):
            raise ValueError("each allowlist rule must be an object")
        target = rule.get("target")
        symbols = rule.get("symbols")
        if not isinstance(target, str) or not target:
            raise ValueError("allowlist rule without a target")
        if not isinstance(symbols, list) or not symbols or \
                not all(isinstance(s, str) and s for s in symbols):
            raise ValueError("allowlist rule for %s needs a non-empty "
                             "symbol list" % target)
        table.setdefault(target, set()).update(symbols)
    return table


def main():
    raw_args = sys.argv[1:]
    allowlist_path = None
    args = []
    i = 0
    while i < len(raw_args):
        if raw_args[i] == "--allowlist":
            if i + 1 >= len(raw_args):
                print("usage: check_globals.py <CMakeFiles-root or object "
                      "files...> [--allowlist <file>]")
                return 2
            allowlist_path = raw_args[i + 1]
            i += 2
        else:
            args.append(raw_args[i])
            i += 1
    if not args:
        print("usage: check_globals.py <CMakeFiles-root or object files...> "
              "[--allowlist <file>]")
        return 2
    if gate_artifacts.fail_stale(args, "CHECK_GLOBALS"):
        print("CHECK_GLOBALS_STALE=1")
        return 1
    allowlist = {}
    if allowlist_path is not None:
        if not os.path.isfile(allowlist_path):
            print("FAIL allowlist file not found: %s" % allowlist_path)
            print("CHECK_GLOBALS_FAIL=1")
            return 1
        try:
            allowlist = load_allowlist(allowlist_path)
        except (ValueError, OSError, json.JSONDecodeError) as exc:
            print("FAIL allowlist %s is unusable: %s" % (allowlist_path, exc))
            print("CHECK_GLOBALS_FAIL=1")
            return 1
    paths = []
    for arg in args:
        if os.path.isdir(arg):
            paths.extend(library_object_files(arg))
        else:
            paths.append((arg, None))
    if not paths:
        print("FAIL no library objects found (nothing was checked)")
        print("CHECK_GLOBALS_FAIL=1")
        return 1
    bad = 0
    excused_total = 0
    asan_total = 0
    n_coff = n_elf = 0
    seen_targets = set()
    matched_pins = {}   # (target, symbol) -> hit count
    for path, target in paths:
        with open(path, "rb") as f:
            data = f.read()
        fmt, hits, excused = coff_writable_symbols(data)
        if fmt == "coff":
            n_coff += 1
        else:
            fmt, hits, excused = elf_writable_symbols(data)
            if fmt == "elf":
                n_elf += 1
        if fmt is None:
            print("FAIL %s: unrecognized or truncated object format" % path)
            bad += 1
            continue
        if excused:
            print("note %s: %d Clang ASan service symbol(s) excused "
                  "(__asan_* instrumentation evidence in this object)"
                  % (path, excused))
            asan_total += excused
        if target is not None:
            seen_targets.add(target)
        excused_names = allowlist.get(target, set()) if target else set()
        for (name, secname) in hits:
            if name in excused_names:
                excused_total += 1
                key = (target, name)
                matched_pins[key] = matched_pins.get(key, 0) + 1
                print("note %s: %s in %s excused by the OQ-7 allowlist "
                      "(target %s)" % (path, name, secname, target))
                continue
            print("FAIL %s: %s in %s" % (path, name, secname))
            bad += 1
    # A pin whose target was scanned but which matched nothing is stale: the
    # sanctioned symbol it names has vanished or been renamed, and the pin may
    # not outlive the state it excuses. A pin whose target was never scanned
    # is dormant (configuration without the test-RNG object set) and only
    # noted. A rule can never be applied outside its own target: hits in other
    # targets were already failed above, allowlist or not.
    for target, symbols in sorted(allowlist.items()):
        if target not in seen_targets:
            print("note allowlist target %s absent from this scan: %d pin(s) "
                  "dormant" % (target, len(symbols)))
            continue
        for sym in sorted(symbols):
            if (target, sym) not in matched_pins:
                print("FAIL stale allowlist pin: %s no longer appears in "
                      "target %s" % (sym, target))
                bad += 1
    print("checked %d objects (coff %d, elf %d)" % (len(paths), n_coff, n_elf))
    if asan_total:
        print("excused %d ASan service symbol(s) total" % asan_total)
    if excused_total:
        print("excused %d allowlisted test-RNG symbol occurrence(s)"
              % excused_total)
    if bad:
        print("CHECK_GLOBALS_FAIL=%d" % bad)
        return 1
    print("CHECK_GLOBALS_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
