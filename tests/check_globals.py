"""Static check: the library must carry no mutable global state. Scans every
library object file (PE COFF x86/x64 or ELF 32/64, either endianness) for
defined symbols (external or static) that live in writable data sections
(.data/.bss/.tls on COFF; SHF_WRITE SHT_PROGBITS/SHT_NOBITS sections, COMMON
and TLS symbols on ELF).

Const tables land in .rdata/.rodata and are fine; on ELF, .data.rel.ro*
(RELRO-protected const tables with relocations) is treated as const. Debug
metadata sections, directives, and the section symbols themselves are
ignored.

An object of unrecognized format, a truncated file, or an empty object set
is a hard FAIL: a silently unchecked object must never pass the audit.

Usage: check_globals.py <CMakeFiles-root or object files...>
"""
import os
import struct
import sys

IMG_SYM_CLASS_EXTERNAL = 2
IMG_SYM_CLASS_STATIC = 3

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


def writable_section(name):
    if not name:
        return False
    if name.startswith(".tls"):
        return True
    return (name.startswith(".data") or name.startswith(".bss"))


def ignored_section(name):
    return any(name.startswith(p) for p in IGNORED_SECTIONS)


def coff_writable_symbols(data):
    """Return ("coff", hits) or (None, None) for unrecognized/truncated data.
    hits: list of (name, section_name) for defined symbols in writable
    sections."""
    if len(data) < 20 or data[:2] not in (b"\x4c\x01", b"\x64\x86"):
        return None, None
    (machine, n_sections, _ts, sym_ptr, n_syms, _opt, _chars) = struct.unpack(
        "<HHIIIHH", data[:20])
    if sym_ptr == 0 or n_syms == 0:
        return None, None
    str_start = sym_ptr + n_syms * 18
    if str_start + 4 > len(data):
        return None, None
    (str_size,) = struct.unpack("<I", data[str_start:str_start + 4])
    if str_start + str_size > len(data):
        return None, None
    # PE string table: offsets in symbol/section records are relative to the
    # table start, i.e. the leading 4-byte size field is part of it.
    strtab = data[str_start:str_start + str_size]

    # Section table
    secs = []
    table_off = 20
    for i in range(n_sections):
        off = table_off + i * 40
        if off + 40 > len(data):
            return None, None
        raw_name = data[off:off + 8].rstrip(b"\x00")
        if raw_name.startswith(b"/"):
            # long section name: offset into string table; the textual
            # offset may be shorter than 4 bytes ("\/4") - zero-pad it
            (so,) = struct.unpack("<I", raw_name[1:].ljust(4, b"\x00"))
            end = strtab.find(b"\x00", so)
            name = strtab[so:end].decode("ascii", "replace")
        else:
            name = raw_name.decode("ascii", "replace")
        secs.append(name)

    hits = []
    i = 0
    while i < n_syms:
        off = sym_ptr + i * 18
        if off + 18 > len(data):
            return None, None
        name_raw = data[off:off + 8]
        if name_raw[:4] == b"\x00\x00\x00\x00":
            (stroff,) = struct.unpack("<I", name_raw[4:8])
            end = strtab.find(b"\x00", stroff)
            name = strtab[stroff:end].decode("ascii", "replace")
        else:
            name = name_raw.rstrip(b"\x00").decode("ascii", "replace")
        (value, sec, typ, cls, aux) = struct.unpack(
            "<IhHBB", data[off + 8:off + 18])
        if sec > 0 and sec <= n_sections and name and not name.startswith("."):
            secname = secs[sec - 1]
            if (not ignored_section(secname)) and writable_section(secname):
                if cls in (IMG_SYM_CLASS_EXTERNAL, IMG_SYM_CLASS_STATIC):
                    hits.append((name, secname))
        i += aux + 1
    return "coff", hits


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
    """Return ("elf", hits) with hits = (name, section_name) for defined
    symbols in writable sections (incl. COMMON and TLS)."""
    _end, secs = elf_sections(data)
    if secs is None:
        return None, None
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

    hits = []
    for (tab_off, tab_size, entsize, link) in symtabs:
        if entsize == 0 or link >= len(secs):
            continue
        str_hdr = secs[link]
        str_off, str_size = str_hdr[4], str_hdr[5]
        n_syms = tab_size // entsize
        for i in range(n_syms):
            off = tab_off + i * entsize
            if ei_class == 2:
                if off + 24 > len(data):
                    return None, None
                (st_name, st_info, _st_other, st_shndx, _st_value,
                 _st_size) = struct.unpack_from("<IBBHQQ", data, off)
            else:
                if off + 16 > len(data):
                    return None, None
                (st_name, _st_value, _st_size, st_info, _st_other,
                 st_shndx) = struct.unpack_from("<IIIBBH", data, off)
            stt = st_info & 0xF
            if stt in (STT_SECTION, STT_FILE):
                continue
            name = elf_symbol_name(data, str_off, str_size, st_name)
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
    return "elf", hits


def library_object_files(root):
    out = []
    for dirpath, _dirs, _files in os.walk(root):
        base = os.path.basename(dirpath)
        if not (base == "crypto_core.dir" or base.startswith("crypto_kernel_")):
            continue
        # Objects live anywhere below the target directory (Ninja mirrors
        # the source-tree layout), not necessarily at its top level.
        for sub, _subdirs, subfiles in os.walk(dirpath):
            for f in subfiles:
                if f.endswith((".o", ".obj")):
                    out.append(os.path.join(sub, f))
    return sorted(set(out))


def main():
    if len(sys.argv) < 2:
        print("usage: check_globals.py <CMakeFiles-root or object files...>")
        return 2
    paths = []
    for arg in sys.argv[1:]:
        if os.path.isdir(arg):
            paths.extend(library_object_files(arg))
        else:
            paths.append(arg)
    if not paths:
        print("FAIL no library objects found (nothing was checked)")
        print("CHECK_GLOBALS_FAIL=1")
        return 1
    bad = 0
    n_coff = n_elf = 0
    for path in paths:
        with open(path, "rb") as f:
            data = f.read()
        fmt, hits = coff_writable_symbols(data)
        if fmt == "coff":
            n_coff += 1
        else:
            fmt, hits = elf_writable_symbols(data)
            if fmt == "elf":
                n_elf += 1
        if fmt is None:
            print("FAIL %s: unrecognized or truncated object format" % path)
            bad += 1
            continue
        for (name, secname) in hits:
            print("FAIL %s: %s in %s" % (path, name, secname))
            bad += 1
    print("checked %d objects (coff %d, elf %d)" % (len(paths), n_coff, n_elf))
    if bad:
        print("CHECK_GLOBALS_FAIL=%d" % bad)
        return 1
    print("CHECK_GLOBALS_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
