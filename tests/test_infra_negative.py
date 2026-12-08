"""Negative controls for the static property checkers (check_globals,
check_noalloc, check_exports, check_portability).

The checkers must fail loudly, not silently pass:
  - an object/image of unknown or truncated format must FAIL;
  - a synthetic object with a mutable global or a forbidden undefined
    symbol must FAIL (both COFF and ELF variants);
  - a synthetic clean object must PASS;
  - the ELF export checker must excuse the linker's version-definition
    service symbol backed by .gnu.version_d (positive control) while
    still rejecting unexpected exports, ABS OBJECT symbols without a
    verdef definition, and version-named symbols of the wrong type;
  - the global-state checker must excuse the Clang ASan registration
    flag only when the object itself shows __asan_* instrumentation
    evidence (positive control), while still failing on the same
    symbol without evidence, on other ASan-prefixed symbols, and on
    real globals hiding next to instrumentation;
  - the allocation rule must be scoped: allocator symbols in an upstream
    object (src/kernels/ or src/foundation/upstream/) pass and are reported
    as NOTE, while the same symbols in CryptoLab's own objects (including
    src/foundation/common and src/foundation/wrappers), in the own glue inside
    a kernel target, or in the test harness fail; abort() in an upstream object
    still fails, because only the allocation rule was rescoped;
  - that scoping must be driven by the source path, so a target name the
    checkers have never seen cannot weaken a rule (unattributable objects get
    the strictest reading) and cannot shrink the audited surface;
  - the D-8 portability gate must be driven by the build's own compile
    database: a tree without one is reported inconclusive instead of clean,
    hardware-dependent code in the active configuration fails, and a library
    object that no recorded command explains fails as unattributable;
  - the artifact-freshness preflight (owner decision 6) must stop every gate
    that reads a build tree when that tree cannot be tied to this checkout: an
    object older than the source recorded for it, a cache naming another source
    directory, a missing compile database, and a build tool that does not
    confirm an up-to-date plan all fail, while a fresh tree passes and a
    directory that is not a build tree gets no freshness verdict claimed;
  - OQ-7 (IA-017): the test-RNG allowlist in check_globals excuses exact
    symbols in exactly the crypto_core_testrng object set -- never without the
    pin, never in a production target, never a neighbouring symbol, and a pin
    that stopped matching fails; the isolation gate must accept a correct
    sanctioned tree and reject the accidental-shipping variants (hooks in the
    production archive, a production compile record carrying the definition,
    a missing test archive, a twin outside a sanctioned build, and an install
    script naming the test artifact);
  - the test-only oracle (D-3, RD-1) must stay out of every shipped object even
    though its names carry the permitted crypto_ prefix, and its import must
    stay byte-identical to the hash pin -- with a deleted pin failing rather
    than leaving the rule unchecked.

Objects are synthesized in-memory (no compiler needed, platform-
independent) and written to a temporary directory outside the repository.
Only the portability live-code control preprocesses, so it runs when a C
compiler is on PATH and prints a NOTE when none is; its per-pattern controls
live in check_portability.py --selftest.
Exit 0 = all controls behaved as expected.
"""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
# The staged trees below are built from the same constants the gates read, so a
# renamed manifest cannot turn a control into a vacuous one.
import check_static_link  # noqa: E402
import check_install_sdk  # noqa: E402
import check_package_config  # noqa: E402
import verify_sha256  # noqa: E402

IMG_SYM_CLASS_EXTERNAL = 2
STB_GLOBAL = 1
STT_NOTYPE = 0
STT_OBJECT = 1
STT_FUNC = 2
SHT_DYNSYM = 11
SHT_GNU_VERDEF = 0x6FFFFFFD
SHN_ABS = 0xFFF1
SHN_COMMON = 0xFFF2


def build_coff64(symbols):
    """Minimal synthetic PE COFF x64 object.
    symbols: list of (name, section_index_1based, storage_class)."""
    n_sections = 2
    text = b"\x90\x90\x90\x90"
    dat = b"\x11" * 8
    sym_ptr = 20 + n_sections * 40 + len(text) + len(dat)

    strings = bytearray(b"\x00\x00\x00\x00")
    str_offset = {}

    def intern(s):
        if len(s) <= 7:
            return None
        if s not in str_offset:
            str_offset[s] = len(strings)
            strings.extend(s.encode("ascii") + b"\x00")
        return str_offset[s]

    records = bytearray()
    for (name, sec, cls) in symbols:
        so = intern(name)
        if so is None:
            field = name.encode("ascii") + b"\x00" * (8 - len(name))
        else:
            field = b"\x00\x00\x00\x00" + struct.pack("<I", so)
        records += field + struct.pack("<IhHBB", 0, sec, 0, cls, 0)

    strtab = bytes(strings)
    strtab = struct.pack("<I", len(strtab)) + strtab[4:]
    out = bytearray()
    out += struct.pack("<HHIIIHH", 0x8664, n_sections, 0, sym_ptr,
                       len(symbols), 0, 0)
    out += struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(text),
                       20 + n_sections * 40, 0, 0, 0, 0, 0x60000020)
    out += struct.pack("<8sIIIIIIHHI", b".data", 0, 0, len(dat),
                       20 + n_sections * 40 + len(text), 0, 0, 0, 0,
                       0xC0400040)
    out += text + dat
    out += records + strtab
    return bytes(out)


def build_elf64(symbols, endian="little"):
    """Minimal synthetic ELF64 relocatable object, either endianness.
    symbols: list of (name, st_info, st_shndx)."""
    end = "<" if endian == "little" else ">"
    shstrtab = bytearray(b"\x00")
    def shname(s):
        off = len(shstrtab)
        shstrtab.extend(s.encode("ascii") + b"\x00")
        return off

    n_text, n_data, n_shstr, n_str, n_sym = 1, 2, 3, 4, 5
    # Reserve all section-name offsets up front: the section header table is
    # built with these, so shstrtab must have its final size before the
    # file layout is computed.
    nm_text = shname(".text")
    nm_data = shname(".data")
    nm_shstr = shname(".shstrtab")
    nm_str = shname(".strtab")
    nm_sym = shname(".symtab")
    text = b"\x90\x90\x90\x90"
    dat = b"\x11" * 8

    strtab = bytearray(b"\x00")
    sym_records = bytearray(24)  # index 0: the mandatory null symbol
    for (name, info, shndx) in symbols:
        stroff = len(strtab)
        strtab.extend(name.encode("ascii") + b"\x00")
        sym_records += struct.pack(end + "IBBHQQ", stroff, info, 0, shndx, 0, 0)

    off = 64
    o_text, off = off, off + len(text)
    o_data, off = off, off + len(dat)
    o_shstr, off = off, off + len(shstrtab)
    o_str, off = off, off + len(strtab)
    off = (off + 7) & ~7
    o_sym, off = off, off + len(sym_records)
    e_shoff = off

    def shdr(name, typ, flags, o, size, link, entsize):
        return struct.pack(end + "IIQQQQIIQQ", name, typ, flags, 0, o, size,
                           link, 0, 8, entsize)

    shdrs = struct.pack(end + "IIQQQQIIQQ", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    shdrs += shdr(nm_text, 1, 0x6, o_text, len(text), 0, 0)
    shdrs += shdr(nm_data, 1, 0x3, o_data, len(dat), 0, 0)
    shdrs += shdr(nm_shstr, 3, 0, o_shstr, len(shstrtab), 0, 0)
    shdrs += shdr(nm_str, 3, 0, o_str, len(strtab), 0, 0)
    shdrs += shdr(nm_sym, 2, 0, o_sym, len(sym_records), n_str, 24)

    ident = (b"\x7fELF" + bytes([2, 1 if end == "<" else 2, 1, 0]) +
             b"\x00" * 8)
    out = ident + struct.pack(end + "HHIQQQIHHHHHH", 1, 62, 1, 0, 0, e_shoff, 0,
                              64, 0, 0, 64, 6, n_shstr)
    out += text + dat + bytes(shstrtab) + bytes(strtab) + b"\x00" * (o_sym - (o_str + len(strtab))) + sym_records + shdrs
    return bytes(out)


def build_elf32(symbols, endian="little"):
    """Minimal synthetic ELF32 relocatable object, either endianness.

    The 32-bit layout is not a shrunk ELF64: the section headers are 40 bytes,
    the symbol records 16, and the fields are ordered name/value/size/info/
    other/shndx. Both checkers claim ELF 32/64 support, so the class-1 branch
    needs its own fixture.
    symbols: list of (name, st_info, st_shndx)."""
    end = "<" if endian == "little" else ">"
    shstrtab = bytearray(b"\x00")

    def shname(s):
        off = len(shstrtab)
        shstrtab.extend(s.encode("ascii") + b"\x00")
        return off

    n_text, n_data, n_shstr, n_str, n_sym = 1, 2, 3, 4, 5
    nm_text = shname(".text")
    nm_data = shname(".data")
    nm_shstr = shname(".shstrtab")
    nm_str = shname(".strtab")
    nm_sym = shname(".symtab")
    text = b"\x90\x90\x90\x90"
    dat = b"\x11" * 8

    strtab = bytearray(b"\x00")
    sym_records = bytearray(16)
    for (name, info, shndx) in symbols:
        stroff = len(strtab)
        strtab.extend(name.encode("ascii") + b"\x00")
        sym_records += struct.pack(end + "IIIBBH", stroff, 0, 0, info, 0, shndx)

    off = 52
    o_text, off = off, off + len(text)
    o_data, off = off, off + len(dat)
    o_shstr, off = off, off + len(shstrtab)
    o_str, off = off, off + len(strtab)
    off = (off + 3) & ~3
    o_sym, off = off, off + len(sym_records)
    e_shoff = off

    def shdr(name, typ, flags, o, size, link, entsize):
        return struct.pack(end + "IIIIIIIIII", name, typ, flags, 0, o, size,
                           link, 0, 8, entsize)

    shdrs = struct.pack(end + "IIIIIIIIII", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    shdrs += shdr(nm_text, 1, 0x6, o_text, len(text), 0, 0)
    shdrs += shdr(nm_data, 1, 0x3, o_data, len(dat), 0, 0)
    shdrs += shdr(nm_shstr, 3, 0, o_shstr, len(shstrtab), 0, 0)
    shdrs += shdr(nm_str, 3, 0, o_str, len(strtab), 0, 0)
    shdrs += shdr(nm_sym, 2, 0, o_sym, len(sym_records), n_str, 16)

    ident = (b"\x7fELF" + bytes([1, 1 if end == "<" else 2, 1, 0]) +
             b"\x00" * 8)
    out = ident + struct.pack(end + "HHIIIIIHHHHHH", 1, 3, 1, 0, 0, e_shoff, 0,
                              52, 0, 0, 40, 6, n_shstr)
    out += (text + dat + bytes(shstrtab) + bytes(strtab)
            + b"\x00" * (o_sym - (o_str + len(strtab))) + sym_records + shdrs)
    return bytes(out)


def build_elf64_dynlib(symbols, verdef_names=()):
    """Minimal synthetic ELF64 little-endian shared object with a .dynsym
    interface and, for every name in verdef_names, a .gnu.version_d entry.
    symbols: list of (name, st_info, st_shndx)."""
    shstrtab = bytearray(b"\x00")
    def shname(s):
        off = len(shstrtab)
        shstrtab.extend(s.encode("ascii") + b"\x00")
        return off

    nm_dynsym = shname(".dynsym")
    nm_dynstr = shname(".dynstr")
    nm_verdef = shname(".gnu.version_d")
    nm_shstr = shname(".shstrtab")

    dynstr = bytearray(b"\x00")
    def stroff(s):
        o = len(dynstr)
        dynstr.extend(s.encode("ascii") + b"\x00")
        return o

    dynsym = bytearray(24)  # index 0: the mandatory null symbol
    for (name, info, shndx) in symbols:
        dynsym += struct.pack("<IBBHQQ", stroff(name), info, 0, shndx, 0, 0)

    verdef = bytearray()
    for k, s in enumerate(verdef_names):
        verdef += struct.pack("<HHHHIII", 1, 1, 1 + k, 1, 0, 20,
                              28 if k + 1 < len(verdef_names) else 0)
        verdef += struct.pack("<II", stroff(s), 0)

    off = 64
    o_dynsym, off = off, off + len(dynsym)
    o_dynstr, off = off, off + len(dynstr)
    o_verdef, off = off, off + len(verdef)
    o_shstr, off = off, off + len(shstrtab)
    e_shoff = off

    def shdr(name, typ, flags, o, size, link, info, entsize):
        return struct.pack("<IIQQQQIIQQ", name, typ, flags, 0, o, size,
                           link, info, 8, entsize)

    shdrs = struct.pack("<IIQQQQIIQQ", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    shdrs += shdr(nm_dynsym, SHT_DYNSYM, 0x2, o_dynsym, len(dynsym), 2, 1, 24)
    shdrs += shdr(nm_dynstr, 3, 0x2, o_dynstr, len(dynstr), 0, 0, 1)
    shdrs += shdr(nm_verdef, SHT_GNU_VERDEF, 0x2, o_verdef, len(verdef),
                  2, len(verdef_names), 0)
    shdrs += shdr(nm_shstr, 3, 0, o_shstr, len(shstrtab), 0, 0, 1)

    ident = b"\x7fELF" + bytes([2, 1, 1, 0]) + b"\x00" * 8
    out = ident + struct.pack("<HHIQQQIHHHHHH", 3, 62, 1, 0, 0, e_shoff, 0,
                              64, 0, 0, 64, 5, 4)
    out += bytes(dynsym) + bytes(dynstr) + bytes(verdef) + \
        bytes(shstrtab) + shdrs
    return bytes(out)


def run(script, *args):
    return subprocess.run([sys.executable, os.path.join(HERE, script)]
                          + list(args), capture_output=True, text=True)


def expect_fail(script, path, needle, what):
    r = run(script, path)
    assert r.returncode == 1, \
        "%s: expected FAIL (exit 1), got exit %d\n%s%s" % (
            what, r.returncode, r.stdout, r.stderr)
    assert needle in r.stdout, \
        "%s: expected %r in output, got:\n%s" % (what, needle, r.stdout)


def expect_ok(script, path, what):
    r = run(script, path)
    assert r.returncode == 0, \
        "%s: expected PASS (exit 0), got exit %d\n%s%s" % (
            what, r.returncode, r.stdout, r.stderr)


def wlines(path, lines):
    """Write a text file with one trailing newline per line."""
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for line in lines:
            f.write(line + "\n")


def main():
    with tempfile.TemporaryDirectory(prefix="cryptolab_infra_neg_") as tmp:
        blob = os.path.join(tmp, "junk.o")
        with open(blob, "wb") as f:
            f.write(b"JUNKJUNKJUNK-not-an-object-file")

        # Unknown format: every checker must refuse silently-passing.
        expect_fail("check_globals.py", blob, "unrecognized",
                    "unknown format / check_globals")
        expect_fail("check_noalloc.py", blob, "unrecognized",
                    "unknown format / check_noalloc")
        r = run("check_exports.py", blob)
        assert r.returncode != 0, \
            "unknown format / check_exports: silently passed"

        dirty_coff = os.path.join(tmp, "dirty_coff.obj")
        with open(dirty_coff, "wb") as f:
            f.write(build_coff64([
                ("leaky_data", 2, IMG_SYM_CLASS_EXTERNAL),
                ("malloc", 0, IMG_SYM_CLASS_EXTERNAL),
            ]))
        expect_fail("check_globals.py", dirty_coff, "leaky_data",
                    "dirty COFF / check_globals")
        expect_fail("check_noalloc.py", dirty_coff, "malloc",
                    "dirty COFF / check_noalloc")

        dirty_elf = os.path.join(tmp, "dirty_elf.o")
        with open(dirty_elf, "wb") as f:
            f.write(build_elf64([
                ("leaky_data", (STB_GLOBAL << 4) | STT_OBJECT, 2),
                ("malloc", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
            ]))
        expect_fail("check_globals.py", dirty_elf, "leaky_data",
                    "dirty ELF / check_globals")
        expect_fail("check_noalloc.py", dirty_elf, "malloc",
                    "dirty ELF / check_noalloc")

        common_elf = os.path.join(tmp, "common_elf.o")
        with open(common_elf, "wb") as f:
            f.write(build_elf64([
                ("tentative_var", (STB_GLOBAL << 4) | STT_OBJECT, 0xFFF2),
            ]))
        expect_fail("check_globals.py", common_elf, "tentative_var",
                    "COMMON symbol / check_globals")

        clean_coff = os.path.join(tmp, "clean_coff.obj")
        with open(clean_coff, "wb") as f:
            f.write(build_coff64([("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)]))
        expect_ok("check_globals.py", clean_coff, "clean COFF / check_globals")
        expect_ok("check_noalloc.py", clean_coff, "clean COFF / check_noalloc")

        clean_elf = os.path.join(tmp, "clean_elf.o")
        with open(clean_elf, "wb") as f:
            f.write(build_elf64([("ok_func", (STB_GLOBAL << 4) | STT_FUNC, 1)]))
        expect_ok("check_globals.py", clean_elf, "clean ELF / check_globals")
        expect_ok("check_noalloc.py", clean_elf, "clean ELF / check_noalloc")

        # Both checkers advertise "either endianness" for ELF, so the byte order
        # has to come from ei_data rather than be assumed: the same violation in
        # a big-endian object must fail for the same named reason, and a clean
        # one must pass instead of being misparsed into silence.
        dirty_elf_be = os.path.join(tmp, "dirty_elf_be.o")
        with open(dirty_elf_be, "wb") as f:
            f.write(build_elf64([
                ("leaky_data", (STB_GLOBAL << 4) | STT_OBJECT, 2),
                ("malloc", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
            ], endian="big"))
        expect_fail("check_globals.py", dirty_elf_be, "leaky_data",
                    "dirty big-endian ELF / check_globals")
        expect_fail("check_noalloc.py", dirty_elf_be, "malloc",
                    "dirty big-endian ELF / check_noalloc")

        clean_elf_be = os.path.join(tmp, "clean_elf_be.o")
        with open(clean_elf_be, "wb") as f:
            f.write(build_elf64([("ok_func", (STB_GLOBAL << 4) | STT_FUNC, 1)],
                                endian="big"))
        expect_ok("check_globals.py", clean_elf_be,
                  "clean big-endian ELF / check_globals")
        expect_ok("check_noalloc.py", clean_elf_be,
                  "clean big-endian ELF / check_noalloc")

        # The class-1 (32-bit) branch has its own record layout, so the two
        # byte-order axes have to be covered separately: little-endian proves
        # the branch is not silently skipped, big-endian proves the byte order
        # reaches the 16-byte records too.
        dirty_elf32 = os.path.join(tmp, "dirty_elf32.o")
        with open(dirty_elf32, "wb") as f:
            f.write(build_elf32([
                ("leaky_data", (STB_GLOBAL << 4) | STT_OBJECT, 2),
                ("malloc", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
            ]))
        expect_fail("check_globals.py", dirty_elf32, "leaky_data",
                    "dirty ELF32 / check_globals")
        expect_fail("check_noalloc.py", dirty_elf32, "malloc",
                    "dirty ELF32 / check_noalloc")

        dirty_elf32_be = os.path.join(tmp, "dirty_elf32_be.o")
        with open(dirty_elf32_be, "wb") as f:
            f.write(build_elf32([
                ("leaky_data", (STB_GLOBAL << 4) | STT_OBJECT, 2),
                ("malloc", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
            ], endian="big"))
        expect_fail("check_globals.py", dirty_elf32_be, "leaky_data",
                    "dirty big-endian ELF32 / check_globals")
        expect_fail("check_noalloc.py", dirty_elf32_be, "malloc",
                    "dirty big-endian ELF32 / check_noalloc")

        clean_elf32_be = os.path.join(tmp, "clean_elf32_be.o")
        with open(clean_elf32_be, "wb") as f:
            f.write(build_elf32([("ok_func", (STB_GLOBAL << 4) | STT_FUNC, 1)],
                                endian="big"))
        expect_ok("check_globals.py", clean_elf32_be,
                  "clean big-endian ELF32 / check_globals")
        expect_ok("check_noalloc.py", clean_elf32_be,
                  "clean big-endian ELF32 / check_noalloc")

        # ELF shared-library export interface: the linker emits one dynsym
        # entry per version definition (GLOBAL OBJECT at SHN_ABS named
        # after the version, e.g. CRYPTOLAB_1.0). The checker must excuse
        # exactly that service pattern when backed by .gnu.version_d and
        # still reject anything else (positive + negative controls).
        elf_exports = [
            ("crypto_get_alg", (STB_GLOBAL << 4) | STT_FUNC, 13),
            ("crypto_get_algorithms", (STB_GLOBAL << 4) | STT_FUNC, 13),
            ("CRYPTOLAB_1.0", (STB_GLOBAL << 4) | STT_OBJECT, SHN_ABS),
        ]

        verlib = os.path.join(tmp, "libver_ok.so")
        with open(verlib, "wb") as f:
            f.write(build_elf64_dynlib(elf_exports, ("CRYPTOLAB_1.0",)))
        expect_ok("check_exports.py", verlib,
                  "ELF version-def service symbol / check_exports")

        extra_lib = os.path.join(tmp, "libver_extra.so")
        with open(extra_lib, "wb") as f:
            f.write(build_elf64_dynlib(elf_exports + [
                ("crypto_secret", (STB_GLOBAL << 4) | STT_FUNC, 13)],
                ("CRYPTOLAB_1.0",)))
        expect_fail("check_exports.py", extra_lib, "crypto_secret",
                    "unexpected ELF export / check_exports")

        abs_lib = os.path.join(tmp, "libver_abs.so")
        with open(abs_lib, "wb") as f:
            f.write(build_elf64_dynlib(elf_exports + [
                ("crypto_table_abs", (STB_GLOBAL << 4) | STT_OBJECT, SHN_ABS)],
                ("CRYPTOLAB_1.0",)))
        expect_fail("check_exports.py", abs_lib, "crypto_table_abs",
                    "ABS OBJECT outside verdef / check_exports")

        novd_lib = os.path.join(tmp, "libver_noverdef.so")
        with open(novd_lib, "wb") as f:
            f.write(build_elf64_dynlib(elf_exports, ()))
        expect_fail("check_exports.py", novd_lib, "CRYPTOLAB_1.0",
                    "version-like symbol without verdef / check_exports")

        notobj_lib = os.path.join(tmp, "libver_func.so")
        with open(notobj_lib, "wb") as f:
            f.write(build_elf64_dynlib([
                ("crypto_get_alg", (STB_GLOBAL << 4) | STT_FUNC, 13),
                ("crypto_get_algorithms", (STB_GLOBAL << 4) | STT_FUNC, 13),
                ("CRYPTOLAB_1.0", (STB_GLOBAL << 4) | STT_FUNC, SHN_ABS)],
                ("CRYPTOLAB_1.0",)))
        expect_fail("check_exports.py", notobj_lib, "CRYPTOLAB_1.0",
                    "version-named FUNC / check_exports")

        # Clang ASan instrumentation: every instrumented TU carries a
        # common-linkage ___asan_globals_registered registration flag plus
        # undefined __asan_* runtime references. check_globals must excuse
        # exactly that service symbol when the same object shows ASan
        # evidence - never by prefix, never section-wide, never without
        # evidence - and still fail on anything else.
        asan_tu = os.path.join(tmp, "asan_tu.o")
        with open(asan_tu, "wb") as f:
            f.write(build_elf64([
                ("___asan_globals_registered",
                 (STB_GLOBAL << 4) | STT_OBJECT, SHN_COMMON),
                ("__asan_report_load8", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
            ]))
        expect_ok("check_globals.py", asan_tu,
                  "ASan service symbol with evidence / check_globals")

        asan_prod = os.path.join(tmp, "asan_name_prod.o")
        with open(asan_prod, "wb") as f:
            f.write(build_elf64([
                ("___asan_globals_registered",
                 (STB_GLOBAL << 4) | STT_OBJECT, SHN_COMMON),
            ]))
        expect_fail("check_globals.py", asan_prod,
                    "___asan_globals_registered",
                    "ASan service name without instrumentation evidence "
                    "/ check_globals")

        asan_dirty = os.path.join(tmp, "asan_dirty_tu.o")
        with open(asan_dirty, "wb") as f:
            f.write(build_elf64([
                ("___asan_globals_registered",
                 (STB_GLOBAL << 4) | STT_OBJECT, SHN_COMMON),
                ("__asan_report_load8", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
                ("leaky_data", (STB_GLOBAL << 4) | STT_OBJECT, 2),
            ]))
        expect_fail("check_globals.py", asan_dirty, "leaky_data",
                    "ASan evidence must not excuse other globals "
                    "/ check_globals")

        asan_prefix = os.path.join(tmp, "asan_prefix_tu.o")
        with open(asan_prefix, "wb") as f:
            f.write(build_elf64([
                ("__asan_evil_state", (STB_GLOBAL << 4) | STT_OBJECT,
                 SHN_COMMON),
                ("__asan_report_load8", (STB_GLOBAL << 4) | STT_NOTYPE, 0),
            ]))
        expect_fail("check_globals.py", asan_prefix, "__asan_evil_state",
                    "ASan-prefixed non-service symbol / check_globals")

        # Allocation-rule scope (owner decision, README): imported upstream
        # kernels may allocate, CryptoLab's own layer and the harness may not,
        # and the non-allocation rules keep binding every shipped object.
        def put_object(root, rel, symbols):
            full = os.path.join(root, *rel)
            os.makedirs(os.path.dirname(full), exist_ok=True)
            with open(full, "wb") as f:
                f.write(build_coff64(symbols))
            return full

        def scoped(name, rel, symbols):
            root = os.path.join(tmp, name, "CMakeFiles")
            put_object(root, rel, symbols)
            return run("check_noalloc.py", root)

        r = scoped("scope_kernel",
                   ("crypto_kernel_up.dir", "src", "kernels", "up", "core.c.obj"),
                   [("malloc", 0, IMG_SYM_CLASS_EXTERNAL),
                    ("free", 0, IMG_SYM_CLASS_EXTERNAL)])
        assert r.returncode == 0, \
            "upstream kernel allocation must pass, got exit %d\n%s%s" % (
                r.returncode, r.stdout, r.stderr)
        assert "NOTE" in r.stdout and "malloc" in r.stdout, \
            "permitted kernel allocation must still be reported:\n%s" % r.stdout

        for label, rel in (
            ("scope_own", ("crypto_core.dir", "src", "crypto.c.obj")),
            ("scope_harness", ("test_probe.dir", "tests", "test_probe.c.obj")),
            ("scope_glue", ("crypto_kernel_sntrup_adapter.dir", "src",
                            "kernels", "sntrup1277", "adapter-nip.c.obj")),
        ):
            r = scoped(label, rel,
                       [("malloc", 0, IMG_SYM_CLASS_EXTERNAL)])
            assert r.returncode == 1, \
                "%s allocation must FAIL, got exit %d\n%s%s" % (
                    label, r.returncode, r.stdout, r.stderr)
            assert "malloc" in r.stdout, \
                "%s: expected malloc in output, got:\n%s" % (label, r.stdout)

        r = scoped("scope_kernel_abort",
                   ("crypto_kernel_up.dir", "src", "kernels", "up", "x.c.obj"),
                   [("abort", 0, IMG_SYM_CLASS_EXTERNAL)])
        assert r.returncode == 1 and "abort" in r.stdout, \
            "abort in an upstream kernel must still FAIL\n%s%s" % (
                r.stdout, r.stderr)

        # Attribution is by source path, not by target name: a future
        # src/foundation/upstream/ import is upstream code, and an object that
        # cannot be attributed to a known group is held to the strictest
        # reading instead of quietly landing in the lenient harness class.
        r = scoped("scope_foundation",
                   ("foundation_hacl.dir", "src", "foundation", "upstream",
                    "hacl", "hash.c.obj"),
                   [("malloc", 0, IMG_SYM_CLASS_EXTERNAL),
                    ("calloc", 0, IMG_SYM_CLASS_EXTERNAL)])
        assert r.returncode == 0 and "NOTE" in r.stdout \
            and "calloc" in r.stdout, \
            "allocation in a src/foundation/upstream/ object must pass as " \
            "upstream and be reported:\n%s%s" % (r.stdout, r.stderr)

        # The Foundation wrapper and common layer is CryptoLab's own code even
        # though it sits next to the imports: it must keep the allocation ban.
        r = scoped("scope_foundation_wrappers",
                   ("foundation_wrappers.dir", "src", "foundation", "wrappers",
                    "hacl_hash.c.obj"),
                   [("malloc", 0, IMG_SYM_CLASS_EXTERNAL)])
        assert r.returncode == 1 and "malloc" in r.stdout, \
            "allocation in a src/foundation/wrappers object must FAIL, the " \
            "wrapper is own code\n%s%s" % (r.stdout, r.stderr)

        r = scoped("scope_foundation_common",
                   ("foundation_common.dir", "src", "foundation", "common",
                    "cf_util.c.obj"),
                   [("calloc", 0, IMG_SYM_CLASS_EXTERNAL)])
        assert r.returncode == 1 and "calloc" in r.stdout, \
            "allocation in a src/foundation/common object must FAIL, the " \
            "common module is own code\n%s%s" % (r.stdout, r.stderr)

        r = scoped("scope_unattributed",
                   ("mystery.dir", "src", "other", "thing.c.obj"),
                   [("malloc", 0, IMG_SYM_CLASS_EXTERNAL)])
        assert r.returncode == 1 and "malloc" in r.stdout, \
            "an unattributable object must not inherit the harness " \
            "leniency\n%s%s" % (r.stdout, r.stderr)

        def scoped_globals(name, entries):
            root = os.path.join(tmp, name, "CMakeFiles")
            for rel, symbols in entries:
                put_object(root, rel, symbols)
            return run("check_globals.py", root)

        dirty = [("leaky_data", 2, IMG_SYM_CLASS_EXTERNAL)]
        clean = [("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)]
        own_clean = (("crypto_core.dir", "src", "crypto.c.obj"), clean)

        r = scoped_globals("glob_foundation", [own_clean,
                                               (("foundation_x.dir", "src",
                                                 "foundation", "upstream",
                                                 "x", "x.c.obj"),
                                                dirty)])
        assert r.returncode == 1 and "leaky_data" in r.stdout, \
            "src/foundation/upstream objects must stay inside the " \
            "mutable-global ban\n%s%s" % (r.stdout, r.stderr)

        r = scoped_globals("glob_foundation_own",
                           [own_clean,
                            (("foundation_cf.dir", "src", "foundation",
                              "common", "cf_util.c.obj"), dirty)])
        assert r.returncode == 1 and "leaky_data" in r.stdout, \
            "src/foundation/common objects are own code and must be inside " \
            "the mutable-global ban\n%s%s" % (r.stdout, r.stderr)

        r = scoped_globals("glob_harness", [own_clean,
                                            (("test_probe.dir", "tests",
                                              "test_probe.c.obj"), dirty)])
        assert r.returncode == 0, \
            "harness objects are not shipped, the globals ban must not bind " \
            "them\n%s%s" % (r.stdout, r.stderr)

        # ---- D-8 portability gate: the entry-point contract -----------------
        # The gate reads the build's own compile database, so what happens when
        # that record is missing, and when an object is not explained by it, has
        # to be pinned from outside the gate's own --selftest: an unevaluated
        # configuration is never a pass, and a hardware-dependent path that the
        # build really compiles always is a failure.
        empty = os.path.join(tmp, "port_empty")
        os.makedirs(os.path.join(empty, "CMakeFiles"))
        r = run("check_portability.py", empty)
        assert r.returncode == 1 and "INCONCLUSIVE" in r.stdout, (
            "a tree without compile_commands.json must be reported "
            "inconclusive, never clean: " + r.stdout + r.stderr)

        live = os.path.join(tmp, "port_live")
        src_dir = os.path.join(live, "src", "kernels", "up")
        os.makedirs(os.path.join(live, "CMakeFiles"))
        os.makedirs(src_dir)
        bad = os.path.join(src_dir, "bad.c").replace(os.sep, "/")
        with open(bad, "w", encoding="utf-8") as f:
            f.write("extern int _mm256_noop(int);\n"
                    "int cf_bad(void) { return _mm256_noop(1); }\n")
        # The gate evaluates the active configuration by preprocessing, so this
        # control needs a real compiler; the rest of the harness does not.
        cc = next((c for c in ("gcc", "clang", "cc") if shutil.which(c)), None)
        if cc is None:
            print("NOTE portability live-code control skipped: no C compiler")
        else:
            with open(os.path.join(live, "compile_commands.json"), "w",
                      encoding="utf-8") as f:
                json.dump([{"directory": live.replace(os.sep, "/"),
                            "command": cc + " -c " + bad, "file": bad}], f)
            r = run("check_portability.py", live)
            assert r.returncode == 1 and "NON-PORTABLE" in r.stdout, (
                "hardware-dependent code in the active configuration must FAIL: "
                + r.stdout + r.stderr)

        # An object the recorded commands do not explain must not shrink the
        # audited surface to nothing.
        obj_dir = os.path.join(live, "CMakeFiles", "crypto_sneaky.dir",
                               "src", "kernels", "evil")
        os.makedirs(obj_dir)
        with open(os.path.join(obj_dir, "evil.c.obj"), "wb") as f:
            f.write(b"\x00\x00\x00not-really-an-object")
        r = run("check_portability.py", live)
        assert r.returncode == 1 and "UNATTRIBUTABLE" in r.stdout, (
            "a build object without a recorded compile command must FAIL: "
            + r.stdout + r.stderr)

        # ---- RD-1 / D-3: the test-only oracle stays out of the library -------
        # Monocypher's public names start with crypto_, which is a permitted
        # CryptoLab prefix, so the namespace rule cannot see them. The exclusion
        # is a separate rule driven by the oracle manifest, and both of its
        # directions are pinned here against a staged build tree.
        oracle_names = check_static_link.oracle_symbols()
        assert oracle_names, \
            "tests/oracle/*/ORACLE_MANIFEST.json must pin the oracle symbols"
        leaky = sorted(oracle_names)[0]
        olink = os.path.join(tmp, "oracle_link", "CMakeFiles",
                             "crypto_sneaky.dir", "src", "kernels", "evil")
        os.makedirs(olink)
        oracle_obj = os.path.join(olink, "monocypher.c.obj")
        empty_baseline = os.path.join(tmp, "baseline_empty.json")
        with open(empty_baseline, "w", encoding="utf-8") as f:
            json.dump({"namespaces": []}, f)
        with open(oracle_obj, "wb") as f:
            f.write(build_coff64([(leaky, 1, IMG_SYM_CLASS_EXTERNAL)]))
        r = run("check_static_link.py", os.path.join(tmp, "oracle_link"),
                empty_baseline)
        assert r.returncode == 1 and "ORACLE-SYMBOL" in r.stdout, (
            "an oracle symbol defined by a library object must FAIL: "
            + r.stdout + r.stderr)
        # Positive twin: the same tree with a CryptoLab-prefixed name that the
        # manifest does not list must pass, so the rule is not failing by
        # construction.
        with open(oracle_obj, "wb") as f:
            f.write(build_coff64([("cf_" + leaky, 1, IMG_SYM_CLASS_EXTERNAL)]))
        r = run("check_static_link.py", os.path.join(tmp, "oracle_link"),
                empty_baseline)
        assert r.returncode == 0, (
            "a non-oracle symbol in the same staged tree must PASS: "
            + r.stdout + r.stderr)

        # The import itself has to stay byte-identical, and a deleted pin has to
        # fail instead of leaving the rule unchecked.
        orepo = os.path.join(tmp, "oracle_repo")
        kernel_dir = os.path.join(orepo, "src", "kernels")
        oracle_rel = verify_sha256.ORACLE_MANIFESTS[0].split("/")
        oracle_dir = os.path.join(orepo, *oracle_rel[:-1])
        os.makedirs(oracle_dir)
        os.makedirs(kernel_dir, exist_ok=True)
        with open(os.path.join(kernel_dir, "EXTRACTION_MANIFEST.json"), "w",
                  encoding="utf-8") as f:
            json.dump({"files": []}, f)
        for pm_rel in verify_sha256.PATCH_MANIFESTS:
            pm = os.path.join(orepo, *pm_rel.split("/"))
            os.makedirs(os.path.dirname(pm), exist_ok=True)
            with open(pm, "w", encoding="utf-8") as f:
                json.dump({"files": []}, f)
        body = b"verbatim upstream file\n"
        with open(os.path.join(oracle_dir, "LICENCE.md"), "wb") as f:
            f.write(body)
        pin = {"scope": "test-only", "import": {"files": [{
            "path": "LICENCE.md", "sha256": hashlib.sha256(body).hexdigest(),
            "bytes": len(body)}]}}
        oman = os.path.join(oracle_dir, oracle_rel[-1])
        with open(oman, "w", encoding="utf-8") as f:
            json.dump(pin, f)
        expect_ok("verify_sha256.py", orepo, "intact oracle import")
        pin["import"]["files"][0]["sha256"] = "0" * 64
        with open(oman, "w", encoding="utf-8") as f:
            json.dump(pin, f)
        expect_fail("verify_sha256.py", orepo, "ORACLE HASH MISMATCH",
                    "oracle import that no longer matches its pin")
        os.remove(oman)
        expect_fail("verify_sha256.py", orepo, "MISSING ORACLE MANIFEST",
                    "deleted oracle pin")

        # ---- owner decision 6 (2026-12-06): no gate may read stale artifacts --
        # A gate that inspects a build tree answers about the objects on disk,
        # and nothing in an object records the source that produced it. So the
        # freshness preflight (tests/gate_artifacts.py) must stop the check when
        # the tree cannot be tied to this checkout: a half-failed preparation, a
        # cleanup that could not remove the old objects, a reconfigured set of
        # flags. Staged here as real trees, because the property is about the
        # tree, not about an object image.
        repo_dir = os.path.dirname(HERE).replace(os.sep, "/")
        NO_TOOL = sys.executable + ".nope"

        def stage_tree(name, home, with_db=True, tool=NO_TOOL, obj_newer=True,
                       db_rows=None):
            """A configured-looking build tree holding one clean object."""
            tree = os.path.join(tmp, name)
            src = os.path.join(tree, "src", "fresh.c")
            obj = os.path.join(tree, "CMakeFiles", "crypto_fresh.dir",
                               "src", "fresh.c.obj")
            os.makedirs(os.path.dirname(obj), exist_ok=True)
            os.makedirs(os.path.dirname(src), exist_ok=True)
            wlines(src, ["int cf_fresh(void) { return 0; }"])
            with open(obj, "wb") as f:
                f.write(build_coff64([("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)]))
            cache = ["CMAKE_HOME_DIRECTORY:INTERNAL=" + home,
                     "CMAKE_GENERATOR:INTERNAL=Ninja"]
            if tool:
                cache.append("CMAKE_MAKE_PROGRAM:FILEPATH=" + tool)
            wlines(os.path.join(tree, "CMakeCache.txt"), cache)
            if with_db:
                if db_rows is None:
                    db_rows = [{
                        "directory": "@TREE@",
                        "command": "cc -c -o @OBJ@ @SRC@",
                        "file": "@SRC@"}]
                subs = {"@TREE@": tree.replace(os.sep, "/"),
                        "@OBJ@": obj.replace(os.sep, "/"),
                        "@SRC@": src.replace(os.sep, "/")}

                def fill(value):
                    if isinstance(value, str):
                        for k, v in subs.items():
                            value = value.replace(k, v)
                        return value
                    if isinstance(value, dict):
                        return {k: fill(v) for k, v in value.items()}
                    if isinstance(value, list):
                        return [fill(v) for v in value]
                    return value

                with open(os.path.join(tree, "compile_commands.json"), "w",
                          encoding="utf-8") as f:
                    json.dump(fill(db_rows), f)
            old_ts, new_ts = 1600000000, 1700000000
            os.utime(src, (old_ts if obj_newer else new_ts,) * 2)
            os.utime(obj, (new_ts if obj_newer else old_ts,) * 2)
            return os.path.join(tree, "CMakeFiles")

        # The same tree addressed as the build directory rather than as its
        # object root: a gate must not mistake the shape of the argument for an
        # absent cache, or every hand-run check would skip the preflight.
        stale_root = stage_tree("tree_stale_root", repo_dir, obj_newer=False)
        expect_fail("check_globals.py", os.path.dirname(stale_root),
                    "STALE OBJECTS",
                    "the build directory passed directly, not its CMakeFiles")

        stale = stage_tree("tree_stale", repo_dir, obj_newer=False)
        expect_fail("check_globals.py", stale, "STALE OBJECTS",
                    "an object older than the source recorded for it")
        expect_fail("check_noalloc.py", stale, "STALE OBJECTS",
                    "the same tree through the allocation gate")

        fresh = stage_tree("tree_fresh", repo_dir)
        r = run("check_globals.py", fresh)
        assert r.returncode == 0, "a fresh tree must PASS, got exit " + str(
            r.returncode) + ": " + r.stdout + r.stderr
        assert "PREFLIGHT NOTE" in r.stdout, (
            "an unavailable build tool must be reported as a coverage gap in the "
            "strongest signal, not silently: " + r.stdout)
        # "PREFLIGHT NOTE" alone is printed for every staged tree (the freshness
        # basis line), so it cannot tell "the tool was asked and said clean" from
        # "this host could not ask". Name the not-queried branch explicitly.
        assert "build-plan check not run" in r.stdout, (
            "the note must say that the build plan was never queried, not just "
            "that some note exists: " + r.stdout)

        nodb = stage_tree("tree_nodb", repo_dir, with_db=False)
        expect_fail("check_globals.py", nodb, "NO COMPILE DATABASE",
                    "cache present but the compile record is missing")

        foreign = stage_tree("tree_foreign", "G:/other/checkout/CryptoLab")
        expect_fail("check_globals.py", foreign, "STALE TREE",
                    "a cache that names a different source tree")

        # The build-plan signal: the tree claims Ninja, and the recorded tool
        # cannot confirm an up-to-date state. That must stop the gate even when
        # every object is newer than its own source, because a flag change looks
        # exactly like a fresh tree to the age check.
        pending = stage_tree("tree_pending", repo_dir, tool=sys.executable)
        expect_fail("check_globals.py", pending, "STALE BUILD PLAN",
                    "a build tool that does not confirm an up-to-date tree")

        # The third build-plan verdict, "clean", had no control: every staged
        # tree above names an unavailable tool, so the dry run was never
        # actually executed. Without this one, "the tool says there is nothing
        # to do" and "this host could not ask" differ only by one note line, and
        # a preflight that always degraded to "unknown" would stay green.
        true_tool = shutil.which("true") or shutil.which("true.exe")
        if true_tool is None:
            print("NOTE build-plan clean control skipped: no always-successful "
                  "executable to act as the recorded build tool")
        else:
            clean_plan = stage_tree("tree_tool_clean", repo_dir,
                                    tool=true_tool.replace(os.sep, "/"))
            r = run("check_globals.py", clean_plan)
            assert r.returncode == 0, \
                "an up-to-date tree with an available tool must PASS, got " \
                "exit %d:\n%s%s" % (r.returncode, r.stdout, r.stderr)
            assert "build-plan check not run" not in r.stdout, \
                "the build plan was queried and answered clean, so the " \
                "not-queried note must be gone: " + r.stdout
            assert "freshness basis" in r.stdout, \
                "a clean build-plan verdict still has to state its evidence: " \
                + r.stdout
            r = run("gate_artifacts.py", os.path.dirname(clean_plan))
            assert r.returncode == 0 and "PREFLIGHT_OK" in r.stdout \
                and "build-plan check not run" not in r.stdout, \
                "the standalone preflight must answer clean without the " \
                "not-queried note: " + r.stdout + r.stderr

        # IA-010: a valid but empty, or only partly usable, compile database must
        # not be able to produce PREFLIGHT_OK. Each control below is one of the
        # skips the preflight used to make silently; the pair count is what turns
        # "nothing to check" into "nothing was checked".
        empty_db = stage_tree("tree_empty_db", repo_dir, db_rows=[])
        expect_fail("check_globals.py", empty_db, "EMPTY COMPILE DATABASE",
                    "a valid compile database holding no record at all")

        ghost_obj = stage_tree("tree_ghost_obj", repo_dir)
        tree_of_ghost = os.path.dirname(ghost_obj)
        os.remove(os.path.join(tree_of_ghost, "CMakeFiles", "crypto_fresh.dir",
                               "src", "fresh.c.obj"))
        expect_fail("check_globals.py", ghost_obj, "UNATTRIBUTED BUILD RECORDS",
                    "a recorded object that is not on disk")

        no_cmd = stage_tree("tree_no_cmd", repo_dir, db_rows=[{
            "directory": "@TREE@",
            "command": "cc -c @SRC@",
            "file": "@SRC@"}])
        expect_fail("check_globals.py", no_cmd, "UNATTRIBUTED BUILD RECORDS",
                    "a record whose command names no output object")

        blind = stage_tree("tree_blind", repo_dir, db_rows=[])
        r = run("gate_artifacts.py", blind)
        assert "PREFLIGHT_OK" not in r.stdout, (
            "an unverifiable tree must never print the clean marker: " + r.stdout)

        # IA-012: the standalone portability CLI must not certify a configuration
        # it never evaluated. Both controls keep the preflight satisfied (one
        # attributable, fresh pair) so what fails is the gate's own coverage
        # floor, not the freshness layer in front of it.
        vacuum = stage_tree("tree_port_vacuum", repo_dir, db_rows=[{
            "directory": "@TREE@",
            "command": "cc -c -o @OBJ@ @SRC@.missing",
            "file": "@SRC@"}])
        r = run("check_portability.py", os.path.dirname(vacuum))
        assert r.returncode != 0 and "EMPTY COVERAGE" in r.stdout + r.stderr, (
            "a portability run with no replayed unit must fail: " + r.stdout)

        # A record without a source is now refused by both layers (the freshness
        # preflight and the portability gate), so this control asserts the
        # user-visible property: no coverage summary, non-zero exit.
        norec = stage_tree("tree_port_norec", repo_dir, db_rows=[
            {"directory": "@TREE@", "command": "cc -c -o @OBJ@ @SRC@",
             "file": "@SRC@"},
            {"directory": "@TREE@", "command": "cc -c -o @OBJ@"}])
        r = run("check_portability.py", os.path.dirname(norec))
        out = r.stdout + r.stderr
        assert r.returncode != 0 and "UNATTRIBUTED BUILD RECORDS" in out and \
            "translation unit(s) in the active configuration" not in out, (
            "a compile record without a source must be a problem, not a skip: "
            + out)

        # A directory argument with no cache above it is not a build tree, which
        # is the shape the object-level controls above use: the preflight must
        # stay out of the way instead of inventing a verdict.
        adhoc = os.path.join(tmp, "adhoc_objects", "CMakeFiles")
        obj_dir = os.path.join(adhoc, "crypto_loose.dir", "src")
        os.makedirs(obj_dir, exist_ok=True)
        with open(os.path.join(obj_dir, "loose.c.obj"), "wb") as f:
            f.write(build_coff64([("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)]))
        r = run("check_globals.py", adhoc)
        assert r.returncode == 0 and "STALE" not in r.stdout, (
            "a non-build object directory must not be judged by the preflight: "
            + r.stdout)

        # ---- OQ-7 (IA-017): the test-RNG allowlist is exact, target-bound ---
        # The sanctioned mutable state of src/random.c exists only in the
        # crypto_core_testrng object set, and check_globals may excuse it only
        # there, only by exact name, only with the pin supplied. Every
        # direction is pinned against staged trees: the same symbols in a
        # production target, a neighbour symbol, a stale pin and a pin-less
        # run must all fail.
        pin_path = os.path.join(HERE, "test_rng_allowlist.json")
        with open(pin_path, encoding="utf-8") as f:
            real_pin = json.load(f)
        sanctioned_state = [(s, 2, 3) for s in
                            real_pin["rules"][0]["symbols"]]

        def allow_tree(name, twin_symbols, core_symbols=()):
            root = os.path.join(tmp, name, "CMakeFiles")
            put_object(root, ("crypto_core_testrng.dir", "src", "random.c.obj"),
                       [("ok_text", 1, IMG_SYM_CLASS_EXTERNAL)] + twin_symbols)
            put_object(root, ("crypto_core.dir", "src", "crypto.c.obj"),
                       [("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)] + list(core_symbols))
            return root

        tree_pin = allow_tree("tg_ok", sanctioned_state)
        r = run("check_globals.py", tree_pin, "--allowlist", pin_path)
        assert r.returncode == 0 and "excused 7" in r.stdout, (
            "the sanctioned state in the twin must be excused by the pin: "
            + r.stdout + r.stderr)
        r = run("check_globals.py", tree_pin)
        assert r.returncode == 1 and "crypto_rng_calls" in r.stdout, (
            "without the pin the same sanctioned state must be a violation: "
            + r.stdout + r.stderr)

        tree_cross = allow_tree("tg_cross", sanctioned_state,
                                [("crypto_rng_calls", 2,
                                  IMG_SYM_CLASS_EXTERNAL)])
        r = run("check_globals.py", tree_cross, "--allowlist", pin_path)
        assert r.returncode == 1 and "crypto_core.dir" in r.stdout, (
            "the same state symbol in a production target must FAIL even "
            "while pinned for the twin: " + r.stdout + r.stderr)

        tree_extra = allow_tree("tg_extra", sanctioned_state +
                                [("crypto_rng_evil", 2, 3)])
        r = run("check_globals.py", tree_extra, "--allowlist", pin_path)
        assert r.returncode == 1 and "crypto_rng_evil" in r.stdout, (
            "an unpinned neighbour symbol in the twin must FAIL: "
            + r.stdout + r.stderr)

        stale_pin = os.path.join(tmp, "stale_pin.json")
        mutated = json.loads(json.dumps(real_pin))
        mutated["rules"][0]["symbols"].append("crypto_rng_gone")
        with open(stale_pin, "w", encoding="utf-8") as f:
            json.dump(mutated, f)
        r = run("check_globals.py", tree_pin, "--allowlist", stale_pin)
        assert r.returncode == 1 and "stale allowlist pin" in r.stdout, (
            "a pin naming a symbol that no longer appears must FAIL: "
            + r.stdout + r.stderr)

        tree_absent = os.path.join(tmp, "tg_absent", "CMakeFiles")
        put_object(tree_absent, ("crypto_core.dir", "src", "crypto.c.obj"),
                   [("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)])
        r = run("check_globals.py", tree_absent, "--allowlist", pin_path)
        assert r.returncode == 0 and "dormant" in r.stdout, (
            "a pin whose target is absent is dormant, not a failure: "
            + r.stdout + r.stderr)

        bad_pin = os.path.join(tmp, "missing_pin.json")
        r = run("check_globals.py", tree_pin, "--allowlist", bad_pin)
        assert r.returncode == 1 and "allowlist file not found" in r.stdout, (
            "a missing allowlist file must be a hard FAIL: " + r.stdout
            + r.stderr)

        # ---- OQ-7 (IA-017): the isolation gate vs accidental shipping -------
        # Staged build trees carry the records the gate reads: cache, compile
        # database with -D flags, Unix archives, install script. The shared-
        # image branch is not staged here (the export predicate it reuses has
        # its own selftest and the branch runs on every real Windows matrix
        # tree); everything else is pinned in both directions.
        NO_TOOL = sys.executable + ".nope"
        repo_dir = os.path.dirname(HERE)

        def build_archive(members):
            """Minimal GNU ar archive: members = [(name, payload)] with short
            names only (every control member name fits in 16 bytes)."""
            out = bytearray(b"!<arch>\n")
            for name, payload in members:
                field = (name + "/").ljust(16)[:16]
                hdr = field.encode("ascii") + b"0".ljust(12) + b"0".ljust(6) \
                    + b"0".ljust(6) + b"0".ljust(8)
                hdr += b"%-10d" % len(payload) + b"\x60\x0a"
                out += hdr + payload
                if len(payload) % 2:
                    out += b"\n"
            return bytes(out)

        hook_names = [
            "crypto_test_rng_fail_next", "crypto_test_rng_fail_after",
            "crypto_test_rng_clear_faults", "crypto_test_rng_count",
            "crypto_test_rng_set_seed", "crypto_test_rng_set_pattern",
            "crypto_test_rng_system"]

        def twin_object_payload():
            # hooks in .text (class 2), sanctioned state in .data (class 3):
            # the composition a real crypto_core_testrng random.c.obj has.
            return build_coff64(
                [(n, 1, IMG_SYM_CLASS_EXTERNAL) for n in hook_names]
                + [(n, 2, 3) for n in real_pin["rules"][0]["symbols"]])

        def stage_rng_tree(name, rng_on, prod_define=False, hooks_in_prod=False,
                           with_twin=True, test_archive=True,
                           install_leak=False):
            tree = os.path.join(tmp, name)
            src = os.path.join(tree, "src", "random.c")
            core_obj = os.path.join(tree, "CMakeFiles", "crypto_core.dir",
                                    "src", "random.c.obj")
            os.makedirs(os.path.dirname(core_obj), exist_ok=True)
            os.makedirs(os.path.dirname(src), exist_ok=True)
            wlines(src, ["int cf_fresh(void) { return 0; }"])
            with open(core_obj, "wb") as f:
                f.write(build_coff64([("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)]))
            rows = []
            core_flags = " -DCRYPTO_TEST_RNG" if prod_define else ""
            rows.append({"directory": tree.replace(os.sep, "/"),
                         "command": "cc -c -o @CORE@ @SRC@".replace(
                             "@CORE@", core_obj.replace(os.sep, "/")).replace(
                             "@SRC@", src.replace(os.sep, "/")) + core_flags,
                         "file": src.replace(os.sep, "/")})
            if with_twin:
                twin_obj = os.path.join(tree, "CMakeFiles",
                                        "crypto_core_testrng.dir", "src",
                                        "random.c.obj")
                os.makedirs(os.path.dirname(twin_obj), exist_ok=True)
                with open(twin_obj, "wb") as f:
                    f.write(build_coff64([("ok_func", 1,
                                           IMG_SYM_CLASS_EXTERNAL)]))
                rows.append({"directory": tree.replace(os.sep, "/"),
                             "command": "cc -c -DCRYPTO_TEST_RNG -o @T@ @S@"
                             .replace("@T@", twin_obj.replace(os.sep, "/"))
                             .replace("@S@", src.replace(os.sep, "/")),
                             "file": src.replace(os.sep, "/")})
            with open(os.path.join(tree, "compile_commands.json"), "w",
                      encoding="utf-8") as f:
                json.dump(rows, f)
            wlines(os.path.join(tree, "CMakeCache.txt"), [
                "CMAKE_HOME_DIRECTORY:INTERNAL=" + repo_dir,
                "CMAKE_GENERATOR:INTERNAL=Ninja",
                "CMAKE_MAKE_PROGRAM:FILEPATH=" + NO_TOOL,
                "CRYPTO_TEST_RNG:BOOL=%s" % ("ON" if rng_on else "OFF"),
                "CRYPTO_BUILD_TESTS:BOOL=ON"])
            os.makedirs(os.path.join(tree, "static"), exist_ok=True)
            prod_members = [("random.c.obj", build_coff64(
                [("ok_func", 1, IMG_SYM_CLASS_EXTERNAL)]
                + ([(n, 1, IMG_SYM_CLASS_EXTERNAL) for n in hook_names]
                   if hooks_in_prod else [])))]
            with open(os.path.join(tree, "static", "libcryptolab.a"), "wb") as f:
                f.write(build_archive(prod_members))
            if rng_on:
                if test_archive:
                    with open(os.path.join(tree, "static",
                                           "libcryptolab_testrng.a"),
                              "wb") as f:
                        f.write(build_archive(
                            [("random.c.obj", twin_object_payload())]))
            os.makedirs(os.path.join(tree, "shared"), exist_ok=True)
            install_text = "# install script\n"
            if install_leak:
                install_text += ("file(INSTALL DESTINATION \"${CMAKE_INSTALL_PREFIX}"
                                 "/lib\" TYPE STATIC_LIBRARY FILES "
                                 "\"${CMAKE_CURRENT_LIST_DIR}/static/"
                                 "libcryptolab_testrng.a\")\n")
            wlines(os.path.join(tree, "cmake_install.cmake"),
                   [install_text.rstrip("\n")])
            return tree

        good = stage_rng_tree("rng_good", rng_on=True)
        r = run("check_test_rng_isolation.py", "--build-dir", good)
        assert r.returncode == 0 and "CHECK_TEST_RNG_ISOLATION_OK" in r.stdout, (
            "a correct sanctioned tree must PASS: " + r.stdout + r.stderr)
        assert "PREFLIGHT NOTE" in r.stdout, (
            "the staged tree must report its freshness basis: " + r.stdout)

        hooks = stage_rng_tree("rng_hooks", rng_on=True, hooks_in_prod=True)
        r = run("check_test_rng_isolation.py", "--build-dir", hooks)
        assert r.returncode == 1 and "defines forbidden symbol" in r.stdout, (
            "hooks defined by a production-archive member must FAIL: "
            + r.stdout + r.stderr)

        defined = stage_rng_tree("rng_define", rng_on=True, prod_define=True)
        r = run("check_test_rng_isolation.py", "--build-dir", defined)
        assert r.returncode == 1 and "PRODUCTION DEFINITION" in r.stdout, (
            "a crypto_core record carrying the test definition must FAIL: "
            + r.stdout + r.stderr)

        missing = stage_rng_tree("rng_missing", rng_on=True,
                                 test_archive=False)
        r = run("check_test_rng_isolation.py", "--build-dir", missing)
        assert r.returncode == 1 and "test archive is missing" in r.stdout, (
            "a sanctioned build without the twin archive must FAIL: "
            + r.stdout + r.stderr)

        offwin = stage_rng_tree("rng_offwin", rng_on=False, with_twin=True,
                                test_archive=False)
        r = run("check_test_rng_isolation.py", "--build-dir", offwin)
        assert r.returncode == 1 and "outside a sanctioned" in r.stdout, (
            "twin records outside a sanctioned build must FAIL: "
            + r.stdout + r.stderr)

        leak = stage_rng_tree("rng_leak", rng_on=False, with_twin=False,
                              test_archive=False, install_leak=True)
        r = run("check_test_rng_isolation.py", "--build-dir", leak)
        assert r.returncode == 1 and "name the test artifact" in r.stdout, (
            "an install script naming the twin artifact must FAIL: "
            + r.stdout + r.stderr)

        off = stage_rng_tree("rng_off", rng_on=False, with_twin=False,
                             test_archive=False)
        r = run("check_test_rng_isolation.py", "--build-dir", off)
        assert r.returncode == 0 and "CHECK_TEST_RNG_ISOLATION_OK" in r.stdout, (
            "a clean non-test-RNG tree must PASS: " + r.stdout + r.stderr)

    # The installed-SDK package-file rule, controlled without a build tree: a
    # complete set and CMake's own per-config companion must be accepted, a stray
    # module, a missing core file and a split directory must each be rejected.
    core = ["lib/cmake/CryptoLab/CryptoLabConfig.cmake",
            "lib/cmake/CryptoLab/CryptoLabConfigVersion.cmake",
            "lib/cmake/CryptoLab/CryptoLabTargets.cmake"]
    good, _ = check_install_sdk.classify_package_files(
        core + ["lib/cmake/CryptoLab/CryptoLabTargets-release.cmake"])
    assert good, "the per-config target companion is part of the package: " + _
    good, _ = check_install_sdk.classify_package_files(core)
    assert good, "a complete package set must PASS: " + _
    for what, pkg in (
            ("a stray find-module", core + ["lib/cmake/CryptoLab/FindZlib.cmake"]),
            ("a missing CryptoLabConfig.cmake", core[1:]),
            ("a missing targets file", core[:2]),
            ("two cmake directories",
             core + ["lib64/cmake/CryptoLab/CryptoLabTargets-debug.cmake"]),
            ("an empty package dir", [])):
        good, msg = check_install_sdk.classify_package_files(pkg)
        assert not good, "%s must FAIL the SDK set check" % what

    # Which license addenda an installed SDK ships follows the registry
    # composition: a configuration that does not link a kernel must not ship its
    # grant record, and one that does must not drop it. Controlled without a build
    # tree, both directions, plus the completeness of the table itself -- an
    # addendum dir that is not in ADDENDA would be installed by nobody and missed
    # by the gate.
    names = sorted(name for name, _kernel in check_install_sdk.ADDENDA)
    dirs = sorted(d for d in os.listdir(os.path.join(
        check_install_sdk.ROOT, "licenses", "upstream"))
        if os.path.isdir(os.path.join(check_install_sdk.ROOT, "licenses",
                                      "upstream", d)))
    assert names == dirs, "licenses/upstream and the addenda table disagree: %s " \
        "vs %s" % (names, dirs)
    allk = ["mlkem", "mldsa", "slh", "sntrup"]
    full = check_install_sdk.addenda_activity(allk, True)
    assert all(full.values()), "the full registry ships every addendum: %s" % full
    for kernel, comp in (("slh", "slhdsa-c"), ("sntrup", "sntrup1277")):
        part = check_install_sdk.addenda_activity(
            [k for k in allk if k != kernel], True)
        assert not part[comp], "with the %s kernel off, licenses/upstream/%s must " \
            "not be installed" % (kernel, comp)
        assert part["krml"], "dropping %s must not drop the krml texts" % kernel
    nohacl = check_install_sdk.addenda_activity(allk, False)
    assert not nohacl["krml"] and nohacl["slhdsa-c"] and nohacl["sntrup1277"], (
        "the krml texts belong to the HACL* component, the kernel records do "
        "not: %s" % nohacl)
    assert not any(check_install_sdk.addenda_activity([], False).values()), (
        "a composition with no kernel and no Foundation ships no addendum")

    # The package gate builds its consumer the way the library itself was built.
    # Dropping that inheritance is invisible in a tree configured with defaults
    # and fatal on a host whose clang driver selects the ABI through
    # --target=<triple>: the consumer then links a foreign runtime and the
    # failure reads as a defect of the package. Pinned without a build tree.
    pkg_work = tempfile.mkdtemp(prefix="cryptolab-infra-pkg-")
    try:
        cfg, _ = check_package_config.consumer_project(
            pkg_work, os.path.join(pkg_work, "sdk"), "crypto", "cmake", "Ninja",
            "cc", "--target=x86_64-w64-mingw32")
        assert "-DCMAKE_C_FLAGS=--target=x86_64-w64-mingw32" in cfg, (
            "the consumer must carry the tested tree's C flags: %s" % cfg)
        assert "-DCMAKE_C_COMPILER=cc" in cfg and "-G" in cfg, (
            "the consumer must carry the tested tree's compiler and generator:"
            " %s" % cfg)
        cfg, _ = check_package_config.consumer_project(
            pkg_work, os.path.join(pkg_work, "sdk"), "crypto", "cmake", "Ninja",
            "cc", "")
        assert not any(a.startswith("-DCMAKE_C_FLAGS=") for a in cfg), (
            "a tree that recorded no C flags must not inject an empty override:"
            " %s" % cfg)
    finally:
        shutil.rmtree(pkg_work, ignore_errors=True)

    print("INFRA_NEGATIVE_OK")

    return 0


if __name__ == "__main__":
    sys.exit(main())
