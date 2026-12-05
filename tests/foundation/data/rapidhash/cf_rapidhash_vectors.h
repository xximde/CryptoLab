/*
 * cf_rapidhash_vectors.h -- known-answer table for the Foundation rapidhash
 * wrapper. Generated file, do not edit by hand.
 *
 * Source: Nicoshev/rapidhash @ bc4b4baa48a15ff52ff4725e1ccdcda62815221c
 *   (tag rapidhash_v3), the revision pinned by owner decision RD-9 and
 *   imported under src/foundation/upstream/rapidhash/. The upstream release
 *   carries no known-answer vectors, so this table is the recorded semantics
 *   of the imported revision: the values were produced by
 *   tests/foundation/data/rapidhash/gen_rapidhash_vectors.py, a pure-integer
 *   re-implementation of rapidhash_internal (rapidhash.h:241-350) written
 *   against the imported header, and cross-checked against the header itself
 *   compiled under GCC 16.2 and clang 23.1.5, and under GCC with
 *   __SIZEOF_INT128__ undefined so the 32-bit multiply decomposition is the
 *   active path. All four agree on every row below.
 *
 * Message: the first `len` bytes of the deterministic buffer used by the
 *   xxHash table as well (gen_rapidhash_vectors.py, message()):
 *     byteGen = 2654435761;
 *     for (i = 0; i < len; i++) { buf[i] = byteGen >> 56; byteGen *= 11400714785074694797ull; }
 *   The first 16 bytes are 0052929bb732a3242d00af950eecb893.
 *
 * Configuration: the header's own default pair, RAPIDHASH_FAST and
 *   RAPIDHASH_COMPACT. RAPIDHASH_PROTECTED gives different values and is not
 *   what the library builds; RAPIDHASH_UNROLLED gives the same values.
 *
 * Corpus: %d lengths x %d seeds = %d rows. The length set covers every value
 *   up to 16 (the small-input branch), the 17/48/64/80/96/112 boundaries of
 *   the nested tail block, 113 (first message that enters the 112-byte loop
 *   and leaves fewer than 16 bytes, so the tail reads back across the block
 *   boundary), 224/225 and 336/337 (loop-exit boundaries), and multi-block
 *   messages up to 2367 bytes. RD-9 requires the above-112 semantics to be
 *   fixed here, and the 113/225/337 rows are what do it.
 *
 * Digest: the 64-bit value the algorithm returns, before the wrapper writes
 *   it little-endian. cf_rapidhash_hash(out, 8, msg, len) must produce the
 *   little-endian bytes of this word.
 */
#ifndef CF_RAPIDHASH_VECTORS_H
#define CF_RAPIDHASH_VECTORS_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t len;
    uint64_t seed;
    uint64_t digest;
} cf_rapidhash_kat;

static const cf_rapidhash_kat cf_rapidhash_kat_tab[] = {
    {    0,                    0ull, 0x0338dc4be2cecdaeull},
    {    0,                    1ull, 0xad700ecdf353d5caull},
    {    0,           2654435761ull, 0x373d1f7fa3249962ull},
    {    0, 11400714785074694797ull, 0xa4c6dfcd41a521d0ull},
    {    0, 16045690984503098046ull, 0x06371798fffbc11full},
    {    1,                    0ull, 0x4f23c791b16eba02ull},
    {    1,                    1ull, 0xbbff856a55b7c7ceull},
    {    1,           2654435761ull, 0xc1ffd915381d706aull},
    {    1, 11400714785074694797ull, 0x5156fde9091dae44ull},
    {    1, 16045690984503098046ull, 0xd37891a8c081dd3eull},
    {    2,                    0ull, 0xe1c69f72839808caull},
    {    2,                    1ull, 0xdbc1c74aa338c4a0ull},
    {    2,           2654435761ull, 0x917aab2679f47fd2ull},
    {    2, 11400714785074694797ull, 0x4119a25bd662e769ull},
    {    2, 16045690984503098046ull, 0x0c5f04cc0ac78557ull},
    {    3,                    0ull, 0xf6a77b49f7838183ull},
    {    3,                    1ull, 0x1526141954a1beb8ull},
    {    3,           2654435761ull, 0xeb93134d8d034518ull},
    {    3, 11400714785074694797ull, 0xbf6af101d83d9db6ull},
    {    3, 16045690984503098046ull, 0x05f2f3d3f08f2abcull},
    {    4,                    0ull, 0xc4a7f2335c53a265ull},
    {    4,                    1ull, 0x60b92d0584750341ull},
    {    4,           2654435761ull, 0x1dbfdc60f4e9eb3bull},
    {    4, 11400714785074694797ull, 0x60af6b063c39359dull},
    {    4, 16045690984503098046ull, 0x89da0aa5b69a9e93ull},
    {    5,                    0ull, 0x42a0ea96ef12f3b2ull},
    {    5,                    1ull, 0xa86f8997c76a4394ull},
    {    5,           2654435761ull, 0x100881971457b077ull},
    {    5, 11400714785074694797ull, 0x5b7b048dbe055127ull},
    {    5, 16045690984503098046ull, 0x5fed97b8f91a1f2eull},
    {    6,                    0ull, 0x741a10ce07f9256cull},
    {    6,                    1ull, 0x068e303431558811ull},
    {    6,           2654435761ull, 0x84fefd37df3b2d56ull},
    {    6, 11400714785074694797ull, 0x7db2a25a366eca4eull},
    {    6, 16045690984503098046ull, 0x9d51420b5a9ebd66ull},
    {    7,                    0ull, 0x5f5a3c0653e8d0e7ull},
    {    7,                    1ull, 0x2fb9809258334977ull},
    {    7,           2654435761ull, 0x75dc3d839ee634aeull},
    {    7, 11400714785074694797ull, 0x848b345de4a51270ull},
    {    7, 16045690984503098046ull, 0x89394f4f6306e5e5ull},
    {    8,                    0ull, 0xb5bc28d7286bfeefull},
    {    8,                    1ull, 0x19f579fa92e44546ull},
    {    8,           2654435761ull, 0x44a9a31b5bb69f3full},
    {    8, 11400714785074694797ull, 0x58c091a49c938d1bull},
    {    8, 16045690984503098046ull, 0xc55e80d82a7353dbull},
    {    9,                    0ull, 0x59c38e5d37c2ac1cull},
    {    9,                    1ull, 0xe7ff3c17f7ccc40aull},
    {    9,           2654435761ull, 0x22202a70c733c6f6ull},
    {    9, 11400714785074694797ull, 0x65e09c7f17ca820full},
    {    9, 16045690984503098046ull, 0xe6237bc2f2749af4ull},
    {   10,                    0ull, 0xc556c5a7af1cc875ull},
    {   10,                    1ull, 0x409ec97796783efdull},
    {   10,           2654435761ull, 0x86fbfac5ced08180ull},
    {   10, 11400714785074694797ull, 0xda0df6a05bb29dbbull},
    {   10, 16045690984503098046ull, 0x8df9984ded16b7b8ull},
    {   11,                    0ull, 0xc80264d09af0dfd1ull},
    {   11,                    1ull, 0x8bdcad0160e7fa01ull},
    {   11,           2654435761ull, 0x06cde272487691a3ull},
    {   11, 11400714785074694797ull, 0x9e404f69dfbcfdd6ull},
    {   11, 16045690984503098046ull, 0xaf71cf413e36a75full},
    {   12,                    0ull, 0x61ad091f8ae4d6a7ull},
    {   12,                    1ull, 0xa0d0060920c19165ull},
    {   12,           2654435761ull, 0xa8f7be5871c8f3aaull},
    {   12, 11400714785074694797ull, 0x1b597b21ae16c1f8ull},
    {   12, 16045690984503098046ull, 0x00dbeaba47c36bacull},
    {   13,                    0ull, 0x931573d7a62dc633ull},
    {   13,                    1ull, 0xe873e28f1cc209b1ull},
    {   13,           2654435761ull, 0x6b4eefaf59ebd821ull},
    {   13, 11400714785074694797ull, 0xb26fab2df525f7a1ull},
    {   13, 16045690984503098046ull, 0xcd9b6022d53ff996ull},
    {   14,                    0ull, 0xfefde10c2b20ccabull},
    {   14,                    1ull, 0x516c2bda32344078ull},
    {   14,           2654435761ull, 0xa901cf50fdbccd20ull},
    {   14, 11400714785074694797ull, 0xbc6d1475face32baull},
    {   14, 16045690984503098046ull, 0xd82597eddba7cf59ull},
    {   15,                    0ull, 0xf066c7199da2da2cull},
    {   15,                    1ull, 0x6be317aaaebff7c5ull},
    {   15,           2654435761ull, 0x068e591d28d80cd8ull},
    {   15, 11400714785074694797ull, 0xe91d9771c566560dull},
    {   15, 16045690984503098046ull, 0xfba2791a78fa6e61ull},
    {   16,                    0ull, 0x5ab7ec3618399f30ull},
    {   16,                    1ull, 0x1d75aa602e2cd51full},
    {   16,           2654435761ull, 0x1401cf01e92548b2ull},
    {   16, 11400714785074694797ull, 0xa1f2a9231a8d67bbull},
    {   16, 16045690984503098046ull, 0xd6f048d7529fd47bull},
    {   17,                    0ull, 0xc207dc4ae8499155ull},
    {   17,                    1ull, 0x6a0298f1a2cc5a16ull},
    {   17,           2654435761ull, 0x2022e2b4d8e9fab4ull},
    {   17, 11400714785074694797ull, 0x72f4fdf2628014f4ull},
    {   17, 16045690984503098046ull, 0x7e4d9227c6d580d2ull},
    {   18,                    0ull, 0x078754008e7ec4e0ull},
    {   18,                    1ull, 0x8d203ff173c3bf3bull},
    {   18,           2654435761ull, 0x948d23ea18701a35ull},
    {   18, 11400714785074694797ull, 0x374316fe9ccfda1dull},
    {   18, 16045690984503098046ull, 0x66603ffc5af2810aull},
    {   23,                    0ull, 0x71144071681a2becull},
    {   23,                    1ull, 0x65d2439660dee5adull},
    {   23,           2654435761ull, 0x87f113f340afda00ull},
    {   23, 11400714785074694797ull, 0x55ccb6abbc04685aull},
    {   23, 16045690984503098046ull, 0xd9cffa1cf99d844full},
    {   24,                    0ull, 0xef497df6d67628f2ull},
    {   24,                    1ull, 0xfeb20d6191ba19d5ull},
    {   24,           2654435761ull, 0x2f60420831c168abull},
    {   24, 11400714785074694797ull, 0xb136f17223108897ull},
    {   24, 16045690984503098046ull, 0x7040c44424b0e0f7ull},
    {   31,                    0ull, 0xb5583959d8c588b9ull},
    {   31,                    1ull, 0xc3e5bb6625e8c199ull},
    {   31,           2654435761ull, 0x47447cc8bb8ac13full},
    {   31, 11400714785074694797ull, 0x817fc169dbf3a12dull},
    {   31, 16045690984503098046ull, 0x3b590819bc42cabeull},
    {   32,                    0ull, 0x5d391a6358220559ull},
    {   32,                    1ull, 0x8f2d1c9729bd4e2full},
    {   32,           2654435761ull, 0xbabd96e5bcf41db3ull},
    {   32, 11400714785074694797ull, 0x3bca845984591e4cull},
    {   32, 16045690984503098046ull, 0x427316a006d3a4e4ull},
    {   33,                    0ull, 0xdccde7596237a758ull},
    {   33,                    1ull, 0x6d51c00fb5663210ull},
    {   33,           2654435761ull, 0x4b3d229c3ecadf8aull},
    {   33, 11400714785074694797ull, 0x437ac10c14febf46ull},
    {   33, 16045690984503098046ull, 0xf94f4863ff514c34ull},
    {   47,                    0ull, 0xf15e65f973721a26ull},
    {   47,                    1ull, 0x416e16478517e655ull},
    {   47,           2654435761ull, 0x124d5fb5915c70acull},
    {   47, 11400714785074694797ull, 0xa22a0bfd0d51a17eull},
    {   47, 16045690984503098046ull, 0x7a2e9ef28f79c927ull},
    {   48,                    0ull, 0xc0489ac31956997dull},
    {   48,                    1ull, 0x02fc3415c64bcaf8ull},
    {   48,           2654435761ull, 0x1c677d845248d03bull},
    {   48, 11400714785074694797ull, 0xf54b9416a0702ba5ull},
    {   48, 16045690984503098046ull, 0xd4041a5d050962afull},
    {   49,                    0ull, 0x2ad35958d0fe1c7aull},
    {   49,                    1ull, 0xcbbdf4a3c8189d1dull},
    {   49,           2654435761ull, 0x4435e1d65c9fe286ull},
    {   49, 11400714785074694797ull, 0x1c064701eb5da27bull},
    {   49, 16045690984503098046ull, 0xe7735a45f998d62bull},
    {   63,                    0ull, 0x66168c58f0b26b76ull},
    {   63,                    1ull, 0xd4ce5a1c49b9dc08ull},
    {   63,           2654435761ull, 0x8f6dc373c3ba6e2bull},
    {   63, 11400714785074694797ull, 0xdd83323419be84b2ull},
    {   63, 16045690984503098046ull, 0xbb8d5f24aa8731b3ull},
    {   64,                    0ull, 0xc35b066a19155f7aull},
    {   64,                    1ull, 0xdc887f6467717514ull},
    {   64,           2654435761ull, 0x09cb07310a388e73ull},
    {   64, 11400714785074694797ull, 0xc692aeb83133e855ull},
    {   64, 16045690984503098046ull, 0x75ba3cf173e34b14ull},
    {   65,                    0ull, 0x535a6eb773a1d5feull},
    {   65,                    1ull, 0x13845b4431d158faull},
    {   65,           2654435761ull, 0x6be7e1f1c9ee7e1eull},
    {   65, 11400714785074694797ull, 0xa1b1a98c7c8e7710ull},
    {   65, 16045690984503098046ull, 0x7850216181234ecbull},
    {   80,                    0ull, 0xcee89f167eabf398ull},
    {   80,                    1ull, 0xb49c30a9d5a819a4ull},
    {   80,           2654435761ull, 0xb3804b16faed5a90ull},
    {   80, 11400714785074694797ull, 0x1c80768916bee2baull},
    {   80, 16045690984503098046ull, 0xa5b9e180a8717c49ull},
    {   81,                    0ull, 0xbe218c52ecf5e6afull},
    {   81,                    1ull, 0x04037030b53f38aeull},
    {   81,           2654435761ull, 0x0aaee33a021742e2ull},
    {   81, 11400714785074694797ull, 0xcf01f97cd373fa4eull},
    {   81, 16045690984503098046ull, 0xe0e3660be0a789d7ull},
    {   96,                    0ull, 0x7ccdaec705faffbbull},
    {   96,                    1ull, 0x4ebf1b9ae5505762ull},
    {   96,           2654435761ull, 0xeded0d8137465a70ull},
    {   96, 11400714785074694797ull, 0xf65795be948c49a7ull},
    {   96, 16045690984503098046ull, 0x1b13c980ce21a9edull},
    {   97,                    0ull, 0xd580f3c9b6fc8cddull},
    {   97,                    1ull, 0x9e13537b184acf7dull},
    {   97,           2654435761ull, 0xa03a1a311d054757ull},
    {   97, 11400714785074694797ull, 0x033dc5f95bf04ed4ull},
    {   97, 16045690984503098046ull, 0xe9aeddaf5723c83aull},
    {  111,                    0ull, 0x6a1d4ec5677ba218ull},
    {  111,                    1ull, 0x749f425d1bcff1abull},
    {  111,           2654435761ull, 0x8506823ee25d3f03ull},
    {  111, 11400714785074694797ull, 0xe1c9663e22924a83ull},
    {  111, 16045690984503098046ull, 0xfe6067b8e84b1240ull},
    {  112,                    0ull, 0x2ed0ef255ec92a60ull},
    {  112,                    1ull, 0x29fd92107370fef1ull},
    {  112,           2654435761ull, 0x80389e39bbd6c5e1ull},
    {  112, 11400714785074694797ull, 0xf726b52ce7f3de1aull},
    {  112, 16045690984503098046ull, 0xb278435308dd775aull},
    {  113,                    0ull, 0xfdadc3fd6ea61a5eull},
    {  113,                    1ull, 0x373445896e09cc9aull},
    {  113,           2654435761ull, 0x1deee2d6619e1ba3ull},
    {  113, 11400714785074694797ull, 0xa90da123b65ffe2full},
    {  113, 16045690984503098046ull, 0xc9581aff2eeadb88ull},
    {  128,                    0ull, 0x632bb25d9869f746ull},
    {  128,                    1ull, 0x5fbf4961ef767b7eull},
    {  128,           2654435761ull, 0x00c02fe597cc952eull},
    {  128, 11400714785074694797ull, 0xb8fb857c44b5c8f9ull},
    {  128, 16045690984503098046ull, 0x8731872234036435ull},
    {  129,                    0ull, 0xfe3c96b31f2e71abull},
    {  129,                    1ull, 0xe6b386752c50480aull},
    {  129,           2654435761ull, 0x3280c74e28f48b75ull},
    {  129, 11400714785074694797ull, 0x6797bb93fd44c7b6ull},
    {  129, 16045690984503098046ull, 0x02432805096d387aull},
    {  224,                    0ull, 0x4b9f262e82345522ull},
    {  224,                    1ull, 0x47c68f4c12e2f020ull},
    {  224,           2654435761ull, 0xbde798b149beabd6ull},
    {  224, 11400714785074694797ull, 0x3d6f9bd4e1d458c9ull},
    {  224, 16045690984503098046ull, 0x3e6a4679e2e5c407ull},
    {  225,                    0ull, 0xf69c75c6d3693cfdull},
    {  225,                    1ull, 0x20c216a5f9b258e7ull},
    {  225,           2654435761ull, 0xbcf06b0669742f53ull},
    {  225, 11400714785074694797ull, 0xe42ced100c150afeull},
    {  225, 16045690984503098046ull, 0xeed8fc7f2e282a9eull},
    {  233,                    0ull, 0xb3daed0f32902cf6ull},
    {  233,                    1ull, 0x1ff4e3206d71eecbull},
    {  233,           2654435761ull, 0xece492027dcade18ull},
    {  233, 11400714785074694797ull, 0x14558e8de0fe08b3ull},
    {  233, 16045690984503098046ull, 0xaedf31a5ebc0e8d0ull},
    {  336,                    0ull, 0xbadee663ec4b7378ull},
    {  336,                    1ull, 0x51e24953d3e2ca8aull},
    {  336,           2654435761ull, 0xbce5b1ceb7f7e920ull},
    {  336, 11400714785074694797ull, 0x6be208457fe361b8ull},
    {  336, 16045690984503098046ull, 0xcea025c053d85192ull},
    {  337,                    0ull, 0x654d9729200c6cc3ull},
    {  337,                    1ull, 0x4ae1118473ead28eull},
    {  337,           2654435761ull, 0x62b5870cef0d0a93ull},
    {  337, 11400714785074694797ull, 0x4249f6cb7773f1eaull},
    {  337, 16045690984503098046ull, 0x333f4047402c641full},
    {  448,                    0ull, 0xb3afff7e03e99008ull},
    {  448,                    1ull, 0x302630115399f75dull},
    {  448,           2654435761ull, 0xb42451d8b3838e30ull},
    {  448, 11400714785074694797ull, 0x558e3791d7251f6eull},
    {  448, 16045690984503098046ull, 0xf9460520d772bbbeull},
    {  449,                    0ull, 0xff4eb4386b48708full},
    {  449,                    1ull, 0xc487a33bb1dabf38ull},
    {  449,           2654435761ull, 0xe31827f42d041a78ull},
    {  449, 11400714785074694797ull, 0x29526c0858feae33ull},
    {  449, 16045690984503098046ull, 0xaf1ed5aaa9eee9c3ull},
    { 1000,                    0ull, 0xf75cb82ef1e6bacaull},
    { 1000,                    1ull, 0x6aaad78f7c2f66efull},
    { 1000,           2654435761ull, 0xf3fae58725e54037ull},
    { 1000, 11400714785074694797ull, 0x5be4aafcb89f3479ull},
    { 1000, 16045690984503098046ull, 0x74e92ce337f0e3c2ull},
    { 1024,                    0ull, 0x6c7055350783f981ull},
    { 1024,                    1ull, 0xcd54e242b0956799ull},
    { 1024,           2654435761ull, 0x7c7fcff0eac3880aull},
    { 1024, 11400714785074694797ull, 0xb44cc6a2da3b6b14ull},
    { 1024, 16045690984503098046ull, 0xedbf39609ce7f9c3ull},
    { 2367,                    0ull, 0x04705b4ed9cec28dull},
    { 2367,                    1ull, 0x60a9b6197ef26271ull},
    { 2367,           2654435761ull, 0xdd11cfb351e817c4ull},
    { 2367, 11400714785074694797ull, 0x71da5a73536e608aull},
    { 2367, 16045690984503098046ull, 0xf319512a99314401ull},
};
static const size_t cf_rapidhash_kat_n =
    sizeof cf_rapidhash_kat_tab / sizeof cf_rapidhash_kat_tab[0];

/* Empty-input anchors, kept as named constants for the byte-order test. */
static const uint8_t cf_rapidhash_empty_le[8] = {
    0xAE, 0xCD, 0xCE, 0xE2, 0x4B, 0xDC, 0x38, 0x03};

/* 113-byte anchor: the first message that runs the block loop. */
static const uint8_t cf_rapidhash_len113_le[8] = {
    0x2F, 0xFE, 0x5F, 0xB6, 0x23, 0xA1, 0x0D, 0xA9};

#endif /* CF_RAPIDHASH_VECTORS_H */
