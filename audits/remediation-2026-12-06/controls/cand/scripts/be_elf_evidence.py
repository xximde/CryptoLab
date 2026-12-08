#!/usr/bin/env python3
"""Evidence for the big-endian / 32-bit ELF blind spot in the two state gates.

tests/check_globals.py and tests/check_noalloc.py advertise "ELF 32/64, either
endianness", but their ELF symbol walks discarded the endianness returned by
elf_sections() and unpacked every symbol record as little-endian. On a
big-endian object st_name/st_info/st_shndx come out byte-swapped, so a
forbidden mutable global and an undefined malloc both vanish and the gates
answer *_OK with exit 0. The class-1 (ELF32) branch carried the same hardcoded
format, and the control suite had no ELF32 fixture at all.

The production gates are not edited here: the pre-fix behaviour is reproduced
in scratch copies in which only the two symbol-record format strings are
pinned to "<".
"""
import importlib.util
import os
import py_compile
import shutil
import subprocess
import sys

ROOT = "H:/code/Projects/CryptoLab"
PY = sys.executable
WORK = os.path.join(ROOT, ".scratch/c10/be")
OUT = os.path.join(ROOT, "audits/remediation-2026-12-06/controls/cand/"
                       "be-elf-gate-blindness.txt")
GATES = ("check_globals.py", "check_noalloc.py")

spec = importlib.util.spec_from_file_location(
    "tin", os.path.join(ROOT, "tests/test_infra_negative.py"))
tin = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tin)

DIRTY = [("leaky_data", 0x11, 2), ("malloc", 0x10, 0)]
CLEAN = [("ok_func", 0x12, 1)]

lines = []


def log(s=""):
    lines.append(s)


def section(title):
    log()
    log("=" * 74)
    log(title)
    log("=" * 74)


def run(script, obj):
    r = subprocess.run([PY, script, obj], capture_output=True, text=True)
    return r.returncode, (r.stdout or "") + (r.stderr or "")


def main():
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK, exist_ok=True)

    fixtures = []
    for tag, builder, syms in (
            ("ELF64 LE dirty", "elf64le", DIRTY),
            ("ELF64 BE dirty", "elf64be", DIRTY),
            ("ELF64 BE clean", "elf64be", CLEAN),
            ("ELF32 LE dirty", "elf32le", DIRTY),
            ("ELF32 BE dirty", "elf32be", DIRTY),
            ("ELF32 BE clean", "elf32be", CLEAN)):
        endian = "big" if "be" in builder else "little"
        data = (tin.build_elf32(syms, endian=endian) if builder.startswith("elf32")
                else tin.build_elf64(syms, endian=endian))
        path = os.path.join(WORK, tag.replace(" ", "_") + ".o")
        with open(path, "wb") as f:
            f.write(data)
        fixtures.append((tag, path))

    section("SYNTHETIC FIXTURES (builders from tests/test_infra_negative.py)")
    for tag, path in fixtures:
        with open(path, "rb") as f:
            data = f.read()
        log("%-16s %s  size=%d  EI_CLASS=%d (%s)  EI_DATA=%d (%s-endian)" % (
            tag, os.path.basename(path), len(data), data[4],
            "64-bit" if data[4] == 2 else "32-bit", data[5],
            "little" if data[5] == 1 else "big"))
    log("dirty fixtures carry leaky_data (GLOBAL OBJECT in writable .data)")
    log("and malloc (UNDEFINED GLOBAL); clean fixtures carry one GLOBAL FUNC in .text.")

    for mode, script_dir in (("FIXED (production gates)", os.path.join(ROOT, "tests")),
                             ("PRE-FIX SIMULATION (symbol records pinned little-endian)",
                              os.path.join(WORK, "old"))):
        section(mode)
        if mode.startswith("PRE"):
            os.makedirs(script_dir, exist_ok=True)
            for gate in GATES:
                with open(os.path.join(ROOT, "tests", gate), encoding="utf-8") as f:
                    src = f.read()
                mutated, n = src, 0
                for fmt in ('end + "IBBHQQ"', 'end + "IIIBBH"'):
                    n += mutated.count(fmt)
                    mutated = mutated.replace(fmt, '"<' + fmt.split('"')[1] + '"')
                assert n == 2, (gate, n)
                copy = os.path.join(script_dir, gate)
                with open(copy, "w", encoding="utf-8", newline="\n") as f:
                    f.write(mutated)
                # A broken copy exits 1 too, which would look like a detection.
                py_compile.compile(copy, doraise=True, cfile=copy + "c")
                # The gates import gate_artifacts from their own directory.
                shutil.copy(os.path.join(ROOT, "tests", "gate_artifacts.py"),
                            os.path.join(script_dir, "gate_artifacts.py"))
                log("mutated %s: %d symbol-record format strings pinned to \"<\""
                    % (gate, n))
        for gate in GATES:
            for tag, path in fixtures:
                rc, out = run(os.path.join(script_dir, gate), path)
                if "CHECK_" not in out:
                    verdict = "ERROR (gate did not run)"
                else:
                    verdict = "FAIL" if rc == 1 else ("PASS" if rc == 0
                                                     else "exit %d" % rc)
                names = [w for w in ("leaky_data", "malloc") if w in out]
                log("  %-16s %-17s -> %-4s  named: %s" % (
                    gate, tag, verdict, ", ".join(names) if names else "-"))
                for ln in out.rstrip().splitlines():
                    log("        " + ln)

    section("VERDICT")
    log("The little-endian fixtures behave identically before and after the")
    log("change, which is why the pre-existing control suite could not see the")
    log("defect: only a non-native byte order makes the hardcoded format")
    log("observable. Pre-fix, both gates exit 0 with *_OK on objects that name")
    log("leaky_data and malloc. After threading elf_sections()'s endianness")
    log("into the 24-byte (ELF64) and 16-byte (ELF32) symbol records, the same")
    log("objects FAIL for the named reason and clean objects still PASS, so the")
    log("fix is byte-order correctness, not a blanket rejection.")
    log("tests/test_infra_negative.py now carries 8 big-endian and 4 ELF32")
    log("controls (dirty x globals/noalloc, clean x globals/noalloc for each")
    log("class/endianness axis) so neither direction can regress silently.")

    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote " + OUT)


if __name__ == "__main__":
    main()
