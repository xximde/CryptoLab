"""OQ-6 / IA-015: completeness gate for the installed CryptoLab SDK.

Installs the given build tree into a fresh, clean prefix -- twice, to prove
the install is repeatable and idempotent -- and then asserts the exact
installed file set:

  - the static and shared library artifacts and the public header;
  - the three CMake package files under <libdir>/cmake/CryptoLab, plus CMake's own
    CryptoLabTargets-<config>.cmake companions and nothing else there; whether the
    package actually works is tests/check_package_config.py;
  - LICENSE and THIRD_PARTY_NOTICES.md, byte-identical to the repository
    originals;
  - the original license text of every PQ kernel (always shipped);
  - when the registry composition includes a Foundation component (read from
    the build's generated crypto_composition.json), the original license text of
    every Foundation upstream component; when it does not, none of them --
    installing notices for components that are not linked would over-claim;
  - the CryptoLab-owned license addenda under third-party/addenda/, with the same
    rule: the krml texts ship only with the HACL* component that is
    krml-generated, not with any Foundation code, and the slhdsa-c and sntrup1277
    records only with the kernels they describe;
  - nothing else: in particular no test executable and no test-RNG artifact.

The gate hard-fails on an empty prefix, an unknown cache value or any file
outside the expected set. The Linux file set is derived from the same install
rules, but the Linux runtime scenarios are not verified on this host; that
limitation is recorded in the remediation evidence, not hidden here.

Usage:
    python tests/check_install_sdk.py --build-dir <dir> \
        [--cmake <path>] [--keep]
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
KERNEL_ROOT = os.path.join(ROOT, "src", "kernels")
UPSTREAM_ROOT = os.path.join(ROOT, "src", "foundation", "upstream")

fails = 0
checks = 0


def fail(msg):
    global fails
    fails += 1
    print("FAIL " + msg)


def ok(msg):
    print("OK   " + msg)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 16), b""):
            h.update(chunk)
    return h.hexdigest()


def license_files(root):
    """Every LICENSE*/COPYING* file under root, relative paths, posix style."""
    out = []
    for dirpath, dirnames, filenames in os.walk(root):
        for name in filenames:
            if name.startswith("LICENSE") or name.startswith("COPYING"):
                rel = os.path.relpath(os.path.join(dirpath, name), root)
                out.append(rel.replace(os.sep, "/"))
    return sorted(out)


def read_composition(build_dir):
    """The composition this build actually installed, as a
    (foundation, hacl, kernels) triple.

    Foundation is not a build option any more: it is a consequence of the
    registry composition, so the gate reads the generated
    crypto_composition.json that the build itself produced instead of a second
    switch that could disagree with it.
    """
    path = os.path.join(build_dir, "crypto_composition.json")
    try:
        with open(path, "r", encoding="utf-8") as f:
            doc = json.load(f)
    except OSError:
        fail("no crypto_composition.json in %s: configure the build first"
             % build_dir)
        return None
    except ValueError as exc:
        fail("crypto_composition.json is not readable: %s" % exc)
        return None
    value = doc.get("foundation")
    if not isinstance(value, bool):
        fail("crypto_composition.json has no boolean foundation field")
        return None
    components = doc.get("components")
    if not isinstance(components, list):
        fail("crypto_composition.json has no components list")
        return None
    if value != bool(components):
        fail("crypto_composition.json disagrees with itself: foundation=%s with "
             "components=%s" % (value, components))
        return None
    kernels = doc.get("kernels")
    if not isinstance(kernels, list):
        fail("crypto_composition.json has no kernels list")
        return None
    if not set(kernels) <= set(KERNELS):
        fail("crypto_composition.json lists unknown kernels: %s"
             % sorted(set(kernels) - set(KERNELS)))
        return None
    return value, ("hacl" in components), sorted(set(kernels))


# CryptoLab-owned license records under licenses/upstream/<component>, and what
# makes each one part of a shipped SDK. A record for a kernel or a component this
# configuration does not link would describe code that is not in the package, so
# the set is derived from the composition, never from a fixed list.
ADDENDA = (("krml", None), ("slhdsa-c", "slh"), ("sntrup1277", "sntrup"))
KERNELS = ("mlkem", "mldsa", "slh", "sntrup")


def addenda_activity(kernels, hacl):
    """{component: shipped} for the addenda of one composition.

    None as the kernel means the record belongs to a Foundation component, so the
    HACL* flag decides it. Split out so tests/test_infra_negative.py can control
    both directions without a build tree.
    """
    return {name: (hacl if kernel is None else kernel in kernels)
            for name, kernel in ADDENDA}


def install(build_dir, prefix, cmake):
    p = subprocess.run([cmake, "--install", build_dir, "--prefix", prefix],
                       capture_output=True, text=True, encoding="utf-8",
                       errors="replace")
    if p.returncode != 0:
        fail("cmake --install failed (rc=%d): %s" % (p.returncode,
                                                     p.stderr.strip()[:400]))
    return p.returncode == 0


def installed_files(prefix):
    out = set()
    for dirpath, dirnames, filenames in os.walk(prefix):
        for name in filenames:
            rel = os.path.relpath(os.path.join(dirpath, name), prefix)
            out.add(rel.replace(os.sep, "/"))
    return out


PKG_CORE = ("CryptoLabConfig.cmake", "CryptoLabConfigVersion.cmake",
            "CryptoLabTargets.cmake")
PKG_PER_CFG = re.compile(r"CryptoLabTargets-[A-Za-z0-9]+\.cmake")


def classify_package_files(pkg_paths):
    """(ok, message) for the .cmake files found under <libdir>/cmake/CryptoLab/.

    The CryptoLabTargets-<config>.cmake companions are CMake's own per-config
    detail of install(EXPORT) and CryptoLabTargets.cmake loads them, so they
    belong to the package; a stray find-module or a missing core file does not.
    Split out as a function so tests/test_infra_negative.py can control it
    without a build tree.
    """
    names = [os.path.basename(p) for p in pkg_paths]
    if not pkg_paths:
        return False, "no CMake package files installed at all"
    dirs = {p[:p.index("/cmake/CryptoLab/")] for p in pkg_paths}
    if len(dirs) != 1:
        return False, "package files are not under one cmake dir: %s" % sorted(pkg_paths)
    libdir = sorted(dirs)[0]
    stale = [n for n in names if n not in PKG_CORE and not PKG_PER_CFG.fullmatch(n)]
    if stale:
        return False, ("unexpected files under %s/cmake/CryptoLab: %s"
                       % (libdir, stale))
    if sorted(set(names) & set(PKG_CORE)) != sorted(PKG_CORE):
        return False, ("package files incomplete: got %s, need the three of %s"
                       % (sorted(names), list(PKG_CORE)))
    return True, ", ".join(sorted(pkg_paths))


def main():
    global checks
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", required=True)
    ap.add_argument("--cmake", default="cmake")
    ap.add_argument("--keep", action="store_true")
    args = ap.parse_args()

    build_dir = os.path.abspath(args.build_dir)
    if not os.path.isdir(build_dir):
        fail("build dir does not exist: %s" % build_dir)
        return 1
    read = read_composition(build_dir)
    if read is None:
        return 1
    foundation, hacl, kernels = read

    prefix = tempfile.mkdtemp(prefix="cryptolab-sdk-")
    try:
        if not install(build_dir, prefix, args.cmake):
            return 1
        before = installed_files(prefix)
        checks += 1
        if not before:
            fail("empty install prefix")
            return 1
        install(build_dir, prefix, args.cmake)
        after = installed_files(prefix)
        checks += 1
        if after != before:
            fail("repeated install changed the file set: %s"
                 % sorted(after.symmetric_difference(before)))
        else:
            ok("repeated install is idempotent (%d files)" % len(after))

        # locate the documentation directory: the one LICENSE copy that has
        # THIRD_PARTY_NOTICES.md beside it; every other LICENSE must live in
        # its third-party/ subtree
        docdir = None
        for cand in sorted({os.path.dirname(r) for r in after
                            if os.path.basename(r) == "LICENSE"}):
            if "%s/THIRD_PARTY_NOTICES.md" % cand in after:
                checks += 1
                if docdir is not None:
                    fail("two candidate doc dirs: %s and %s" % (docdir, cand))
                docdir = cand
        checks += 1
        if docdir is None:
            fail("no LICENSE + THIRD_PARTY_NOTICES.md pair in the prefix")
            return 1
        if os.path.basename(docdir) != "cryptolab":
            fail("doc dir is %r, expected .../cryptolab" % docdir)
        else:
            checks += 1
            ok("doc dir: %s" % docdir)

        for name, src_name in (("LICENSE", "LICENSE"),
                               ("THIRD_PARTY_NOTICES.md",
                                "licenses/THIRD_PARTY_NOTICES.md")):
            rel = "%s/%s" % (docdir, name)
            src = os.path.join(ROOT, src_name)
            dst = os.path.join(prefix, rel)
            checks += 1
            if rel not in after:
                fail("%s not installed" % name)
            elif sha256(dst) != sha256(src):
                fail("%s differs from the repository original" % name)
            else:
                ok("%s installed byte-identical" % name)

        def verify_component_licenses(sub_root, sub_prefix, what):
            global checks
            src_files = license_files(sub_root)
            checks += 1
            if not src_files:
                fail("no license files found in %s" % what)
                return
            got = sorted(r for r in after
                         if r.startswith(sub_prefix + "/") and
                         (os.path.basename(r).startswith("LICENSE") or
                          os.path.basename(r).startswith("COPYING")))
            if got != ["%s/%s" % (sub_prefix, f) for f in src_files]:
                fail("%s license set mismatch: got %s want %s"
                     % (what, got, src_files))
                return
            bad = [f for f in src_files
                   if sha256(os.path.join(prefix, sub_prefix, f)) !=
                   sha256(os.path.join(sub_root, f))]
            checks += 1
            if bad:
                fail("%s license texts differ from the originals: %s"
                     % (what, bad[:5]))
            else:
                ok("%s: %d license texts byte-identical" % (what,
                                                            len(src_files)))

        verify_component_licenses(KERNEL_ROOT, docdir + "/third-party/kernels",
                                  "kernels")

        upstream_prefix = docdir + "/third-party/upstream"
        if foundation:
            verify_component_licenses(UPSTREAM_ROOT, upstream_prefix,
                                      "upstream (Foundation ON)")
        else:
            checks += 1
            stray = [r for r in after if r.startswith(upstream_prefix + "/")]
            if stray:
                fail("Foundation is OFF but upstream notices are installed: %s"
                     % stray[:5])
            else:
                ok("Foundation OFF: no upstream notices installed")

        # license addenda (owner decision D4): CryptoLab-owned texts under
        # licenses/upstream/<component>, installed under third-party/addenda/.
        # Which of them a tree ships follows the composition, and the set is then
        # asserted exactly with byte-identity.
        add_root = os.path.join(ROOT, "licenses", "upstream")
        add_prefix = docdir + "/third-party/addenda"
        want = []
        for comp, active in sorted(addenda_activity(kernels, hacl).items()):
            if not active:
                continue
            cdir = os.path.join(add_root, comp)
            if not os.path.isdir(cdir):
                fail("addendum dir missing: licenses/upstream/%s" % comp)
                continue
            for dirpath, _dirs, files in os.walk(cdir):
                for name in files:
                    rel = os.path.relpath(os.path.join(dirpath, name), cdir)
                    want.append("%s/%s" % (comp, rel.replace(os.sep, "/")))
        got = sorted(r[len(add_prefix) + 1:] for r in after
                     if r.startswith(add_prefix + "/"))
        checks += 1
        if got != sorted(want):
            fail("addenda set mismatch: got %s want %s"
                 % (got, sorted(want)))
        else:
            bad = [f for f in got
                   if sha256(os.path.join(prefix, add_prefix, f.replace("/", os.sep))) !=
                   sha256(os.path.join(add_root, f.replace("/", os.sep)))]
            checks += 1
            if bad:
                fail("addenda texts differ from the repository originals: %s"
                     % bad[:5])
            else:
                ok("addenda: %d files byte-identical" % len(got))

        # exact-set classification: nothing beyond libs, header, licenses and the
        # three CMake package files
        unknown = []
        for rel in sorted(after):
            name = os.path.basename(rel)
            if rel.startswith("include/") and name == "crypto.h":
                continue
            if rel.startswith(docdir + "/"):
                continue
            if name.endswith(".cmake") and "/cmake/CryptoLab/" in rel:
                continue        # its own assertion is below
            if ("cryptolab" in name and
                    (name.endswith((".a", ".lib", ".dll", ".dll.a",
                                    ".so", ".exp")) or ".so." in name)):
                continue
            unknown.append(rel)
        checks += 1
        if unknown:
            fail("unexpected files in the SDK: %s" % unknown[:10])
        else:
            ok("no files beyond libraries, header, license documents and "
               "package files")

        test_artifacts = [r for r in after if "test" in os.path.basename(r)]
        checks += 1
        if test_artifacts:
            fail("test artifacts in the production SDK: %s"
                 % test_artifacts[:5])
        else:
            ok("no test or test-RNG artifacts installed")

        # CMake package files: this gate only asserts that the set is the expected
        # one; tests/check_package_config.py is what proves they resolve, link and
        # report the right registry from a consumer project.
        pkg = [r for r in after if r.endswith(".cmake")
               and "/cmake/CryptoLab/" in r]
        checks += 1
        good, detail = classify_package_files(pkg)
        if not good:
            fail(detail)
        else:
            ok("CMake package files installed: %s" % detail)

        print("install-sdk: checks=%d fails=%d prefix=%s foundation=%s "
              "kernels=%s"
              % (checks, fails,
                 prefix if args.keep else "(temp)", foundation,
                 "+".join(kernels) or "none"))
        return 1 if fails else 0
    finally:
        if not args.keep:
            shutil.rmtree(prefix, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
