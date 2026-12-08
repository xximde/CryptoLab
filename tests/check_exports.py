"""Static check: the shared library must export EXACTLY crypto_get_alg and
crypto_get_algorithms and nothing else.

PE: parses the export directory of the DLL directly.
ELF: parses .dynsym section entries, counting only what the dynamic linker
itself would publish - a defined (not UND) GLOBAL or WEAK symbol with DEFAULT
visibility - and excusing the version-definition service symbols the linker
adds per version definition (GLOBAL OBJECT at SHN_ABS named after the version,
backed by a .gnu.version_d section). Imports, local and hidden symbols and
version metadata are not exports, in either direction.

This is the only export predicate in the project: scripts/verify_matrix.sh asks
this file for the published set instead of re-deriving it from tool text, so the
two views cannot disagree the way the previous readelf Type-only filter did.

Usage: check_exports.py [--list] <shared-library-file>
       check_exports.py --selftest
Exit status: 0 contract satisfied, 1 contract violated, 2 usage or parse error.
--list prints the resolved export names for the caller's log; the verdict is the
same either way.
"""
import struct
import sys

EXPECTED = {"crypto_get_alg", "crypto_get_algorithms"}


def pe_export_names(data):
    if len(data) < 0x40:
        raise ValueError("PE header truncated")
    dos_e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    if not 0 < dos_e_lfanew <= len(data) - 4:
        raise ValueError("e_lfanew 0x%x points outside the file" % dos_e_lfanew)
    if data[dos_e_lfanew:dos_e_lfanew + 4] != b"PE\x00\x00":
        raise ValueError("not a PE image")
    coff = dos_e_lfanew + 4
    (machine, n_sections, _ts, _sym, _nsyms, opt_size, _chars) = \
        struct.unpack_from("<HHIIIHH", data, coff)
    opt = coff + 20
    magic = struct.unpack_from("<H", data, opt)[0]
    if magic == 0x20B:      # PE32+
        dd_off = opt + 112
    elif magic == 0x10B:    # PE32
        dd_off = opt + 96
    else:
        raise ValueError("unknown optional header magic 0x%x" % magic)
    exp_rva, exp_size = struct.unpack_from("<II", data, dd_off)
    if exp_rva == 0:
        return []

    secs = []
    table_off = coff + 20 + opt_size
    for i in range(n_sections):
        off = table_off + i * 40
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, off + 8)
        secs.append((vaddr, max(vsize, rawsize), rawptr))

    def rva2off(rva):
        for (vaddr, size, rawptr) in secs:
            if vaddr <= rva < vaddr + size:
                return rawptr + (rva - vaddr)
        raise ValueError("RVA 0x%x not mapped" % rva)

    d = rva2off(exp_rva)
    (_flags, _ts, _maj, _min, _name_rva, _base, n_funcs, n_names,
     addr_funcs_rva, addr_names_rva, _addr_ord) = struct.unpack_from(
        "<IIHHIIIIIII", data, d)
    names_off = rva2off(addr_names_rva)
    out = []
    for i in range(n_names):
        (nrva,) = struct.unpack_from("<I", data, names_off + 4 * i)
        noff = rva2off(nrva)
        end = data.find(b"\x00", noff)
        out.append(data[noff:end].decode("ascii", "replace"))
    # Export-directory size sanity: all names must be inside exp_size.
    if len(out) > 65536:
        raise ValueError("implausible export count")
    return out


SHT_DYNSYM = 11
SHT_GNU_VERDEF = 0x6FFFFFFD
SHN_UNDEF = 0
SHN_ABS = 0xFFF1
STB_LOCAL = 0
STB_GLOBAL = 1
STB_WEAK = 2
STT_FUNC = 2
STT_OBJECT = 1


def elf_verdef_names(data, end, shdr, e_shnum, read_str):
    """All version names defined by SHT_GNU_verdef sections."""
    names = set()
    for i in range(e_shnum):
        (sh_name, sh_type, sh_flags, sh_addr, sh_off, sh_size,
         sh_link, sh_info, sh_align, sh_entsize) = shdr(i)
        if sh_type != SHT_GNU_VERDEF or sh_link == 0:
            continue
        str_off = shdr(sh_link)[4]
        off = sh_off
        sec_end = sh_off + sh_size
        while off + 20 <= sec_end:
            (_ver, _flags, _ndx, vd_cnt, _hash, vd_aux, vd_next) = \
                struct.unpack_from(end + "HHHHIII", data, off)
            if vd_aux < 20:
                break
            aux = off + vd_aux
            for _ in range(vd_cnt):
                if aux + 8 > sec_end:
                    break
                (vda_name, vda_next) = struct.unpack_from(end + "II", data, aux)
                names.add(read_str(str_off + vda_name))
                if vda_next == 0:
                    break
                aux += vda_next
            if vd_next == 0:
                break
            off += vd_next
    return names


def elf_export_names(data):
    if data[:4] != b"\x7fELF":
        raise ValueError("not an ELF image")
    is64 = data[4] == 2
    little = data[5] == 1
    end = "<" if little else ">"
    shentsize = 64 if is64 else 40
    if data[5] not in (1, 2) or data[4] not in (1, 2):
        raise ValueError("ELF class or data encoding is not ELFCLASS32/64 with "
                         "a defined byte order")
    if len(data) < shentsize + 1:
        raise ValueError("ELF header truncated")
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
    if e_shoff == 0 or e_shnum == 0 or e_shentsize < shentsize:
        raise ValueError("ELF section header table is missing or uses an "
                         "undersized entry")
    if e_shoff + e_shnum * e_shentsize > len(data):
        raise ValueError("ELF section header table runs past the end of the file")
    if e_shstrndx >= e_shnum:
        raise ValueError("ELF shstrtab index %d is out of range" % e_shstrndx)

    def shdr(i):
        off = e_shoff + i * e_shentsize
        if off + shentsize > len(data):
            raise ValueError("section header %d runs past the end of the file" % i)
        if is64:
            return struct.unpack_from(end + "IIQQQQIIQQ", data, off)
        return struct.unpack_from(end + "IIIIIIIIII", data, off)

    def read_str(off):
        endpos = data.find(b"\x00", off)
        if endpos < 0:
            raise ValueError("ELF string at 0x%x has no terminator in the file"
                             % off)
        return data[off:endpos].decode("ascii", "replace")

    verdef_names = elf_verdef_names(data, end, shdr, e_shnum, read_str)
    out = []
    for i in range(e_shnum):
        (sh_name, sh_type, sh_flags, sh_addr, sh_off, sh_size,
         sh_link, sh_info, sh_align, sh_entsize) = shdr(i)
        # Only .dynsym counts as the exported interface.
        if sh_type != SHT_DYNSYM:
            continue
        strhdr = shdr(sh_link)
        n = sh_size // sh_entsize if sh_entsize else 0
        for j in range(n):
            off = sh_off + j * sh_entsize
            if is64:
                (st_name, st_info, st_other, st_shndx, st_value, st_size) = \
                    struct.unpack_from(end + "IBBHQQ", data, off)
            else:
                (st_name, st_value, st_size, st_info, st_other, st_shndx) = \
                    struct.unpack_from(end + "IIIBBH", data, off)
            if st_shndx == 0:  # undefined
                continue
            if (st_info >> 4) not in (1, 2):  # GLOBAL, WEAK
                continue
            vis = st_other & 3
            if vis != 0:  # not DEFAULT visibility
                continue
            name = read_str(strhdr[4] + st_name)
            # ELF version-definition service symbol: the linker emits one
            # dynsym entry per version definition (e.g. CRYPTOLAB_1.0) as a
            # GLOBAL OBJECT at SHN_ABS named exactly after the version. It
            # is linker metadata, not an export. Excuse exactly that
            # pattern when the name is backed by a verdef definition; any
            # other OBJECT/ABS symbol is still reported.
            if (name in verdef_names and st_shndx == SHN_ABS
                    and (st_info >> 4) == STB_GLOBAL
                    and (st_info & 0xf) == STT_OBJECT):
                continue
            out.append(name)
    return out


def parse_exports(data):
    """The exported names of one shared artifact, or raises ValueError."""
    if data[:2] == b"MZ":
        return pe_export_names(data)
    if data[:4] == b"\x7fELF":
        return elf_export_names(data)
    raise ValueError("unknown image format")


SHT_STRTAB = 3


def synth_elf(syms, verdef=(), little=True, is64=True):
    """A minimal but real ELF artifact holding only what the predicate reads.

    ``syms`` is [(name, bind, type, visibility, shndx)]; ``verdef`` lists version
    names to declare through a .gnu.version_d section. Built in memory, so the
    control exercises the parser rather than the availability of a cross
    toolchain, and nothing here is a claim about an operating system that could
    load the result.
    """
    end = "<" if little else ">"
    hdr_size = 64 if is64 else 52
    shentsize = 64 if is64 else 40
    symsize = 24 if is64 else 16
    sym_fmt = end + ("IBBHQQ" if is64 else "IIIBBH")
    hdr_fmt = end + ("HHIQQQIHHHHHH" if is64 else "HHIIIIIHHHHHH")
    sh_fmt = end + ("IIQQQQIIQQ" if is64 else "IIIIIIIIII")

    dynstr = b"\x00"
    str_off = {}

    def intern(name):
        nonlocal dynstr
        if name not in str_off:
            str_off[name] = len(dynstr)
            dynstr += name.encode("ascii", "replace") + b"\x00"
        return str_off[name]

    sym_recs = b"\x00" * symsize  # the reserved STN_UNDEF entry
    for (name, bind, typ, vis, shndx) in syms:
        info = (bind << 4) | typ
        if is64:
            sym_recs += struct.pack(sym_fmt, intern(name), info, vis & 3, shndx, 0, 0)
        else:
            sym_recs += struct.pack(sym_fmt, intern(name), 0, 0, info, vis & 3, shndx)
    intern("")  # keeps offset 0, the empty name, a legitimate lookup target

    ver_bytes = b""
    for vname in verdef:
        aux = struct.pack(end + "II", intern(vname), 0)
        ver_bytes += struct.pack(end + "HHHHIII", 1, 0, len(ver_bytes) + 1, 1,
                                 0, 20, 0) + aux

    shnames = b"\x00"
    sh_off = {}

    def shname(name):
        nonlocal shnames
        sh_off[name] = len(shnames)
        shnames += name.encode("ascii", "replace") + b"\x00"
        return sh_off[name]

    for name in (".dynsym", ".dynstr") + ((".gnu.version_d",) if verdef else ()) \
            + (".shstrtab",):
        shname(name)

    tables = [sym_recs, dynstr, ver_bytes, shnames]
    base = hdr_size
    offsets, cursor = [], base
    for blob in tables:
        offsets.append(cursor)
        cursor += len(blob)
    sh_table_off = cursor

    sections = [(sh_off[".dynsym"], SHT_DYNSYM, 0, 0, offsets[0], len(sym_recs),
                 2, 0, 1, symsize),
                (sh_off[".dynstr"], SHT_STRTAB, 0, 0, offsets[1], len(dynstr),
                 0, 0, 1, 0)]
    next_index = 3
    if verdef:
        sections.append((sh_off[".gnu.version_d"], SHT_GNU_VERDEF, 0, 0,
                         offsets[2], len(ver_bytes), 2, len(verdef), 1, 0))
        next_index += 1
    sections.append((sh_off[".shstrtab"], SHT_STRTAB, 0, 0, offsets[3],
                     len(shnames), 0, 0, 1, 0))

    ident = (b"\x7fELF" + bytes([2 if is64 else 1, 1 if little else 2, 1, 0, 0])
             + b"\x00" * 7)
    out = bytearray(ident)
    out += struct.pack(hdr_fmt, 3, 0x3E, 1, 0, 0, sh_table_off, 0, hdr_size, 0,
                       0, shentsize, len(sections) + 1, next_index)
    out += b"\x00" * (base - len(out))
    for blob in tables:
        out += blob
    out += b"\x00" * shentsize  # the SHT_NULL entry
    for row in sections:
        out += struct.pack(sh_fmt, *row)
    assert len(out) == sh_table_off + shentsize * (len(sections) + 1)
    return bytes(out)


def selftest():
    """Negative controls for both readers, with no toolchain and no OS.

    Each case is a whole artifact built here, so the predicate - not the
    availability of readelf - is what is under test: an import, a local symbol,
    a hidden or protected one and version metadata must stay out of the export
    set, and a defined symbol that is really extra must be in it.
    """
    ok = True

    def case(label, want, syms, verdef=(), little=True, is64=True):
        nonlocal ok
        try:
            got = sorted(set(elf_export_names(synth_elf(syms, verdef, little,
                                                       is64))))
        except ValueError as exc:
            print("FAIL %s: %s" % (label, exc))
            ok = False
            return
        if got != sorted(want):
            print("FAIL %s: expected %s, got %s" % (label, sorted(want), got))
            ok = False
        else:
            print("ok %s" % label)

    def func(name, bind=STB_GLOBAL, vis=0, shndx=1):
        return (name, bind, STT_FUNC, vis, shndx)

    base = [func("crypto_get_alg"), func("crypto_get_algorithms")]
    case("selftest: two defined defaults", EXPECTED, base)
    case("control: an undefined FUNC is an import, not an export",
         EXPECTED, base + [func("malloc", shndx=SHN_UNDEF)])
    case("control: a LOCAL defined symbol is not published",
         EXPECTED, base + [func("helper", bind=STB_LOCAL)])
    case("control: HIDDEN and PROTECTED are not published",
         EXPECTED, base + [func("cf_hidden", vis=2), func("cf_prot", vis=1)])
    case("control: an extra defined FUNC is an unexpected export",
         EXPECTED | {"crypto_test_hook"}, base + [func("crypto_test_hook")])
    case("control: a WEAK definition is published",
         EXPECTED | {"weaker"}, base + [func("weaker", bind=STB_WEAK)])
    case("control: the version-definition service symbol is metadata",
         EXPECTED, base + [("CRYPTOLAB_1.0", STB_GLOBAL, STT_OBJECT, 0, SHN_ABS)],
         verdef=("CRYPTOLAB_1.0",))
    case("control: an OBJECT at SHN_ABS with no verdef behind it",
         EXPECTED | {"stray_abs"},
         base + [("stray_abs", STB_GLOBAL, STT_OBJECT, 0, SHN_ABS)])
    for is64 in (True, False):
        for little in (True, False):
            case("control: defined, imported and hidden under %s %s-endian"
                 % ("ELF64" if is64 else "ELF32",
                    "little" if little else "big"), EXPECTED,
                 base + [func("malloc", shndx=SHN_UNDEF), func("cf_h", vis=2)],
                 little=little, is64=is64)
    # A reader that cannot finish the file must say so instead of answering
    # "nothing is exported", which is the one thing this gate may never imply.
    good = synth_elf(base)
    for cut in (40, len(good) // 2, len(good) - 1):
        try:
            elf_export_names(good[:cut])
        except (ValueError, struct.error):
            print("ok control: truncated ELF at %d bytes is refused" % cut)
        else:
            print("FAIL control: truncated ELF at %d bytes parsed" % cut)
            ok = False
    print("CHECK_EXPORTS_SELFTEST " + ("OK" if ok else "FAIL"))
    return 0 if ok else 3


def main():
    argv = sys.argv[1:]
    if "--selftest" in argv:
        return selftest()
    listing = "--list" in argv
    paths = [a for a in argv if not a.startswith("-")]
    if len(paths) != 1:
        print("usage: check_exports.py [--list] <shared-library-file> "
              "[--selftest]", file=sys.stderr)
        return 2
    path = paths[0]
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as e:
        print("CHECK_EXPORTS_UNCHECKED %s: %s" % (path, e), file=sys.stderr)
        return 2
    try:
        exports = parse_exports(data)
    except (ValueError, struct.error) as e:
        print("CHECK_EXPORTS_UNCHECKED %s: %s" % (path, e), file=sys.stderr)
        return 2

    unexpected = sorted(set(exports) - EXPECTED)
    missing = sorted(EXPECTED - set(exports))
    if listing:
        for name in sorted(set(exports)):
            print(name)
    else:
        print("exports (%d): %s" % (len(exports), ", ".join(sorted(exports))))
        for s in unexpected:
            print("FAIL unexpected export: %s" % s)
        for s in missing:
            print("FAIL missing export: %s" % s)
    if unexpected or missing:
        if not listing:
            print("CHECK_EXPORTS_FAIL")
        else:
            print("CHECK_EXPORTS_FAIL: unexpected %s, missing %s"
                  % (unexpected, missing), file=sys.stderr)
        return 1
    if not listing:
        print("CHECK_EXPORTS_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
