/*
 * cf_xxh_vectors.h -- known-answer table for the Foundation xxHash wrapper.
 * Generated file, do not edit by hand.
 *
 * Source: Cyan4973/xxHash @ c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0 (v0.8.4),
 *   tests/sanity_test_vectors.h, tables XSUM_XXH32_testdata,
 *   XSUM_XXH64_testdata, XSUM_XXH3_testdata and XSUM_XXH128_testdata. That file
 *   carries no license notice of its own, so the repository's root LICENSE
 *   (BSD-2-Clause, imported as src/foundation/upstream/xxhash/LICENSE, SHA-256
 *   6ffedbc0f7878612d2b23589f1ff2ab15633e1df7963a5d9fc750ec5500c7e7a) is the
 *   grant covering it; the row selection follows the compact table in
 *   cli/xsum_sanity_check.c,
 *   which is GPLv2 (cli/COPYING) and is not imported. All 71 rows are present in
 *   both files, so the values are attested twice and rest on the BSD-covered
 *   copy. Only numeric vectors are reproduced, no code or text.
 *   Bundle xxhash.tar.gz, SHA-256
 *   ed9fa05b338a5b308eca0c25e93fe4ba8e3adfaa6f94bedf1f39b0a0d1010751
 *
 * Message: the first `len` bytes of the upstream test buffer, defined by
 * XSUM_fillTestBuffer in cli/xsum_sanity_check.c:
 *     byteGen = 2654435761;                       (PRIME32)
 *     for (i = 0; i < len; i++) { buf[i] = byteGen >> 56; byteGen *= 11400714785074694797; }
 * The first 16 bytes are 0052929bb732a3242d00af950eecb893.
 * A byte-identical reimplementation of that rule lives in
 * tests/foundation/test_xxhash.c and is what the table is checked against.
 *
 * Seeds: PRIME32 = 2654435761, PRIME64 = 11400714785074694797, expanded to literals below.
 * Digests are stored as the integer the algorithm produces, before the
 * wrapper's little-endian write; for XXH128 `low` is the low 64 bits, which
 * the wrapper writes first.
 *
 * Not taken from the corpus: XSUM_XXH3_withSecret_testdata and
 * XSUM_XXH128_withSecret_testdata. CryptoLab registers no secret-parameterised
 * xxHash (owner decision RD-2), so those rows have no descriptor to drive.
 *
 * Counts: XXH32 8, XXH64 9, XXH3-64 28, XXH3-128 26 vectors; longest
 * message 2367 bytes.
 */
#ifndef CF_XXH_VECTORS_H
#define CF_XXH_VECTORS_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t len;
    uint64_t seed;
    uint32_t digest;
} cf_xxh32_kat;

typedef struct {
    uint32_t len;
    uint64_t seed;
    uint64_t digest;
} cf_xxh64_kat;

typedef struct {
    uint32_t len;
    uint64_t seed;
    uint64_t digest;
} cf_xxh3_64_kat;

typedef struct {
    uint32_t len;
    uint64_t seed;
    uint64_t low;
    uint64_t high;
} cf_xxh3_128_kat;

static const cf_xxh32_kat cf_xxh32_kat_tab[] = {
    {    0,                    0ull, 0x02CC5D05u},
    {    0,           2654435761ull, 0x36B78AE7u},
    {    1,                    0ull, 0xCF65B03Eu},
    {    1,           2654435761ull, 0xB4545AA4u},
    {   14,                    0ull, 0x1208E7E2u},
    {   14,           2654435761ull, 0x6AF1D1FEu},
    {  222,                    0ull, 0x5BD11DBDu},
    {  222,           2654435761ull, 0x58803C5Fu},
};
static const size_t cf_xxh32_kat_n = sizeof cf_xxh32_kat_tab / sizeof cf_xxh32_kat_tab[0];

static const cf_xxh64_kat cf_xxh64_kat_tab[] = {
    {    0,                    0ull, 0xEF46DB3751D8E999ull},
    {    0,           2654435761ull, 0xAC75FDA2929B17EFull},
    {    1,                    0ull, 0xE934A84ADB052768ull},
    {    1,           2654435761ull, 0x5014607643A9B4C3ull},
    {    4,                    0ull, 0x9136A0DCA57457EEull},
    {   14,                    0ull, 0x8282DCC4994E35C8ull},
    {   14,           2654435761ull, 0xC3BD6BF63DEB6DF0ull},
    {  222,                    0ull, 0xB641AE8CB691C174ull},
    {  222,           2654435761ull, 0x20CB8AB7AE10C14Aull},
};
static const size_t cf_xxh64_kat_n = sizeof cf_xxh64_kat_tab / sizeof cf_xxh64_kat_tab[0];

static const cf_xxh3_64_kat cf_xxh3_64_kat_tab[] = {
    {    0,                    0ull, 0x2D06800538D394C2ull},
    {    0, 11400714785074694797ull, 0xA8A6B918B2F0364Aull},
    {    1,                    0ull, 0xC44BDFF4074EECDBull},
    {    1, 11400714785074694797ull, 0x032BE332DD766EF8ull},
    {    6,                    0ull, 0x27B56A84CD2D7325ull},
    {    6, 11400714785074694797ull, 0x84589C116AB59AB9ull},
    {   12,                    0ull, 0xA713DAF0DFBB77E7ull},
    {   12, 11400714785074694797ull, 0xE7303E1B2336DE0Eull},
    {   24,                    0ull, 0xA3FE70BF9D3510EBull},
    {   24, 11400714785074694797ull, 0x850E80FC35BDD690ull},
    {   48,                    0ull, 0x397DA259ECBA1F11ull},
    {   48, 11400714785074694797ull, 0xADC2CBAA44ACC616ull},
    {   80,                    0ull, 0xBCDEFBBB2C47C90Aull},
    {   80, 11400714785074694797ull, 0xC6DD0CB699532E73ull},
    {  195,                    0ull, 0xCD94217EE362EC3Aull},
    {  195, 11400714785074694797ull, 0xBA68003D370CB3D9ull},
    {  403,                    0ull, 0xCDEB804D65C6DEA4ull},
    {  403, 11400714785074694797ull, 0x6259F6ECFD6443FDull},
    {  512,                    0ull, 0x617E49599013CB6Bull},
    {  512, 11400714785074694797ull, 0x3CE457DE14C27708ull},
    { 2048,                    0ull, 0xDD59E2C3A5F038E0ull},
    { 2048, 11400714785074694797ull, 0x66F81670669ABABCull},
    { 2099,                    0ull, 0xC6B9D9B3FC9AC765ull},
    { 2099, 11400714785074694797ull, 0x184F316843663974ull},
    { 2240,                    0ull, 0x6E73A90539CF2948ull},
    { 2240, 11400714785074694797ull, 0x757BA8487D1B5247ull},
    { 2367,                    0ull, 0xCB37AEB9E5D361EDull},
    { 2367, 11400714785074694797ull, 0xD2DB3415B942B42Aull},
};
static const size_t cf_xxh3_64_kat_n = sizeof cf_xxh3_64_kat_tab / sizeof cf_xxh3_64_kat_tab[0];

static const cf_xxh3_128_kat cf_xxh3_128_kat_tab[] = {
    {    0,                    0ull, 0x6001C324468D497Full, 0x99AA06D3014798D8ull},
    {    0,           2654435761ull, 0x5444F7869C671AB0ull, 0x92220AE55E14AB50ull},
    {    1,                    0ull, 0xC44BDFF4074EECDBull, 0xA6CD5E9392000F6Aull},
    {    1,           2654435761ull, 0xB53D5557E7F76F8Dull, 0x89B99554BA22467Cull},
    {    6,                    0ull, 0x3E7039BDDA43CFC6ull, 0x082AFE0B8162D12Aull},
    {    6,           2654435761ull, 0x269D8F70BE98856Eull, 0x5A865B5389ABD2B1ull},
    {   12,                    0ull, 0x061A192713F69AD9ull, 0x6E3EFD8FC7802B18ull},
    {   12,           2654435761ull, 0x9BE9F9A67F3C7DFBull, 0xD7E09D518A3405D3ull},
    {   24,                    0ull, 0x1E7044D28B1B901Dull, 0x0CE966E4678D3761ull},
    {   24,           2654435761ull, 0xD7304C54EBAD40A9ull, 0x3162026714A6A243ull},
    {   48,                    0ull, 0xF942219AED80F67Bull, 0xA002AC4E5478227Eull},
    {   48,           2654435761ull, 0x7BA3C3E453A1934Eull, 0x163ADDE36C072295ull},
    {   81,                    0ull, 0x5E8BAFB9F95FB803ull, 0x4952F58181AB0042ull},
    {   81,           2654435761ull, 0x703FBB3D7A5F755Cull, 0x2724EC7ADC750FB6ull},
    {  222,                    0ull, 0xF1AEBD597CEC6B3Aull, 0x337E09641B948717ull},
    {  222,           2654435761ull, 0xAE995BB8AF917A8Dull, 0x91820016621E97F1ull},
    {  403,                    0ull, 0xCDEB804D65C6DEA4ull, 0x1B6DE21E332DD73Dull},
    {  403, 11400714785074694797ull, 0x6259F6ECFD6443FDull, 0xBED311971E0BE8F2ull},
    {  512,                    0ull, 0x617E49599013CB6Bull, 0x18D2D110DCC9BCA1ull},
    {  512, 11400714785074694797ull, 0x3CE457DE14C27708ull, 0x925D06B8EC5B8040ull},
    { 2048,                    0ull, 0xDD59E2C3A5F038E0ull, 0xF736557FD47073A5ull},
    { 2048,           2654435761ull, 0x230D43F30206260Bull, 0x7FB03F7E7186C3EAull},
    { 2240,                    0ull, 0x6E73A90539CF2948ull, 0xCCB134FBFA7CE49Dull},
    { 2240,           2654435761ull, 0xED385111126FBA6Full, 0x50A1FE17B338995Full},
    { 2367,                    0ull, 0xCB37AEB9E5D361EDull, 0xE89C0F6FF369B427ull},
    { 2367,           2654435761ull, 0x6F5360AE69C2F406ull, 0xD23AAE4B76C31ECBull},
};
static const size_t cf_xxh3_128_kat_n = sizeof cf_xxh3_128_kat_tab / sizeof cf_xxh3_128_kat_tab[0];

#endif /* CF_XXH_VECTORS_H */
