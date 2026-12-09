#!/usr/bin/env python3
"""CMake package-config gate: the installed SDK must be usable by find_package.

check_install_sdk.py proves WHAT lands in the install prefix. This gate proves
the prefix is usable from somewhere else: it installs the build under test, then
configures, builds and RUNS two throwaway consumer projects whose only link to
CryptoLab is CMAKE_PREFIX_PATH plus a find_package() call -- one against
CryptoLab::crypto (static archive) and one against CryptoLab::crypto_shared
(import library plus DLL). Each consumer is configured with the compiler,
generator and C flags recorded in the tested tree's own CMakeCache.txt, so it is
built against the same ABI the library was built for. Three things have to hold
at once, which is why the
consumer is executed rather than only linked:

1. The package files exist and resolve, in both link flavours.
2. What the consumer sees is the library that was built: the registry size the
   running consumer reports is the size recorded in the build's own
   crypto_composition.json, so a stale or mismatched package file cannot pass,
   and a configuration that trimmed the registry is described correctly.
3. The link flavour is the one that was asked for: objdump of the consumer
   binary shows a cryptolab shared object only in the shared case. Failing
   closed when objdump is unavailable keeps rule 3 from silently degrading to
   "it linked somehow".

Usage: check_package_config.py --build-dir DIR [--cmake C] [--objdump O] [--keep]
       check_package_config.py --selftest --build-dir DIR [--cmake C]

The selftest installs once, then deletes the package configuration file from a
copy of the prefix and requires find_package to fail there: a package that
cannot be broken cannot be trusted to have been fixed.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from check_install_sdk import install  # noqa: E402  (same install machinery)

fails = 0
checks = 0


def fail(msg):
    global fails
    fails += 1
    print("FAIL " + msg)


def ok(msg):
    print("OK   " + msg)


def run(cmd, cwd=None, env=None):
    return subprocess.run(cmd, cwd=cwd, env=env, capture_output=True, text=True,
                          encoding="utf-8", errors="replace")


def cache_value(build_dir, key):
    path = os.path.join(build_dir, "CMakeCache.txt")
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            for line in f:
                if line.startswith(key + ":"):
                    return line.split("=", 1)[1].strip()
    except OSError:
        pass
    return None


def composition(build_dir):
    """(registry count, mode) as the build itself recorded them."""
    path = os.path.join(build_dir, "crypto_composition.json")
    if not os.path.isfile(path):
        fail("no crypto_composition.json in %s: configure the build first"
             % build_dir)
        return None, None
    try:
        with open(path, encoding="utf-8") as f:
            doc = json.load(f)
    except (OSError, ValueError) as exc:
        fail("crypto_composition.json is not readable: %s" % exc)
        return None, None
    count = doc.get("count")
    if not isinstance(count, int) or count <= 0:
        fail("crypto_composition.json has no positive integer count")
        return None, None
    return count, doc.get("mode")


CONSUMER_C = r"""/* Throwaway consumer: no CryptoLab sources, no build-tree paths. */
#include <crypto.h>
#include <stdio.h>

int main(void)
{
    size_t n = 0;
    const crypto_algorithm *a = crypto_get_algorithms(&n);
    if (a == NULL || n == 0) {
        printf("count=0\n");
        return 3;
    }
    /* A lookup by the name the registry itself reports must hit. That is what
     * proves the registry data, not just the two entry points, is linked in. */
    if (crypto_get_alg(a[0].name) != a) {
        printf("count=%u\nlookup=0\n", (unsigned) n);
        return 4;
    }
    printf("count=%u\nlookup=1\n", (unsigned) n);
    return 0;
}
"""

CONSUMER_CMAKE = """cmake_minimum_required(VERSION 3.24)
project(cryptolab_consumer C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
find_package(CryptoLab REQUIRED CONFIG)
add_executable(consumer main.c)
target_link_libraries(consumer PRIVATE CryptoLab::%(target)s)
"""


def consumer_project(dirs, prefix, target, cmake, generator, compiler, cflags):
    src = os.path.join(dirs, "consumer-" + target)
    os.makedirs(os.path.join(src, "src"), exist_ok=True)
    with open(os.path.join(src, "src", "main.c"), "w",
              encoding="utf-8") as f:
        f.write(CONSUMER_C)
    with open(os.path.join(src, "src", "CMakeLists.txt"), "w",
              encoding="utf-8") as f:
        f.write(CONSUMER_CMAKE % {"target": target})
    build = os.path.join(dirs, "build-" + target)
    cfg = [cmake, "-S", os.path.join(src, "src"), "-B", build,
           "-DCMAKE_PREFIX_PATH=" + prefix]
    if generator:
        cfg += ["-G", generator]
    if compiler:
        cfg += ["-DCMAKE_C_COMPILER=" + compiler]
    # The consumer has to be built the way the library was built. On a host whose
    # clang driver needs --target=<triple> to select the ABI, a consumer
    # configured without that flag links the same archive against a different
    # runtime and fails on libc symbols -- which would be a property of this
    # command line, not of the package.
    if cflags:
        cfg += ["-DCMAKE_C_FLAGS=" + cflags]
    return cfg, build


def exe_of(build_dir):
    for root, _, files in os.walk(build_dir):
        for name in files:
            if name in ("consumer", "consumer.exe"):
                return os.path.join(root, name)
    return None


def links_shared(objdump, exe):
    """True if the binary imports a cryptolab shared object.

    ELF (GNU objdump): NEEDED libcryptolab.so.X
    PE (MinGW/LLVM objdump): "dll" or "Name: ...cryptolab..."
    """
    p = run([objdump, "-p", exe])
    if p.returncode != 0:
        fail("objdump -p on %s failed: %s" % (exe, p.stderr.strip()[:200]))
        return None
    for line in (p.stdout or "").splitlines():
        low = line.lower()
        if "cryptolab" not in low:
            continue
        if "needed" in low:
            return True
        if "dll" in low:
            return True
        if "shared library" in low:
            return True
        if "name:" in low and ".dll" in low:
            return True
    return False


def main():
    global checks
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", required=True)
    ap.add_argument("--cmake", default="cmake")
    ap.add_argument("--objdump", default=None)
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--keep", action="store_true")
    args = ap.parse_args()

    build_dir = os.path.abspath(args.build_dir)
    if not os.path.isdir(build_dir):
        fail("build dir does not exist: %s" % build_dir)
        return 1
    expected, mode = composition(build_dir)
    if expected is None:
        return 1
    cmake = shutil.which(args.cmake) or args.cmake
    objdump = args.objdump or shutil.which("objdump")
    generator = cache_value(build_dir, "CMAKE_GENERATOR")
    compiler = cache_value(build_dir, "CMAKE_C_COMPILER")
    cflags = cache_value(build_dir, "CMAKE_C_FLAGS") or ""
    # An AddressSanitizer-built archive carries references to the ASan runtime,
    # so an un-instrumented consumer does not link it; the instrumentation is
    # forwarded from the tree's own cache. UBSan is deliberately not forwarded:
    # its MinGW runtime clashes with the ucrt shim (duplicate
    # __local_stdio_printf_options) as soon as the consumer links it too, and the
    # library-only form already links and runs.
    if cache_value(build_dir, "CRYPTO_SANITIZE_ADDRESS") == "ON":
        cflags = (cflags + " -fsanitize=address").strip()
    if not os.path.isfile(cmake):
        fail("cmake executable not found (%s); the package config cannot be"
             " exercised without configuring a real consumer" % cmake)
        return 1
    if not objdump:
        fail("no objdump available: the link flavour of the consumer is not"
             " verifiable, and guessing it would make this gate meaningless")
        return 1

    work = tempfile.mkdtemp(prefix="cryptolab-pkg-")
    prefix = os.path.join(work, "sdk")
    rc = 1
    try:
        install(build_dir, prefix, cmake)
        checks += 1
        pkgdir = None
        for cand in ("lib/cmake/CryptoLab", "lib64/cmake/CryptoLab",
                     "share/cmake/CryptoLab"):
            if os.path.isdir(os.path.join(prefix, cand.replace("/", os.sep))):
                pkgdir = cand
                break
        if pkgdir is None:
            fail("no cmake package directory under %s: the install rules"
                 " produce libraries but no find_package() entry point" % prefix)
            return 1
        checks += 1
        for name in ("CryptoLabConfig.cmake", "CryptoLabConfigVersion.cmake",
                     "CryptoLabTargets.cmake"):
            if not os.path.isfile(os.path.join(prefix,
                                               pkgdir.replace("/", os.sep), name)):
                fail("package file missing: %s/%s" % (pkgdir, name))

        if args.selftest:
            broken = os.path.join(work, "sdk-broken")
            shutil.copytree(prefix, broken)
            os.remove(os.path.join(broken, pkgdir.replace("/", os.sep),
                                   "CryptoLabConfig.cmake"))
            cfg, bdir = consumer_project(work, broken, "crypto", cmake,
                                         generator, compiler, cflags)
            p = run(cfg)
            checks += 1
            if p.returncode == 0:
                fail("control: a prefix without CryptoLabConfig.cmake still"
                     " configured; find_package is not the only route in use")
            else:
                ok("control: removing the package file makes the consumer"
                   " configure fail")
            print("PACKAGE_CONFIG_SELFTEST_OK checks=%d fails=%d"
                  % (checks, fails) if fails == 0 else
                  "PACKAGE_CONFIG_SELFTEST_FAILED checks=%d fails=%d"
                  % (checks, fails))
            return 0 if fails == 0 else 1

        for target, shared_expected in (("crypto", False),
                                        ("crypto_shared", True)):
            cfg, bdir = consumer_project(work, prefix, target, cmake, generator,
                                         compiler, cflags)
            p = run(cfg)
            checks += 1
            if p.returncode != 0:
                fail("consumer CryptoLab::%s failed to configure: %s"
                     % (target, (p.stderr or p.stdout).strip()[-500:]))
                continue
            b = run([cmake, "--build", bdir])
            checks += 1
            if b.returncode != 0:
                fail("consumer CryptoLab::%s failed to build: %s"
                     % (target, (b.stderr or b.stdout).strip()[-500:]))
                continue
            exe = exe_of(bdir)
            if exe is None:
                fail("consumer CryptoLab::%s built but no executable found"
                     % target)
                continue
            env = dict(os.environ)
            bindir = os.path.join(prefix, "bin")
            if os.path.isdir(bindir):
                env["PATH"] = bindir + os.pathsep + env.get("PATH", "")
            libdir = os.path.join(prefix, "lib")
            if os.path.isdir(libdir):
                env["LD_LIBRARY_PATH"] = libdir + os.pathsep + \
                    env.get("LD_LIBRARY_PATH", "")
            r = run([exe], env=env)
            checks += 1
            out = (r.stdout or "").strip()
            if r.returncode != 0:
                fail("consumer CryptoLab::%s ran with rc=%d (%s)"
                     % (target, r.returncode, out.replace("\n", " | ")))
                continue
            if "lookup=1" not in out:
                fail("consumer CryptoLab::%s did not resolve its own registry"
                     " entry by name (%s)" % (target, out.replace("\n", " | ")))
                continue
            seen = None
            for token in out.splitlines():
                if token.startswith("count="):
                    seen = int(token.split("=", 1)[1])
            if seen != expected:
                fail("consumer CryptoLab::%s reports %s registry entries,"
                     " the build recorded %s (mode %s)"
                     % (target, seen, expected, mode))
                continue
            ok("consumer CryptoLab::%s links, runs and sees %d entries"
               % (target, seen))
            shared = links_shared(objdump, exe)
            checks += 1
            if shared is None:
                continue
            if shared != shared_expected:
                fail("consumer CryptoLab::%s %s a cryptolab shared object;"
                     " the requested flavour was %s"
                     % (target, "imports" if shared else "does not import",
                        "shared" if shared_expected else "static"))
            else:
                ok("consumer CryptoLab::%s %s the shared object as requested"
                   % (target, "imports" if shared else "does not import"))

        print("PACKAGE_CONFIG_FAILED checks=%d fails=%d" % (checks, fails)
              if fails else
              "PACKAGE_CONFIG_OK checks=%d fails=%d (composition %s, %d entries)"
              % (checks, fails, mode, expected))
        rc = 0 if fails == 0 else 1
        if args.keep:
            print("kept: %s" % work)
            return rc
    finally:
        if not args.keep:
            shutil.rmtree(work, ignore_errors=True)
    return rc


if __name__ == "__main__":
    sys.exit(main())
