"""Static check: the library must not allocate memory, spawn threads, or
abort/exit. Scans every library object file (PE COFF x86/x64 or ELF 32/64,
either endianness) for undefined external symbols referencing
allocation/exit machinery.

An object of unrecognized format, a truncated file, or an empty object set
is a hard FAIL: a silently unchecked object must never pass the audit.

Usage: check_noalloc.py <CMakeFiles-root or object files...>
"""
import os
import struct
import sys

FORBIDDEN = {
    "malloc", "calloc", "realloc", "free", "aligned_alloc", "reallocarray",
    "posix_memalign", "memalign", "_aligned_malloc", "_aligned_free",
    "strdup", "wcsdup", "mmap", "munmap", "mprotect", "sbrk",
    "pthread_create", "pthread_mutex_lock", "pthread_mutex_init",
    "CreateThread", "_beginthreadex", "OpenThread",
    "abort", "exit", "_exit", "quick_exit", "terminate", "signal",
    "setjmp", "longjmp",
    "dlopen", "dlsym", "LoadLibraryA", "LoadLibraryW", "GetProcAddress",
}

IMG_SYM_UNDEFINED = 0
IMG_SYM_CLASS_EXTERNAL = 2

SHT_SYMTAB = 2
STB_GLOBAL = 1
STB_WEAK = 2
STT_SECTION = 3
STT_FILE = 4


def library_object_files(root):
    """All .o/.obj under the given root that belong to library targets
    (crypto_core.dir / crypto_kernel_*.dir), excluding test executables.
    Objects live anywhere below the target directory (Ninja mirrors the
    source-tree layout), not necessarily at its top level."""
    out = []
    for dirpath, _dirs, _files in os.walk(root):
        base = os.path.basename(dirpath)
        if not (base == "crypto_core.dir" or base.startswith("crypto_kernel_")):
            continue
        for sub, _subdirs, subfiles in os.walk(dirpath):
            for f in subfiles:
                if f.endswith((".o", ".obj")):
                    out.append(os.path.join(sub, f))
    return sorted(set(out))


def coff_undefined_symbols(data):
    """Return ("coff", set) of undefined external symbol names, or
    (None, None) for unrecognized/truncated data."""
    if len(data) < 20 or data[:2] not in (b"\x4c\x01", b"\x64\x86"):
        # x86 or x86_64 machine only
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

    undef = set()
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
        if sec == IMG_SYM_UNDEFINED and cls == IMG_SYM_CLASS_EXTERNAL:
            if name and not name.startswith("."):
                undef.add(name)
        i += aux + 1
    return "coff", undef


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


def elf_undefined_symbols(data):
    """Return ("elf", set) of undefined GLOBAL/WEAK symbol names, or
    (None, None) for unrecognized/truncated data."""
    _end, secs = elf_sections(data)
    if secs is None:
        return None, None
    ei_class = data[4]

    undef = set()
    for (name, typ, _flags, _addr, off, size, link, _info, _align,
         entsize) in secs:
        if typ != SHT_SYMTAB:
            continue
        if entsize == 0 or link >= len(secs):
            continue
        str_hdr = secs[link]
        str_off, str_size = str_hdr[4], str_hdr[5]
        n_syms = size // entsize
        for i in range(n_syms):
            sym_off = off + i * entsize
            if ei_class == 2:
                if sym_off + 24 > len(data):
                    return None, None
                (st_name, st_info, _st_other, st_shndx, _st_value,
                 _st_size) = struct.unpack_from("<IBBHQQ", data, sym_off)
            else:
                if sym_off + 16 > len(data):
                    return None, None
                (st_name, _st_value, _st_size, st_info, _st_other,
                 st_shndx) = struct.unpack_from("<IIIBBH", data, sym_off)
            stt = st_info & 0xF
            if stt in (STT_SECTION, STT_FILE):
                continue
            if st_shndx != 0:  # SHN_UNDEF
                continue
            binding = st_info >> 4
            if binding not in (STB_GLOBAL, STB_WEAK):
                continue
            if st_name >= str_size:
                continue
            raw = data[str_off + st_name:str_off + str_size]
            endn = raw.find(b"\x00")
            if endn < 0:
                endn = len(raw)
            try:
                sym = raw[:endn].decode("ascii")
            except UnicodeDecodeError:
                continue
            if sym and not sym.startswith("."):
                undef.add(sym)
    return "elf", undef


def main():
    if len(sys.argv) < 2:
        print("usage: check_noalloc.py <CMakeFiles-root or object files...>")
        return 2
    paths = []
    for arg in sys.argv[1:]:
        if os.path.isdir(arg):
            paths.extend(library_object_files(arg))
        else:
            paths.append(arg)
    if not paths:
        print("FAIL no library objects found (nothing was checked)")
        print("CHECK_NOALLOC_FAIL=1")
        return 1
    bad = 0
    n_coff = n_elf = 0
    for path in paths:
        with open(path, "rb") as f:
            data = f.read()
        fmt, syms = coff_undefined_symbols(data)
        if fmt == "coff":
            n_coff += 1
        else:
            fmt, syms = elf_undefined_symbols(data)
            if fmt == "elf":
                n_elf += 1
        if fmt is None:
            print("FAIL %s: unrecognized or truncated object format" % path)
            bad += 1
            continue
        hit = sorted(syms & FORBIDDEN)
        if hit:
            print("FAIL %s: %s" % (path, ", ".join(hit)))
            bad += 1
    print("checked %d objects (coff %d, elf %d)" % (len(paths), n_coff, n_elf))
    if bad:
        print("CHECK_NOALLOC_FAIL=%d" % bad)
        return 1
    print("CHECK_NOALLOC_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
