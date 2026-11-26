"""Static check: the shared library must export EXACTLY crypto_get_alg and
crypto_get_algorithms and nothing else.

PE: parses the export directory of the DLL directly.
ELF: parses .dynsym section entries (defined globals with default
visibility), excusing the version-definition service symbols the linker
adds per version definition (GLOBAL OBJECT at SHN_ABS named after the
version, backed by a .gnu.version_d section).

Usage: check_exports.py <shared-library-file>
"""
import struct
import sys

EXPECTED = {"crypto_get_alg", "crypto_get_algorithms"}


def pe_export_names(data):
    dos_e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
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
SHN_ABS = 0xFFF1
STB_GLOBAL = 1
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

    def shdr(i):
        off = e_shoff + i * e_shentsize
        if is64:
            return struct.unpack_from(end + "IIQQQQIIQQ", data, off)
        return struct.unpack_from(end + "IIIIIIIIII", data, off)

    def read_str(off):
        endpos = data.find(b"\x00", off)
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


def main():
    if len(sys.argv) != 2:
        print("usage: check_exports.py <shared-library-file>")
        return 2
    path = sys.argv[1]
    with open(path, "rb") as f:
        data = f.read()
    try:
        if data[:2] == b"MZ":
            exports = pe_export_names(data)
        elif data[:4] == b"\x7fELF":
            exports = elf_export_names(data)
        else:
            raise ValueError("unknown image format")
    except (ValueError, struct.error) as e:
        print("FAIL parse %s: %s" % (path, e))
        return 1

    unexpected = sorted(set(exports) - EXPECTED)
    missing = sorted(EXPECTED - set(exports))
    print("exports (%d): %s" % (len(exports), ", ".join(sorted(exports))))
    for s in unexpected:
        print("FAIL unexpected export: %s" % s)
    for s in missing:
        print("FAIL missing export: %s" % s)
    if unexpected or missing:
        print("CHECK_EXPORTS_FAIL")
        return 1
    print("CHECK_EXPORTS_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
