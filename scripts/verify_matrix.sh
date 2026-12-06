#!/bin/sh
# CryptoLab stage-5 validation matrix (owner decision RD-13 / decision 9).
#
# POSIX sh only (dash/bash compatible); designed for Debian/Ubuntu, where the
# shipped configurations can be built with GCC and Clang, AddressSanitizer and
# UndefinedBehaviorSanitizer, and -fstack-usage. Run it from the repository
# root or pass CRYPTOLAB_REPO.
#
# Guarantees this script is built around:
#   * every build tree is created fresh; a preparation error stops the run
#     (decision 6), so no gate can read objects left behind by an older tree;
#   * the compile database is exported for every configuration, because
#     tests/check_portability.py judges the flags the build really used;
#   * nothing is reported as passed that did not run: each configuration keeps
#     its own log, and the summary lists PASS/FAIL/NOT RUN per test;
#   * the ABI/API pass names the artifacts the host actually produces (the
#     archive plus libcryptolab.so on Linux, plus cryptolab.dll and its MinGW
#     import library on Windows) and reads published symbols with the tool that
#     parses that format, so a missing reader is a NOTE rather than a silent
#     empty pass.
#
# Overridable:
#   CRYPTOLAB_REPO  repository root (default: parent of this script)
#   BUILD_ROOT      where build trees are created (default: $REPO/build-debian);
#                   must not be under a .scratch directory (see the guard below)
#   RESULTS_DIR     where logs land (default: $REPO/results/<host>-<utc>)
#   JOBS            parallelism (default: number of processors)
#   CTEST_TIMEOUT   per-test timeout in seconds (default: 900)
#   CONFIGS         space-separated subset of the configuration ids below
#   CC_GCC          gcc-compatible compiler for the gcc-* ids (default: gcc)
#   CC_CLANG        clang-compatible compiler for the clang-* ids (default: clang)
#   CRYPTO_MATRIX_C_FLAGS  extra -DCMAKE_C_FLAGS for every configuration
#   CRYPTO_MATRIX_C_FLAGS_GCC   extra flags for the gcc-* ids only
#   CRYPTO_MATRIX_C_FLAGS_CLANG extra flags for the clang-* ids only
#                   Empty on Debian. On a host whose clang driver does not
#                   default to the GNU ABI, only CRYPTO_MATRIX_C_FLAGS_CLANG
#                   should carry --target=...: a GCC driver rejects it, so
#                   applying a Clang flag to the gcc-* ids breaks configure.
#   PYTHON          python interpreter for the gates (default: python3)
set -u

die() {
    printf 'FATAL: %s\n' "$*" >&2
    # A fatal has to outlive whatever filtered stdout: a matrix that dies between
    # two rows must not read as a run that simply had fewer rows.
    [ -n "${RESULTS:-}" ] && [ -d "$RESULTS" ] &&
        printf 'FATAL: %s\n' "$*" >>"$RESULTS/run.log"
    [ -n "${SUMMARY:-}" ] && [ -e "$SUMMARY" ] &&
        printf 'abort\tFAIL\t%s\n' "$*" >>"$SUMMARY"
    exit 2
}

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO=${CRYPTOLAB_REPO:-$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)}
[ -f "$REPO/CMakeLists.txt" ] || die "no CMakeLists.txt in $REPO"
cd "$REPO" || die "cannot enter $REPO"

PY=${PYTHON:-python3}
command -v "$PY" >/dev/null 2>&1 || die "$PY not found (apt-get install python3)"
command -v cmake >/dev/null 2>&1 || die "cmake not found"
command -v ninja >/dev/null 2>&1 || die "ninja not found (apt-get install ninja-build)"

BUILD_ROOT=${BUILD_ROOT:-"$REPO/build-debian"}
HOST=$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)
UTC=$(date -u +%Y%m%dT%H%M%SZ)
RESULTS=${RESULTS_DIR:-"$REPO/results/$HOST-$UTC"}
JOBS=${JOBS:-$( (getconf _NPROCESSORS_ONLN 2>/dev/null) || echo 2)}
CTEST_TIMEOUT=${CTEST_TIMEOUT:-900}
# A flag that one driver family needs is not a flag the other accepts: on this
# Windows host clang needs --target=x86_64-w64-mingw32 and MinGW GCC rejects
# exactly that option, so the per-family variables are what make a single
# invocation build all eight configurations. On Debian all three are empty.
CFLAGS_COMMON=${CRYPTO_MATRIX_C_FLAGS:-}
CFLAGS_GCC=${CRYPTO_MATRIX_C_FLAGS_GCC:-$CFLAGS_COMMON}
CFLAGS_CLANG=${CRYPTO_MATRIX_C_FLAGS_CLANG:-$CFLAGS_COMMON}

# tests/check_portability.py deliberately drops objects whose path contains a
# .scratch component, so a build tree there gives the gate an empty object set
# and check_portability_selftest fails as "vacuous". That is a layout accident,
# not a finding, so refuse the combination instead of reporting it.
case "$BUILD_ROOT" in
    */.scratch/*|*/.scratch) die "BUILD_ROOT must not be under a .scratch directory ($BUILD_ROOT): the portability gate excludes those objects, so its verdict would be vacuous" ;;
esac

# id | generator | compiler | build type | extra cmake flags
CONFIGS_ALL="gcc-debug clang-debug gcc-release clang-release clang-ubsan clang-asan gcc-stack gcc-testrng"
CONFIGS=${CONFIGS:-$CONFIGS_ALL}

mkdir -p "$RESULTS" || die "cannot create $RESULTS"
SUMMARY="$RESULTS/summary.tsv"
: >"$SUMMARY" || die "cannot write $SUMMARY"

say() { printf '%s\n' "$*"; }
log() { printf '%s\n' "$*" | tee -a "$RESULTS/run.log"; }

# The gates' verdicts are only reproducible together with the toolchain that
# produced them, so the run records it next to the logs.
TCHAIN="$RESULTS/toolchain.txt"
{
    printf 'host        %s\n' "$(uname -a)"
    printf 'libc        %s\n' "$( (ldd --version 2>/dev/null | head -n 1) )"
    printf 'cmake       %s\n' "$(cmake --version | head -n 1)"
    printf 'ninja       %s\n' "$(ninja --version 2>/dev/null)"
    printf 'python      %s\n' "$("$PY" --version 2>&1)"
    printf 'objdump     %s\n' "$(objdump --version 2>/dev/null | head -n 1)"
    printf 'nm          %s\n' "$(nm --version 2>/dev/null | head -n 1)"
    printf 'gcc         %s\n' "$( "${CC_GCC:-gcc}" --version 2>/dev/null | head -n 1)"
    printf 'clang       %s\n' "$( "${CC_CLANG:-clang}" --version 2>/dev/null | head -n 1)"
    printf 'repo commit %s\n' "$( (git -C "$REPO" rev-parse HEAD 2>/dev/null) )"
    printf 'repo dirty  %s\n' "$( (git -C "$REPO" status --porcelain 2>/dev/null | head -n 1 | sed 's/.*/yes/'; true) )"
} >"$TCHAIN" 2>&1
log "toolchain recorded in $TCHAIN"

compiler_of() {
    case "$1" in
        gcc*)   printf '%s\n' "${CC_GCC:-gcc}" ;;
        clang*) printf '%s\n' "${CC_CLANG:-clang}" ;;
    esac
}

flags_of() {
    case "$1" in
        gcc*)   printf '%s\n' "$CFLAGS_GCC" ;;
        clang*) printf '%s\n' "$CFLAGS_CLANG" ;;
    esac
}

# The directory holding the compiler's own sanitizer runtime. Clang installs it
# under its resource directory and does not put it in the process search path,
# so an instrumented test binary needs to be told where it is. Empty result is
# reported by the caller, never treated as a pass.
san_runtime_dir() {
    cc=$1
    root=$("$cc" -print-resource-dir 2>/dev/null) || return 0
    [ -n "$root" ] || return 0
    for cand in "$root"/lib/*/clang_rt.asan_dynamic-*.dll \
                "$root"/lib/*/libclang_rt.asan*.so \
                "$root"/lib/*/libclang_rt.asan*.so.*; do
        if [ -e "$cand" ]; then
            (CDPATH= cd -- "$(dirname -- "$cand")" && pwd)
            return 0
        fi
    done
    return 0
}

# The symbols a shared artifact actually publishes, one per line: the dynamic
# table on ELF, the .edata export table on PE (which is all the loader reads).
# tests/check_exports.py is the gate that FAILs on a wrong set; this is only the
# matrix log's independent reading of the same fact, so both formats are asked
# in their own terms rather than reported as "nothing found".
shared_exports() {
    f=$1
    {
        nm -D --defined-only "$f" 2>/dev/null |
            awk '$2=="T"||$2=="D"||$2=="B"{print $3}'
        readelf -W --dyn-syms "$f" 2>/dev/null |
            awk '$4=="FUNC"||$4=="OBJECT"{print $8}' | sed 's/@.*//'
        case "$(uname -s)" in
            MINGW*|MSYS*|CYGWIN*)
                # In objdump's .edata dump the address table lines end with the
                # word RVA and the name table lines end with the symbol name, so
                # the names are exactly the +base[] lines whose last field is not
                # RVA. State tracking over the section headers proved fragile.
                objdump -p "$f" 2>/dev/null |
                    awk '/\+base\[ / && $NF != "RVA" { print $NF }' ;;
        esac
    } | sed '/^$/d' | sort -u
}

build_type_of() {
    case "$1" in
        *-debug)   printf 'Debug\n' ;;
        *-release) printf 'Release\n' ;;
        clang-ubsan|clang-asan) printf 'Debug\n' ;;
        gcc-stack) printf 'Release\n' ;;
        gcc-testrng) printf 'Release\n' ;;
        *) printf '\n' ;;
    esac
}

extra_of() {
    case "$1" in
        clang-ubsan)  printf -- '-DCRYPTO_SANITIZE_UNDEFINED=ON\n' ;;
        clang-asan)   printf -- '-DCRYPTO_SANITIZE_ADDRESS=ON\n' ;;
        gcc-stack)    printf -- '-DCRYPTO_STACK_USAGE=ON\n' ;;
        gcc-testrng)  printf -- '-DCRYPTO_TEST_RNG=ON\n' ;;
        *)            printf '\n' ;;
    esac
}

# Decision 6: a stale tree is worse than no tree. Remove, verify removal, and
# fail loudly if the directory survives the rm.
prepare_tree() {
    dir=$1
    case "$dir" in
        "$BUILD_ROOT"/*) ;;
        *) die "refusing to touch a tree outside $BUILD_ROOT: $dir" ;;
    esac
    if [ -e "$dir" ]; then
        log "cleanup: removing existing tree $dir"
        if rm -rf -- "$dir" 2>/dev/null; then :; fi
        if [ -e "$dir" ]; then
            # A Windows test process that has not finished releasing a DLL makes
            # rm -rf leave the directory behind. Renaming it aside keeps the
            # fresh-tree guarantee, deletes nothing that is still evidence, and
            # says so; building into a directory that may hold stale objects is
            # the one option that would make the run meaningless.
            stale="$dir.stale-$(date -u +%Y%m%dT%H%M%SZ)"
            log "cleanup: $dir survived removal (locked artifact?), moving it aside to $stale"
            mv -- "$dir" "$stale" ||
                die "cleanup failed: $dir is neither removable nor movable"
            [ -e "$dir" ] && die "cleanup left $dir in place after moving aside"
        fi
    fi
    mkdir -p "$dir" || die "cannot create $dir"
    [ -d "$dir" ] || die "$dir is not a directory after creation"
}

run_config() {
    cfg=$1
    cc=$(compiler_of "$cfg")
    bt=$(build_type_of "$cfg")
    extra=$(extra_of "$cfg")
    tree="$BUILD_ROOT/$cfg"
    cfglog="$RESULTS/$cfg"
    mkdir -p "$cfglog" || die "cannot write $cfglog"

    command -v "$cc" >/dev/null 2>&1 || {
        log "$cfg: NOT RUN (compiler $cc missing)"
        printf '%s\t%s\t%s\n' "$cfg" "NOT RUN" "compiler $cc missing" >>"$SUMMARY"
        return 1
    }

    log ""
    log "=== $cfg ($cc, ${bt:-default build type} $extra)"
    prepare_tree "$tree"

    # shellcheck disable=SC2086
    cmake -S "$REPO" -B "$tree" -G Ninja \
        -DCMAKE_C_COMPILER="$cc" \
        -DCMAKE_C_FLAGS="$(flags_of "$cfg")" \
        -DCMAKE_BUILD_TYPE="$bt" \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
        -DCRYPTO_FOUNDATION=ON \
        -DCRYPTO_BUILD_TESTS=ON \
        $extra >"$cfglog/configure.log" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then
        log "$cfg: FAIL (configure rc=$rc, see $cfglog/configure.log)"
        tail -n 20 "$cfglog/configure.log" | tee -a "$RESULTS/run.log"
        printf '%s\t%s\t%s\n' "$cfg" "FAIL" "configure rc=$rc" >>"$SUMMARY"
        return 1
    fi
    [ -f "$tree/compile_commands.json" ] || {
        log "$cfg: FAIL (no compile database; check_portability would be blind)"
        printf '%s\t%s\t%s\n' "$cfg" "FAIL" "missing compile_commands.json" >>"$SUMMARY"
        return 1
    }

    cmake --build "$tree" -j "$JOBS" >"$cfglog/build.log" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then
        log "$cfg: FAIL (build rc=$rc, see $cfglog/build.log)"
        tail -n 20 "$cfglog/build.log" | tee -a "$RESULTS/run.log"
        printf '%s\t%s\t%s\n' "$cfg" "FAIL" "build rc=$rc" >>"$SUMMARY"
        return 1
    fi

    # Freshness has to hold before any verdict is read, not after.
    "$PY" tests/gate_artifacts.py "$tree" >"$cfglog/preflight.log" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then
        log "$cfg: FAIL (preflight rc=$rc, see $cfglog/preflight.log)"
        cat "$cfglog/preflight.log" | tee -a "$RESULTS/run.log"
        printf '%s\t%s\t%s\n' "$cfg" "FAIL" "preflight rc=$rc" >>"$SUMMARY"
        return 1
    fi

    # Linux has LeakSanitizer, so leaks are actually checked here; the Windows
    # records had to set detect_leaks=0 because the runtime does not exist there.
    #
    # A sanitizer-instrumented executable must also find its runtime. Clang
    # records an rpath for that on Linux; on Windows the loader searches PATH
    # only, so every native test would die with 0xc0000135 (DLL not found) and
    # the ASan row would describe the host rather than the library.
    san_dir=""
    case "$cfg" in
        *-asan) san_dir=$(san_runtime_dir "$cc") ;;
    esac
    if [ -n "$san_dir" ]; then
        log "$cfg: sanitizer runtime directory $san_dir"
    elif [ "$cfg" != "${cfg%-asan}" ]; then
        log "$cfg: NOTE no ASan runtime located for $cc; native tests may fail on"
        log "$cfg: NOTE a loader error rather than on the library itself"
    fi
    saved_path=$PATH
    [ -n "$san_dir" ] && PATH="$san_dir:$PATH"
    # Leak checking belongs to the ASan configuration only where it exists. LSan
    # has no Windows backend, and asking for it there is not a no-op: ASan prints
    # "detect_leaks is not supported on this platform" and exits, which turns
    # every native test into a failure that says nothing about the library. The
    # Debian run carries the leak guarantee; on such a host this row covers
    # memory errors only, and the log has to say so instead of staying quiet.
    san_default="allocator_may_return_null=1"
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            [ "$cfg" != "${cfg%-asan}" ] &&
                log "$cfg: NOTE no LSan backend on $(uname -s): leak detection is skipped, the Debian clang-asan run is where leaks are checked"
            ;;
        *) san_default="$san_default:detect_leaks=1" ;;
    esac
    env ASAN_OPTIONS="${ASAN_OPTIONS:-$san_default}" \
        UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}" \
        ctest --test-dir "$tree" --output-on-failure --timeout "$CTEST_TIMEOUT" \
        >"$cfglog/ctest.log" 2>&1
    rc=$?
    PATH=$saved_path
    passed=$(grep -cE '^[[:space:]]*[0-9]+/[0-9]+[[:space:]]+Test.*Passed' "$cfglog/ctest.log")
    total=$(grep -cE '^[[:space:]]*[0-9]+/[0-9]+[[:space:]]+Test' "$cfglog/ctest.log")
    # ctest's own "The following tests FAILED:" block is the authoritative list,
    # and it is the only shape that also covers loader crashes: a test that dies
    # with an exit code rather than an assertion is reported there as
    # "  1 - test_crypto (Exit code 0xc0000135)", which no Passed/Failed line
    # pattern in the progress output names. Reading it keeps the summary from
    # claiming "failing: none" next to a FAIL row.
    failed=$(awk '/^The following tests FAILED:/ {f = 1; next}
                  f && /^[ \t]+[0-9]+ - [A-Za-z_0-9]+/ {
                      sub(/^[ \t]+[0-9]+ - /, ""); split($0, a, " ");
                      printf "%s ", a[1]
                  }' "$cfglog/ctest.log" | sed 's/[ \t]*$//')
    [ -z "$failed" ] && [ $rc -ne 0 ] && failed="unnamed-see-$cfglog/ctest.log"
    log "$cfg: ctest rc=$rc  ($passed/$total passed, failing: ${failed:-none})"
    grep -E "tests passed|The following tests FAILED" "$cfglog/ctest.log" | tee -a "$RESULTS/run.log"
    if [ $rc -eq 0 ]; then
        printf '%s\t%s\t%s\n' "$cfg" "PASS" "ctest rc=0" >>"$SUMMARY"
    else
        printf '%s\t%s\t%s\n' "$cfg" "FAIL" "failing tests: ${failed:-see $cfglog/ctest.log}" >>"$SUMMARY"
    fi
    return $rc
}

# API/ABI surface of the shipped artifacts: install into a prefix, link a
# third-party C17 consumer statically and dynamically, and compare the
# exported symbol set with the two names the contract allows.
abi_check() {
    cfg=$1
    tree="$BUILD_ROOT/$cfg"
    prefix="$RESULTS/prefix-$cfg"
    alog="$RESULTS/$cfg"
    [ -d "$tree" ] || { log "abi-$cfg: NOT RUN (no tree)"; return 1; }
    say ""
    say "=== api/abi ($cfg)"
    mkdir -p "$alog" 2>/dev/null
    rm -rf -- "$prefix"
    cmake --install "$tree" --prefix "$prefix" >"$alog/install.log" 2>&1 || {
        log "abi-$cfg: FAIL (install, see $alog/install.log)"; return 1; }

    cat >"$alog/consumer.c" <<'CONSUMER'
#include <crypto.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Room for the registry-name buffers: 128 names at 32 bytes each. Generous
 * against the current 62 entries, and the consumer fails loudly rather than
 * overflowing if the registry ever outgrows it. */
#define CONSUMER_REGISTRY_MAX 128u

/* Third-party view of the shipped surface: the descriptor is reached only
 * through the two exported entry points, the union is read through the tag the
 * descriptor declares, and every length comes from the descriptor itself. This
 * compiles as C17 with -pedantic-errors, which is the contract's own rule. */
int main(void) {
    const crypto_algorithm *sha = crypto_get_alg("sha256");
    const crypto_algorithm *bad = crypto_get_alg("no-such-algorithm");
    const crypto_algorithm *kem = crypto_get_alg("kem_ml1024");
    const crypto_algorithm *all = NULL;
    size_t n = 0, i, listed = 0;
    unsigned char out[32];
    unsigned char fingerprint[32];
    static unsigned char per_name[CONSUMER_REGISTRY_MAX * 32];
    static const unsigned char msg[4] = { 'a', 'b', 'c', 'd' };

    if (bad != NULL) { printf("consumer: unknown name must give NULL\n"); return 1; }
    if (sha == NULL || sha->type != CRYPTO_ALG_HASH) {
        printf("consumer: sha256 missing or wrong kind\n"); return 1;
    }
    if (sha->hash.hash == NULL || sha->hash.digest_size != sizeof out) {
        printf("consumer: sha256 ops wrong\n"); return 1;
    }
    if (sha->hash.hash(out, sizeof out, msg, sizeof msg) != CRYPTO_OK) {
        printf("consumer: sha256 call failed\n"); return 1;
    }
    if (kem == NULL || kem->type != CRYPTO_ALG_KEM || kem->kem.encaps == NULL ||
        kem->public_key_size == 0 || kem->secret_key_size == 0 ||
        kem->kem.ciphertext_size == 0 || kem->kem.shared_secret_size == 0) {
        printf("consumer: kem_ml1024 descriptor wrong\n"); return 1;
    }
    all = crypto_get_algorithms(&n);
    if (all == NULL || n == 0) { printf("consumer: registry empty\n"); return 1; }
    for (i = 0; i < n; i++) if (all[i].name != NULL) listed++;
    if (listed != n) { printf("consumer: registry name hole\n"); return 1; }
    if (crypto_get_algorithms(NULL) == NULL) {
        printf("consumer: NULL count argument must still give the registry\n");
        return 1;
    }
    /* A fingerprint of what the ABI actually exposes: the digest of every name
     * in registry order, then a digest over those digests. Two builds that
     * agree on n but differ on a name, its spelling or its position disagree
     * here, which the entry count alone cannot see. Fixed buffers only, because
     * the consumer is a harness object and the allocation ban binds it too. */
    if (n > CONSUMER_REGISTRY_MAX) {
        printf("consumer: %zu registry entries exceed the fixed buffers\n", n);
        return 1;
    }
    for (i = 0; i < n; i++) {
        if (sha->hash.hash(per_name + i * 32, 32,
                           (const uint8_t *) all[i].name,
                           strlen(all[i].name)) != CRYPTO_OK) {
            printf("consumer: registry name hash failed\n"); return 1;
        }
    }
    if (sha->hash.hash(fingerprint, sizeof fingerprint, per_name,
                       n * 32) != CRYPTO_OK) {
        printf("consumer: registry fingerprint failed\n"); return 1;
    }
    printf("consumer: registry %zu entries, fingerprint ", n);
    for (i = 0; i < sizeof fingerprint; i++) printf("%02x", fingerprint[i]);
    printf(" (sha256 of the sha256 of each name, in registry order)");
    printf(", sha256(\"abcd\") api self-test ");
    for (i = 0; i < sizeof out; i++) printf("%02x", out[i]);
    printf("\n");
    return 0;
}
CONSUMER

    libdir=$(find "$tree" -maxdepth 3 -name "libcryptolab.a" | head -n 1)
    [ -n "$libdir" ] || libdir=$(find "$prefix" -name "libcryptolab.a" | head -n 1)
    # What a consumer links against and what the loader needs at run time are the
    # same file on ELF and two different files on Windows (an import library and
    # a DLL), so the shared half of this check has to name them separately.
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            imp=$(find "$tree" "$prefix" -name "libcryptolab.dll.a" 2>/dev/null | head -n 1)
            runtime=$(find "$tree" "$prefix" -name "cryptolab.dll" 2>/dev/null | head -n 1)
            exe=".exe" ;;
        Darwin)
            imp=$(find "$tree" "$prefix" -name "libcryptolab.dylib" 2>/dev/null | head -n 1)
            runtime=$imp; exe="" ;;
        *)
            imp=$(find "$tree" "$prefix" -name "libcryptolab.so" 2>/dev/null | head -n 1)
            runtime=$imp; exe="" ;;
    esac
    if [ -z "$libdir" ] || [ -z "$imp" ]; then
        log "abi-$cfg: FAIL (no static archive or no shared artifact for $(uname -s): archive='$libdir' shared='$imp')"
        printf 'abi-%s\tFAIL\tartifacts\n' "$cfg" >>"$SUMMARY"
        return 1
    fi
    rtdir=""
    [ -n "$runtime" ] && rtdir=$(CDPATH= cd -- "$(dirname -- "$runtime")" && pwd)

    out_static="$alog/consumer_static"
    out_shared="$alog/consumer_shared"
    cc=$(compiler_of "$cfg")
    # A hand-written consumer link line has to state the OS libraries the RNG
    # bridge needs, which is what target_link_libraries(crypto PUBLIC bcrypt)
    # gives a CMake consumer automatically. On Linux getrandom() is in libc, so
    # nothing is added there and the check stays honest about the difference.
    syslibs=""
    case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) syslibs="-lbcrypt" ;; esac
    # The consumer has to be driven with the same flags the tree was configured
    # with. Dropping them is not a stricter test: on a host whose clang driver
    # does not default to the GNU ABI it builds a consumer for a different ABI
    # than the library, and the link then fails for the wrong reason.
    cfgflags=$(flags_of "$cfg")
    log "abi-$cfg: consumer link: $cc $cfgflags (static $libdir / shared $imp, system libs ${syslibs:-none})"
    "$cc" $cfgflags -std=c17 -Wall -Wextra -pedantic-errors -I"$prefix/include" \
        "$alog/consumer.c" "$libdir" $syslibs -o "$out_static$exe" \
        >"$alog/link_static.log" 2>&1
    rc1=$?
    # Explicit artifact path instead of -L dir -lcryptolab: GCC's bfd driver and
    # clang's lld-link disagree about how a MinGW import library is spelled
    # (libcryptolab.dll.a vs cryptolab.lib), and this check is about the
    # library's contract, not about linker name lookup.
    "$cc" $cfgflags -std=c17 -Wall -Wextra -pedantic-errors -I"$prefix/include" \
        "$alog/consumer.c" "$imp" $syslibs -o "$out_shared$exe" \
        >"$alog/link_shared.log" 2>&1
    rc2=$?
    if [ $rc1 -ne 0 ] || [ $rc2 -ne 0 ]; then
        log "abi-$cfg: FAIL (static rc=$rc1 shared rc=$rc2, see $alog/link_*.log)"
        tail -n 15 "$alog/link_static.log" "$alog/link_shared.log" | tee -a "$RESULTS/run.log"
        printf 'abi-%s\tFAIL\tlink\n' "$cfg" >>"$SUMMARY"
        return 1
    fi
    saved_path=$PATH
    saved_ld=${LD_LIBRARY_PATH:-}
    if [ -n "$rtdir" ]; then
        case "$(uname -s)" in
            MINGW*|MSYS*|CYGWIN*) PATH="$rtdir:$PATH" ;;
            *) LD_LIBRARY_PATH="$rtdir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ;;
        esac
    fi
    export PATH LD_LIBRARY_PATH
    "$out_static$exe" >"$alog/consumer_static.txt" 2>&1; r1=$?
    "$out_shared$exe" >"$alog/consumer_shared.txt" 2>&1; r2=$?
    PATH=$saved_path
    LD_LIBRARY_PATH=$saved_ld
    export PATH LD_LIBRARY_PATH
    if [ $r1 -ne 0 ] || [ $r2 -ne 0 ] ||
       ! cmp -s "$alog/consumer_static.txt" "$alog/consumer_shared.txt"; then
        log "abi-$cfg: FAIL (consumer rc=$r1/$r2 or outputs differ)"
        printf 'abi-%s\tFAIL\tconsumer\n' "$cfg" >>"$SUMMARY"
        return 1
    fi
    # The published set lives in the shared object itself: the dynamic table on
    # ELF, .edata on the DLL. tests/check_exports.py remains the gate that FAILs
    # on a wrong set (and it also covers the static archive); here the same
    # question is read from the artifact, so the two views cannot disagree
    # silently. With no tool able to read the file, that is reported as such
    # rather than as an empty pass.
    share_obj=$runtime
    [ -n "$share_obj" ] || share_obj=$imp
    published=$(shared_exports "$share_obj")
    n_pub=$(printf '%s\n' "$published" | sed '/^$/d' | wc -l | tr -d ' ')
    log "abi-$cfg: consumer identical for static and shared ($(cat "$alog/consumer_static.txt"))"
    if [ "$n_pub" = "0" ]; then
        log "abi-$cfg: NOTE no nm/readelf/objdump view of $share_obj — export contract covered by tests/check_exports.py only"
    else
        extra=$(printf '%s\n' "$published" |
                grep -vE '^(crypto_get_alg|crypto_get_algorithms)$')
        if [ -n "$extra" ]; then
            log "abi-$cfg: FAIL (shared artifact publishes $n_pub symbol(s), beyond the contract: $(printf '%s' "$extra" | tr '\n' ' '))"
            printf 'abi-%s\tFAIL\texports\n' "$cfg" >>"$SUMMARY"
            return 1
        fi
        log "abi-$cfg: shared artifact publishes exactly $n_pub symbol(s): $(printf '%s' "$published" | tr '\n' ' ')"
    fi
    printf 'abi-%s\tPASS\t%s\n' "$cfg" "$(printf '%s' "$published" | tr '\n' ' ')" >>"$SUMMARY"
    return 0
}

say "CryptoLab stage-5 validation matrix"
say "repo:     $REPO"
say "builds:   $BUILD_ROOT"
say "results:  $RESULTS"
say "jobs:     $JOBS   per-test timeout: ${CTEST_TIMEOUT}s"
say "configs:  $CONFIGS"

overall=0
for cfg in $CONFIGS; do
    case " $CONFIGS_ALL " in
        *" $cfg "*) ;;
        *) die "unknown configuration '$cfg' (known: $CONFIGS_ALL)" ;;
    esac
    run_config "$cfg" || overall=1
done

# One ABI/API pass per available compiler, on the Release-shaped tree.
[ -d "$BUILD_ROOT/gcc-release" ] && { abi_check gcc-release || overall=1; }
[ -d "$BUILD_ROOT/clang-release" ] && { abi_check clang-release || overall=1; }

say ""
say "=== summary ($RESULTS/summary.tsv)"
# A configuration that never wrote its own row — the process was killed, an abort
# landed between two configurations — must not silently read as "not part of this
# run". Missing evidence is a result, and it is reported as one.
missing=""
for cfg in $CONFIGS; do
    grep -qE "^$cfg[[:space:]]" "$SUMMARY" || missing="$missing $cfg"
done
if [ -n "$missing" ]; then
    for cfg in $missing; do
        printf '%s\tNOT RUN\taborted before this configuration produced a result row\n' "$cfg" >>"$SUMMARY"
    done
    say "missing result row(s):$missing"
    overall=1
fi
column -t "$SUMMARY" 2>/dev/null || cat "$SUMMARY"
say ""
if [ $overall -ne 0 ]; then
    say "MATRIX_FAIL  (see the rows above; failing tests are listed with their names)"
elif [ -z "$(printf '%s' "$CONFIGS" | tr -d '[:space:]')" ]; then
    say "MATRIX_OK  (no configuration selected: only the ABI/API pass ran)"
else
    say "MATRIX_OK  (every selected configuration built, passed preflight and passed CTest)"
fi
exit $overall
