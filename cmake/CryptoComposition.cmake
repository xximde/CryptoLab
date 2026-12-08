# ---------------------------------------------------------------------------
# Registry composition -- the single source of truth.
#
# One record per registry ID. Everything else is derived from these records:
# which wrapper and kernel targets are built, which internal dependencies a
# configuration needs, which adapters reach the library, which test suites are
# registered, what the installed SDK must contain, and what the documentation
# generator describes. Nothing here is duplicated by hand elsewhere: the C
# sources read the generated crypto_config.h, the Python gates and the
# documentation generator read the generated crypto-composition.json, and both
# files come from this one list.
#
# Three configuration levels, in this order of precedence:
#
#   1. CRYPTO_ENABLE_<FAMILY>   twelve BOOL options, default ON
#   2. CRYPTO_ENABLE_<ALGORITHM> one tri-state option per registry ID, where
#                               ALGORITHM is the ID in upper case with '-'
#                               written as '_'; unset or ON enables the ID,
#                               OFF removes it. Unset means ON, so the default
#                               build registers all 62.
#   3. CRYPTO_MINIMAL_BUILD     semicolon list of registry IDs. When non-empty
#                               it is authoritative: the library contains
#                               exactly those IDs.
#
# CMake stops with an error on: an option name this module does not own, an
# ID in CRYPTO_MINIMAL_BUILD that is not in the record set (or listed twice, or
# an empty list), a value that is neither ON nor OFF, an algorithm explicitly
# ON inside a family that is OFF, an algorithm explicitly OFF while
# CRYPTO_MINIMAL_BUILD names it, an algorithm explicitly ON while
# CRYPTO_MINIMAL_BUILD omits it, and a configuration that enables nothing.
# ---------------------------------------------------------------------------

set(CRYPTO_FAMILIES KEM SIGN RNG HASH XOF MAC KDF PBKDF CIPHER AEAD
    FAST_HASH CHECKSUM)

# The families whose algorithms come from the Foundation layer. KEM and SIGN
# are the post-quantum entries and never need it.
set(CRYPTO_FOUNDATION_FAMILIES RNG HASH XOF MAC KDF PBKDF CIPHER AEAD
    FAST_HASH CHECKSUM)

# Component and kernel object targets, listed once here so that no build switch
# has to be written down twice. The sntrup list is filled by the build itself,
# module by module, because its translation units come from its own table.
set(CRYPTO_COMPONENT_NAMES rng blake2 blake3 siphash ascon aegis bearssl argon2
    xkcp hacl libsodium xxhash rapidhash crc)
set(CRYPTO_COMPONENT_TARGETS_rng crypto_foundation_rng)
set(CRYPTO_COMPONENT_TARGETS_blake2 crypto_foundation_blake2_up crypto_foundation_blake2_own)
set(CRYPTO_COMPONENT_TARGETS_blake3 crypto_foundation_blake3_up crypto_foundation_blake3_own)
set(CRYPTO_COMPONENT_TARGETS_siphash crypto_foundation_siphash_up crypto_foundation_siphash_own)
set(CRYPTO_COMPONENT_TARGETS_ascon crypto_foundation_ascon_up crypto_foundation_ascon_own)
set(CRYPTO_COMPONENT_TARGETS_aegis crypto_foundation_aegis_up crypto_foundation_aegis_own)
set(CRYPTO_COMPONENT_TARGETS_bearssl crypto_foundation_bearssl_up crypto_foundation_bearssl_own)
set(CRYPTO_COMPONENT_TARGETS_argon2 crypto_foundation_argon2_up crypto_foundation_argon2_own)
set(CRYPTO_COMPONENT_TARGETS_xkcp crypto_foundation_xkcp_up crypto_foundation_xkcp_own)
set(CRYPTO_COMPONENT_TARGETS_hacl crypto_foundation_hacl_up crypto_foundation_hacl_own)
set(CRYPTO_COMPONENT_TARGETS_libsodium crypto_foundation_libsodium_up crypto_foundation_libsodium_own)
set(CRYPTO_COMPONENT_TARGETS_xxhash crypto_foundation_xxhash_up crypto_foundation_xxhash_own)
set(CRYPTO_COMPONENT_TARGETS_rapidhash crypto_foundation_rapidhash_up crypto_foundation_rapidhash_own)
set(CRYPTO_COMPONENT_TARGETS_crc crypto_foundation_crc_up crypto_foundation_crc_own)
set(CRYPTO_KERNEL_NAMES mlkem mldsa sntrup slh)
set(CRYPTO_KERNEL_TARGETS_mlkem crypto_kernel_mlkem)
set(CRYPTO_KERNEL_TARGETS_mldsa crypto_kernel_mldsa)
set(CRYPTO_KERNEL_TARGETS_slh crypto_kernel_slh)
set(CRYPTO_KERNEL_TARGETS_sntrup "")

# id|FAMILY|component|kernel
#   component  Foundation component whose wrapper serves the ID; "-" when the
#              ID is served by CryptoLab's own adapter instead. A component is
#              built when at least one enabled ID names it, so a configuration
#              without AEAD still gets HACL* if any other HACL family is on.
#   kernel     kernel object group the ID needs; "-" when none.
set(CRYPTO_ALG_RECORDS
    "kem_ml1024|KEM|-|mlkem"
    "kem_sntrup1277|KEM|-|sntrup"
    "sign_ml87|SIGN|-|mldsa"
    "slh-dsa-sha2-256f|SIGN|-|slh"

    "system-rng|RNG|rng|-"

    "blake2b|HASH|blake2|-"
    "blake2s|HASH|blake2|-"
    "sha224|HASH|hacl|-"
    "sha256|HASH|hacl|-"
    "sha384|HASH|hacl|-"
    "sha512|HASH|hacl|-"
    "sha3-224|HASH|hacl|-"
    "sha3-256|HASH|hacl|-"
    "sha3-384|HASH|hacl|-"
    "sha3-512|HASH|hacl|-"

    "blake3|XOF|blake3|-"
    "shake128|XOF|hacl|-"
    "shake256|XOF|hacl|-"
    "cshake128|XOF|xkcp|-"
    "cshake256|XOF|xkcp|-"
    "turboshake128|XOF|xkcp|-"
    "turboshake256|XOF|xkcp|-"
    "kt128|XOF|xkcp|-"
    "kt256|XOF|xkcp|-"

    "blake2b-keyed|MAC|blake2|-"
    "blake2s-keyed|MAC|blake2|-"
    "blake3-keyed|MAC|blake3|-"
    "siphash-2-4|MAC|siphash|-"
    "kmac128|MAC|xkcp|-"
    "kmac256|MAC|xkcp|-"
    "hmac-sha256|MAC|hacl|-"
    "hmac-sha384|MAC|hacl|-"
    "hmac-sha512|MAC|hacl|-"
    "hmac-sha3-256|MAC|hacl|-"
    "hmac-sha3-384|MAC|hacl|-"
    "hmac-sha3-512|MAC|hacl|-"
    "poly1305|MAC|hacl|-"

    "blake3-derive-key|KDF|blake3|-"
    "hkdf-sha256|KDF|hacl|-"
    "hkdf-sha384|KDF|hacl|-"
    "hkdf-sha512|KDF|hacl|-"

    "argon2id|PBKDF|argon2|-"

    "aes-128|CIPHER|bearssl|-"
    "aes-192|CIPHER|bearssl|-"
    "aes-256|CIPHER|bearssl|-"
    "chacha20|CIPHER|hacl|-"
    "xchacha20|CIPHER|libsodium|-"

    "ascon-aead128|AEAD|ascon|-"
    "aegis-256|AEAD|aegis|-"
    "aes-128-gcm|AEAD|bearssl|-"
    "aes-192-gcm|AEAD|bearssl|-"
    "aes-256-gcm|AEAD|bearssl|-"
    "chacha20-poly1305|AEAD|hacl|-"
    "xchacha20-poly1305|AEAD|libsodium|-"

    "xxh32|FAST_HASH|xxhash|-"
    "xxh64|FAST_HASH|xxhash|-"
    "xxh3-64|FAST_HASH|xxhash|-"
    "xxh3-128|FAST_HASH|xxhash|-"
    "rapidhash|FAST_HASH|rapidhash|-"

    "crc32|CHECKSUM|crc|-"
    "crc32c|CHECKSUM|crc|-"
    "crc64-xz|CHECKSUM|crc|-")

# Registry ID -> the adapter translation unit that validates its kernel glue.
set(CRYPTO_ADAPTER_KEM_ML1024 src/adapters/mlkem1024.c)
set(CRYPTO_ADAPTER_KEM_SNTRUP1277 src/adapters/sntrup1277.c)
set(CRYPTO_ADAPTER_SIGN_ML87 src/adapters/mldsa87.c)
set(CRYPTO_ADAPTER_SLH_DSA_SHA2_256F src/adapters/slhdsa256f.c)

# Test suite -> what the configuration must contain for the suite to mean
# anything. Tokens: component:<name> (every ID of that component), id:<ID>.
# A suite whose subject is only partly present is not registered: it would
# either crash dereferencing an absent descriptor or pass while testing less
# than it claims. The registry-wide suites (test_crypto, capabilities,
# refusal semantics) have no entry here because they walk
# crypto_get_algorithms() and are correct in every configuration.
set(CRYPTO_SUITE_RECORDS
    "test_foundation_blake|component:blake2 component:blake3"
    "test_foundation_argon2|component:argon2"
    "test_foundation_ascon|component:ascon"
    "test_foundation_aegis|component:aegis"
    "test_foundation_aes|component:bearssl"
    "test_foundation_xkcp|component:xkcp"
    "test_foundation_hacl_hash|id:sha224 id:sha256 id:sha384 id:sha512 id:sha3-224 id:sha3-256 id:sha3-384 id:sha3-512 id:shake128 id:shake256"
    "test_foundation_hacl_stream|id:chacha20 id:chacha20-poly1305 id:poly1305 id:hmac-sha256 id:hmac-sha384 id:hmac-sha512 id:hmac-sha3-256 id:hmac-sha3-384 id:hmac-sha3-512"
    "test_foundation_hacl_keccak|id:sha3-256 id:shake128"
    "test_foundation_xxhash|component:xxhash"
    "test_foundation_rapidhash|component:rapidhash"
    "test_foundation_crc|component:crc"
    "test_foundation_libsodium|component:libsodium"
    "test_foundation_rng|component:rng"
    "test_kat_mlkem|id:kem_ml1024"
    "test_kat_mldsa|id:sign_ml87"
    "test_kat_slhdsa|id:slh-dsa-sha2-256f"
    "test_slh_pure|id:slh-dsa-sha2-256f"
    "test_rng_fail|id:kem_ml1024 id:sign_ml87 id:kem_sntrup1277 id:slh-dsa-sha2-256f"
    "test_differential|id:kem_ml1024 id:sign_ml87 id:kem_sntrup1277"
    "test_threads|id:kem_ml1024 id:sign_ml87 id:kem_sntrup1277 id:slh-dsa-sha2-256f"
    "test_oracle_monocypher|component:blake2 id:chacha20 id:chacha20-poly1305 id:poly1305 id:argon2id"
    "test_oracle_libsodium_xchacha|component:libsodium"
    "test_oracle_libsodium_aegis|component:aegis"
    "test_oracle_xz_crc64|component:crc")

# ---------------------------------------------------------------------------

function(crypto_id_macro id out)
    string(TOUPPER "${id}" _up)
    string(REPLACE "-" "_" _up "${_up}")
    set(${out} "${_up}" PARENT_SCOPE)
endfunction()

function(crypto_record_split record id family component kernel)
    string(REPLACE "|" ";" _f "${record}")
    list(GET _f 0 _id)
    list(GET _f 1 _fam)
    list(GET _f 2 _comp)
    list(GET _f 3 _kern)
    set(${id} "${_id}" PARENT_SCOPE)
    set(${family} "${_fam}" PARENT_SCOPE)
    set(${component} "${_comp}" PARENT_SCOPE)
    set(${kernel} "${_kern}" PARENT_SCOPE)
endfunction()

# ON or OFF for a tri-state knob; anything else is a configuration error rather
# than a false.
function(crypto_knob_state name value out)
    if(value STREQUAL "")
        set(${out} ON PARENT_SCOPE)
        return()
    endif()
    if(value MATCHES "^(ON|TRUE|YES|Y|1)$")
        set(${out} ON PARENT_SCOPE)
        return()
    endif()
    if(value MATCHES "^(OFF|FALSE|NO|N|0)$")
        set(${out} OFF PARENT_SCOPE)
        return()
    endif()
    message(FATAL_ERROR
        "${name} must be ON or OFF (or left unset, which means ON); got "
        "'${value}'.")
endfunction()

# Resolve one configuration into the enabled ID set plus everything derived
# from it. Assumes the record lists above and CRYPTO_ALG_IDS_ALL.
function(crypto_composition_resolve)
    set(_minimal_ids "")
    if(NOT CRYPTO_MINIMAL_BUILD STREQUAL "")
        set(_empty_n 0)
        foreach(token IN LISTS CRYPTO_MINIMAL_BUILD)
            string(STRIP "${token}" _clean)
            if(_clean STREQUAL "")
                # A list of empty strings has length 0 in CMake, so the count is
                # kept in its own variable instead of a list.
                math(EXPR _empty_n "${_empty_n} + 1")
                continue()
            endif()
            set(token "${_clean}")
            if(NOT token IN_LIST CRYPTO_ALG_IDS_ALL)
                list(APPEND _bad "${token}")
            endif()
            if(token IN_LIST _minimal_ids)
                list(APPEND _dup "${token}")
            endif()
            list(APPEND _minimal_ids "${token}")
        endforeach()
        if(NOT "${_bad}" STREQUAL "")
            list(REMOVE_DUPLICATES _bad)
            string(REPLACE ";" ", " _bad "${_bad}")
            message(FATAL_ERROR
                "CRYPTO_MINIMAL_BUILD names IDs that are not in the registry: "
                "${_bad}. The valid names are the ${CRYPTO_EXPECTED_ALG_COUNT} "
                "IDs of cmake/CryptoComposition.cmake, which is the same list "
                "the library, the tests and the documentation use.")
        endif()
        if(NOT _empty_n EQUAL 0)
            message(FATAL_ERROR
                "CRYPTO_MINIMAL_BUILD contains an empty list entry (count: "
                "${_empty_n}), so an ID was dropped by mistake. List registry "
                "IDs separated by ';' with no empty slots.")
        endif()
        if(NOT "${_dup}" STREQUAL "")
            list(REMOVE_DUPLICATES _dup)
            string(REPLACE ";" ", " _dup "${_dup}")
            message(FATAL_ERROR
                "CRYPTO_MINIMAL_BUILD lists ${_dup} more than once.")
        endif()
        if("${_minimal_ids}" STREQUAL "")
            message(FATAL_ERROR
                "CRYPTO_MINIMAL_BUILD is set but names no registry ID. Leave "
                "it unset to build the whole registry.")
        endif()
    endif()

    set(_enabled "")
    set(_components "")
    set(_kernels "")
    set(_adapters "")
    set(_conflicts "")
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        set(_ids_of_${fam} "")
    endforeach()

    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        crypto_id_macro("${_id}" _mac)
        set(_alg_raw "${CRYPTO_ENABLE_${_mac}}")
        crypto_knob_state("CRYPTO_ENABLE_${_mac}" "${_alg_raw}" _alg)

        if(NOT "${_minimal_ids}" STREQUAL "")
            # Level 3 wins, but an explicit statement to the contrary is a
            # contradiction, not something to override in silence.
            if(_id IN_LIST _minimal_ids)
                if(NOT _alg)
                    list(APPEND _conflicts
                        "CRYPTO_ENABLE_${_mac}=OFF but CRYPTO_MINIMAL_BUILD names ${_id}")
                endif()
                if(NOT CRYPTO_ENABLE_${_fam})
                    list(APPEND _conflicts
                        "CRYPTO_ENABLE_${_fam}=OFF but CRYPTO_MINIMAL_BUILD names ${_id}")
                endif()
                set(_on ON)
            else()
                if(NOT "${_alg_raw}" STREQUAL "" AND _alg)
                    list(APPEND _conflicts
                        "CRYPTO_ENABLE_${_mac}=ON but CRYPTO_MINIMAL_BUILD omits ${_id}")
                endif()
                set(_on OFF)
            endif()
        elseif(NOT CRYPTO_ENABLE_${_fam})
            if(NOT "${_alg_raw}" STREQUAL "" AND _alg)
                list(APPEND _conflicts
                    "CRYPTO_ENABLE_${_mac}=ON while its family CRYPTO_ENABLE_${_fam}=OFF")
            endif()
            set(_on OFF)
        else()
            set(_on "${_alg}")
        endif()

        set(CRYPTO_STATE_${_id} "${_on}")
        if(_on)
            list(APPEND _enabled "${_id}")
            list(APPEND _ids_of_${_fam} "${_id}")
            if(NOT "${_comp}" STREQUAL "-")
                list(APPEND _components "${_comp}")
            endif()
            if(NOT "${_kern}" STREQUAL "-")
                list(APPEND _kernels "${_kern}")
            endif()
            if(DEFINED CRYPTO_ADAPTER_${_mac})
                list(APPEND _adapters "${CRYPTO_ADAPTER_${_mac}}")
            endif()
        endif()
    endforeach()

    if(NOT "${_conflicts}" STREQUAL "")
        list(REMOVE_DUPLICATES _conflicts)
        list(JOIN _conflicts "\n  - " _conflicts)
        message(FATAL_ERROR
            "Contradictory CRYPTO configuration:\n  - ${_conflicts}\n"
            "An algorithm option cannot resurrect a disabled family, and "
            "CRYPTO_MINIMAL_BUILD alone decides the ID set.")
    endif()

    list(SORT _enabled)
    list(REMOVE_DUPLICATES _components)
    list(REMOVE_DUPLICATES _kernels)
    list(REMOVE_DUPLICATES _adapters)

    if("${_enabled}" STREQUAL "")
        message(FATAL_ERROR
            "This configuration registers no algorithm. Re-enable a family "
            "(CRYPTO_ENABLE_<FAMILY>=ON) or name IDs in CRYPTO_MINIMAL_BUILD.")
    endif()

    set(_foundation OFF)
    foreach(fam IN LISTS CRYPTO_FOUNDATION_FAMILIES)
        if(NOT "${_ids_of_${fam}}" STREQUAL "")
            set(_foundation ON)
        endif()
    endforeach()

    set(_families_active "")
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        if(NOT "${_ids_of_${fam}}" STREQUAL "")
            list(APPEND _families_active "${fam}")
        endif()
        set(CRYPTO_IDS_${fam} "${_ids_of_${fam}}")
    endforeach()

    list(LENGTH _enabled _count)
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        set(CRYPTO_STATE_${_id} "${CRYPTO_STATE_${_id}}" PARENT_SCOPE)
    endforeach()
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        set(CRYPTO_IDS_${fam} "${_ids_of_${fam}}" PARENT_SCOPE)
    endforeach()
    set(CRYPTO_ALGS_ENABLED "${_enabled}" PARENT_SCOPE)
    set(CRYPTO_REGISTRY_COUNT "${_count}" PARENT_SCOPE)
    set(CRYPTO_COMPONENTS_ENABLED "${_components}" PARENT_SCOPE)
    set(CRYPTO_KERNELS_ENABLED "${_kernels}" PARENT_SCOPE)
    set(CRYPTO_ADAPTERS_ENABLED "${_adapters}" PARENT_SCOPE)
    set(CRYPTO_FAMILIES_ACTIVE "${_families_active}" PARENT_SCOPE)
    set(CRYPTO_HAS_FOUNDATION "${_foundation}" PARENT_SCOPE)
    if(NOT "${_minimal_ids}" STREQUAL "")
        set(CRYPTO_COMPOSITION_MODE "minimal" PARENT_SCOPE)
    elseif(_count EQUAL CRYPTO_EXPECTED_ALG_COUNT)
        set(CRYPTO_COMPOSITION_MODE "full" PARENT_SCOPE)
    else()
        # A level-1 or level-2 knob removed something. Calling this "default"
        # would describe a narrowed registry as the one nobody configured.
        set(CRYPTO_COMPOSITION_MODE "partial" PARENT_SCOPE)
    endif()
endfunction()

# True when every requirement token of a suite is satisfied by the resolved
# configuration.
function(crypto_composition_suite_ok req out)
    string(REPLACE " " ";" _tokens "${req}")
    set(_ok ON)
    foreach(tok IN LISTS _tokens)
        if(tok STREQUAL "")
            continue()
        endif()
        if(tok MATCHES "^component:(.+)$")
            set(_want "${CMAKE_MATCH_1}")
            foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
                crypto_record_split("${rec}" _id _fam _comp _kern)
                if("${_comp}" STREQUAL "${_want}" AND NOT CRYPTO_STATE_${_id})
                    set(_ok OFF)
                endif()
            endforeach()
        elseif(tok MATCHES "^id:(.+)$")
            if(NOT CRYPTO_STATE_${CMAKE_MATCH_1})
                set(_ok OFF)
            endif()
        else()
            message(FATAL_ERROR "CRYPTO suite record: unknown requirement ${tok}")
        endif()
        if(NOT _ok)
            break()
        endif()
    endforeach()
    set(${out} "${_ok}" PARENT_SCOPE)
endfunction()

function(crypto_composition_quoted_list items out)
    list(LENGTH items _n)
    if(_n EQUAL 0)
        set(${out} "" PARENT_SCOPE)
        return()
    endif()
    list(JOIN items "\", \"" _q)
    string(PREPEND _q "\"")
    string(APPEND _q "\"")
    list(JOIN _q ", " _q)
    set(${out} "${_q}" PARENT_SCOPE)
endfunction()

# Write the two machine-readable views of the resolved configuration: the
# internal C header the registry table is compiled against, and the JSON every
# gate, test and documentation tool reads.
function(crypto_composition_emit)
    if(CRYPTO_HAS_FOUNDATION)
        set(_found_int 1)
        set(_found_json true)
    else()
        set(_found_int 0)
        set(_found_json false)
    endif()

    string(APPEND _h "/* Generated by cmake/CryptoComposition.cmake. Do not edit.\n"
           "*\n"
           "* The registry composition of this build. It is an internal header:\n"
           "* include/crypto.h never mentions configuration, so the public API,\n"
           "* the descriptor layout and the ABI are the same in every\n"
           "* combination of the enable options. What changes is which entries\n"
           "* crypto_get_algorithms() reports.\n"
           "*/\n"
           "#ifndef CRYPTO_INTERNAL_CONFIG_H\n"
           "#define CRYPTO_INTERNAL_CONFIG_H\n\n"
           "#define CRYPTO_COMPOSITION_SCHEMA 1\n"
           "#define CRYPTO_COMPOSITION_COUNT ${CRYPTO_REGISTRY_COUNT}u\n\n"
           "#define CRYPTO_COMPOSITION_HAS_FOUNDATION ${_found_int}\n\n")

    string(APPEND _h "/* Families with at least one enabled algorithm. */\n")
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        if(fam IN_LIST CRYPTO_FAMILIES_ACTIVE)
            string(APPEND _h "#define CRYPTO_ENABLE_FAMILY_${fam} 1\n")
        else()
            string(APPEND _h "#define CRYPTO_ENABLE_FAMILY_${fam} 0\n")
        endif()
    endforeach()
    string(APPEND _h "\n/* Registry IDs; 1 means the entry is built. */\n")
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        crypto_id_macro("${_id}" _mac)
        if(CRYPTO_STATE_${_id})
            string(APPEND _h "#define CRYPTO_ENABLE_ALG_${_mac} 1\n")
        else()
            string(APPEND _h "#define CRYPTO_ENABLE_ALG_${_mac} 0\n")
        endif()
    endforeach()

    # The same composition as data, so the gate that proves the shipped registry
    # matches the configuration reads this list instead of keeping its own copy
    # of the identifiers. One row per record: {"id", CRYPTO_ALG_<family>, flag},
    # and the consuming code adds its own sentinel row.
    list(LENGTH CRYPTO_ALG_RECORDS _ntot)
    string(APPEND _h "\n/* Every record: registry ID, family, built or not. */\n"
                      "#define CRYPTO_COMPOSITION_RECORDS ${_ntot}u\n"
                      "#define CRYPTO_COMPOSITION_TABLE \\\n")
    set(_i 0)
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        crypto_id_macro("${_id}" _mac)
        math(EXPR _i "${_i} + 1")
        if(_i LESS _ntot)
            set(_tail " \\")
            set(_comma ",")
        else()
            set(_tail "")
            set(_comma "")
        endif()
        string(APPEND _h "    { \"${_id}\", CRYPTO_ALG_${_fam}, "
                         "CRYPTO_ENABLE_ALG_${_mac} }${_comma}${_tail}\n")
    endforeach()
    string(APPEND _h "\n#endif /* CRYPTO_INTERNAL_CONFIG_H */\n")
    file(WRITE "${CONFIG_HEADER_OUT}" "${_h}")

    crypto_composition_quoted_list("${CRYPTO_COMPONENTS_ENABLED}" _compq)
    crypto_composition_quoted_list("${CRYPTO_KERNELS_ENABLED}" _kernq)
    crypto_composition_quoted_list("${CRYPTO_ALGS_ENABLED}" _enq)
    crypto_composition_quoted_list("${CRYPTO_FAMILIES_ACTIVE}" _famq)

    set(_j "{\n")
    string(APPEND _j "  \"schema\": 1,\n")
    string(APPEND _j "  \"mode\": \"${CRYPTO_COMPOSITION_MODE}\",\n")
    string(APPEND _j "  \"count\": ${CRYPTO_REGISTRY_COUNT},\n")
    string(APPEND _j "  \"enabled\": [${_enq}],\n")
    string(APPEND _j "  \"families_present\": [${_famq}],\n")
    string(APPEND _j "  \"components\": [${_compq}],\n")
    string(APPEND _j "  \"kernels\": [${_kernq}],\n")
    string(APPEND _j "  \"foundation\": ${_found_json},\n")
    string(APPEND _j "  \"adapters\": [")
    list(LENGTH CRYPTO_ADAPTERS_ENABLED _nad)
    if(_nad GREATER 0)
        list(JOIN CRYPTO_ADAPTERS_ENABLED "\", \"" _adq)
        string(APPEND _j "\"${_adq}\"")
    endif()
    string(APPEND _j "],\n  \"family_index\": {\n")
    set(_fi 0)
    list(LENGTH CRYPTO_FAMILIES _nfam)
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        math(EXPR _fi "${_fi} + 1")
        crypto_composition_quoted_list("${CRYPTO_IDS_${fam}}" _fq)
        string(APPEND _j "    \"${fam}\": [${_fq}]")
        if(_fi LESS _nfam)
            string(APPEND _j ",")
        endif()
        string(APPEND _j "\n")
    endforeach()
    string(APPEND _j "  },\n  \"algorithms\": [\n")
    list(LENGTH CRYPTO_ALG_RECORDS _nrec)
    set(_i 0)
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        math(EXPR _i "${_i} + 1")
        if("${_comp}" STREQUAL "-")
            set(_cj null)
        else()
            set(_cj "\"${_comp}\"")
        endif()
        if("${_kern}" STREQUAL "-")
            set(_kj null)
        else()
            set(_kj "\"${_kern}\"")
        endif()
        if(CRYPTO_STATE_${_id})
            set(_ej true)
        else()
            set(_ej false)
        endif()
        string(APPEND _j "    {\"id\": \"${_id}\", \"family\": \"${_fam}\", "
                         "\"component\": ${_cj}, \"kernel\": ${_kj}, "
                         "\"enabled\": ${_ej}}")
        if(_i LESS _nrec)
            string(APPEND _j ",")
        endif()
        string(APPEND _j "\n")
    endforeach()
    string(APPEND _j "  ],\n  \"tests\": {\n")
    list(LENGTH CRYPTO_SUITE_RECORDS _nsuite)
    set(_si 0)
    foreach(rec IN LISTS CRYPTO_SUITE_RECORDS)
        string(REPLACE "|" ";" _f "${rec}")
        list(GET _f 0 _suite)
        list(GET _f 1 _req)
        math(EXPR _si "${_si} + 1")
        crypto_composition_suite_ok("${_req}" _ok)
        set(CRYPTO_SUITE_${_suite} "${_ok}" PARENT_SCOPE)
        if(_ok)
            set(_sv true)
        else()
            set(_sv false)
        endif()
        string(APPEND _j "    \"${_suite}\": ${_sv}")
        if(_si LESS _nsuite)
            string(APPEND _j ",")
        endif()
        string(APPEND _j "\n")
    endforeach()
    string(APPEND _j "  }\n}\n")
    file(WRITE "${CONFIG_JSON_OUT}" "${_j}")

    message(STATUS "CRYPTO composition (${CRYPTO_COMPOSITION_MODE}): "
                   "${CRYPTO_REGISTRY_COUNT} of ${CRYPTO_EXPECTED_ALG_COUNT} "
                   "IDs -- families ${CRYPTO_FAMILIES_ACTIVE}; components "
                   "${CRYPTO_COMPONENTS_ENABLED}; kernels "
                   "${CRYPTO_KERNELS_ENABLED}")
endfunction()

# Declare the options, resolve them and emit the derived views.
function(crypto_composition_setup)
    set(_gen "${CMAKE_CURRENT_BINARY_DIR}")
    set(CONFIG_HEADER_OUT "${_gen}/crypto_composition.h")
    set(CONFIG_JSON_OUT "${_gen}/crypto_composition.json")
    set(CONFIG_HEADER_OUT "${CONFIG_HEADER_OUT}" PARENT_SCOPE)
    set(CONFIG_JSON_OUT "${CONFIG_JSON_OUT}" PARENT_SCOPE)
    set(CRYPTO_COMPOSITION_INCLUDE_DIR "${_gen}" PARENT_SCOPE)
    set(CRYPTO_COMPOSITION_JSON "${CONFIG_JSON_OUT}" PARENT_SCOPE)
    set(_ids "")
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        crypto_id_macro("${_id}" _mac)
        list(APPEND _ids "${_id}")
        if(NOT _fam IN_LIST CRYPTO_FAMILIES)
            message(FATAL_ERROR
                "cmake/CryptoComposition.cmake: ${_id} declares family ${_fam}, "
                "which is not one of ${CRYPTO_FAMILIES}.")
        endif()
        if(_mac IN_LIST CRYPTO_FAMILIES)
            message(FATAL_ERROR
                "cmake/CryptoComposition.cmake: ${_id} upper-cases to ${_mac}, "
                "which collides with the family option CRYPTO_ENABLE_${_mac}.")
        endif()
    endforeach()
    list(LENGTH _ids _n)
    if(NOT _n EQUAL CRYPTO_EXPECTED_ALG_COUNT)
        message(FATAL_ERROR
            "cmake/CryptoComposition.cmake declares ${_n} algorithm records but "
            "the project expects ${CRYPTO_EXPECTED_ALG_COUNT}; the record set, "
            "the registry and the documentation are one list and must agree.")
    endif()
    list(REMOVE_DUPLICATES _ids)
    list(LENGTH _ids _nu)
    if(NOT _nu EQUAL CRYPTO_EXPECTED_ALG_COUNT)
        message(FATAL_ERROR
            "cmake/CryptoComposition.cmake declares duplicate registry IDs.")
    endif()
    set(CRYPTO_ALG_IDS_ALL "${_ids}")
    set(CRYPTO_ALG_IDS_ALL "${_ids}" PARENT_SCOPE)

    foreach(fam IN LISTS CRYPTO_FAMILIES)
        option(CRYPTO_ENABLE_${fam}
            "Build the ${fam} family of the registry (level 1)" ON)
    endforeach()
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        crypto_id_macro("${_id}" _mac)
        set(CRYPTO_ENABLE_${_mac} "" CACHE STRING
            "Build registry ID ${_id} (level 2; unset or ON enables, OFF removes)")
    endforeach()
    set(CRYPTO_MINIMAL_BUILD "" CACHE STRING
        "Minimal build: semicolon list of registry IDs; when set it alone decides the registry (level 3)")

    # An option that is not one this module owns is a typo, and a typo in a
    # build configuration must not be able to silently widen or narrow the
    # registry.
    set(_known "")
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        list(APPEND _known "CRYPTO_ENABLE_${fam}")
    endforeach()
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        crypto_id_macro("${_id}" _mac)
        list(APPEND _known "CRYPTO_ENABLE_${_mac}")
    endforeach()
    get_cmake_property(_cache_vars CACHE_VARIABLES)
    foreach(v IN LISTS _cache_vars)
        if(v MATCHES "^CRYPTO_ENABLE_" AND NOT v IN_LIST _known)
            message(FATAL_ERROR
                "CRYPTO configuration: unknown option ${v}. Level 1 is "
                "CRYPTO_ENABLE_<FAMILY> for ${CRYPTO_FAMILIES}; level 2 is "
                "CRYPTO_ENABLE_<ALGORITHM> with ALGORITHM the registry ID upper-"
                "cased and '-' written as '_'. Nothing is enabled by an option "
                "CMake does not know.")
        endif()
    endforeach()

    # The monolithic switch that used to decide the Foundation half of the
    # registry is retired. Ignoring it would hand an old command line the full
    # build while its author expected a narrowed one, so it is refused.
    if(DEFINED CRYPTO_FOUNDATION)
        message(FATAL_ERROR
            "CRYPTO configuration: CRYPTO_FOUNDATION no longer exists; the "
            "registry composition is decided by three levels. Level 1 is "
            "CRYPTO_ENABLE_<FAMILY> for ${CRYPTO_FAMILIES}; level 2 is "
            "CRYPTO_ENABLE_<ALGORITHM> for one registry ID upper-cased with '-' "
            "written as '_'; level 3 is CRYPTO_MINIMAL_BUILD=<id;id;...>. The "
            "default of every one of them is the full registry, so a stale "
            "-DCRYPTO_FOUNDATION=OFF would not have meant what it says. If this "
            "comes from a cache written before the change, drop the entry: "
            "cmake -U CRYPTO_FOUNDATION -B <build-dir>.")
    endif()

    crypto_composition_resolve()
    crypto_composition_emit()

    foreach(v CRYPTO_ALGS_ENABLED CRYPTO_REGISTRY_COUNT CRYPTO_COMPONENTS_ENABLED
             CRYPTO_KERNELS_ENABLED CRYPTO_ADAPTERS_ENABLED
             CRYPTO_FAMILIES_ACTIVE CRYPTO_HAS_FOUNDATION
             CRYPTO_COMPOSITION_MODE)
        set(${v} "${${v}}" PARENT_SCOPE)
    endforeach()
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        set(CRYPTO_STATE_${_id} "${CRYPTO_STATE_${_id}}" PARENT_SCOPE)
    endforeach()
    foreach(fam IN LISTS CRYPTO_FAMILIES)
        set(CRYPTO_IDS_${fam} "${CRYPTO_IDS_${fam}}" PARENT_SCOPE)
    endforeach()

    # Component and kernel switches, so the rest of CMakeLists reads one derived
    # boolean per unit instead of re-deriving the record set.
    foreach(comp IN LISTS CRYPTO_COMPONENT_NAMES)
        if(comp IN_LIST CRYPTO_COMPONENTS_ENABLED)
            set(CRYPTO_COMPONENT_${comp} ON PARENT_SCOPE)
        else()
            set(CRYPTO_COMPONENT_${comp} OFF PARENT_SCOPE)
        endif()
        set(CRYPTO_COMPONENT_TARGETS_${comp}
            "${CRYPTO_COMPONENT_TARGETS_${comp}}" PARENT_SCOPE)
    endforeach()
    foreach(k IN LISTS CRYPTO_KERNEL_NAMES)
        if(k IN_LIST CRYPTO_KERNELS_ENABLED)
            set(CRYPTO_KERNEL_${k} ON PARENT_SCOPE)
        else()
            set(CRYPTO_KERNEL_${k} OFF PARENT_SCOPE)
        endif()
        set(CRYPTO_KERNEL_TARGETS_${k}
            "${CRYPTO_KERNEL_TARGETS_${k}}" PARENT_SCOPE)
    endforeach()
    foreach(rec IN LISTS CRYPTO_SUITE_RECORDS)
        string(REPLACE "|" ";" _f "${rec}")
        list(GET _f 0 _suite)
        set(CRYPTO_SUITE_${_suite} "${CRYPTO_SUITE_${_suite}}" PARENT_SCOPE)
    endforeach()
endfunction()

# Object targets contributed by the enabled units of one kind: COMPONENT for
# the Foundation wrapper pairs, KERNEL for the imported post-quantum kernels,
# ADAPTER for the own translation units that validate a kernel glue. The names
# come from the records above, so adding an algorithm never means adding a
# build condition anywhere.
function(crypto_composition_source_list kind out)
    set(_units "")
    set(_out "")
    foreach(rec IN LISTS CRYPTO_ALG_RECORDS)
        crypto_record_split("${rec}" _id _fam _comp _kern)
        if(kind STREQUAL "COMPONENT")
            set(_unit "${_comp}")
        elseif(kind STREQUAL "KERNEL")
            set(_unit "${_kern}")
        elseif(kind STREQUAL "ADAPTER")
            crypto_id_macro("${_id}" _mac)
            if(CRYPTO_STATE_${_id} AND DEFINED CRYPTO_ADAPTER_${_mac})
                list(APPEND _out "${CRYPTO_ADAPTER_${_mac}}")
            endif()
            continue()
        else()
            message(FATAL_ERROR
                "crypto_composition_source_list: unknown kind ${kind}")
        endif()
        if(NOT "${_unit}" STREQUAL "-" AND CRYPTO_STATE_${_id}
           AND NOT _unit IN_LIST _units)
            list(APPEND _units "${_unit}")
            list(APPEND _out ${CRYPTO_${kind}_TARGETS_${_unit}})
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _out)
    set(${out} "${_out}" PARENT_SCOPE)
endfunction()

# Why an opt-in test-only import is not being built in this configuration. The
# answer is the same registry composition the suites are gated by, so the
# message cannot drift from the behaviour.
function(crypto_composition_note text)
    message(STATUS "${text}")
endfunction()
