cmake_minimum_required(VERSION 3.24)

project(cryptolab
    VERSION 0.1.0
    DESCRIPTION "Minimalist cryptographic library (PQC kernels)"
    LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(CRYPTO_BUILD_TESTS "Build the test suite" ON)
option(CRYPTO_TEST_RNG "Compile the library RNG with test hooks (fault injection + deterministic stream); test builds only" OFF)
option(CRYPTO_SANITIZE_ADDRESS "Build library and tests with AddressSanitizer" OFF)
option(CRYPTO_SANITIZE_UNDEFINED "Build library and tests with UndefinedBehaviorSanitizer" OFF)
option(CRYPTO_STACK_USAGE "Emit -fstack-usage files and run the per-operation stack analysis test" OFF)

set(CRYPTO_KERNEL_FLAGS -Wall -Wextra -O3)
set(CRYPTO_SNTRUP_FLAGS -Wall -Wextra -O2)
set(CRYPTO_LIB_FLAGS -Wall -Wextra)

if(CRYPTO_STACK_USAGE)
    add_compile_options(-fstack-usage)
endif()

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

# ML-KEM-1024: mlkem-native reference kernel, single unity TU.
add_library(crypto_kernel_mlkem OBJECT
    src/kernels/mlkem1024/mlkem_native/mlkem_native.c)
target_include_directories(crypto_kernel_mlkem PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native)
target_compile_definitions(crypto_kernel_mlkem PRIVATE
    MLK_CONFIG_PARAMETER_SET=1024
    randombytes=crypto_mlkem_randombytes)
target_compile_options(crypto_kernel_mlkem PRIVATE ${CRYPTO_KERNEL_FLAGS})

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

# sntrup1277: Streamlined NTRU Prime 1277 from
# libntruprime 20260717, factored core, compiled per module with dedicated
# namespaces exactly as in the audited build. c0/ (lowercase) is the canonical
# upstream interface directory name. The core carries the P2.1 approved RNG
# error-propagation patch (see src/kernels/sntrup1277/RNG_ERROR_PATCH.json).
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

# ---------------------------------------------------------------------------
# Library core object library (registry, RNG, adapters)
# ---------------------------------------------------------------------------
set(CRYPTO_CORE_SOURCES
    src/crypto.c
    src/random.c
    src/adapters/mlkem1024.c
    src/adapters/mldsa87.c
    src/adapters/sntrup1277.c)

add_library(crypto_core OBJECT ${CRYPTO_CORE_SOURCES})
target_include_directories(crypto_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/adapters
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native
    ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mldsa87/mldsa
    ${SNTRUP_ROOT}/src
    ${SNTRUP_NIP}/glue)
target_compile_definitions(crypto_core PRIVATE
    MLK_CONFIG_PARAMETER_SET=1024
    MLD_CONFIG_PARAMETER_SET=87
    MLD_CONFIG_NAMESPACE_PREFIX=mld)
if(CRYPTO_TEST_RNG)
    target_compile_definitions(crypto_core PRIVATE CRYPTO_TEST_RNG)
endif()
target_compile_options(crypto_core PRIVATE ${CRYPTO_LIB_FLAGS})

# ---------------------------------------------------------------------------
# Final library targets: static + shared, exactly two exported symbols
# ---------------------------------------------------------------------------
set(CRYPTO_ALL_OBJECTS
    $<TARGET_OBJECTS:crypto_core>
    $<TARGET_OBJECTS:crypto_kernel_mlkem>
    $<TARGET_OBJECTS:crypto_kernel_mldsa>)
foreach(t IN LISTS SNTRUP_OBJECT_TARGETS)
    list(APPEND CRYPTO_ALL_OBJECTS $<TARGET_OBJECTS:${t}>)
endforeach()

add_library(crypto STATIC ${CRYPTO_ALL_OBJECTS})
add_library(crypto_shared SHARED ${CRYPTO_ALL_OBJECTS})

foreach(tgt crypto crypto_shared)
    target_include_directories(${tgt} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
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
    VERSION 0.1.0
    SOVERSION 0
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/shared
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/shared)
if(WIN32)
    # File name must match the PE import name (cryptolab.dll, from the .def
    # LIBRARY statement); MinGW would otherwise emit libcryptolab.dll.
    # Linux keeps the lib prefix: libcryptolab.so.0.1.0, SONAME
    # libcryptolab.so.0, linked as -lcryptolab.
    set_target_properties(crypto_shared PROPERTIES PREFIX "")
endif()

# ---------------------------------------------------------------------------
# Install: static/shared libraries + the public header
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS crypto crypto_shared
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES include/crypto.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(CRYPTO_BUILD_TESTS)
    find_package(Threads)
    find_package(Python3 COMPONENTS Interpreter)

    enable_testing()

    # --- Public-API functional tests (work in any configuration) ---
    add_executable(test_crypto tests/test_crypto.c)
    target_link_libraries(test_crypto PRIVATE crypto)
    target_compile_options(test_crypto PRIVATE ${CRYPTO_LIB_FLAGS})
    add_test(NAME test_crypto COMMAND test_crypto)

    if(Threads_FOUND)
        add_executable(test_threads tests/test_threads.c)
        target_link_libraries(test_threads PRIVATE crypto Threads::Threads)
        target_compile_options(test_threads PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_threads COMMAND test_threads)
    endif()

    # --- Upstream KAT tests: link kernel objects directly, provide the RNG
    # bridge in the test TU (system RNG is never exercised) ---
    add_executable(test_kat_mlkem tests/test_kat_mlkem.c)
    target_sources(test_kat_mlkem PRIVATE $<TARGET_OBJECTS:crypto_kernel_mlkem>)
    target_include_directories(test_kat_mlkem PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/kernels/mlkem1024/mlkem_native
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/mlkem1024)
    target_compile_definitions(test_kat_mlkem PRIVATE
        MLK_CONFIG_PARAMETER_SET=1024)
    target_compile_options(test_kat_mlkem PRIVATE ${CRYPTO_LIB_FLAGS})
    add_test(NAME test_kat_mlkem COMMAND test_kat_mlkem)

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

    # --- RNG fault injection + differential equivalence (test-RNG builds) ---
    if(CRYPTO_TEST_RNG)
        add_executable(test_rng_fail tests/test_rng_fail.c)
        target_link_libraries(test_rng_fail PRIVATE crypto)
        target_include_directories(test_rng_fail PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_definitions(test_rng_fail PRIVATE CRYPTO_TEST_RNG)
        target_compile_options(test_rng_fail PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_rng_fail COMMAND test_rng_fail)

        add_executable(test_differential tests/test_differential.c)
        target_link_libraries(test_differential PRIVATE crypto)
        target_include_directories(test_differential PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/data)
        target_compile_definitions(test_differential PRIVATE CRYPTO_TEST_RNG)
        target_compile_options(test_differential PRIVATE ${CRYPTO_LIB_FLAGS})
        add_test(NAME test_differential COMMAND test_differential)
    endif()

    # --- Static property checks ---
    # Scripts walk ${CMAKE_BINARY_DIR}/CMakeFiles and inspect only the
    # library object directories (crypto_core.dir, crypto_kernel_*.dir);
    # test executables are not part of the library surface.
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

        add_test(NAME check_noalloc
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_noalloc.py
                    ${CRYPTO_OBJECT_ROOT})

        # Negative controls: the property checkers must FAIL on crafted
        # malformed/synthetic objects (unknown format, forbidden symbol,
        # mutable global) and PASS on clean ones.
        add_test(NAME check_infra_negative
            COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_infra_negative.py)

        if(NOT CRYPTO_TEST_RNG)
            add_test(NAME check_globals
                COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_globals.py
                        ${CRYPTO_OBJECT_ROOT})
            if(WIN32 OR UNIX)
                add_test(NAME check_exports
                    COMMAND ${Python3_EXECUTABLE}
                            ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_exports.py
                            $<TARGET_FILE:crypto_shared>)
            endif()
        endif()

        if(CRYPTO_STACK_USAGE)
            add_test(NAME stack_analysis
                COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_CURRENT_SOURCE_DIR}/tests/stack_analysis.py
                        ${CMAKE_BINARY_DIR}
                        ${CMAKE_OBJDUMP})
        endif()

        # Per-test timeouts: a hanging test (e.g. a kernel retry-loop
        # regression) must fail the suite instead of blocking forever.
        set(CRYPTO_TIMEOUT_TESTS
            test_crypto test_kat_mlkem test_kat_mldsa
            verify_sha256 check_noalloc check_infra_negative)
        if(Threads_FOUND)
            list(APPEND CRYPTO_TIMEOUT_TESTS test_threads)
        endif()
        if(CRYPTO_TEST_RNG)
            list(APPEND CRYPTO_TIMEOUT_TESTS test_rng_fail test_differential)
        else()
            list(APPEND CRYPTO_TIMEOUT_TESTS check_globals)
            if(WIN32 OR UNIX)
                list(APPEND CRYPTO_TIMEOUT_TESTS check_exports)
            endif()
        endif()
        if(CRYPTO_STACK_USAGE)
            list(APPEND CRYPTO_TIMEOUT_TESTS stack_analysis)
        endif()
        set_tests_properties(${CRYPTO_TIMEOUT_TESTS} PROPERTIES TIMEOUT 600)
    endif()
endif()
