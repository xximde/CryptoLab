/*
 * cf_xkcp_namespace.h -- symbol namespacing for the imported XKCP portable C
 * files (Group C). D-7 mechanism (b): compile definitions supplied by this
 * project. XKCP has no namespace mechanism of its own (no prefix macro, no
 * versioned symbols), so every link-visible function defined by the 16
 * imported files is renamed here, without editing a single upstream byte and
 * without mass-renaming anything inside the upstream sources.
 *
 * Applied to every translation unit that declares or calls these symbols:
 * the five upstream .c files (compiled with -include of this header) and this
 * component's wrapper. Type names (KeccakP1600_state, cSHAKE_Instance,
 * KMAC_Instance, TurboSHAKE_Instance, KangarooTwelve_Instance, KCP_Phases,
 * BitSequence, BitLength, ...) keep the upstream spelling: they carry no link
 * name. The rename is consistent under the upstream token-pasting machinery
 * (JOIN/## in KeccakSponge.inc and SP800-185.inc) because a pasted result is
 * rescanned, so the generated definitions and the header declarations get the
 * same final spelling.
 *
 * Renaming matters for more than tidiness: the whole library is linked into one
 * archive and the mldsa87 PQ kernel already ships its own FIPS 202 implementation
 * (shake128/shake200-style names, "Keccak_"-family). The cf_ prefix keeps this
 * import out of that namespace and satisfies tests/check_static_link.py rule 2
 * with no entry in tests/static_link_baseline.json.
 *
 * This header is CryptoLab own code and lives in the wrapper directory, which
 * the gates classify as strict "own".
 */
#ifndef CF_XKCP_NAMESPACE_H
#define CF_XKCP_NAMESPACE_H

#define KMAC128 cf_xkcp_KMAC128
#define KMAC128_Final cf_xkcp_KMAC128_Final
#define KMAC128_Initialize cf_xkcp_KMAC128_Initialize
#define KMAC128_Squeeze cf_xkcp_KMAC128_Squeeze
#define KMAC128_Update cf_xkcp_KMAC128_Update
#define KMAC256 cf_xkcp_KMAC256
#define KMAC256_Final cf_xkcp_KMAC256_Final
#define KMAC256_Initialize cf_xkcp_KMAC256_Initialize
#define KMAC256_Squeeze cf_xkcp_KMAC256_Squeeze
#define KMAC256_Update cf_xkcp_KMAC256_Update
#define KT128 cf_xkcp_KT128
#define KT256 cf_xkcp_KT256
#define KangarooTwelve cf_xkcp_KangarooTwelve
#define KangarooTwelve_Final cf_xkcp_KangarooTwelve_Final
#define KangarooTwelve_Initialize cf_xkcp_KangarooTwelve_Initialize
#define KangarooTwelve_Squeeze cf_xkcp_KangarooTwelve_Squeeze
#define KangarooTwelve_Update cf_xkcp_KangarooTwelve_Update
#define KeccakP1600OnWords cf_xkcp_KeccakP1600OnWords
#define KeccakP1600Round cf_xkcp_KeccakP1600Round
#define KeccakP1600_AddByte cf_xkcp_KeccakP1600_AddByte
#define KeccakP1600_AddBytes cf_xkcp_KeccakP1600_AddBytes
#define KeccakP1600_DisplayRhoOffsets cf_xkcp_KeccakP1600_DisplayRhoOffsets
#define KeccakP1600_DisplayRoundConstants cf_xkcp_KeccakP1600_DisplayRoundConstants
#define KeccakP1600_ExtractAndAddBytes cf_xkcp_KeccakP1600_ExtractAndAddBytes
#define KeccakP1600_ExtractBytes cf_xkcp_KeccakP1600_ExtractBytes
#define KeccakP1600_Initialize cf_xkcp_KeccakP1600_Initialize
#define KeccakP1600_OverwriteBytes cf_xkcp_KeccakP1600_OverwriteBytes
#define KeccakP1600_OverwriteWithZeroes cf_xkcp_KeccakP1600_OverwriteWithZeroes
#define KeccakP1600_Permute_12rounds cf_xkcp_KeccakP1600_Permute_12rounds
#define KeccakP1600_Permute_24rounds cf_xkcp_KeccakP1600_Permute_24rounds
#define KeccakP1600_Permute_Nrounds cf_xkcp_KeccakP1600_Permute_Nrounds
#define KeccakWidth1600_Sponge cf_xkcp_KeccakWidth1600_Sponge
#define KeccakWidth1600_SpongeAbsorb cf_xkcp_KeccakWidth1600_SpongeAbsorb
#define KeccakWidth1600_SpongeAbsorbLastFewBits cf_xkcp_KeccakWidth1600_SpongeAbsorbLastFewBits
#define KeccakWidth1600_SpongeInitialize cf_xkcp_KeccakWidth1600_SpongeInitialize
#define KeccakWidth1600_SpongeSqueeze cf_xkcp_KeccakWidth1600_SpongeSqueeze
#define ParallelHash128 cf_xkcp_ParallelHash128
#define ParallelHash128_Final cf_xkcp_ParallelHash128_Final
#define ParallelHash128_Initialize cf_xkcp_ParallelHash128_Initialize
#define ParallelHash128_Squeeze cf_xkcp_ParallelHash128_Squeeze
#define ParallelHash128_Update cf_xkcp_ParallelHash128_Update
#define ParallelHash256 cf_xkcp_ParallelHash256
#define ParallelHash256_Final cf_xkcp_ParallelHash256_Final
#define ParallelHash256_Initialize cf_xkcp_ParallelHash256_Initialize
#define ParallelHash256_Squeeze cf_xkcp_ParallelHash256_Squeeze
#define ParallelHash256_Update cf_xkcp_ParallelHash256_Update
#define TupleHash128 cf_xkcp_TupleHash128
#define TupleHash128_Final cf_xkcp_TupleHash128_Final
#define TupleHash128_Initialize cf_xkcp_TupleHash128_Initialize
#define TupleHash128_Squeeze cf_xkcp_TupleHash128_Squeeze
#define TupleHash128_Update cf_xkcp_TupleHash128_Update
#define TupleHash256 cf_xkcp_TupleHash256
#define TupleHash256_Final cf_xkcp_TupleHash256_Final
#define TupleHash256_Initialize cf_xkcp_TupleHash256_Initialize
#define TupleHash256_Squeeze cf_xkcp_TupleHash256_Squeeze
#define TupleHash256_Update cf_xkcp_TupleHash256_Update
#define TurboSHAKE cf_xkcp_TurboSHAKE
#define TurboSHAKE_Absorb cf_xkcp_TurboSHAKE_Absorb
#define TurboSHAKE_AbsorbDomainSeparationByte cf_xkcp_TurboSHAKE_AbsorbDomainSeparationByte
#define TurboSHAKE_Initialize cf_xkcp_TurboSHAKE_Initialize
#define TurboSHAKE_Sponge cf_xkcp_TurboSHAKE_Sponge
#define TurboSHAKE_SpongeAbsorb cf_xkcp_TurboSHAKE_SpongeAbsorb
#define TurboSHAKE_SpongeAbsorbLastFewBits cf_xkcp_TurboSHAKE_SpongeAbsorbLastFewBits
#define TurboSHAKE_SpongeInitialize cf_xkcp_TurboSHAKE_SpongeInitialize
#define TurboSHAKE_SpongeSqueeze cf_xkcp_TurboSHAKE_SpongeSqueeze
#define TurboSHAKE_Squeeze cf_xkcp_TurboSHAKE_Squeeze
/* Type names, not symbols. KeccakSponge.h writes its pasted names in two
 * different ways: XKCP_DeclareSpongeStructure() uses prefix##_SpongeInstance,
 * where the macro argument is not expanded before the paste, while
 * KeccakSponge.inc reaches the same name through JOIN(prefix, ...), where it
 * is expanded first. Because TurboSHAKE itself is renamed, the two spellings
 * would otherwise describe two different types in one translation unit.
 * Renaming the pasted type names closes that gap; typedefs and struct tags
 * emit no link symbol, so nothing here changes the object's symbol set. */
#define TurboSHAKE_SpongeInstance cf_xkcp_TurboSHAKE_SpongeInstance
#define TurboSHAKE_SpongeInstanceStruct cf_xkcp_TurboSHAKE_SpongeInstanceStruct
#define cSHAKE128 cf_xkcp_cSHAKE128
#define cSHAKE128_Final cf_xkcp_cSHAKE128_Final
#define cSHAKE128_Initialize cf_xkcp_cSHAKE128_Initialize
#define cSHAKE128_Squeeze cf_xkcp_cSHAKE128_Squeeze
#define cSHAKE128_Update cf_xkcp_cSHAKE128_Update
#define cSHAKE256 cf_xkcp_cSHAKE256
#define cSHAKE256_Final cf_xkcp_cSHAKE256_Final
#define cSHAKE256_Initialize cf_xkcp_cSHAKE256_Initialize
#define cSHAKE256_Squeeze cf_xkcp_cSHAKE256_Squeeze
#define cSHAKE256_Update cf_xkcp_cSHAKE256_Update

#endif /* CF_XKCP_NAMESPACE_H */
