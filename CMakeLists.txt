cmake_minimum_required(VERSION 3.24)

project(cryptolab
    VERSION 1.0.0
    DESCRIPTION "Minimalist cryptographic library (PQC kernels)"
    LANGUAGES C)

# Release candidate marker. Independent verification (item 5 of the release
# acceptance directive, 2026-12-08) is not finished, so the project version is
# 1.0.0-rc.1: the numeric part is the frozen ABI v1.0.0 contract (version
# script CRYPTOLAB_1.0, struct layout pinned by tests/test_abi.c) and the
# suffix says this build is not the stable release. CMake package versions must
# be numeric, so the suffix is carried here and reported at configure time;
# clearing it is the owner's release decision, not a build-time option.
set(CRYPTOLAB_RELEASE_CANDIDATE "rc.1")
set(CRYPTOLAB_VERSION "${PROJECT_VERSION}-${CRYPTOLAB_RELEASE_CANDIDATE}")
message(STATUS "CryptoLab ${CRYPTOLAB_VERSION} "
       "(release candidate: стабильный релиз 1.0.0 не объявлен)")

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# The D-8 portability gate (tests/check_portability.py) has to know which flags
# each translation unit really got: an inert platform branch and a live one are
# the same bytes, and only the preprocessed view under the build's own -D set
# says which is which. compile_commands.json is that record, so it is emitted in
# every configuration.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(CRYPTO_BUILD_TESTS "Build the test suite" ON)
option(CRYPTO_TEST_RNG "Compile the library RNG with test hooks (fault injection + deterministic stream); test builds only" OFF)
option(CRYPTO_SANITIZE_ADDRESS "Build library and tests with AddressSanitizer" OFF)
option(CRYPTO_SANITIZE_UNDEFINED "Build library and tests with UndefinedBehaviorSanitizer" OFF)
option(CRYPTO_STACK_USAGE "Emit -fstack-usage files and run the per-operation stack analysis test" OFF)

# Registry composition. The organization follows liboqs' CONFIGURE.md split --
# family, then algorithm, then an explicit minimal list -- but the records live
# here and nowhere else: cmake/CryptoComposition.cmake holds one line per
# registry ID with its family, its wrapper component and its kernel group, and
# the build, the tests, the gates and the documentation generator all read what
# that one list derives. The old monolithic CRYPTO_FOUNDATION switch is gone:
# it is replaced by CRYPTO_HAS_FOUNDATION, which is true as soon as any
# enabled algorithm is served by a Foundation component.
set(CRYPTO_EXPECTED_ALG_COUNT 62)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/CryptoComposition.cmake)
crypto_composition_setup()
option(CRYPTO_TEST_ORACLE_MONOCYPHER "Link Monocypher into the test harness as an external differential oracle (never into the library; owner decisions D-3, RD-13 follow-up 2026-12-06)" ON)
option(CRYPTO_TEST_ORACLE_XZ_CRC64 "Link XZ's crc64_small.c into the test harness as the CRC-64/XZ differential oracle (never into the library; owner decisions D-3, RD-8)" ON)
option(CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS "Link libsodium's soft AEGIS-256 backend into the test harness as the AEGIS-256 differential oracle (never into the library; owner decisions D-3, RD-5 requirement 5)" ON)

# Build configurations. The validation matrix requires every suite to run in
# both Debug and Release, so the two names are declared here; the default stays
# empty (plain -O0 for own code, the audited -O3/-O2 for the kernel targets)
# because setting a CMAKE_BUILD_TYPE would silently add -DNDEBUG to the whole
# build and change the behaviour the existing baselines were measured against.
# Use -DCMAKE_BUILD_TYPE=Debug or =Release for those runs.
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release)

# IA-017. The two RNG options have to be read together: the hooks are what the
# test suite drives, and an archive built with them but without the suite is
# still an archive with the production file name. Rejecting the combination at
# configure time is what keeps "test-only" in CRYPTO_TEST_RNG a fact instead of
# a documentation promise; the sanctioned test builds (tests ON, RNG ON) are
# unaffected.
if(CRYPTO_TEST_RNG AND NOT CRYPTO_BUILD_TESTS)
    message(FATAL_ERROR
        "CRYPTO_TEST_RNG=ON requires CRYPTO_BUILD_TESTS=ON: the test hooks make "
        "the RNG stream deterministic, so an archive built without the test "
        "suite cannot be distinguished from a production library by name. "
        "Turn CRYPTO_TEST_RNG off, or build the tests that use it.")
endif()

set(CRYPTO_KERNEL_FLAGS -Wall -Wextra -O3)
set(CRYPTO_SNTRUP_FLAGS -Wall -Wextra -O2)
# Own code is held to strict C17 with pedantic diagnostics promoted to errors
# (owner decision D-2). Imported upstream code keeps the audited kernel flag
# set; any upstream exception is declared per target, never globally.
set(CRYPTO_LIB_FLAGS -Wall -Wextra -pedantic-errors)
set(CRYPTO_FOUNDATION_FLAGS -Wall -Wextra -pedantic-errors)
# Imported Foundation code is compiled like the imported PQ kernels: warnings
# on, no pedantic promotion, the same optimisation level the kernels use. Any
# further exception is declared per component by the helper below, never here.
set(CRYPTO_FOUNDATION_UPSTREAM_FLAGS -Wall -Wextra -O2)

# The registry composition reaches the sources through a generated internal
# header (crypto_composition.h), never through a public macro and never through
# include/crypto.h: the public API, the descriptor layout and the ABI are the
# same in every configuration, and what changes is only which entries
# crypto_get_algorithms() reports.
set(CRYPTO_COMPOSITION_INCLUDE ${CRYPTO_COMPOSITION_INCLUDE_DIR})

if(CRYPTO_STACK_USAGE)
    add_compile_options(-fstack-usage)
endif()

# Per-component upstream flag exceptions, empty unless the matching option is on.
set(CRYPTO_BEARSSL_UPSTREAM_FLAGS "")

if(CRYPTO_SANITIZE_ADDRESS OR CRYPTO_SANITIZE_UNDEFINED)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        if(CRYPTO_SANITIZE_ADDRESS)
            add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
            add_link_options(-fsanitize=address -fno-sanitize-recover=all)
        endif()
        if(CRYPTO_SANITIZE_UNDEFINED)
            # Trap mode needs no sanitizer runtime (libubsan is unavailable
            # in this environment's toolchains); any UB check aborts with
            # SIGILL, which fails the test process.
            add_compile_options(-fsanitize=undefined -fsanitize-trap=undefined)
            # BearSSL installs its class vtables by casting an implementation
            # pointer to the class function type (see
            # src/symcipher/aes_ct64_ctr.c:111), the usual C "objects by common
            # prefix" idiom. On Windows, Clang's -fsanitize=undefined also
            # switches on the machine-CFI based function check, which traps on
            # exactly that indirect call. GCC does not enable function in
            # -fsanitize=undefined, so this exception is Clang-only.
            if(CMAKE_C_COMPILER_ID STREQUAL "Clang" OR CMAKE_C_COMPILER_ID STREQUAL "AppleClang")
                set(CRYPTO_BEARSSL_UPSTREAM_FLAGS -fno-sanitize=function)
            endif()
        endif()
    else()
        message(WARNING "Sanitizer options require GNU/Clang; ignored for ${CMAKE_C_COMPILER_ID}")
    endif()
endif()

# ---------------------------------------------------------------------------
# Kernel object libraries (compiled exactly as audited; namespaces and RNG
# bridges are wired purely through compile definitions, kernel sources are
# byte-identical to the extracted tree)
# ---------------------------------------------------------------------------

# The kernel groups are compiled only for the algorithms this composition
# selected. The sources themselves are never edited for a configuration.
if(CRYPTO_KERNEL_mlkem)
# ML-KEM-1024: mlkem-native reference kernel, single unity TU.
add_library(crypto_kernel_mlkem OBJECT
    src/kernels/mlkem1024/mlkem_native/mlkem_native.c)
target_include_directories(crypto_kernel_mlkem PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native)
target_compile_definitions(crypto_kernel_mlkem PRIVATE
    MLK_CONFIG_PARAMETER_SET=1024
    randombytes=crypto_mlkem_randombytes)
target_compile_options(crypto_kernel_mlkem PRIVATE ${CRYPTO_KERNEL_FLAGS})
endif()

if(CRYPTO_KERNEL_mldsa)
# ML-DSA-87: mldsa-native reference kernel.
add_library(crypto_kernel_mldsa OBJECT
    src/kernels/mldsa87/mldsa/src/ct.c
    src/kernels/mldsa87/mldsa/src/debug.c
    src/kernels/mldsa87/mldsa/src/fips202/fips202.c
    src/kernels/mldsa87/mldsa/src/fips202/fips202x4.c
    src/kernels/mldsa87/mldsa/src/fips202/keccakf1600.c
    src/kernels/mldsa87/mldsa/src/packing.c
    src/kernels/mldsa87/mldsa/src/poly.c
    src/kernels/mldsa87/mldsa/src/poly_kl.c
    src/kernels/mldsa87/mldsa/src/polyvec.c
    src/kernels/mldsa87/mldsa/src/polyvec_lazy.c
    src/kernels/mldsa87/mldsa/src/sign.c)
target_include_directories(crypto_kernel_mldsa PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa/src)
target_compile_definitions(crypto_kernel_mldsa PRIVATE
    MLD_CONFIG_PARAMETER_SET=87
    MLD_CONFIG_NAMESPACE_PREFIX=mld
    randombytes=crypto_mldsa_randombytes)
target_compile_options(crypto_kernel_mldsa PRIVATE ${CRYPTO_KERNEL_FLAGS})
endif()

# sntrup1277: Streamlined NTRU Prime 1277 from
# libntruprime 20260717, factored core, compiled per module with dedicated
# namespaces exactly as in the audited build. c0/ (lowercase) is the canonical
# upstream interface directory name. The core carries the P2.1 approved RNG
# error-propagation patch (see src/kernels/sntrup1277/RNG_ERROR_PATCH.json).
if(CRYPTO_KERNEL_sntrup)
set(SNTRUP_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/sntrup1277)
set(SNTRUP_NIP ${SNTRUP_ROOT}/src-libntruprime)
set(SNTRUP_MODULES
    "kem|crypto_kem/sntrup1277/factored/kem.c|crypto_kem_sntrup1277_nip_##name|crypto_kem/sntrup1277/factored|c0/kem/sntrup1277/factored"
    "verify1847|crypto_verify/1847/ref/verify.c|crypto_##name##_1847|crypto_verify/1847/ref|c0/verify/1847/ref"
    "enc7879|crypto_encode/1277x7879/portable/encode.c|crypto_##name##_1277x7879|crypto_encode/1277x7879/portable|c0/encode/1277x7879/portable"
    "dec7879|crypto_decode/1277x7879/int16/decode.c|crypto_##name##_1277x7879|crypto_decode/1277x7879/int16|c0/decode/1277x7879/int16"
    "dec2627|crypto_decode/1277x2627/int16/decode.c|crypto_##name##_1277x2627|crypto_decode/1277x2627/int16|c0/decode/1277x2627/int16"
    "enc2627r|crypto_encode/1277x2627round/ref/encode.c|crypto_##name##_1277x2627round|crypto_encode/1277x2627round/ref|c0/encode/1277x2627round/ref"
    "enc2627|crypto_encode/1277x2627/portable/encode.c|crypto_##name##_1277x2627|crypto_encode/1277x2627/portable|c0/encode/1277x2627/portable"
    "encx3|crypto_encode/1277x3/ref/encode.c|crypto_##name##_1277x3|crypto_encode/1277x3/ref|c0/encode/1277x3/ref"
    "decx3|crypto_decode/1277x3/ref/decode.c|crypto_##name##_1277x3|crypto_decode/1277x3/ref|c0/decode/1277x3/ref"
    "encxf3|crypto_encode/1277xfreeze3/ref/encode.c|crypto_##name##_1277xfreeze3|crypto_encode/1277xfreeze3/ref|c0/encode/1277xfreeze3/ref"
    "decxint32|crypto_decode/1277xint32/ref/decode.c|crypto_##name##_1277xint32|crypto_decode/1277xint32/ref|c0/decode/1277xint32/ref"
    "decxint16|crypto_decode/1277xint16/ref/decode.c|crypto_##name##_1277xint16|crypto_decode/1277xint16/ref|c0/decode/1277xint16/ref"
    "encxint16|crypto_encode/1277xint16/ref/encode.c|crypto_##name##_1277xint16|crypto_encode/1277xint16/ref|c0/encode/1277xint16/ref"
    "decint16|crypto_decode/int16/ref/decode.c|crypto_##name##_int16|crypto_decode/int16/ref|c0/decode/int16/ref"
    "encint16|crypto_encode/int16/ref/encode.c|crypto_##name##_int16|crypto_encode/int16/ref|c0/encode/int16/ref"
    "weight|crypto_core/weightsntrup1277/ref/weight.c|crypto_##name##_weightsntrup1277|crypto_core/weightsntrup1277/ref|c0/core/weightsntrup1277/ref"
    "wforce|crypto_core/wforcesntrup1277/simpler/wforce.c|crypto_##name##_wforcesntrup1277|crypto_core/wforcesntrup1277/simpler|c0/core/wforcesntrup1277/simpler"
    "scale3|crypto_core/scale3sntrup1277/ref/core.c|crypto_##name##_scale3sntrup1277|crypto_core/scale3sntrup1277/ref|c0/core/scale3sntrup1277/ref"
    "invsn|crypto_core/invsntrup1277/portable/recip.c|crypto_##name##_invsntrup1277|crypto_core/invsntrup1277/portable|c0/core/invsntrup1277/portable"
    "inv3|crypto_core/inv3sntrup1277/bits64/recip.c|crypto_##name##_inv3sntrup1277|crypto_core/inv3sntrup1277/bits64|c0/core/inv3sntrup1277/bits64"
    "mult3|crypto_core/mult3sntrup1277/compact/mult.c|crypto_##name##_mult3sntrup1277|crypto_core/mult3sntrup1277/compact|c0/core/mult3sntrup1277/compact"
    "mults|crypto_core/multsntrup1277/compact/mult.c|crypto_##name##_multsntrup1277|crypto_core/multsntrup1277/compact|c0/core/multsntrup1277/compact"
    "sortu32|crypto_sort/uint32/useint32/sort.c|crypto_##name##_uint32|crypto_sort/uint32/useint32|c0/sort/uint32/useint32"
    "sorti32|crypto_sort/int32/portable4/sort.c|crypto_##name##_int32|crypto_sort/int32/portable4|c0/sort/int32/portable4"
    "hashsha|crypto_hash/sha512/ref/hash.c|crypto_##name##_sha512|crypto_hash/sha512/ref|c0/hash/sha512/ref"
    "hblocks|crypto_hashblocks/sha512/compact/blocks.c|crypto_##name##_sha512|crypto_hashblocks/sha512/compact|c0/hashblocks/sha512/compact")

foreach(spec IN LISTS SNTRUP_MODULES)
    string(REPLACE "|" ";" fields "${spec}")
    list(GET fields 0 mod)
    list(GET fields 1 src_rel)
    list(GET fields 2 ns)
    list(GET fields 3 inc1)
    list(GET fields 4 inc2)
    add_library(crypto_kernel_sntrup_${mod} OBJECT ${SNTRUP_NIP}/${src_rel})
    # CMake refuses to pass function-style macro definitions on the
    # command line; the audited P1 build passed them as plain compiler
    # flags, which we replicate here verbatim.
    target_compile_options(crypto_kernel_sntrup_${mod} PRIVATE
        "-DCRYPTO_NAMESPACE(name)=${ns}")
    if(mod STREQUAL "kem")
        target_compile_definitions(crypto_kernel_sntrup_${mod} PRIVATE
            randombytes=crypto_sntrup_randombytes)
    endif()
    target_include_directories(crypto_kernel_sntrup_${mod} PRIVATE
        ${SNTRUP_NIP}/${inc1}
        ${SNTRUP_NIP}/${inc2}
        ${SNTRUP_NIP}/glue
        ${SNTRUP_NIP}/cryptoint)
    target_compile_options(crypto_kernel_sntrup_${mod} PRIVATE ${CRYPTO_SNTRUP_FLAGS})
    list(APPEND SNTRUP_OBJECT_TARGETS crypto_kernel_sntrup_${mod})
endforeach()
# Adapter over the factored core.
add_library(crypto_kernel_sntrup_adapter OBJECT ${SNTRUP_ROOT}/adapter-nip.c)
target_include_directories(crypto_kernel_sntrup_adapter PRIVATE
    ${SNTRUP_ROOT}/src
    ${SNTRUP_NIP}/glue)
target_compile_options(crypto_kernel_sntrup_adapter PRIVATE ${CRYPTO_SNTRUP_FLAGS})
list(APPEND SNTRUP_OBJECT_TARGETS crypto_kernel_sntrup_adapter)
# The object set is resolved from this list, so the per-module kernel targets
# are named in one place.
set(CRYPTO_KERNEL_TARGETS_sntrup ${SNTRUP_OBJECT_TARGETS})
endif()

# SLH-DSA-SHA2-256f: the slhdsa-c reference kernel (pq-code-package/slhdsa-c @
# dbfe42e6b0268ba31d568166550ee5bffa3be67d), imported byte-identically. These
# four TUs are the production closure of the SHA-2 family; the other parameter
# sets inside slh_sha2.c are struct initializers that nothing references here.
# The kernel takes its RBG as a function pointer, so no randombytes rename is
# needed, and it is built without SLH_EXPERIMENTAL: that switch would enable the
# upstream instrumentation counters, which are mutable globals.
if(CRYPTO_KERNEL_slh)
add_library(crypto_kernel_slh OBJECT
    src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_dsa.c
    src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_sha2.c
    src/kernels/slh-dsa-sha2-256f/slhdsa-c/sha2_256.c
    src/kernels/slh-dsa-sha2-256f/slhdsa-c/sha2_512.c)
target_include_directories(crypto_kernel_slh PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/slh-dsa-sha2-256f/slhdsa-c)
target_compile_options(crypto_kernel_slh PRIVATE ${CRYPTO_KERNEL_FLAGS})
endif()

if(CRYPTO_TEST_ORACLE_MONOCYPHER)
    # D-3: an external differential oracle lives in the test tree only. The
    # option must never be a silently ineffective knob, so the missing import
    # (a partial checkout) is a configured-time failure rather than a skipped
    # suite. ON by default since the owner ruling of 2026-12-06: an oracle that
    # a default build does not run is a differential test nobody runs, and the
    # Monocypher import is the only external corroboration of ten Foundation
    # registry entries (six from RD-1 plus xchacha20 and xchacha20-poly1305 from
    # RD-6). Nothing here links into the shipped library: the oracle objects are
    # reachable only from test executables, and check_static_link.py fails with
    # ORACLE-SYMBOL if any name in tests/oracle/monocypher/ORACLE_MANIFEST.json
    # reaches a shipped artifact.
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/monocypher/monocypher.c)
        message(FATAL_ERROR
            "CRYPTO_TEST_ORACLE_MONOCYPHER=ON needs tests/oracle/monocypher/"
            "monocypher.c (Monocypher 4.0.3, test-only per D-3); the import is "
            "pinned by tests/oracle/monocypher/ORACLE_MANIFEST.json. Use "
            "-DCRYPTO_TEST_ORACLE_MONOCYPHER=OFF to build without it.")
    endif()
    if(NOT CRYPTO_SUITE_test_oracle_monocypher AND NOT CRYPTO_SUITE_test_oracle_libsodium_xchacha)
        # The oracle has no subject: neither its own suite nor the XChaCha
        # differential can run in this composition. Reported, not fatal, so
        # every composition configures. Same treatment as the crc64 and AEGIS
        # cases.
        message(STATUS
            "CRYPTO_TEST_ORACLE_MONOCYPHER=ON has no effect in this registry "
            "composition; the oracle is not built.")
        set(CRYPTO_TEST_ORACLE_MONOCYPHER OFF)
    endif()
endif()

if(CRYPTO_TEST_ORACLE_XZ_CRC64)
    # D-3 + RD-8, same shape as the Monocypher oracle above. ON by default
    # because the imported module is one 1 KiB upstream file plus a table
    # header, so the differential costs nothing to build; the check that it
    # agrees with the wrapper is the provenance evidence RD-8 asked for, and a
    # silently skipped oracle would be a formally passed gate with no content.
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/xz-crc64/crc64_small.c)
        message(FATAL_ERROR
            "CRYPTO_TEST_ORACLE_XZ_CRC64=ON needs tests/oracle/xz-crc64/"
            "crc64_small.c (XZ 5.8.2beta, test-only per D-3); the import is "
            "pinned by tests/oracle/xz-crc64/ORACLE_MANIFEST.json. Use "
            "-DCRYPTO_TEST_ORACLE_XZ_CRC64=OFF to build without it.")
    endif()
    if(NOT CRYPTO_SUITE_test_oracle_xz_crc64)
        # No crc64-xz entry in this composition means no subject for the oracle;
        # switching the knob off is then correct rather than a silent skip.
        message(STATUS
            "CRYPTO_TEST_ORACLE_XZ_CRC64=ON has no effect in this registry "
            "composition; the oracle is not built.")
        set(CRYPTO_TEST_ORACLE_XZ_CRC64 OFF)
    endif()
endif()

if(CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS)
    # D-3 + RD-5 owner requirement 5, same shape as the two oracles above. ON by
    # default: the whole import is three upstream translation units, and an
    # oracle that is configured off by default is a differential test that
    # nobody runs, which would leave the bitsliced kernel corroborated only by
    # the nine RFC 10032 vectors.
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/libsodium-aegis/src/libsodium/crypto_aead/aegis256/aegis256_soft.c)
        message(FATAL_ERROR
            "CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS=ON needs tests/oracle/libsodium-aegis/"
            "src/libsodium/crypto_aead/aegis256/aegis256_soft.c (libsodium "
            "77e1ce5d6dee871c49ef211222ba18ef0c486bda, test-only per D-3); the import is "
            "pinned by tests/oracle/libsodium-aegis/ORACLE_MANIFEST.json. Use "
            "-DCRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS=OFF to build without it.")
    endif()
    if(NOT CRYPTO_SUITE_test_oracle_libsodium_aegis)
        # No aegis-256 entry in this composition means no subject for the oracle.
        message(STATUS
            "CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS=ON has no effect in this "
            "registry composition; the oracle is not built.")
        set(CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS OFF)
    endif()
endif()

# ---------------------------------------------------------------------------
# Foundation component helper.
#
# Every imported component needs the same shape: upstream files compiled with
# the kernel-style flags (imported code is not held to -pedantic-errors; owner
# decision D-2 declares exceptions per target, never globally) and own wrapper
# files compiled strictly. Two OBJECT targets per component express exactly
# that split. Attribution in the property gates stays path-based, so the
# target names carry no security meaning.
function(crypto_foundation_component name)
    if(NOT CRYPTO_COMPONENT_${name})
        # No enabled algorithm is served by this component, so neither its
        # imported sources nor its wrapper are compiled or linked.
        return()
    endif()
    cmake_parse_arguments(CFC "" ""
        "UPSTREAM_SOURCES;OWN_SOURCES;DEFINES;INCLUDES;UPSTREAM_FLAGS" ${ARGN})
    set(CFC_ALL_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/common
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/upstream/${name}
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/${name}
        ${CFC_INCLUDES})
    set(CFC_TARGETS "")
    if(CFC_UPSTREAM_SOURCES)
        add_library(crypto_foundation_${name}_up OBJECT ${CFC_UPSTREAM_SOURCES})
        target_include_directories(crypto_foundation_${name}_up
            PUBLIC ${CFC_ALL_INCLUDES})
        target_compile_definitions(crypto_foundation_${name}_up
            PRIVATE ${CFC_DEFINES})
        target_compile_options(crypto_foundation_${name}_up PRIVATE
            ${CRYPTO_FOUNDATION_UPSTREAM_FLAGS} ${CFC_UPSTREAM_FLAGS})
        list(APPEND CFC_TARGETS crypto_foundation_${name}_up)
    endif()
    if(CFC_OWN_SOURCES)
        add_library(crypto_foundation_${name}_own OBJECT ${CFC_OWN_SOURCES})
        target_include_directories(crypto_foundation_${name}_own
            PUBLIC ${CFC_ALL_INCLUDES})
        target_compile_definitions(crypto_foundation_${name}_own
            PRIVATE ${CFC_DEFINES})
        target_compile_options(crypto_foundation_${name}_own PRIVATE
            ${CRYPTO_FOUNDATION_FLAGS})
        target_link_libraries(crypto_foundation_${name}_own
            PRIVATE crypto_foundation_common)
        list(APPEND CFC_TARGETS crypto_foundation_${name}_own)
    endif()
    # Append as a list, not as a concatenated string: a leading ";" would
    # reach the library targets as an empty element and yield
    # $<TARGET_OBJECTS:> with no target in it.
    set(CRYPTO_FOUNDATION_TARGETS
        ${CRYPTO_FOUNDATION_TARGETS} ${CFC_TARGETS} PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------
# Foundation layer, own code: the common utility module every wrapper builds
# on. It is CryptoLab-authored, so the allocation ban and strict C17 bind it
# exactly like the wrapper and the adapters; only the trees under
# src/foundation/upstream/ are treated as imported upstream.
#
# Behind the derived CRYPTO_HAS_FOUNDATION so that a build without any
# Foundation algorithm stays byte-for-byte the library it was before Foundation
# existed (owner decision D-5: the PQ kernels must not acquire a Foundation
# dependency).
# ---------------------------------------------------------------------------
if(CRYPTO_HAS_FOUNDATION)
    add_library(crypto_foundation_common OBJECT src/foundation/common/cf_util.c)
    target_include_directories(crypto_foundation_common PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/common)
    target_compile_options(crypto_foundation_common PRIVATE
        ${CRYPTO_FOUNDATION_FLAGS})

    # Group I: the system CSPRNG exposed as a registry entry. Only the contract
    # adapter is Foundation code; the implementation stays src/random.c, which is
    # compiled in every configuration because it is also where the kernels and
    # adapters get their entropy.
    if(CRYPTO_COMPONENT_rng)
        add_library(crypto_foundation_rng OBJECT
            src/foundation/wrappers/rng/cf_rng.c)
        target_include_directories(crypto_foundation_rng PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/rng
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_options(crypto_foundation_rng PRIVATE
            ${CRYPTO_FOUNDATION_FLAGS})
        # The object set is resolved from this list, so the wrapper is named once.
        list(APPEND CRYPTO_FOUNDATION_TARGETS crypto_foundation_rng)
    endif()

    # ---------------------------------------------------------------------
    # Imported Foundation components (owner decisions D-0, D-7, D-8). Each
    # call creates an "<name>_up" target for the imported code and an
    # "<name>_own" target for the wrapper, so the flag discipline is visible
    # per file class rather than negotiated per directory.
    #
    # The -include of a wrapper-side namespace header, or the -D renames, are
    # the D-7 mechanism: upstream sources stay byte-identical while their
    # link-visible names stop colliding with other components in the same
    # library (Argon2's blake2b() and Group D's BLAKE2b would otherwise be
    # two different definitions of one symbol).
    # ---------------------------------------------------------------------
    crypto_foundation_component(blake2
        UPSTREAM_SOURCES
            src/foundation/upstream/blake2/blake2b-ref.c
            src/foundation/upstream/blake2/blake2s-ref.c
        OWN_SOURCES src/foundation/wrappers/blake2/cf_blake2.c
        UPSTREAM_FLAGS -include cf_blake2_namespace.h)

    crypto_foundation_component(blake3
        UPSTREAM_SOURCES
            src/foundation/upstream/blake3/blake3.c
            src/foundation/upstream/blake3/blake3_portable.c
        OWN_SOURCES
            src/foundation/wrappers/blake3/cf_blake3.c
            src/foundation/wrappers/blake3/cf_blake3_dispatch_portable.c
        DEFINES BLAKE3_NO_SSE2 BLAKE3_NO_SSE41 BLAKE3_NO_AVX2
                BLAKE3_NO_AVX512 BLAKE3_USE_NEON=0
        UPSTREAM_FLAGS -include cf_blake3_namespace.h)

    crypto_foundation_component(siphash
        UPSTREAM_SOURCES src/foundation/upstream/siphash/siphash.c
        OWN_SOURCES src/foundation/wrappers/siphash/cf_siphash.c
        UPSTREAM_FLAGS -include cf_siphash_namespace.h)

    crypto_foundation_component(ascon
        UPSTREAM_SOURCES src/foundation/upstream/ascon/aead.c
        OWN_SOURCES src/foundation/wrappers/ascon/cf_ascon.c
        DEFINES crypto_aead_encrypt=cf_ascon_aead128_encrypt
                crypto_aead_decrypt=cf_ascon_aead128_decrypt)

    # RD-5: aegis-bitsliced, imported with AEGIS_NO_VECTOR_SBOX so the active
    # configuration is the portable bitsliced scalar S-box (D-8), and with the
    # one-line localization patch for the mutable optblocker_u16 (CL-AEGIS-01).
    crypto_foundation_component(aegis
        UPSTREAM_SOURCES
            src/foundation/upstream/aegis/src/aegis256.c
            src/foundation/upstream/aegis/src/common.c
        OWN_SOURCES src/foundation/wrappers/aegis/cf_aegis.c
        DEFINES AEGIS_NO_VECTOR_SBOX
        INCLUDES src/foundation/upstream/aegis/src
        UPSTREAM_FLAGS -include cf_aegis_namespace.h)

    # RD-6, option B: the isolated libsodium XChaCha closure. Eight
    # translation units and their 22-header include closure, pinned to
    # 77e1ce5d6dee871c49ef211222ba18ef0c486bda (ISC); see
    # src/foundation/upstream/libsodium/FOUNDATION_MANIFEST.json. The dispatchers
    # (CL-SODIUM-04/05) are made stateless, so the portable scalar path
    # (chacha20_ref, donna32) is what this build produces by construction rather
    # than by an uninitialised library, which is the D-8 requirement for these
    # two algorithms. CONFIGURED=1 is what makes private/common.h take the
    # "build was configured" branch instead of falling back to detection;
    # tests/check_portability.py re-derives the active preprocessed view from the
    # compile command, so the inert SIMD/text branches in the imported files are
    # judged as configured, not as raw text. HAVE_GCC_MEMORY_FENCES is the macro
    # upstream's own configure step defines for GCC and Clang; without it
    # private/common.h:288-293 expands ACQUIRE_FENCE to (void) 0 and the barrier
    # that aead_xchacha20poly1305.c:115 puts between crypto_verify_16() and the
    # plaintext write disappears from the source-level build. Measured on this
    # target: defining it changes no instruction (x86-64 acquire fences are free)
    # for GCC and Clang at -O1/-O2/-O3/-Os, and adds no undefined symbol, so this
    # is fidelity to the configured upstream rather than a claim of new machine
    # protection; the ordering itself is confirmed in the shipped object, where
    # the verify call precedes the branch that skips the keystream call.
    crypto_foundation_component(libsodium
        UPSTREAM_SOURCES
            src/foundation/upstream/libsodium/src/libsodium/crypto_aead/xchacha20poly1305/aead_xchacha20poly1305.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_core/hchacha20/core_hchacha20.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_onetimeauth/poly1305/donna/poly1305_donna.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_onetimeauth/poly1305/onetimeauth_poly1305.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_stream/chacha20/ref/chacha20_ref.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_stream/chacha20/stream_chacha20.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_stream/xchacha20/stream_xchacha20.c
            src/foundation/upstream/libsodium/src/libsodium/crypto_verify/verify.c
        OWN_SOURCES src/foundation/wrappers/libsodium/cf_libsodium.c
        DEFINES CONFIGURED=1 HAVE_GCC_MEMORY_FENCES=1
        INCLUDES
            src/foundation/upstream/libsodium/src/libsodium/include
            src/foundation/upstream/libsodium/src/libsodium/include/sodium
        UPSTREAM_FLAGS -include cf_libsodium_namespace.h)

    crypto_foundation_component(bearssl
        UPSTREAM_SOURCES
            src/foundation/upstream/bearssl/src/symcipher/aes_ct64.c
            src/foundation/upstream/bearssl/src/symcipher/aes_ct64_enc.c
            src/foundation/upstream/bearssl/src/symcipher/aes_ct64_dec.c
            src/foundation/upstream/bearssl/src/symcipher/aes_ct64_ctr.c
            src/foundation/upstream/bearssl/src/symcipher/aes_ct64_cbcenc.c
            src/foundation/upstream/bearssl/src/symcipher/aes_ct64_cbcdec.c
            src/foundation/upstream/bearssl/src/aead/gcm.c
            src/foundation/upstream/bearssl/src/hash/ghash_ctmul.c
            src/foundation/upstream/bearssl/src/codec/dec32le.c
            src/foundation/upstream/bearssl/src/codec/enc32le.c
        OWN_SOURCES src/foundation/wrappers/bearssl/cf_bearssl.c
        UPSTREAM_FLAGS ${CRYPTO_BEARSSL_UPSTREAM_FLAGS}
        INCLUDES
            src/foundation/upstream/bearssl/src
            src/foundation/upstream/bearssl/inc)
    crypto_foundation_component(argon2
        UPSTREAM_SOURCES
            src/foundation/upstream/argon2/src/argon2.c
            src/foundation/upstream/argon2/src/core.c
            src/foundation/upstream/argon2/src/ref.c
            src/foundation/upstream/argon2/src/encoding.c
            src/foundation/upstream/argon2/src/blake2/blake2b.c
        OWN_SOURCES src/foundation/wrappers/argon2/cf_argon2.c
        DEFINES ARGON2_NO_THREADS
        INCLUDES
            src/foundation/upstream/argon2/include
            src/foundation/upstream/argon2/src
        UPSTREAM_FLAGS -include cf_argon2_namespace.h)

    # XKCP is the Keccak layer: SHA3, SHAKE, cSHAKE, KMAC, TurboSHAKE and
    # KangarooTwelve, one-shot and streaming (owner decision D-6). The
    # component's config.h and align.h are wrapper-side build configuration,
    # not imported files, and live in the wrapper directory that the helper
    # already puts on the include path.
    crypto_foundation_component(xkcp
        UPSTREAM_SOURCES
            src/foundation/upstream/xkcp/KeccakP-1600-reference.c
            src/foundation/upstream/xkcp/KeccakSponge.c
            src/foundation/upstream/xkcp/KangarooTwelve.c
            src/foundation/upstream/xkcp/TurboSHAKE.c
            src/foundation/upstream/xkcp/SP800-185.c
        OWN_SOURCES src/foundation/wrappers/xkcp/cf_xkcp.c
        UPSTREAM_FLAGS -include cf_xkcp_namespace.h)

    # HACL* is the hash/MAC/KDF/stream layer: SHA-2, SHA-3, SHAKE, HMAC, HKDF,
    # ChaCha20, Poly1305 and ChaCha20-Poly1305 (owner decisions D-6, D-7). The
    # imported units are KaRaMeL output with no namespacing mechanism, so the
    # 100 link-visible Hacl_* globals are renamed by compile definitions
    # supplied here through cf_hacl_namespace.h; the wrapper translation units
    # include the same header, so nothing in the objects keeps an unprefixed
    # Hacl_* name.
    crypto_foundation_component(hacl
        UPSTREAM_SOURCES
            src/foundation/upstream/hacl/Hacl_Hash_SHA2.c
            src/foundation/upstream/hacl/Hacl_Hash_SHA3.c
            src/foundation/upstream/hacl/Hacl_HMAC.c
            src/foundation/upstream/hacl/Hacl_HKDF.c
            src/foundation/upstream/hacl/Hacl_Chacha20.c
            src/foundation/upstream/hacl/Hacl_MAC_Poly1305.c
            src/foundation/upstream/hacl/Hacl_AEAD_Chacha20Poly1305.c
        OWN_SOURCES
            src/foundation/wrappers/hacl/cf_hacl_hash.c
            src/foundation/wrappers/hacl/cf_hacl_keccak.c
            src/foundation/wrappers/hacl/cf_hacl_mac.c
            src/foundation/wrappers/hacl/cf_hacl_kdf.c
            src/foundation/wrappers/hacl/cf_hacl_stream.c
            src/foundation/wrappers/hacl/cf_hacl_aead.c
        UPSTREAM_FLAGS -D_DEFAULT_SOURCE -include cf_hacl_namespace.h)

    # Group H (owner decision RD-2): xxHash v0.8.4 for the four registered
    # fast hashes. The upstream ships no separate XXH3 unit at this revision
    # (xxh3.h is a retirement stub; the XXH3 implementation lives inside
    # xxhash.h), so the whole scalar backend is one translation unit. The
    # defines below are what the revised D-8 asks for: XXH_VECTOR pins the
    # portable scalar computational path (an SSE2/AVX2/AVX512 branch would
    # otherwise be selected from host macros), XXH_FORCE_MEMORY_ACCESS=0 keeps
    # every word load on the memcpy form, XXH_NO_STDLIB removes the malloc
    # path that XXH*_createState would otherwise reach, and XXH_NAMESPACE is
    # the upstream namespacing mechanism (D-7 (a)), recorded in
    # tests/static_link_baseline.json rather than renamed away. xxh_x86dispatch
    # is not imported: it is the runtime CPU dispatch D-8 forbids.
    crypto_foundation_component(xxhash
        UPSTREAM_SOURCES src/foundation/upstream/xxhash/xxhash.c
        OWN_SOURCES src/foundation/wrappers/xxhash/cf_xxhash.c
        DEFINES XXH_NAMESPACE=CFLAB_ XXH_VECTOR=XXH_SCALAR
                XXH_FORCE_MEMORY_ACCESS=0 XXH_NO_STDLIB=1)

    # Group H (owner decision RD-9): rapidhash v3, pinned at the tag revision
    # rather than the repository HEAD. The component is header-only -- the
    # upstream release contains no .c file -- so there is no upstream object
    # target: the imported header is included by the own wrapper and compiled
    # with the strict Foundation flags, which it survives clean on both
    # compilers. Nothing is defined on the command line: rapidhash.h's own
    # guards install the default RAPIDHASH_FAST / RAPIDHASH_COMPACT pair, and
    # passing either macro would make the header redefine it. No D-7
    # namespacing is needed because every upstream definition has internal
    # linkage, so the component adds no symbol to the archive at all (see
    # src/foundation/upstream/rapidhash/FOUNDATION_MANIFEST.json).
    crypto_foundation_component(rapidhash
        OWN_SOURCES src/foundation/wrappers/rapidhash/cf_rapidhash.c)

    # Group H (owner decisions RD-7, RD-8): the CRC checksum family. No
    # UPSTREAM_SOURCES at all -- the shipped object is CryptoLab's own C17 code
    # over compile-time tables whose *values* carry the approved provenance.
    # The imported libcrc files under src/foundation/upstream/libcrc/ are the
    # development-time table generator: they belong to no target, so no libcrc
    # object can reach the library (RD-7), and check_portability reports them as
    # an imported source that is not part of this configuration rather than as
    # a violation.
    crypto_foundation_component(crc
        OWN_SOURCES src/foundation/wrappers/crc/cf_crc.c)

    # Component test suites include their wrapper headers for the context-size
    # and limit macros, which are wrapper-side and not part of the public
    # header; the Argon2 suite additionally reads the upstream headers it
    # cross-checks against. The list is explicit so a new component cannot
    # become includable by accident.
    set(CRYPTO_FOUNDATION_WRAPPER_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/rng
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/blake2
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/blake3
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/siphash
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/ascon
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/aegis
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/bearssl
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/argon2
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/xkcp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/hacl
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/libsodium
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/xxhash
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/rapidhash
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/crc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/upstream/argon2/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/upstream/argon2/src)

    # Generated KAT vectors live one directory deeper than the suites that
    # include them by bare name, so each data directory is on the include path.
    set(CRYPTO_FOUNDATION_DATA_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/ascon
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/aegis
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/blake
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/hacl
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/xkcp
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/xxhash
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/rapidhash
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/libsodium)
endif()

# ---------------------------------------------------------------------------
# Library core object library (registry, RNG, adapters)
# ---------------------------------------------------------------------------
# The core is the registry, the internal entropy bridge and exactly the
# adapters this composition selected. src/random.c is never conditional: it is
# the entropy source the kernels and adapters call, and removing the public
# system-rng entry does not remove it.
set(CRYPTO_CORE_SOURCES src/crypto.c src/random.c)
crypto_composition_source_list(ADAPTER _crypto_adapters)
list(APPEND CRYPTO_CORE_SOURCES ${_crypto_adapters})

# Kernel namespaces and RNG bridges are wired per adapter rather than globally,
# so an adapter that is not built brings no definitions with it.
set(CRYPTO_ADAPTER_DEFINES "")
if(CRYPTO_STATE_kem_ml1024)
    list(APPEND CRYPTO_ADAPTER_DEFINES MLK_CONFIG_PARAMETER_SET=1024)
endif()
if(CRYPTO_STATE_sign_ml87)
    list(APPEND CRYPTO_ADAPTER_DEFINES MLD_CONFIG_PARAMETER_SET=87
        MLD_CONFIG_NAMESPACE_PREFIX=mld)
endif()

add_library(crypto_core OBJECT ${CRYPTO_CORE_SOURCES})
target_include_directories(crypto_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/adapters
    ${CRYPTO_COMPOSITION_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/slh-dsa-sha2-256f/slhdsa-c
    ${SNTRUP_ROOT}/src
    ${SNTRUP_NIP}/glue)
target_compile_definitions(crypto_core PRIVATE ${CRYPTO_ADAPTER_DEFINES})
# OQ-7: crypto_core is compiled WITHOUT CRYPTO_TEST_RNG in every
# configuration -- the production object set never carries the test hooks.
# The sanctioned test-RNG state lives only in crypto_core_testrng below.
target_compile_options(crypto_core PRIVATE ${CRYPTO_LIB_FLAGS})

# ---------------------------------------------------------------------------
# Final library targets: static + shared, exactly two exported symbols
# ---------------------------------------------------------------------------
# Static and shared are assembled from one object list, so both libraries
# report the same registry in every configuration. Kernel and wrapper objects
# come from the composition records, never from a second list kept by hand.
# GNUInstallDirs is included here, not next to the install rules, because the
# targets themselves reference the install-relative include path below.
include(GNUInstallDirs)
set(CRYPTO_ALL_OBJECTS $<TARGET_OBJECTS:crypto_core>)
crypto_composition_source_list(KERNEL _crypto_kernel_targets)
foreach(tgt IN LISTS _crypto_kernel_targets)
    list(APPEND CRYPTO_ALL_OBJECTS $<TARGET_OBJECTS:${tgt}>)
endforeach()
if(CRYPTO_HAS_FOUNDATION)
    list(APPEND CRYPTO_ALL_OBJECTS $<TARGET_OBJECTS:crypto_foundation_common>)
    foreach(tgt IN LISTS CRYPTO_FOUNDATION_TARGETS)
        list(APPEND CRYPTO_ALL_OBJECTS $<TARGET_OBJECTS:${tgt}>)
    endforeach()
endif()

add_library(crypto STATIC ${CRYPTO_ALL_OBJECTS})
add_library(crypto_shared SHARED ${CRYPTO_ALL_OBJECTS})

foreach(tgt crypto crypto_shared)
    # BUILD_INTERFACE keeps the in-tree absolute path for the harness,
    # INSTALL_INTERFACE the relative one is what an exported target may carry: a
    # package file that names the source tree of the machine that built it would
    # resolve to nothing on the consumer's machine.
    target_include_directories(${tgt} PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    set_target_properties(${tgt} PROPERTIES
        C_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON)
endforeach()

if(WIN32)
    target_link_libraries(crypto_shared PRIVATE bcrypt)
    target_link_libraries(crypto PUBLIC bcrypt)
    set_target_properties(crypto_shared PROPERTIES
        LINK_FLAGS "${CMAKE_CURRENT_SOURCE_DIR}/src/cryptolab.def")
else()
    target_link_libraries(crypto_shared PRIVATE ${CMAKE_DL_LIBS})
    set_target_properties(crypto_shared PROPERTIES
        LINK_FLAGS "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/cryptolab.exports")
endif()

# Artifact name: cryptolab, NOT crypto. The crypto name collides with
# OpenSSL on Debian (libcrypto) and previously produced a DLL whose import
# name (from the .def LIBRARY statement) differed from its file name.
# The public API symbols crypto_get_alg / crypto_get_algorithms and the
# public header crypto.h keep their names.
set_target_properties(crypto PROPERTIES
    OUTPUT_NAME cryptolab
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/static)
set_target_properties(crypto_shared PROPERTIES
    OUTPUT_NAME cryptolab
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/shared
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/shared)
if(WIN32)
    # File name must match the PE import name (cryptolab.dll, from the .def
    # LIBRARY statement); MinGW would otherwise emit libcryptolab.dll.
    # Linux keeps the lib prefix: libcryptolab.so.1.0.0, SONAME
    # libcryptolab.so.1, linked as -lcryptolab. The SONAME major follows the
    # CRYPTOLAB_1.0 symbol version in src/cryptolab.exports.
    set_target_properties(crypto_shared PROPERTIES PREFIX "")
endif()

# ---------------------------------------------------------------------------
# OQ-7 (IA-017): the test-RNG twin of the shipped library (test builds only)
#
# CRYPTO_TEST_RNG must never change what a production artifact contains. The
# sanctioned test-RNG state therefore lives in a separate object set
# (crypto_core_testrng, the same sources as crypto_core plus the
# CRYPTO_TEST_RNG definition) that reaches exactly one consumer: the
# test-only static archive libcryptolab_testrng.a. That archive is never
# named by any install() rule and never enters an export set, so it cannot
# reach a production SDK; the installed-SDK gate (tests/check_install_sdk.py)
# additionally rejects any file with "test" in its name. The three suites
# that drive the hooks (test_rng_fail, test_differential,
# test_foundation_rng) link this archive; every other test keeps linking the
# production library, so test-RNG state cannot spread through the harness.
# The IA-017 configure guard above remains as defense in depth: without the
# test suite there is no sanctioned consumer, so the combination is rejected.
# ---------------------------------------------------------------------------
if(CRYPTO_BUILD_TESTS AND CRYPTO_TEST_RNG)
    set(CRYPTO_TESTRNG_OBJECTS ${CRYPTO_ALL_OBJECTS})
    list(REMOVE_ITEM CRYPTO_TESTRNG_OBJECTS $<TARGET_OBJECTS:crypto_core>)
    list(PREPEND CRYPTO_TESTRNG_OBJECTS $<TARGET_OBJECTS:crypto_core_testrng>)

    add_library(crypto_core_testrng OBJECT ${CRYPTO_CORE_SOURCES})
    target_include_directories(crypto_core_testrng PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/src/adapters
        ${CRYPTO_COMPOSITION_INCLUDE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native
        ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa
        ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/slh-dsa-sha2-256f/slhdsa-c
        ${SNTRUP_ROOT}/src
        ${SNTRUP_NIP}/glue)
    target_compile_definitions(crypto_core_testrng PRIVATE
        ${CRYPTO_ADAPTER_DEFINES}
        CRYPTO_TEST_RNG)
    target_compile_options(crypto_core_testrng PRIVATE ${CRYPTO_LIB_FLAGS})

    add_library(crypto_testrng STATIC ${CRYPTO_TESTRNG_OBJECTS})
    target_include_directories(crypto_testrng
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    # Same system dependency the production static target propagates to its
    # consumers: the RNG bridge calls BCryptGenRandom on Windows.
    if(WIN32)
        target_link_libraries(crypto_testrng PUBLIC bcrypt)
    endif()
    set_target_properties(crypto_testrng PROPERTIES
        OUTPUT_NAME cryptolab_testrng
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/static)
endif()

# ---------------------------------------------------------------------------
# Install: static/shared libraries + the public header + the CMake package
#
# The export set carries both flavours under one package name, so a consumer
# writes find_package(CryptoLab) and then links either CryptoLab::crypto
# (static) or CryptoLab::crypto_shared, and gets the same registry either way.
# EXPORT_NAME keeps the flavour distinction visible in the target name: the
# in-tree names are crypto/crypto_shared, and the bare `crypto` would be a
# confusing alias next to OpenSSL's. Nothing here changes what either library
# contains, which symbols it exports, or the ABI — see the two gates at the end
# of this file: check_install_sdk asserts the exact installed file set,
# check_package_config builds throwaway consumers against the installed tree and
# proves the shared one really imports the DLL and the static one really does
# not.
# ---------------------------------------------------------------------------
set_target_properties(crypto PROPERTIES EXPORT_NAME crypto)
set_target_properties(crypto_shared PROPERTIES EXPORT_NAME crypto_shared)

# No INCLUDES DESTINATION here: the targets already carry the install-relative
# include directory through INSTALL_INTERFACE, and adding it here too puts the
# same path in CryptoLab::crypto twice.
install(TARGETS crypto crypto_shared EXPORT CryptoLabTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES include/crypto.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

include(CMakePackageConfigHelpers)
set(CRYPTO_CMAKE_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/CryptoLab)
configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CryptoLabConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/CryptoLabConfig.cmake
    INSTALL_DESTINATION ${CRYPTO_CMAKE_INSTALL_DIR})
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/CryptoLabConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(EXPORT CryptoLabTargets
    FILE CryptoLabTargets.cmake
    NAMESPACE CryptoLab::
    DESTINATION ${CRYPTO_CMAKE_INSTALL_DIR})
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/CryptoLabConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/CryptoLabConfigVersion.cmake
    DESTINATION ${CRYPTO_CMAKE_INSTALL_DIR})

# ---------------------------------------------------------------------------
# Install: licenses and third-party notices (OQ-6, closes IA-015)
#
# An installed SDK must ship its own license, the third-party notices and the
# original license text of every component actually linked into the installed
# libraries. The PQ kernels are always part of the library; the Foundation
# upstream sources are linked only when some enabled registry entry is served by
# a Foundation component, and the notices follow that same switch -- shipping
# them in a build with no Foundation code would over-claim. The layout mirrors
# the source tree
# (third-party/<root>/<component>/LICENSE), so a notice stays attributable to
# its component without being rewritten. Test targets are never part of
# install(), so no test or test-RNG artifact can enter the SDK; the
# completeness gate (tests/check_install_sdk.py) asserts the exact file set.
# ---------------------------------------------------------------------------
install(FILES LICENSE licenses/THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(DIRECTORY src/kernels/
    DESTINATION ${CMAKE_INSTALL_DOCDIR}/third-party/kernels
    FILES_MATCHING
    PATTERN "LICENSE*" PATTERN "COPYING*")
if(CRYPTO_HAS_FOUNDATION)
    install(DIRECTORY src/foundation/upstream/
        DESTINATION ${CMAKE_INSTALL_DOCDIR}/third-party/upstream
        FILES_MATCHING
        PATTERN "LICENSE*" PATTERN "COPYING*")
endif()

# License addenda (owner decision D4, 2026-12-08): CryptoLab-owned texts and
# choice records, shipped WITHOUT touching any kernel or upstream tree. They
# follow the registry composition like everything else: a record for a kernel that
# this configuration does not link would describe an SDK that is not being shipped,
# so each one is installed only when its kernel is (requirement 8 of the
# composition change; tests/check_install_sdk.py derives the same set from
# crypto_composition.json rather than from a second list).
if("slh" IN_LIST CRYPTO_KERNELS_ENABLED)
    install(FILES licenses/upstream/slhdsa-c/README.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR}/third-party/addenda/slhdsa-c)
endif()
if("sntrup" IN_LIST CRYPTO_KERNELS_ENABLED)
    install(FILES licenses/upstream/sntrup1277/README.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR}/third-party/addenda/sntrup1277)
endif()
if(CRYPTO_COMPONENT_hacl)
    install(DIRECTORY licenses/upstream/krml
        DESTINATION ${CMAKE_INSTALL_DOCDIR}/third-party/addenda)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(CRYPTO_BUILD_TESTS)
    find_package(Threads)
    find_package(Python3 COMPONENTS Interpreter)
    if(NOT Python3_Interpreter_FOUND)
        message(FATAL_ERROR
            "CRYPTO_BUILD_TESTS=ON requires a Python 3 interpreter: the "
            "property gates (allocation, globals, exports, portability, "
            "provenance, static-link, install-SDK) are implemented in Python "
            "and cannot run without it. Install Python 3, or set "
            "CRYPTO_BUILD_TESTS=OFF for a build-only configuration.")
    endif()

    enable_testing()

    # --- Public-API functional tests (work in any configuration) ---
    add_executable(test_crypto tests/test_crypto.c)
    target_link_libraries(test_crypto PRIVATE crypto)
    # The expected registry composition reaches the test through the generated
    # header, so the assertions follow what was configured instead of a number
    # written down in the test source.
    target_include_directories(test_crypto PRIVATE ${CRYPTO_COMPOSITION_INCLUDE})
    target_compile_options(test_crypto PRIVATE ${CRYPTO_LIB_FLAGS})
    add_test(NAME test_crypto COMMAND test_crypto)

    # The configuration and the shipped registry must be one fact, not two lists
    # that happen to agree. Registered in every composition, minimal builds
    # included: it asserts the agreement, not any particular set of algorithms.
    add_executable(test_composition tests/test_composition.c)
    target_link_libraries(test_composition PRIVATE crypto)
    target_include_directories(test_composition PRIVATE ${CRYPTO_COMPOSITION_INCLUDE})
    target_compile_options(test_composition PRIVATE ${CRYPTO_LIB_FLAGS})
    add_test(NAME test_composition COMMAND test_composition)
    set_tests_properties(test_composition PROPERTIES LABELS "api;infra;tier0")

    # ABI v1.0.0 fixation. The layout of the public structures is part of the
    # contract, so it is pinned in the source of a test rather than in a table a
    # report can drift away from: the _Static_assert lines are checked by
    # whichever compiler builds this target, which is how the GCC and Clang legs
    # of the matrix each prove their structuring agrees, and the runtime half
    # reads the shipped descriptors through literal byte offsets. Registered in
    # every composition; it asserts a layout, not a set of algorithms.
    add_executable(test_abi tests/test_abi.c)
    target_link_libraries(test_abi PRIVATE crypto)
    target_compile_options(test_abi PRIVATE ${CRYPTO_LIB_FLAGS})
    add_test(NAME test_abi COMMAND test_abi)
    set_tests_properties(test_abi PROPERTIES LABELS "api;infra;tier0")

    if(Threads_FOUND AND CRYPTO_SUITE_test_threads)
        add_executable(test_threads tests/test_threads.c)
        target_link_libraries(test_threads PRIVATE crypto Threads::Threads)
        target_compile_options(test_threads PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_threads COMMAND test_threads)
    endif()

    # --- Upstream KAT tests: link kernel objects directly, provide the RNG
    # bridge in the test TU (system RNG is never exercised) ---
    # Each suite is registered only when this composition contains the registry
    # entry it drives; the requirement per suite is the one line it holds in
    # cmake/CryptoComposition.cmake.
    if(CRYPTO_SUITE_test_kat_mlkem)
        add_executable(test_kat_mlkem tests/test_kat_mlkem.c)
        target_sources(test_kat_mlkem PRIVATE $<TARGET_OBJECTS:crypto_kernel_mlkem>)
        target_include_directories(test_kat_mlkem PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/mlkem1024)
        target_compile_definitions(test_kat_mlkem PRIVATE
            MLK_CONFIG_PARAMETER_SET=1024)
        target_compile_options(test_kat_mlkem PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_kat_mlkem COMMAND test_kat_mlkem)
    endif()

    if(CRYPTO_SUITE_test_kat_mldsa)
        add_executable(test_kat_mldsa
            tests/test_kat_mldsa.c
            tests/data/mldsa87/notrandombytes.c)
        target_sources(test_kat_mldsa PRIVATE $<TARGET_OBJECTS:crypto_kernel_mldsa>)
        target_include_directories(test_kat_mldsa PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa
            ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa/src
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/mldsa87)
        target_compile_definitions(test_kat_mldsa PRIVATE
            MLD_CONFIG_PARAMETER_SET=87
            MLD_CONFIG_NAMESPACE_PREFIX=mld)
        target_compile_options(test_kat_mldsa PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_kat_mldsa COMMAND test_kat_mldsa)
    endif()

    # SLH-DSA-SHA2-256f: the vectors carry their own seeds and rho, so this KAT
    # needs no RNG bridge at all; slh_keygen() is driven by a staged byte source
    # inside the test TU.
    if(CRYPTO_SUITE_test_kat_slhdsa)
        add_executable(test_kat_slhdsa tests/test_kat_slhdsa.c)
        target_sources(test_kat_slhdsa PRIVATE $<TARGET_OBJECTS:crypto_kernel_slh>)
        target_include_directories(test_kat_slhdsa PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/slh-dsa-sha2-256f/slhdsa-c
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/slh-dsa-sha2-256f)
        target_compile_options(test_kat_slhdsa PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_kat_slhdsa COMMAND test_kat_slhdsa)
    endif()

    # OQ-1: the public sign/verify path is Pure FIPS 205 (empty context).
    # This suite drives the production library against the NIST external/pure
    # vectors and proves the negative cross-verification: official
    # internal-mode signatures of the same key and message are rejected, and
    # no fallback exists. Links production crypto only, no test-RNG hooks.
    if(CRYPTO_SUITE_test_slh_pure)
        add_executable(test_slh_pure tests/test_slh_pure.c)
        target_link_libraries(test_slh_pure PRIVATE crypto)
        target_include_directories(test_slh_pure PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/slh-dsa-sha2-256f)
        target_compile_options(test_slh_pure PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_slh_pure COMMAND test_slh_pure)
    endif()

    # --- RNG fault injection + differential equivalence (test-RNG builds) ---
    # These three suites link the test-RNG archive (OQ-7), not the production
    # library: the hooks they drive exist only in crypto_core_testrng objects.
    # The CRYPTO_TEST_RNG define on the test TU itself only selects the hook
    # declarations in src/random.h; the harness is not a shipped artifact.
    if(CRYPTO_TEST_RNG AND CRYPTO_SUITE_test_rng_fail)
        add_executable(test_rng_fail tests/test_rng_fail.c)
        target_link_libraries(test_rng_fail PRIVATE crypto_testrng)
        target_include_directories(test_rng_fail PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_definitions(test_rng_fail PRIVATE CRYPTO_TEST_RNG)
        target_compile_options(test_rng_fail PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_rng_fail COMMAND test_rng_fail)
    endif()

    if(CRYPTO_TEST_RNG AND CRYPTO_SUITE_test_differential)
        add_executable(test_differential tests/test_differential.c)
        target_link_libraries(test_differential PRIVATE crypto_testrng)
        target_include_directories(test_differential PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/data)
        target_compile_definitions(test_differential PRIVATE CRYPTO_TEST_RNG)
        target_compile_options(test_differential PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_differential COMMAND test_differential)
    endif()

    # --- Foundation: own-code unit tests (no upstream involved) ---
    if(CRYPTO_HAS_FOUNDATION)
        add_executable(test_cf_util tests/foundation/test_cf_util.c)
        target_sources(test_cf_util PRIVATE
            $<TARGET_OBJECTS:crypto_foundation_common>)
        target_include_directories(test_cf_util PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/common)
        target_compile_options(test_cf_util PRIVATE ${CRYPTO_FOUNDATION_FLAGS})
        add_test(NAME test_cf_util COMMAND test_cf_util)
        set_tests_properties(test_cf_util PROPERTIES
            LABELS "foundation;common;tier0;tier1")

        # Group I: system-rng as a public registry entry. Links the library,
        # because the descriptor under test is the one crypto_get_alg returns.
        # With the test RNG enabled it links the test-RNG archive instead
        # (OQ-7): the hooks it drives exist only there.
        if(CRYPTO_SUITE_test_foundation_rng)
            add_executable(test_foundation_rng tests/foundation/test_foundation_rng.c)
            target_include_directories(test_foundation_rng PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src)
            if(CRYPTO_TEST_RNG)
                target_link_libraries(test_foundation_rng PRIVATE crypto_testrng)
                target_compile_definitions(test_foundation_rng PRIVATE CRYPTO_TEST_RNG)
            else()
                target_link_libraries(test_foundation_rng PRIVATE crypto)
            endif()
            target_compile_options(test_foundation_rng PRIVATE
                ${CRYPTO_FOUNDATION_FLAGS})
            add_test(NAME test_foundation_rng COMMAND test_foundation_rng)
            set_tests_properties(test_foundation_rng PROPERTIES
                LABELS "foundation;rng;tier0;tier1")
        endif()

        # Component suites. Each one drives its descriptors through
        # crypto_get_alg, so what is tested is the registry surface, not a
        # private entry point. A suite is registered only when this composition
        # still contains the entries it drives.
        foreach(cf_suite blake argon2 ascon aegis aes xkcp hacl_hash hacl_stream hacl_keccak xxhash rapidhash crc libsodium)
            if(NOT CRYPTO_SUITE_test_foundation_${cf_suite})
                continue()
            endif()
            add_executable(test_foundation_${cf_suite}
                tests/foundation/test_${cf_suite}.c)
            target_link_libraries(test_foundation_${cf_suite} PRIVATE crypto)
            target_include_directories(test_foundation_${cf_suite} PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation
                ${CRYPTO_COMPOSITION_INCLUDE}
                ${CRYPTO_FOUNDATION_WRAPPER_INCLUDES}
                ${CRYPTO_FOUNDATION_DATA_INCLUDES})
            target_compile_options(test_foundation_${cf_suite} PRIVATE
                ${CRYPTO_FOUNDATION_FLAGS})
            add_test(NAME test_foundation_${cf_suite}
                     COMMAND test_foundation_${cf_suite})
            set_tests_properties(test_foundation_${cf_suite} PROPERTIES
                LABELS "foundation;${cf_suite};tier1")
        endforeach()

        # IA-003: one registry-wide refusal-semantics probe. It walks every ID
        # crypto_get_algorithms reports and drives each descriptor the way a
        # generic caller would, so the "a refusal writes nothing" half and the
        # "an authentication failure zeroizes" half of include/crypto.h are both
        # asserted against the shipped registry instead of against one component
        # suite at a time.
        add_executable(test_foundation_refusal
            tests/foundation/test_refusal_semantics.c)
        target_link_libraries(test_foundation_refusal PRIVATE crypto)
        target_include_directories(test_foundation_refusal PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_options(test_foundation_refusal PRIVATE
            ${CRYPTO_FOUNDATION_FLAGS})
        add_test(NAME test_foundation_refusal
                 COMMAND test_foundation_refusal)
        set_tests_properties(test_foundation_refusal PROPERTIES
            LABELS "foundation;semantics;tier1")

        # IA-002: one registry-wide capability probe. The static half of the
        # same invariant lives in test_crypto.c's capability_consistency(); this
        # one asks the library instead of the descriptor, because the finding
        # was a capability bit that disagreed with what the operation accepts.
        # It walks all IDs, so a metadata edit in one component is caught even
        # when that component's own suite does not look at the bit. Since the
        # 208-byte descriptor the owner approved carries parameter tables, it
        # also sweeps every table row at its own edges through the call the row
        # names, which is the behaviour half of "the tables match the contracts
        # of all 62 algorithms".
        add_executable(test_foundation_capabilities
            tests/foundation/test_capabilities.c)
        target_link_libraries(test_foundation_capabilities PRIVATE crypto)
        target_include_directories(test_foundation_capabilities PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_options(test_foundation_capabilities PRIVATE
            ${CRYPTO_FOUNDATION_FLAGS})
        add_test(NAME test_foundation_capabilities
                 COMMAND test_foundation_capabilities)
        # The capability probe also sweeps every row of the parameter tables
        # against what the library accepts, so --selftest proves that sweep
        # detects a row that lies rather than merely running it.
        add_test(NAME test_foundation_capabilities_selftest
                 COMMAND test_foundation_capabilities --selftest)
        set_tests_properties(test_foundation_capabilities
                             test_foundation_capabilities_selftest
            PROPERTIES LABELS "foundation;semantics;tier1")

        # RD-8: test_crc.c includes XZ's byte-identical crc64_table_le.h so all
        # 1024 shipped words are compared with the provenance copy of the
        # upstream table. The file lives in the test tree, so this pulls in no
        # library dependency; the ORACLE-SYMBOL rule in check_static_link.py
        # keeps lzma_crc64_table out of every shipped object.
        if(CRYPTO_SUITE_test_foundation_crc)
            target_include_directories(test_foundation_crc PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/xz-crc64)
        endif()

        # RD-7: the frozen CRC tables have a stated derivation, and this gate
        # re-runs it. gen_crc_tables.py in check mode re-derives every word from
        # the catalogue polynomial, re-emits the header and requires the file on
        # disk to match byte for byte, so a hand-edit, a truncation or a changed
        # parameter fails the suite even where the values still decode. The
        # script also self-tests the published check values of all three
        # algorithms and compares the CRC-64/XZ slice words with the pinned
        # upstream header.
        if(Python3_Interpreter_FOUND AND CRYPTO_COMPONENT_crc)
            add_test(NAME check_crc_tables
                COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/crc/gen_crc_tables.py
                check --repo ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(check_crc_tables PROPERTIES
                LABELS "foundation;crc;tier1" TIMEOUT 120)
        endif()

        # RD-5: kat_aegis256.h is generated, not typed. check_aegis_vectors
        # re-derives it from the byte-pinned RFC 10032 section A.3 slice and
        # fails on any drift, so neither the header nor the source text can be
        # edited into a smaller or reinterpreted vector set unnoticed. The second
        # case runs the script's own negative controls: each mutation of the
        # published text that could drop a vector, lose a "MUST return a
        # verification failed" marker or shorten a field has to make the parser
        # refuse, and a control whose anchor is gone counts as a failure, so a
        # reworded RFC cannot pass by doing nothing.
        if(Python3_Interpreter_FOUND AND CRYPTO_COMPONENT_aegis)
            add_test(NAME check_aegis_vectors
                COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/aegis/gen_aegis_vectors.py
                check --repo ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(check_aegis_vectors PROPERTIES
                LABELS "foundation;aegis;tier1" TIMEOUT 120)
            add_test(NAME check_aegis_vectors_selftest
                COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/aegis/gen_aegis_vectors.py
                selftest)
            set_tests_properties(check_aegis_vectors_selftest PROPERTIES
                LABELS "foundation;aegis;tier1" TIMEOUT 120)
        endif()

        # RD-6: kat_xchacha.h is generated from the byte-pinned Appendix A.3 slice
        # of draft-irtf-cfrg-xchacha-03, and check_libsodium_vectors re-derives it
        # so neither the header nor the source text can be edited into a smaller or
        # reinterpreted vector set unnoticed. The generator's own consistency
        # assertions are what make the published values load-bearing: plaintext XOR
        # keystream equals ciphertext, and the counter-1 keystream is the counter-0
        # keystream advanced exactly one 64-byte block. The second case runs the
        # negative controls, where a mutation with a missing anchor counts as a
        # failure, so a reworded draft cannot pass by doing nothing.
        if(Python3_Interpreter_FOUND AND CRYPTO_COMPONENT_libsodium)
            add_test(NAME check_libsodium_vectors
                COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/libsodium/gen_xchacha_vectors.py
                check)
            set_tests_properties(check_libsodium_vectors PROPERTIES
                LABELS "foundation;libsodium;tier1" TIMEOUT 120)
            add_test(NAME check_libsodium_vectors_selftest
                COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/libsodium/gen_xchacha_vectors.py
                selftest)
            set_tests_properties(check_libsodium_vectors_selftest PROPERTIES
                LABELS "foundation;libsodium;tier1" TIMEOUT 120)
        endif()

        # RD-8 (owner decision D-3): XZ's own size-optimized CRC-64 module as the
        # differential oracle for crc64-xz. Test subsystem only, exactly as the
        # Monocypher block below: the upstream file is compiled into its own
        # object target, only tests/foundation/test_oracle_xz_crc64.c links it,
        # nothing below tests/oracle/ reaches a shipped artifact, and
        # check_static_link.py fails with ORACLE-SYMBOL if lzma_crc64 does. The
        # upstream file is compiled with the upstream flag set (D-8 revised: the
        # oracle keeps its own dialect, tabs and // comments included); the
        # shim check.h is CryptoLab-authored and sits in the same include dir.
        if(CRYPTO_TEST_ORACLE_XZ_CRC64 AND CRYPTO_SUITE_test_oracle_xz_crc64)
            add_library(crypto_oracle_xz_crc64 OBJECT
                tests/oracle/xz-crc64/crc64_small.c)
            target_include_directories(crypto_oracle_xz_crc64 PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/xz-crc64)
            target_compile_options(crypto_oracle_xz_crc64 PRIVATE
                ${CRYPTO_FOUNDATION_UPSTREAM_FLAGS})

            add_executable(test_oracle_xz_crc64
                tests/foundation/test_oracle_xz_crc64.c)
            target_link_libraries(test_oracle_xz_crc64 PRIVATE crypto)
            target_sources(test_oracle_xz_crc64 PRIVATE
                $<TARGET_OBJECTS:crypto_oracle_xz_crc64>)
            target_include_directories(test_oracle_xz_crc64 PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src)
            target_compile_options(test_oracle_xz_crc64 PRIVATE
                ${CRYPTO_FOUNDATION_FLAGS})
            add_test(NAME test_oracle_xz_crc64 COMMAND test_oracle_xz_crc64)
            set_tests_properties(test_oracle_xz_crc64 PROPERTIES
                LABELS "foundation;oracle;xz-crc64;crc;tier1" TIMEOUT 300)
        endif()

        # RD-1 (owner decision D-3): Monocypher 4.0.3 as an external
        # differential oracle. Test subsystem only: the upstream files are
        # compiled into their own object target, which no library, kernel or
        # Foundation target references, and the resulting objects are linked
        # into the single test executable below. Their source path lives under
        # tests/, so the property gates classify them as harness code, and
        # check_static_link.py fails if any symbol named in
        # tests/oracle/monocypher/ORACLE_MANIFEST.json reaches a shipped
        # artifact. Upstream flags apply to the imported sources (D-8 revised:
        # the oracle keeps its own dialect), the strict Foundation flags to the
        # CryptoLab-authored test file.
        if(CRYPTO_TEST_ORACLE_MONOCYPHER
           AND (CRYPTO_SUITE_test_oracle_monocypher
                OR CRYPTO_SUITE_test_oracle_libsodium_xchacha))
            add_library(crypto_oracle_monocypher OBJECT
                tests/oracle/monocypher/monocypher.c
                tests/oracle/monocypher/monocypher-ed25519.c)
            target_include_directories(crypto_oracle_monocypher PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/monocypher)
            target_compile_options(crypto_oracle_monocypher PRIVATE
                ${CRYPTO_FOUNDATION_UPSTREAM_FLAGS})

            if(CRYPTO_SUITE_test_oracle_monocypher)
            add_executable(test_oracle_monocypher
                tests/foundation/test_oracle_monocypher.c)
            target_link_libraries(test_oracle_monocypher PRIVATE crypto)
            target_sources(test_oracle_monocypher PRIVATE
                $<TARGET_OBJECTS:crypto_oracle_monocypher>)
            target_include_directories(test_oracle_monocypher PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/monocypher)
            target_compile_options(test_oracle_monocypher PRIVATE
                ${CRYPTO_FOUNDATION_FLAGS})
            add_test(NAME test_oracle_monocypher COMMAND test_oracle_monocypher)
            set_tests_properties(test_oracle_monocypher PROPERTIES
                LABELS "foundation;oracle;monocypher;tier1"
                TIMEOUT 600)
            endif()

            # RD-6: the same Monocypher objects drive the XChaCha differential for
            # the two libsodium registry entries. Separate executable on purpose --
            # the AEGIS/BLAKE/ChaCha matrix above is pinned by its own manifest
            # rows, and the XChaCha suite needs the generated libsodium vectors on
            # the include path.
            if(CRYPTO_SUITE_test_oracle_libsodium_xchacha)
            add_executable(test_oracle_libsodium_xchacha
                tests/foundation/test_oracle_libsodium_xchacha.c)
            target_link_libraries(test_oracle_libsodium_xchacha PRIVATE crypto)
            target_sources(test_oracle_libsodium_xchacha PRIVATE
                $<TARGET_OBJECTS:crypto_oracle_monocypher>)
            target_include_directories(test_oracle_libsodium_xchacha PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/monocypher
                ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/libsodium
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/libsodium)
            target_compile_options(test_oracle_libsodium_xchacha PRIVATE
                ${CRYPTO_FOUNDATION_FLAGS})
            add_test(NAME test_oracle_libsodium_xchacha
                     COMMAND test_oracle_libsodium_xchacha)
            set_tests_properties(test_oracle_libsodium_xchacha PROPERTIES
                LABELS "foundation;oracle;libsodium;tier1"
                TIMEOUT 600)
            endif()
        endif()

        # RD-5 owner requirement 5 (D-3): libsodium's own soft AEGIS-256 backend as
        # the differential oracle for the bitsliced kernel. Test subsystem only, the
        # same shape as the two blocks above: three upstream translation units go into
        # their own OBJECT target, only test_oracle_libsodium_aegis.c links it, and
        # check_static_link.py fails with ORACLE-SYMBOL if any name in
        # tests/oracle/libsodium-aegis/ORACLE_MANIFEST.json reaches a shipped artifact.
        # The sources are verbatim, so the include flags reproduce upstream's own
        # layout rather than flattening the tree; CONFIGURED=1 only silences the
        # #warning in sodium/private/common.h:13 and selects no code.
        if(CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS
           AND CRYPTO_SUITE_test_oracle_libsodium_aegis)
            set(CRYPTO_ORACLE_LIBSODIUM_ROOT
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/libsodium-aegis/src/libsodium)
            add_library(crypto_oracle_libsodium_aegis OBJECT
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/crypto_aead/aegis256/aegis256_soft.c
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/crypto_core/softaes/softaes.c
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/crypto_verify/verify.c)
            target_include_directories(crypto_oracle_libsodium_aegis PRIVATE
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/include
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/include/sodium
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/crypto_aead/aegis256)
            target_compile_definitions(crypto_oracle_libsodium_aegis PRIVATE CONFIGURED=1)
            target_compile_options(crypto_oracle_libsodium_aegis PRIVATE
                ${CRYPTO_FOUNDATION_UPSTREAM_FLAGS})

            add_executable(test_oracle_libsodium_aegis
                tests/foundation/test_oracle_libsodium_aegis.c)
            target_link_libraries(test_oracle_libsodium_aegis PRIVATE crypto)
            target_sources(test_oracle_libsodium_aegis PRIVATE
                $<TARGET_OBJECTS:crypto_oracle_libsodium_aegis>)
            target_include_directories(test_oracle_libsodium_aegis PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
                ${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/wrappers/aegis
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/foundation/data/aegis
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/crypto_aead/aegis256
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/include
                ${CRYPTO_ORACLE_LIBSODIUM_ROOT}/include/sodium)
            target_compile_options(test_oracle_libsodium_aegis PRIVATE
                ${CRYPTO_FOUNDATION_FLAGS})
            add_test(NAME test_oracle_libsodium_aegis
                     COMMAND test_oracle_libsodium_aegis)
            set_tests_properties(test_oracle_libsodium_aegis PROPERTIES
                LABELS "foundation;oracle;libsodium-aegis;aegis;tier1"
                TIMEOUT 600)
        endif()
    endif()

    # --- Test selection: Foundation, PQ and infrastructure are separable ---
    # Labels allow targeted runs without rebuilding:
    #   ctest -L tier0                    infrastructure only
    #   ctest -L pq                       the post-quantum suite
    #   ctest -L foundation               the Foundation suite
    #   ctest -L foundation -L tier2      Foundation heavy validation
    # Labels are attached to the suites that were registered in this
    # configuration; if(TEST) reads the CTest registry itself, so a suite that
    # the composition left out needs no second condition here.
    set_tests_properties(test_crypto PROPERTIES LABELS "pq;api;tier0;tier1")
    if(TEST test_kat_mlkem)
        set_tests_properties(test_kat_mlkem PROPERTIES LABELS "pq;mlkem1024;tier1")
    endif()
    if(TEST test_kat_mldsa)
        set_tests_properties(test_kat_mldsa PROPERTIES LABELS "pq;mldsa87;tier1")
    endif()
    if(TEST test_kat_slhdsa)
        set_tests_properties(test_kat_slhdsa PROPERTIES
            LABELS "pq;slh-dsa-sha2-256f;tier1")
    endif()
    if(TEST test_slh_pure)
        set_tests_properties(test_slh_pure PROPERTIES
            LABELS "pq;slh-dsa-sha2-256f;api;tier1")
    endif()
    if(TEST test_threads)
        set_tests_properties(test_threads PROPERTIES LABELS "pq;tier1")
    endif()
    if(TEST test_rng_fail)
        set_tests_properties(test_rng_fail PROPERTIES LABELS "pq;rng;tier1")
    endif()
    if(TEST test_differential)
        set_tests_properties(test_differential PROPERTIES
            LABELS "pq;diff;tier1;tier2")
    endif()

    # --- Static property checks ---
    # Scripts walk ${CMAKE_BINARY_DIR}/CMakeFiles. check_noalloc.py separates
    # the objects it finds there by source path, which is what the contract
    # binds: imported upstream code below src/kernels/ or
    # src/foundation/upstream/ is not held to the allocation ban (reported as
    # NOTE), CryptoLab's own objects are (including src/foundation/common and
    # src/foundation/wrappers), the own glue inside an upstream target is, and
    # harness objects below tests/ are held to the allocation ban only. The non-
    # allocation rules (threads, abort/exit, dynamic loading) bind every
    # shipped object. Attribution is path-based so a renamed or new target
    # cannot weaken a rule; check_globals.py and check_exports.py keep
    # inspecting the shipped library surface only.
    set(CRYPTO_OBJECT_ROOT ${CMAKE_BINARY_DIR}/CMakeFiles)

    if(Python3_Interpreter_FOUND)
        add_test(NAME verify_sha256
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_sha256.py
                    ${CMAKE_CURRENT_SOURCE_DIR})
        # Optional cross-check against the pre-patch P1 kernel tree: set
        # CRYPTOLAB_P1_KERNELS to the P1 src/kernels directory; without it
        # the P1 comparison is skipped and reported as such.
        set_tests_properties(verify_sha256 PROPERTIES
            ENVIRONMENT "CRYPTOLAB_P1_KERNELS=$ENV{CRYPTOLAB_P1_KERNELS}")

        # Owner decision D-8 (refined 2026-12-06) permits the original scalar
        # inline assembler inside src/kernels/** as-is, and the portability gate
        # grants that permission only while each kernel file still hashes to the
        # value tests/PQ_KERNEL_ASM_ALLOWANCE.json pinned. This gate is the
        # independent half of that arrangement: it compares the whole kernel
        # tree, byte for byte, against the pinned baseline commit and its tree
        # object, so a kernel edit fails even where it adds no assembler and
        # even if the allowance were regenerated to match the edit.
        add_test(NAME check_kernel_integrity
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_kernel_integrity.py
                    ${CMAKE_CURRENT_SOURCE_DIR})
        add_test(NAME check_kernel_integrity_selftest
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_kernel_integrity.py
                    --selftest ${CMAKE_CURRENT_SOURCE_DIR})
        set_tests_properties(check_kernel_integrity
                             check_kernel_integrity_selftest
            PROPERTIES LABELS "infra;tier0")

        add_test(NAME check_noalloc
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_noalloc.py
                    ${CRYPTO_OBJECT_ROOT})

        # D-8 (revised 2026-12-05) binds the configuration the build really
        # used, so this gate reads the compile commands CMake recorded and
        # scans the preprocessed view of every imported translation unit. The
        # object layer is secondary: it answers the dispatch question and the
        # instruction set beyond the x86-64 baseline, precisely because
        # auto-vectorisation inside the baseline is permitted.
        set(CRYPTO_PORT_OBJDUMP)
        if(CMAKE_OBJDUMP AND NOT (CMAKE_OBJDUMP MATCHES "NOTFOUND"))
            set(CRYPTO_PORT_OBJDUMP --objdump ${CMAKE_OBJDUMP})
        endif()
        add_test(NAME check_portability
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_portability.py
                    ${CMAKE_BINARY_DIR} ${CRYPTO_PORT_OBJDUMP})
        add_test(NAME check_portability_selftest
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_portability.py
                    --selftest ${CMAKE_BINARY_DIR} ${CRYPTO_PORT_OBJDUMP})
        set_tests_properties(check_portability check_portability_selftest
            PROPERTIES LABELS "infra;tier0")

        # OQ-6 / IA-015: the installed SDK must be complete -- own license,
        # third-party notices, the original license text of every component
        # actually linked -- and must contain nothing else. The gate installs
        # this build tree into a fresh temp prefix twice and asserts the
        # exact file set; see tests/check_install_sdk.py.
        add_test(NAME check_install_sdk
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_install_sdk.py
                    --build-dir ${CMAKE_BINARY_DIR}
                    --cmake ${CMAKE_COMMAND})
        set_tests_properties(check_install_sdk PROPERTIES LABELS "infra;tier0")

        # The package files must do their job from the installed tree, not just
        # exist in it: this gate installs the build, then configures, builds and
        # runs a throwaway consumer against each flavour and compares the
        # registry count the consumer prints with the count this build recorded.
        # The selftest deletes CryptoLabConfig.cmake from a copy of the prefix
        # and requires the consumer configure to fail, so a broken find_package
        # path cannot read as a pass. See tests/check_package_config.py.
        add_test(NAME check_package_config
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_package_config.py
                    --build-dir ${CMAKE_BINARY_DIR}
                    --cmake ${CMAKE_COMMAND} ${CRYPTO_PORT_OBJDUMP})
        add_test(NAME check_package_config_selftest
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_package_config.py
                    --build-dir ${CMAKE_BINARY_DIR}
                    --cmake ${CMAKE_COMMAND} ${CRYPTO_PORT_OBJDUMP} --selftest)
        set_tests_properties(check_package_config check_package_config_selftest
            PROPERTIES LABELS "infra;tier0")

        # Negative controls: the property checkers must FAIL on crafted
        # malformed/synthetic objects (unknown format, forbidden symbol,
        # mutable global) and PASS on clean ones.
        add_test(NAME check_infra_negative
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_infra_negative.py)

        # Foundation gates. The selftest is unconditional: it proves, without
        # any imported code, that the manifest verifier detects hash drift,
        # untracked imports, assembly/intrinsics/dispatch, a missing allocation
        # contract and an undocumented patch, and - for the RD-14 schema - a
        # v2 field, an unknown key, an abbreviated commit, an archive digest
        # written as a revision, a missing version note, an undeclared patch
        # target and a tampered provenance bundle. The real verification runs
        # only when Foundation is enabled, and fails there if nothing is
        # imported, so the gate cannot be emptied out silently.
        add_test(NAME check_foundation_selftest
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_foundation.py
                    --selftest)
        set_tests_properties(check_foundation_selftest PROPERTIES
            LABELS "foundation;infra;tier0")

        # Static-link gate (D-9): no conflicting global definitions across the
        # own/kernel/Foundation object set, and every global outside crypto_/cf_
        # must be excused by tests/static_link_baseline.json. Runs in every
        # configuration; the selftest proves the checks fail on crafted sets.
        add_test(NAME check_static_link
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_static_link.py
                    ${CRYPTO_OBJECT_ROOT}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/static_link_baseline.json)
        add_test(NAME check_static_link_selftest
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_static_link.py
                    --selftest)
        set_tests_properties(check_static_link check_static_link_selftest
            PROPERTIES LABELS "infra;tier0")
        if(CRYPTO_HAS_FOUNDATION)
            add_test(NAME verify_foundation
                COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_foundation.py
                        ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(verify_foundation PROPERTIES
                LABELS "foundation;infra;tier0")
        endif()

        # OQ-7: check_globals and check_exports run in EVERY configuration,
        # including test-RNG builds. The production objects are clean in all of
        # them (crypto_core never carries CRYPTO_TEST_RNG), so the production
        # surface is audited unconditionally; the sanctioned test-RNG state in
        # crypto_core_testrng objects is excused only by the exact-symbol,
        # exact-target allowlist that tests/test_rng_allowlist.json pins, never
        # by a prefix or a whole translation unit.
        add_test(NAME check_globals
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_globals.py
                    ${CRYPTO_OBJECT_ROOT}
                    --allowlist ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_rng_allowlist.json)
        if(WIN32 OR UNIX)
            add_test(NAME check_exports
                COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_exports.py
                        $<TARGET_FILE:crypto_shared>)
        endif()

        # OQ-7: mechanical test-RNG isolation. Reads the build's own records
        # (compile database, CMake cache, install scripts) and the shipped
        # artifacts themselves (static archive, shared library) and asserts
        # that no test-RNG hook or state reaches a production-named artifact,
        # that compile definitions went to the right object set, and that the
        # sanctioned twin (static/libcryptolab_testrng.a) carries the hooks in
        # test-RNG builds without being installable. See
        # tests/check_test_rng_isolation.py.
        add_test(NAME check_test_rng_isolation
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_test_rng_isolation.py
                    --build-dir ${CMAKE_BINARY_DIR})
        set_tests_properties(check_test_rng_isolation
            PROPERTIES LABELS "infra;tier0")

        # OQ-8 variant C+: the conditional stack-bound proof mechanism must
        # fail loudly whenever any premise behind a CONTRACT_BOUNDED root is
        # violated. Controls are isolated staged trees plus real compiled
        # -fstack-usage kind fixtures; the library sources are never touched.
        # See tests/test_stack_bound_negative.py and STACK-BOUND-PROOF-MODEL.md.
        add_test(NAME stack_bound_controls
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_stack_bound_negative.py
                    --compiler ${CMAKE_C_COMPILER})
        set_tests_properties(stack_bound_controls
            PROPERTIES LABELS "infra;tier0")

        if(CRYPTO_STACK_USAGE)
            add_test(NAME stack_analysis
                COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_CURRENT_SOURCE_DIR}/tests/stack_analysis.py
                        ${CMAKE_BINARY_DIR}
                        ${CMAKE_OBJDUMP})
        endif()

        # Infrastructure checks are Tier 0 in every configuration: a build
        # change must not be able to remove them from the audit silently.
        set_tests_properties(verify_sha256 check_noalloc check_infra_negative
                             check_kernel_integrity
                             check_kernel_integrity_selftest
                             check_globals check_test_rng_isolation
                             stack_bound_controls
            PROPERTIES LABELS "infra;tier0")
        if(WIN32 OR UNIX)
            set_tests_properties(check_exports PROPERTIES
                LABELS "infra;tier0")
        endif()

        # Per-test timeouts: a hanging test (e.g. a kernel retry-loop
        # regression) must fail the suite instead of blocking forever.
        set(CRYPTO_TIMEOUT_TESTS
            test_crypto test_kat_mlkem test_kat_mldsa test_kat_slhdsa
            test_slh_pure
            verify_sha256 check_noalloc check_infra_negative
            check_portability check_portability_selftest
            check_kernel_integrity check_kernel_integrity_selftest
            check_globals check_test_rng_isolation
            stack_bound_controls)
        if(Threads_FOUND)
            list(APPEND CRYPTO_TIMEOUT_TESTS test_threads)
        endif()
        if(CRYPTO_TEST_RNG)
            list(APPEND CRYPTO_TIMEOUT_TESTS test_rng_fail test_differential)
        endif()
        if(WIN32 OR UNIX)
            list(APPEND CRYPTO_TIMEOUT_TESTS check_exports)
        endif()
        if(CRYPTO_STACK_USAGE)
            list(APPEND CRYPTO_TIMEOUT_TESTS stack_analysis)
        endif()
        # Timeouts are attached to the suites this configuration registered; a
        # suite the composition left out has nothing to time out, and naming it
        # here would be a second list to keep in sync.
        set(_crypto_timeout_present "")
        foreach(t IN LISTS CRYPTO_TIMEOUT_TESTS)
            if(TEST ${t})
                list(APPEND _crypto_timeout_present ${t})
            endif()
        endforeach()
        set_tests_properties(${_crypto_timeout_present} PROPERTIES TIMEOUT 600)
    endif()
endif()
