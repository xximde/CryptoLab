/*
 * Foundation wrapper tests: HACL* hash / HMAC / HKDF half.
 * Exercises src/foundation/wrappers/hacl/cf_hacl_{hash,mac,kdf}.c.
 *
 * Expectation sources (nothing is checked against the code under test):
 *   1. Published standard vectors, quoted literally in the vector block below:
 *      FIPS 180-4 section 6.1/6.2 examples (SHA-224/256/384/512 of "", "abc",
 *      the 56- and 112-byte sample messages and 1e6 x 'a'), FIPS 202 examples
 *      (SHA3-224/256/384/512 of "" and "abc"), RFC 4231 sections 4.2-4.8
 *      (HMAC-SHA-224/256/384/512, all seven cases; case 5 is published with a
 *      16-octet truncated tag and is checked as a prefix of the full tag),
 *      RFC 5869 appendices A.1-A.3 (HKDF-SHA-256).
 *   2. Independent oracles for shapes the published sets do not cover: the
 *      boundary-length digests and the HMAC-SHA3 tags were produced with
 *      CPython 3.14.4 hashlib/hmac (OpenSSL-backed), the extra HKDF rows with
 *      OpenSSL 3.5.4 `openssl kdf` cross-checked against a Python HKDF
 *      reference. The generator (.scratch/hacl1/gen_frag.py) asserts every
 *      published literal quoted in item 1 against the same oracle before
 *      emitting anything, so a transcription slip aborts generation rather
 *      than quietly weakening this suite.
 *
 * SHA-3 streaming is covered here through cf_hacl_keccak.c, which drives the
 * allocation-free raw-state kernels (Hacl_Hash_SHA3_init_ and friends); D-6
 * leaves only the customization-sensitive family (cSHAKE/KMAC/TurboSHAKE/KT)
 * with XKCP. The SHAKE XOF surface is covered by test_hacl_keccak.c.
 *
 * Local scratch suite: it runs on the host that built it and is wired into
 * CMake by the integrator. It is not a differential test against another
 * implementation and not a constant-time audit; the constant-time claim for
 * HMAC verify is a structural one (cf_ct_eq), exercised here only by the
 * wrong-tag checks.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_hacl.h"
#include "tf_composition.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                        \
    do {                                                        \
        checks++;                                               \
        if (!(cond)) { fails++; printf("FAIL %s\n", (tag)); }    \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

static char tag[160];
#define T(...) (snprintf(tag, sizeof tag, __VA_ARGS__), tag)

/* ------------------------------------------------------------------ */
/* helpers                                                             */
/* ------------------------------------------------------------------ */

static int hexnib(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* hex literal -> bytes; returns the number of octets written */
static size_t unhex(const char *hx, uint8_t *out)
{
    size_t n = 0;
    while (hx[0] != '\0' && hx[1] != '\0') {
        int hi = hexnib(hx[0]), lo = hexnib(hx[1]);
        if (hi < 0 || lo < 0) return (size_t)-1;  /* malformed literal */
        out[n++] = (uint8_t)((hi << 4) | lo);
        hx += 2;
    }
    return n;
}

/* got[] equals the hex literal (length included) */
static int eqhex(const uint8_t *got, size_t gotn, const char *hex)
{
    uint8_t exp[256];
    size_t n = unhex(hex, exp);
    return n == gotn && memcmp(got, exp, n) == 0;
}

static void fill_pat(uint8_t *b, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) b[i] = (uint8_t)(i % 251u);
}

typedef int (*hash_fn)(uint8_t *out, size_t out_len, const uint8_t *in,
                       size_t in_len);

static const hash_fn fn2[4] = { cf_hacl_sha224_hash, cf_hacl_sha256_hash,
                                cf_hacl_sha384_hash, cf_hacl_sha512_hash };
static const hash_fn fn3[4] = { cf_hacl_sha3_224_hash, cf_hacl_sha3_256_hash,
                                cf_hacl_sha3_384_hash, cf_hacl_sha3_512_hash };
static const size_t dgs[4] = { 28u, 32u, 48u, 64u };
static const char *const n2[4] = { "sha224", "sha256", "sha384", "sha512" };
static const char *const n3[4] = { "sha3_224", "sha3_256", "sha3_384",
                                   "sha3_512" };

/* ------------------------------------------------------------------ */
/* storage (no dynamic allocation anywhere in this suite)              */
/* ------------------------------------------------------------------ */

static uint8_t out[256];
static uint8_t ref[256];
static uint8_t msg[2560];          /* >= 2222-byte HKDF ikm */
static uint8_t inb[8192];          /* over-limit info / output probes */
static uint8_t biga[1000000];      /* FIPS 180-4 1e6 x 'a' sample */
static uint8_t zerob[64];          /* all-zero salt stand-in */
static uint8_t os2[4][64];         /* one-shot anchors for the streaming checks */
static uint8_t kb[512];              /* HMAC key / HKDF salt */
static uint8_t db[512];              /* HKDF info */
static uint8_t pb[64];               /* HKDF PRK */
static uint8_t os3[4][64];          /* SHA-3 one-shot anchors for S5 */
static uint8_t bigout[16400];        /* over-255x HKDF output probes */
static _Alignas(CF_HACL_KECCAK_CTX_ALIGN) uint8_t kctx[CF_HACL_KECCAK_CTX_SIZE + 16u];
static _Alignas(CF_HACL_SHA2_CTX_ALIGN) uint8_t ctxb[2][CF_HACL_SHA2_CTX_SIZE + 16];

static const char *const m56 =
    "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
static const char *const m112 =
    "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmno"
    "ijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
/* RFC 4231 case 5 publishes a 16-octet truncated tag (alg order 224/256/384/512) */
static const char *const trunc5[4] = {
    "0e2aea68a90c8d37c988bcdb9fca6fa8", "a3b6167473100ee06e0c796c2955552b",
    "3abf34c3503b2a23a46efc619baef897", "415fad6271580a531d4179bc891d87a6"
};

/* ---- vectors: generated literals, see .scratch/hacl1/gen_frag.py ---- */
/* Published FIPS 180-4 samples, alg order 224/256/384/512, message order
   "", "abc", 56-byte, 112-byte, 1e6 x 'a' (input arrays in the test).
   Oracle-checked against CPython hashlib before emission. */
static const char *const fips2[4][5] = {
    { /* sha224 */
        "d14a028c2a3a2bc9476102bb288234c415a2b01f828ea62ac5b3e42f",
        "23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7",
        "75388b16512776cc5dba5da1fd890150b0c6455cb4f58b1952522525",
        "c97ca9a559850ce97a04a96def6d99a9e0e0e2ab14e6b8df265fc0b3",
        "20794655980c91d8bbb4c1ea97618a4bf03f42581948b2ee4ee7ad67",
    },
    { /* sha256 */
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
        "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1",
        "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
    },
    { /* sha384 */
        
        "38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebf"
        "e76f65fbd51ad2f14898b95b",
        
        "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072b"
        "a1e7cc2358baeca134c825a7",
        
        "3391fdddfc8dc7393707a65b1b4709397cf8b1d162af05abfe8f450de5f36bc6b0455a85"
        "20bc4e6f5fe95b1fe3c8452b",
        
        "09330c33f71147e83d192fc782cd1b4753111b173b3b05d22fa08086e3b0f712fcc7c71a"
        "557e2db966c3e9fa91746039",
        
        "9d0e1809716474cb086e834e310a4a1ced149e9c00f248527972cec5704c2a5b07b8b3dc"
        "38ecc4ebae97ddd87f3d8985",
    },
    { /* sha512 */
        
        "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c"
        "5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e",
        
        "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a"
        "274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f",
        
        "204a8fc6dda82f0a0ced7beb8e08a41657c16ef468b228a8279be331a703c33596fd15c1"
        "3b1b07f9aa1d3bea57789ca031ad85c7a71dd70354ec631238ca3445",
        
        "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018501d289e"
        "4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909",
        
        "e718483d0ce769644e2e42c7bc15b4638e1f98b13b2044285632a803afa973ebde0ff244"
        "877ea60a4cb0432ce577c31beb009c5c2c49aa2e4eadb217ad8cc09b",
    },
};
/* Published FIPS 202 samples, alg order sha3-224/256/384/512, msg "" and "abc". */
static const char *const fips3[4][2] = {
    { /* sha3_224 */
        "6b4e03423667dbb73b6e15454f0eb1abd4597f9a1b078e3f5b5a6bc7",
        "e642824c3f8cf24ad09234ee7d3c766fc9a3a5168d0c94ad73b46fdf",
    },
    { /* sha3_256 */
        "a7ffc6f8bf1ed76651c14756a061d662f580ff4de43b49fa82d80a4b80f8434a",
        "3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532",
    },
    { /* sha3_384 */
        "0c63a75b845e4f7d01107d852e4c2485c51a50aaaa94fc61995e71bbee983a2ac3713831264adb47fb6bd1e058d5f004",
        "ec01498288516fc926459f58e2c6ad8df9b473cb0fc08c2596da7cf0e49be4b298d88cea927ac7f539f1edf228376d25",
    },
    { /* sha3_512 */
        "a69f73cca23a9ac5c8b567dc185a756e97c982164fe25859e0d1dcc1475c80a615b2123af1f5f94c11e3e9402c3ac558f500199d95b6d3e301758586281dcd26",
        "b751850b1a57168a5693cd924b6b096e08f621827444f70d884f5d0240d2712e10e116e9192af3c91a7ec57647e3934057340b4cf408d5a56592f8274eec53f0",
    },
};
/* Boundary-length digests, input[i] = i %% 251. Source: CPython hashlib
   3.14.4 (independent oracle; the same oracle reproduces the published
   FIPS values above). Lengths straddle the SHA-2 64/128-byte blocks and
   the SHA-3 rate boundaries 144/136/104/72. */
static const size_t blen[] = {1, 55, 56, 57, 63, 64, 65, 111, 112, 113, 119, 127, 128, 129, 200, 255};
#define BLEN_N 16u
static const char *const bdig2[4][BLEN_N] = {
    { /* sha224 */
        "fff9292b4201617bdc4d3053fce02734166a683d7d858a7f5f59b073",
        "8991dfba74284e04dc7581c7c3e4068ff6cb7a63733361429834bb56",
        "2b2cd637c16ad7290bb067ad7d8fd04e204fa43a84366afc7130f4ef",
        "e87f5bc938c3b981c197d4b163c635a5049fac81c4c6467e1251be48",
        "049e8dd7eab3378ce9f823bfb569e5b270235d4b7f9623606971998f",
        "c37b88a3522dbf7ac30d1c68ea397ac11d4773571aed01ddab73531e",
        "114b5fd665736a96585c5d5837d35250aed73c725252cbf7f8b121f6",
        "1aeef583c448a9ae00fbc931b50bc0da5bb8323e616b11076cee8b44",
        "01e5abf50619b5c2078e754eddedcf4de8d31185a2219313cb91a8c9",
        "b7ff114ca77757cad67801e6761af20f4cbb8328aef290f77eb612c3",
        "762f18c0df65c3d0ea64126c8a6e51db4425e76d4d969ed0f83899be",
        "554c9c3f7e92b80f4121e00cc147535d377eaeb4fb1fa8e25c7f81c1",
        "67d88da33fd632d8742424791dface672ff59d597fe38b3f2a998386",
        "a80cb91e08a62f062bd17db00d0e1979d041edeb52b497b205266b9c",
        "ab3e334a37953e18f4f673736dddb64e850bfdf29d5a7ba268c567d9",
        "386720d2e4e444bac7ff48ff19e51dabe470931b8cf5bb032c6fbcbf",
    },
    { /* sha256 */
        "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d",
        "463eb28e72f82e0a96c0a4cc53690c571281131f672aa229e0d45ae59b598b59",
        "da2ae4d6b36748f2a318f23e7ab1dfdf45acdc9d049bd80e59de82a60895f562",
        "2fe741af801cc238602ac0ec6a7b0c3a8a87c7fc7d7f02a3fe03d1c12eac4d8f",
        "29af2686fd53374a36b0846694cc342177e428d1647515f078784d69cdb9e488",
        "fdeab9acf3710362bd2658cdc9a29e8f9c757fcf9811603a8c447cd1d9151108",
        "4bfd2c8b6f1eec7a2afeb48b934ee4b2694182027e6d0fc075074f2fabb31781",
        "60780e9451bdc43cf4530ffc95cbb0c4eb24dae2c39f55f334d679e076c08065",
        "09373f127d34e61dbbaa8bc4499c87074f2ddb10e1b465f506d7d70a15011979",
        "13aaa9b5fb739cdb0e2af99d9ac0a409390adc4d1cb9b41f1ef94f8552060e92",
        "da18797ed7c3a777f0847f429724a2d8cd5138e6ed2895c3fa1a6d39d18f7ec6",
        "92ca0fa6651ee2f97b884b7246a562fa71250fedefe5ebf270d31c546bfea976",
        "471fb943aa23c511f6f72f8d1652d9c880cfa392ad80503120547703e56a2be5",
        "5099c6a56203f9687f7d33f4bfdf576d31dc91f6b695ecea38b2770c87631135",
        "1901da1c9f699b48f6b2636e65cbf73abf99d0441ef67f5c540a42f7051dec6f",
        "857df204175f077a9986709897f00ee0bcc0449585248e4b42498337e9329999",
    },
    { /* sha384 */
        "bec021b4f368e3069134e012c2b4307083d3a9bdd206e24e5f0d86e13d6636655933ec2b413465966817a9c208a11717",
        "dcedb6b590edb4efa849c801e6b6490657a5c1e64f69269f5f63c9267f6223de24cea7aaa6b267d9bcecc15147b6c875",
        "7b9132d597b8873ad55bbc30f18ed3f2c9f340e7de69fb5774056c71a06d9bc2b14137e9e1c68b6b645fed28b188249d",
        "0901b1e5b13fce000486bda64fbe45c79fce15f38a4ddd9335a521d98829d267abccd84284bef1ea3c2d4e4687c6d3b8",
        "dd66b519f51a925814407a449c60b34c553d7652d41783ee903a810a4c9f833b8181c91c7f12283eacd6a5f8a2639ddf",
        "9f2c9eb7116b3d7a4ba84a74a4d4eff8a5efcf54b6d7b662693c38577914c73a214766f0a175339bb0895a863824fc0a",
        "14b0a9ffce149426bf5045ffc24c057451d2473186deb4f150117b855911a7641651fb1e15df406eb373d71151c46f25",
        "f5f9fe110d809d34029de262a01b208356caec6e054c7f926b2591f6c9780579d4b59f5578c6f531a84f158a33660cef",
        "33ba080ec0ccb378e4e95fed3b26c23aa1a280476e007519ee47f60cd9c5c8a65d627259a9aa2fd33ca06d3c14ee5548",
        "f14fc73c4192759b70993dc35fbee193a60a98dbd1f8b2421afa253dec63015a0d6b75fb50f9f9a5f7fb8e7241540699",
        "0c8d3031d85cefa23a09e13ce03623f0e648a030e43700c82aa1c8aa7e3ea9cecef3029a23815ad940cc39adb7747d2f",
        "d5fcfe2fcf6b3ef375ede37c8123d9b78065fecc1d55197e2f7721e6e9a93d0ba4d7fd15f9b96dea2744df24141ba2ef",
        "ca2385773319124534111a36d0581fc3f00815e907034b90cff9c3a861e126a741d5dfcff65a417b6d7296863ac0ec17",
        "ef49ae5b9ad51433d00323528d81ea8d2e4d2b507dbd9f1cb84f952b66249a788b1c89fcdb77a0db9f1feb901d47fc73",
        "7ea4bb2534c67036f49de7beb5fe8a2478df04ff3fef40a9cd4923999a590e9912df1297217ce1a021aa2fb1013498b8",
        "0ba9892ce126be582d86f75cd5e682092525cc6a232c5d8b83ce4b8b0eefd644a14cb58c7989108d90a16a99325e99b5",
    },
    { /* sha512 */
        "b8244d028981d693af7b456af8efa4cad63d282e19ff14942c246e50d9351d22704a802a71c3580b6370de4ceb293c324a8423342557d4e5c38438f0e36910ee",
        "6856647f269c2ee3d8128f0b25427659d880641ef343300dd3cd4679168f58d6527fda70b4ebc854e2065e172b7d58c1536992c0810599259ba84a2b40c65414",
        "8b12b2f6fe400a51d29656e2b8c42a1bbfe6fcf3e425da430db05d1a2dda14790dee20fa8b22d8762afffe4988a5c98a4430d22a17e41e23d90fa61ab75671a9",
        "92cb9f2e4eee07c7b32b06cf4917fbe54365f55247cc9b5bc4478d9fada52b07d1c302b3959d0ca9a75a629653ea7c245a8fbba2a265cda4ea70ac5a860a6f3d",
        "9dc9c5598e55dc42955695320839788e353f1d7f6ba74df74c80a8a52f463c0697f57f68835d1418f4ce9b6530cd79bd0f4c6f7e13c93feb1218c0b65c2c0561",
        "ee4320ebaf3fdb4f2c832b137200c08e235e0fa7bbd0eb1740c7063ba8a0d151da77e003398e1714a955d475b05e3e950b639503b452ec185de4229bc4873949",
        "02856cef735f9acec6b9e33f0fbc8f9804d2aa54187f382b8ae842e5d3696c07459aad2a5aed25ea5e117eb1c7ba35da6a7a8adce9e6afe3ad79e9fa42d5bba8",
        "a1a111449b198d9b1f538bad7f3fc1022b3a5b1a5e90a0bc860de8512746cbc31599e6c834de3a3235327af0b51ff57bf7acf1974a73014d9c3953812edc7c8d",
        "c5fbd731d19d2ae1180f001be72c2c1aaba1d7b094b3748880e24593b8e117a750e11c1bd867cc2f96dace8c8b74abd2d5c4f236be444e77d30d1916174070b9",
        "61b2e77db697dfe5571fff3ed06bd60c41e1e7b7c08a80de01cb16526d9a9a52d690dfbe792278a60f6e2b4c57a97c729773f26e258d2393890c985d645f6715",
        "43e497279c2ce805903a33b54b746ea92d607f7c4807986c849823b81097a9099b5896ac7cc66df3a93edc8a91b6f3971d6c7f5688daf635737760bd080e27b3",
        "eab89674feaa34e27aebeeff3c0a4d70070bb872d5e9f186cf1dbbdee517b6e35724d629ff025a5b07185e911ada7e3c8acf830aa0e4f71777bd2d44f504f7f0",
        "1dffd5e3adb71d45d2245939665521ae001a317a03720a45732ba1900ca3b8351fc5c9b4ca513eba6f80bc7b1d1fdad4abd13491cb824d61b08d8c0e1561b3f7",
        "1d9da57fbbdab09afb3506ab2d223d06109d65c1c8ad197f50138f714bc4c3f2fe5787922639c680acad1c651f955990425954ce2cba0c5cc83f2667d878eb0f",
        "986058e9895e2c2ab8f9e8cbdf801db12a44842a56a91d5a4e87b1fc98b293722c4664142e42c3c551ff898646268cd92b84ed230b8c94bed7798d4f27cd7465",
        "e9746a5516961da1fdc8e6c59350cd147b7d80c120cc7ed621399faeb2462c28f34217a13009a8e6a721f538356db9a9b64d9a5412e0fd07d24cac1315d95548",
    },
};
static const char *const bdig3[4][BLEN_N] = {
    { /* sha3-224 */
        "bdd5167212d2dc69665f5a8875ab87f23d5ce7849132f56371a19096",
        "10681e293cce004e088be7c67426f50d6aacc7e31447b0f73a425c35",
        "fc95d44e806cbbd484e379882238f555fda923878c443abe4ce4cdd6",
        "1e348592e91c1fe6ad862ad5311868830075c4189334e04ec22ca930",
        "05e05c93d7f8b002eb5fab6958a32d124e000143b63835ddf64e48fa",
        "fe7c26ee7d8a00d407efc65dcd88809f25f8e37395148733e6efc3b5",
        "c5c12a29147a04da59ce54cc657a26ad2b7e65e679f64684915be492",
        "4fa336790d224b4a79fe2992c5a2b604988a8dbf85a76068dc5cf3f1",
        "fc8b641fe0a9268a14bc1ce81587b80f31a7bbc8d5600e310f70bc9f",
        "dfc4ed11af8646b394e816dc1efabd6908e6ed5adfa1cd911c905dba",
        "0509bc607abb229f4f9328159195249390630860534528d260be452e",
        "e0ab99e85cc24d5aa35b2b2d5a80f15cc70fe6443fa8ed433f9dd8e2",
        "935982770b8e39a960c38939824e4236085fcab2ec5c00d72fbf1c78",
        "f95558a7f2a0e7a5b6f205f1d7570ae7aa08d3d50ff137cffb5201c9",
        "8bcd90dbc5379549b5e78a1fbe24ae120d92caef17750461262b1e97",
        "c9373a545e330c07645446a78138362fd52c02d741c3f7ef00342bb1",
    },
    { /* sha3-256 */
        "5d53469f20fef4f8eab52b88044ede69c77a6a68a60728609fc4a65ff531e7d0",
        "a91a138e3374d2d8fa4791b83a93a311a06a2926ef70153428cf6e1b239c10d4",
        "d192f5964dc70118fcac64bf0eb838009b816d344f67b04e8e78d5bde783e54a",
        "6adc19a25346d39409c264466ac7ef7efe4a88e765a8beaa191266791a906064",
        "ba7af58d214bb604bcaad40ad55cca7d9815e7535f1c9837be8fb8fee2519560",
        "c8ad478f4e1dd9d47dfc3b985708d92db1f8db48fe9cddd459e63c321f490402",
        "9a11f135d2231be8ee824d1e9d3204018870defc2f469f34ef5969b4815cec3c",
        "b08646567d09c477939ea7f417fa307ec0d522a41d4f8e7aab4d9a889ec67fef",
        "575f18078b5874147ecd662f4260cdb3548756081ec3d2e7bed2397f67888622",
        "9213ee952527591e3c10fe51de916c10b72d90b234bd366bf2d3da89c660678e",
        "a226deff22f92e994b1818026d923b9c93a72f8d5b4f2cc3cf622d6492373db3",
        "c66018e60c774d770cc6539d42c023fa974c29e3fe2db5925f226b9cc5cf8b05",
        "bec3ebfba06834f224543cca2a427cb9329147be93e19aeb0e33a7119c7f63ef",
        "0f41a20921bcbc39ee382dfb54daf2db373ce6b178833111e22f45266124f3cc",
        "5f728f63bf5ee48c77f453c0490398fa645b8d4c4e56be9a41cfec344d6ca899",
        "fe5b10ba37915e57ddc4916ccfda25c017c962d3dc8206e36a780b59517a921e",
    },
    { /* sha3-384 */
        "127677f8b66725bbcb7c3eae9698351ca41e0eb6d66c784bd28dcdb3b5fb12d0c8e840342db03ad1ae180b92e3504933",
        "a9fb298676f605c92c722fb6ab428a0e8739d019eb7c11728627128c7c94b66ed5d85fc95852cc4cae72b809600d6b27",
        "d21e03c7c28b25e16e92c070361fe0a66d7038fefb67f1684da7cd498325f837018c92ec8009ed6cf75b94fdc758ee2e",
        "1abce3d5590bfce73548209e667a8de7a17b8999be5089bcadc8b0c76f2b2a3de8b6950fb55cc9d0505a3d1f860ca4af",
        "327f97ee34ea7ddce677a4f7cf3531fc5d47f57394a0e62b8e86dd5fd0690286ee28e6235e8fd296070ef2813c816aed",
        "adf2ec9d4c135c64ddd796af90462ff4ec1d3542cc7002dd8cfc20fac50a0fae01a65d35b000d191398a5ec57a1954e4",
        "75d6ea64d59ec622bda970ed8bf034ef19840e1797426651198982fbd8899f6907ca3a5910e2cb44aa48adc149d07b43",
        "bcb12b36f8bc6d74e23736d19008d07ad6a9ca3e29fc17f5d505bccabd0f2309d7ba11ba421f14286adaa5575fcb83af",
        "ad107fffd282b3f49f01ab1c88f62e88f779671721facfb7f969df1d96e942ffe13e1629b8df9bf4c4b13b218fdbdf3a",
        "e65ff7bda6a992b32d4c6f8a13481ca6cd80161d6f44780d1244b02f8b06533ed0630dadb4954cd7b88ab6ffc35399ca",
        "00af631f808431398e9ef320e97ee5c28110aa9fc9dd9365d536e8170a7cf3f36699a0b99e15bd7db8e2ce614268d9fa",
        "ec728f56eaefc03913fd2540aa1ea2d10bc4631a074a793aa8db687e9c3fe8b6581c37445aa6c2c90bf76a489b62d2c2",
        "77c4b75f9e92eb8db8e3f9074c3d3abdf06babc9868b11f789112ff5822f6115421e0ec1627ab580b830e6c12db692e5",
        "5e7aca003b911f6cb318c1182631d9252f90750f901a377f5f4fbb87bf2a55ddd11d87b1d6a51658b3a20b1baaa296c0",
        "b13febb1b3c54a7c6b69367f693a1d1f3145709b6ddef23ff15874133ea1fb9cfa48ee7ff4ec9aa987dea641e33ccdf7",
        "369966be2d5d2c8c4cc3d46a4cee90157f698feb7d984d95a5eb49b36078baf683b3e2720813d4030f336812c3bcd273",
    },
    { /* sha3-512 */
        "7127aab211f82a18d06cf7578ff49d5089017944139aa60d8bee057811a15fb55a53887600a3eceba004de51105139f32506fe5b53e1913bfa6b32e716fe97da",
        "355541fa3eecd27b1dca8d596b3c41f0c60d85034f8811e2d15fa8977e25433f297c5c14775a0e5c26429062b952be7dc2dab84a69a56ffab826cdcb49aab4ab",
        "2cb606cd80f35fcb14183916dd04c4508eb0ac03cc24cf0da485248758bf0910084ce6c503acfc76962564c13d9eeec408c3cea22eeff9c7d41b206ed8f74f10",
        "0bc7a701fe7ae86e7186d27f85435d088385269fc333d124c17ac32c10a38e494291007532b06114199245cebe8b4b83ae85c435cd2983a2c342af893a161169",
        "6a930b07a37e9f0c62e2a220ffce9dea8d8e34ba52c0a7311c5f4090a253f16c9281bc0de528e5ef86f187c3185f2ed244352a5ddf5fc09e99b4008feafc584c",
        "cb29601efbee71f4dfbb7f1c2bdaeafdb212df6ae35f8bb1ee6c0a245b99f3f35a82957567a30cfb01ae28b94c7223a62c5c786e8624b8faddcb913e3ab2ce71",
        "c4d102c41b4f588324e3c9e880addf370874b30fb6c814ece42b599eb8c1563d88e89225e7bb5cf4dc8caec9e7b729664d421e5ad72b94552d57fd04b254d551",
        "265cc0491a1ae6071edb97771ee58406c0670dec9c531dd0b44e8b7111fe51fdc6d44c3547d350e134116f9fa75d9836e6c38bc78c099a98e476a3a7cb955c8b",
        "b44e1e6a3b4c597cc576754772b57904bea0cc132520a265cfebf27079f494073ed2520da03b5370404ac5cd342c1253d261a60a8ecbb04f453f0c9972863004",
        "287ac1401ef422fb02aa9cbd63d6d9b1f4ce54e468385822aeb353517a1322f04489c632891a261e9e24d4eddfd9b603ef9e3854b8e41ac96a6b9bd7f995d04d",
        "dfb1ae03e491e5c637def10aee4a668a35c5d3ea13e02c626f5527399fafb1625fb93ba389813cc2d728fd6bee207da07847ccd13aa1a7b7dce7fdda30fa9afe",
        "73bb20ba4987e427db00b5d42e431b3a37232f41ca4d29591758f26e73788a3b3468eacc9415f4bce5ba6aecda14750080ede3f0d1017727359d215a770f76d0",
        "989c1995da9d2d341f993c2e2ca695f3477075061bfbd2cdf0be75cf7ba99fbe33d8d2c4dcc31fa89917786b883e6c9d5b02ed81b7483a4cb3ea98671588f745",
        "4d8f28ea5211c66a28b6a0f98b34b45e9c51ca6759193ff52d10ee579d64441d9b240a40c3660f39af600a9fd15f137c635ed13494fc26a5e27a23f04242bd3f",
        "ea5d05f19348dd589793354793a15f37a73b4c0bb4e750b9a00757dfce2f8b65a64191bb9b137de00feef6474cfd47abf7880efbc51614a5715df12cfe0caee3",
        "3bd2b6baa7c14a59c7af2e0475ef779d35713a95e1f6454c34f0e96b3cbf6c0d6533dd3a1ae9654615eacc35b0f84ea27a7d3a5610d1886d24259161a45ae6a8",
    },
};
/* RFC 4231 section 4 keys and data, verbatim. */
static const char *const hmkey[7] = {
    "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",  /* case 1, 20 bytes */
    "4a656665",  /* case 2, 4 bytes */
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",  /* case 3, 20 bytes */
    "0102030405060708090a0b0c0d0e0f10111213141516171819",  /* case 4, 25 bytes */
    "0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c",  /* case 5, 20 bytes */
    
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",  /* case 6, 131 bytes */
    
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",  /* case 7, 131 bytes */
};
static const char *const hmdata[7] = {
    "4869205468657265",  /* case 1, 8 bytes */
    "7768617420646f2079612077616e7420666f72206e6f7468696e673f",  /* case 2, 28 bytes */
    
   "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
   "dddddddddddddddddddddddddddd",  /* case 3, 50 bytes */
    
   "cdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcd"
   "cdcdcdcdcdcdcdcdcdcdcdcdcdcd",  /* case 4, 50 bytes */
    "546573742057697468205472756e636174696f6e",  /* case 5, 20 bytes */
    
   "54657374205573696e67204c6172676572205468616e20426c6f636b2d53697a65204b65"
   "79202d2048617368204b6579204669727374",  /* case 6, 54 bytes */
    
   "5468697320697320612074657374207573696e672061206c6172676572207468616e2062"
   "6c6f636b2d73697a65206b657920616e642061206c6172676572207468616e20626c6f63"
   "6b2d73697a6520646174612e20546865206b6579206e6565647320746f20626520686173"
   "686564206265666f7265206265696e6720757365642062792074686520484d414320616c"
   "676f726974686d2e",  /* case 7, 152 bytes */
};
/* HMAC-SHA-2 full tags for the 7 RFC 4231 cases, alg order 224/256/384/512.
   Cases 1-4 and 6-7 are the published values (anchored here); case 5 is
   published truncated to 16 octets, so the full tag is oracle-derived and
   its first 16 octets are checked against the published truncation. */
static const char *const hmtag2[4][7] = {
    { /* sha224 */
        "896fb1128abbdf196832107cd49df33f47b4b1169912ba4f53684b22",
        "a30e01098bc6dbbf45690f3a7e9e6d0f8bbea2a39e6148008fd05e44",
        "7fb3cb3588c6c1f6ffa9694d7d6ad2649365b0c1f65d69d1ec8333ea",
        "6c11506874013cac6a2abc1bb382627cec6a90d86efc012de7afec5a",
        "0e2aea68a90c8d37c988bcdb9fca6fa8099cd857c7ec4a1815cac54c",
        "95e9a0db962095adaebe9b2d6f0dbce2d499f112f2d2b7273fa6870e",
        "3a854166ac5d9f023f54d517d0b39dbd946770db9c2b95c9f6f565d1",
    },
    { /* sha256 */
        "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7",
        "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843",
        "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe",
        "82558a389a443c0ea4cc819899f2083a85f0faa3e578f8077a2e3ff46729665b",
        "a3b6167473100ee06e0c796c2955552bfa6f7c0a6a8aef8b93f860aab0cd20c5",
        "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54",
        "9b09ffa71b942fcb27635fbcd5b0e944bfdc63644f0713938a7f51535c3a35e2",
    },
    { /* sha384 */
        "afd03944d84895626b0825f4ab46907f15f9dadbe4101ec682aa034c7cebc59cfaea9ea9076ede7f4af152e8b2fa9cb6",
        "af45d2e376484031617f78d2b58a6b1b9c7ef464f5a01b47e42ec3736322445e8e2240ca5e69e2c78b3239ecfab21649",
        "88062608d3e6ad8a0aa2ace014c8a86f0aa635d947ac9febe83ef4e55966144b2a5ab39dc13814b94e3ab6e101a34f27",
        "3e8a69b7783c25851933ab6290af6ca77a9981480850009cc5577c6e1f573b4e6801dd23c4a7d679ccf8a386c674cffb",
        "3abf34c3503b2a23a46efc619baef897f4c8e42c934ce55ccbae9740fcbc1af4ca62269e2a37cd88ba926341efe4aeea",
        "4ece084485813e9088d2c63a041bc5b44f9ef1012a2b588f3cd11f05033ac4c60c2ef6ab4030fe8296248df163f44952",
        "6617178e941f020d351e2f254e8fd32c602420feb0b8fb9adccebb82461e99c5a678cc31e799176d3860e6110c46523e",
    },
    { /* sha512 */
        "87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cdedaa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854",
        "164b7a7bfcf819e2e395fbe73b56e0a387bd64222e831fd610270cd7ea2505549758bf75c05a994a6d034f65f8f0e6fdcaeab1a34d4a6b4b636e070a38bce737",
        "fa73b0089d56a284efb0f0756c890be9b1b5dbdd8ee81a3655f83e33b2279d39bf3e848279a722c806b485a47e67c807b946a337bee8942674278859e13292fb",
        "b0ba465637458c6990e5a8c5f61d4af7e576d97ff94b872de76f8050361ee3dba91ca5c11aa25eb4d679275cc5788063a5f19741120c4f2de2adebeb10a298dd",
        "415fad6271580a531d4179bc891d87a650188707922a4fbb36663a1eb16da008711c5b50ddd0fc235084eb9d3364a1454fb2ef67cd1d29fe6773068ea266e96b",
        "80b24263c7c1a3ebb71493c1dd7be8b49b46d1f41b4aeec1121b013783f8f3526b56d037e05f2598bd0fd2215d6a1e5295e64f73f63f0aec8b915a985d786598",
        "e37b6a775dc87dbaa4dfa9f96e5e3ffddebd71f8867289865df5a32d20cdc944b6022cac3c4982b10d5eeb55c3e4de15134676fb6de0446065c97440fa8c6a58",
    },
};
/* HMAC-SHA3-256/384/512 over the same RFC 4231 key/data shapes (no
   published SHA-3 HMAC set exists; oracle = CPython hmac/hashlib). */
static const char *const hmtag3[3][7] = {
    { /* sha3-256 */
        "ba85192310dffa96e2a3a40e69774351140bb7185e1202cdcc917589f95e16bb",
        "c7d4072e788877ae3596bbb0da73b887c9171f93095b294ae857fbe2645e1ba5",
        "84ec79124a27107865cedd8bd82da9965e5ed8c37b0ac98005a7f39ed58a4207",
        "57366a45e2305321a4bc5aa5fe2ef8a921f6af8273d7fe7be6cfedb3f0aea6d7",
        "6e02c64537fb118057abb7fb66a23b3c5d31bc4b9832edf9528474ce498bdd97",
        "ed73a374b96c005235f948032f09674a58c0ce555cfc1f223b02356560312c3b",
        "65c5b06d4c3de32a7aef8763261e49adb6e2293ec8e7c61e8de61701fc63e123",
    },
    { /* sha3-384 */
        "68d2dcf7fd4ddd0a2240c8a437305f61fb7334cfb5d0226e1bc27dc10a2e723a20d370b47743130e26ac7e3d532886bd",
        "f1101f8cbf9766fd6764d2ed61903f21ca9b18f57cf3e1a23ca13508a93243ce48c045dc007f26a21b3f5e0e9df4c20a",
        "275cd0e661bb8b151c64d288f1f782fb91a8abd56858d72babb2d476f0458373b41b6ab5bf174bec422e53fc3135ac6e",
        "3a5d7a879702c086bc96d1dd8aa15d9c46446b95521311c606fdc4e308f4b984da2d0f9449b3ba8425ec7fb8c31bc136",
        "47c51ace1ffacffd74947246826157838fe243be4734c51835e02aaebca45b272fdb8395389a25831645baf174697e0c",
        "0fc19513bf6bd878037016706a0e57bc528139836b9a42c3d419e498e0e1fb9616fd669138d33a1105e07c72b6953bcc",
        "026fdf6b50741e373899c9f7d5406d4eb09fc6665636fc1a530029ddf5cf3ca5a900edce01f5f61e2f408cdf2fd3e7e8",
    },
    { /* sha3-512 */
        "eb3fbd4b2eaab8f5c504bd3a41465aacec15770a7cabac531e482f860b5ec7ba47ccb2c6f2afce8f88d22b6dc61380f23a668fd3888bb80537c0a0b86407689e",
        "5a4bfeab6166427c7a3647b747292b8384537cdb89afb3bf5665e4c5e709350b287baec921fd7ca0ee7a0c31d022a95e1fc92ba9d77df883960275beb4e62024",
        "309e99f9ec075ec6c6d475eda1180687fcf1531195802a99b5677449a8625182851cb332afb6a89c411325fbcbcd42afcb7b6e5aab7ea42c660f97fd8584bf03",
        "b27eab1d6e8d87461c29f7f5739dd58e98aa35f8e823ad38c5492a2088fa0281993bbfff9a0e9c6bf121ae9ec9bb09d84a5ebac817182ea974673fb133ca0d1d",
        "0fa7475948f43f48ca0516671e18978c6e21415f4e7d4e47ab7659e73acffa9f0665eb712bfe8369ed2d3d0bda0a6d5dff68918662d639abfd1725187d85a665",
        "00f751a9e50695b090ed6911a4b65524951cdc15a73a5d58bb55215ea2cd839ac79d2b44a39bafab27e83fde9e11f6340b11d991b1b91bf2eee7fc872426c3a4",
        "38a456a004bd10d32c9ab8336684112862c3db61adcca31829355eaf46fd5c73d06a1f0d13fec9a652fb3811b577b1b1d1b9789f97ae5b83c6f44dfcf1d67eba",
    },
};
/* HKDF rows. ikm/salt/info are hex strings (empty string = 0 octets;
   an absent salt is written as 0 octets here because HMAC(key="") and
   HMAC(key=0^HashLen) are identical -- both pad the key to the block size).
   Rows 1-3: RFC 5869 A.1/A.2/A.3, published PRK+OKM anchored against the
   oracle. Rows 4+: openssl 3.5.4 `kdf` (EXTRACT_ONLY and
   EXTRACT_AND_EXPAND), each asserted against a Python HKDF reference. */
static const char *const hk_alg[8] = {"sha256", "sha256", "sha256", "sha384", "sha384", "sha512", "sha512", "sha256"};
static const size_t hk_len[] = {42, 82, 42, 42, 136, 82, 64, 32};
#define HK_N 8u
static const char *const hk_ikm[HK_N] = {
    "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
    
    "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20212223"
    "2425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f4041424344454647"
    "48494a4b4c4d4e4f",
    "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
    "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
    
    NULL, /* 2222 octets of 0x02; built at run time in s7 because a
             literal this long exceeds the 4095-octet minimum a
             conforming C compiler must support */
    "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
    "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
    "",  /* 0 octets */
};
static const char *const hk_salt[HK_N] = {
    "000102030405060708090a0b0c",  /* 13 bytes */
    "606162636465666768696a6b6c6d6e6f707172737475767778797a7b7c7d7e7f808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9fa0a1a2a3a4a5a6a7a8a9aaabacadaeaf",  /* 80 bytes */
    "",  /* 0 bytes */
    "f0f1f2f3f4f5f6f7f8f9",  /* 10 bytes */
    "01010101010101010101010101020202020202020202020202020303030303030303030303030304040404040404040404040404",  /* 52 bytes */
    "f0f1f2f3f4f5f6f7f8f9",  /* 10 bytes */
    "",  /* absent */
    "0000000000000000000000000000000000000000000000000000000000000000",  /* 32 bytes */
};
static const char *const hk_info[HK_N] = {
    "f0f1f2f3f4f5f6f7f8f9",  /* 10 bytes */
    "b0b1b2b3b4b5b6b7b8b9babbbcbdbebfc0c1c2c3c4c5c6c7c8c9cacbcccdcecfd0d1d2d3d4d5d6d7d8d9dadbdcdddedfe0e1e2e3e4e5e6e7e8e9eaebecedeeeff0f1f2f3f4f5f6f7f8f9fafbfcfdfeff",  /* 80 bytes */
    "",  /* 0 bytes */
    "3c4b282229c0bea21a330fb79a00d1a84240d7f5",  /* 20 bytes */
    "4c6162656c",  /* 5 bytes */
    "3c4b282229c0bea21a330fb79a00d1a84240d7f5",  /* 20 bytes */
    "",  /* absent */
    "",  /* 0 bytes */
};
static const char *const hk_prk[HK_N] = {
    "077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5",
    "06a6b88c5853361a06104c9ceb35b45cef760014904671014a193f40c15fc244",
    "19ef24a32c717b167f33a91d6f648bdf96596776afdb6377ac434c1c293ccb04",
    
    "b2114b8fe8f47f5503650dc6706d23e2019d0c1bc271f6548e116fa1ee61668e933bf464"
    "771f70d624e0dc0fbd5a615a",
    
    "0a93265dda87196b787c203ca82e2ff49a07ab850893dcb794467df8b5440836ea5be827"
    "f08bcf848e3ed1d4c06e878d",
    
    "dc4fafd59ab383e17c191ec9b7ae497fe7978d6c9b4b86962298094d7fcd9b44d3683144"
    "b1c8af8fbe3b158c3f12a8c51092d6aa12b25e165c30f77f7936239b",
    
    "fd200c4987ac491313bd4a2a13287121247239e11c9ef82802044b66ef357e5b194498d0"
    "682611382348572a7b1611de54764094286320578a863f36562b0df6",
    "b613679a0814d9ec772f95d778c35fc5ff1697c493715653c6c712144292c5ad",
};
static const char *const hk_okm[HK_N] = {
    
    "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208"
    "d5b887185865",
    
    "b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c59045a99"
    "cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71cc30c58179ec3e87"
    "c14c01d5c1f3434f1d87",
    
    "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395"
    "faa4b61a96c8",
    
    "bb397a1fd8cdad70df906637763e6e2ca9bd044b812ef68b7181bc84d51f00cb71e6d9b0"
    "3c9d04305bfe",
    
    "65c30eb61a9be4e1172fa097fb8159884a3173aab9b6a1190199ab8b0bf6812cd3dceb33"
    "0dc3f67ecf734282cc5def57ed88d61eecff5e596640ff1ad6427918480828a90b27d7d6"
    "8dd900763857fe6dec6b8b7ae03a018c0f1fe2c8f17cd4f27551cd7d74d395804b0c6673"
    "e93b1be2199d428a971eae0d5ad84dddae9ebaa0bcc09b96ced63ef4",
    
    "d598dbcc5685dbc1baf0561a2b6a6208a3b931b1a8c9fe36599e20271ffe741039792574"
    "492ad25726037f2f3694201db17be42d3b993606da616ad5059ea40bddd5e3e4ca292c25"
    "9ba159e916e40864fc54",
    
    "f5fa02b18298a72a8c23898a8703472c6eb179dc204c03425c970e3b164bf90fff22d048"
    "36d0e2343bacc4e7cb6045faaa698e0e3b3eb91331306def1db8319e",
    "eb70f01dede9afafa449eee1b1286504e1f62388b3f7dd4f956697b0e828fe18",
};
/* hk row 0: sha256, ikm 22, salt 13, info 10, L 42 */
/* hk row 1: sha256, ikm 80, salt 80, info 80, L 82 */
/* hk row 2: sha256, ikm 22, salt 0, info 0, L 42 */
/* hk row 3: sha384, ikm 22, salt 10, info 20, L 42 */
/* hk row 4: sha384, ikm 2222, salt 52, info 5, L 136 */
/* hk row 5: sha512, ikm 22, salt 10, info 20, L 82 */
/* hk row 6: sha512, ikm 22, salt absent, info absent, L 64 */
/* hk row 7: sha256, ikm 0, salt 32, info 0, L 32 */

/* ------------------------------------------------------------------ */
/* S1: published one-shot digests                                      */
/* ------------------------------------------------------------------ */

static void s1_published(void)
{
    /* same message order as fips2[]: "", "abc", 56B, 112B, 1e6 x 'a' */
    static const char *const ms[5] = { "", "abc", "", "", "" };
    const uint8_t *mp[5];
    size_t ml[5];
    int i, j;

    SECTION("published one-shot digests");
    memset(biga, 'a', sizeof biga);   /* the 1e6 x 'a' FIPS 180-4 sample */
    mp[0] = (const uint8_t *)ms[0]; ml[0] = 0u;
    mp[1] = (const uint8_t *)ms[1]; ml[1] = 3u;
    mp[2] = (const uint8_t *)m56;   ml[2] = 56u;
    mp[3] = (const uint8_t *)m112;  ml[3] = 112u;
    mp[4] = biga;                   ml[4] = sizeof biga;    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            memset(out, 0xa5, sizeof out);
            CHECK(fn2[i](out, dgs[i], mp[j], ml[j]) == CRYPTO_OK &&
                  eqhex(out, dgs[i], fips2[i][j]),
                  T("fips1804 %s msg%d", n2[i], j));
        }
        memset(out, 0xa5, sizeof out);
        CHECK(fn2[i](out, dgs[i], (const uint8_t *)"", 0u) == CRYPTO_OK &&
              eqhex(out, dgs[i], fips2[i][0]),
              T("empty via non-NULL ptr %s", n2[i]));
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            memset(out, 0xa5, sizeof out);
            CHECK(fn3[i](out, dgs[i], (const uint8_t *)(j ? "abc" : ""),
                         j ? 3u : 0u) == CRYPTO_OK &&
                  eqhex(out, dgs[i], fips3[i][j]),
                  T("fips202 %s msg%d", n3[i], j));
        }
    }
}

/* ------------------------------------------------------------------ */
/* S2: one-shot argument matrix                                        */
/* ------------------------------------------------------------------ */

static void s2_args(void)
{
    uint8_t keep[200];
    int i;

    SECTION("one-shot argument matrix");
    fill_pat(msg, 200u);
    for (i = 0; i < 4; i++) {
        /* NULL output: an argument error, not a size one */
        CHECK(fn2[i](NULL, dgs[i], msg, 200u) == CRYPTO_ERR_INVALID_ARG,
              T("null out %s", n2[i]));
        CHECK(fn3[i](NULL, dgs[i], msg, 200u) == CRYPTO_ERR_INVALID_ARG,
              T("null out %s", n3[i]));
        /* NULL input with a non-zero length is never dereferenced */
        memset(out, 0xa5, sizeof out);
        CHECK(fn2[i](out, dgs[i], NULL, 5u) == CRYPTO_ERR_INVALID_ARG &&
              out[0] == 0xa5u, T("null in len>0 %s", n2[i]));
        /* a NULL input of length 0 is the documented empty message */
        CHECK(fn2[i](out, dgs[i], NULL, 0u) == CRYPTO_OK &&
              eqhex(out, dgs[i], fips2[i][0]), T("null in len0 %s", n2[i]));
        /* zero / short / long output, nothing written on a short buffer */
        memset(out, 0xa5, sizeof out);
        CHECK(fn2[i](out, 0u, msg, 64u) == CRYPTO_ERR_OUTPUT_TOO_SMALL &&
              out[0] == 0xa5u, T("out_len 0 %s", n2[i]));
        memset(out, 0xa5, sizeof out);
        CHECK(fn2[i](out, dgs[i] - 1u, msg, 64u) == CRYPTO_ERR_OUTPUT_TOO_SMALL &&
              out[0] == 0xa5u, T("out_len short %s", n2[i]));
        memset(out, 0xa5, sizeof out);
        CHECK(fn2[i](out, dgs[i] + 1u, msg, 64u) == CRYPTO_ERR_INVALID_ARG &&
              out[0] == 0xa5u, T("out_len long %s", n2[i]));
        memset(out, 0xa5, sizeof out);
        CHECK(fn3[i](out, dgs[i] - 1u, msg, 64u) == CRYPTO_ERR_OUTPUT_TOO_SMALL &&
              out[0] == 0xa5u, T("out_len short %s", n3[i]));
        memset(out, 0xa5, sizeof out);
        CHECK(fn3[i](out, dgs[i] + 1u, msg, 64u) == CRYPTO_ERR_INVALID_ARG &&
              out[0] == 0xa5u, T("out_len long %s", n3[i]));
        /* output aliasing the input is refused before anything is written */
        /* Output aliasing the input is refused before anything is written.
         * The snapshot is the assertion: comparing the destination against
         * itself would hold even if the wrapper had written through the
         * alias, and arming the global sentinel would be meaningless here
         * because that call does not use it. */
        memcpy(keep, msg, 200u);
        CHECK(fn2[i](msg + 8u, dgs[i], msg, 200u) == CRYPTO_ERR_INVALID_ARG &&
              memcmp(keep, msg, 200u) == 0, T("overlap out/in %s", n2[i]));
        CHECK(fn3[i](msg + 8u, dgs[i], msg, 200u) == CRYPTO_ERR_INVALID_ARG &&
              memcmp(keep, msg, 200u) == 0,
              T("overlap out/in %s", n3[i]));
    }
}

/* ------------------------------------------------------------------ */
/* S3: one-shot at block / rate boundary lengths                       */
/* ------------------------------------------------------------------ */

static void s3_boundary(void)
{
    unsigned i, k;

    SECTION("boundary-length one-shot vectors");
    for (i = 0; i < 4u; i++) {
        for (k = 0u; k < BLEN_N; k++) {
            fill_pat(msg, blen[k]);
            memset(out, 0xa5, sizeof out);
            CHECK(fn2[i](out, dgs[i], msg, blen[k]) == CRYPTO_OK &&
                  eqhex(out, dgs[i], bdig2[i][k]),
                  T("oneshot %s len%u", n2[i], (unsigned)blen[k]));
            memset(out, 0xa5, sizeof out);
            CHECK(fn3[i](out, dgs[i], msg, blen[k]) == CRYPTO_OK &&
                  eqhex(out, dgs[i], bdig3[i][k]),
                  T("oneshot %s len%u", n3[i], (unsigned)blen[k]));
        }
    }
}

/* ------------------------------------------------------------------ */
/* S4: SHA-2 streaming                                                 */
/* ------------------------------------------------------------------ */

/* the five streaming entry points, addressed by algorithm index */
typedef struct {
    int (*init)(void *);
    int (*update)(void *, const uint8_t *, size_t);
    int (*finalize)(void *, uint8_t *, size_t);
    int (*reset)(void *);
    void (*clear)(void *);
} cf_ops;

static const cf_ops OPS[4] = {
    { cf_hacl_sha224_ctx_init, cf_hacl_sha224_ctx_update,
      cf_hacl_sha224_ctx_finalize, cf_hacl_sha224_ctx_reset,
      cf_hacl_sha224_ctx_clear },
    { cf_hacl_sha256_ctx_init, cf_hacl_sha256_ctx_update,
      cf_hacl_sha256_ctx_finalize, cf_hacl_sha256_ctx_reset,
      cf_hacl_sha256_ctx_clear },
    { cf_hacl_sha384_ctx_init, cf_hacl_sha384_ctx_update,
      cf_hacl_sha384_ctx_finalize, cf_hacl_sha384_ctx_reset,
      cf_hacl_sha384_ctx_clear },
    { cf_hacl_sha512_ctx_init, cf_hacl_sha512_ctx_update,
      cf_hacl_sha512_ctx_finalize, cf_hacl_sha512_ctx_reset,
      cf_hacl_sha512_ctx_clear },
};

/* feed [0,n) in chunks of chunk bytes (0 = one single update) */
static int feed(const cf_ops *o, void *c, size_t n, size_t chunk)
{
    size_t off = 0u, step = chunk == 0u ? n : chunk;

    if (o->init(c) != CRYPTO_OK) return 0;
    if (step == 0u) step = 1u;
    while (off < n) {
        size_t take = n - off < step ? n - off : step;
        if (o->update(c, msg + off, take) != CRYPTO_OK) return 0;
        if (o->update(c, msg, 0u) != CRYPTO_OK) return 0;  /* empty update */
        off += take;
    }
    return o->finalize(c, out, dgs[(unsigned)(o - OPS)]) == CRYPTO_OK;
}

static void s4_stream(void)
{
    unsigned i, k;
    size_t lens3[3] = { 55u, 64u, 128u };
    /* the blen[] indices of the three padding-block lengths below */
    static const size_t padix[3] = { 1u, 5u, 12u };
    void *c = ctxb[0];

    /* Reference for the 200-byte streaming checks below: the one-shot path of
     * the same algorithm over the same pattern-filled message. */
    fill_pat(msg, 200u);
    for (i = 0u; i < 4u; i++)
        CHECK(fn2[i](os2[i], dgs[i], msg, 200u) == CRYPTO_OK,
              T("oneshot anchor len200 %s", n2[i]));

    SECTION("SHA-2 streaming vs one-shot");
    for (i = 0u; i < 4u; i++) {
        for (k = 0u; k < BLEN_N; k++) {
            fill_pat(msg, blen[k]);
            /* single update */
            memset(out, 0xa5, sizeof out);
            CHECK(feed(&OPS[i], c, blen[k], 0u) &&
                  eqhex(out, dgs[i], bdig2[i][k]),
                  T("stream whole %s len%u", n2[i], (unsigned)blen[k]));
            /* byte at a time */
            memset(out, 0xa5, sizeof out);
            CHECK(feed(&OPS[i], c, blen[k], 1u) &&
                  eqhex(out, dgs[i], bdig2[i][k]),
                  T("stream byte %s len%u", n2[i], (unsigned)blen[k]));
            /* 7-byte chunks */
            memset(out, 0xa5, sizeof out);
            CHECK(feed(&OPS[i], c, blen[k], 7u) &&
                  eqhex(out, dgs[i], bdig2[i][k]),
                  T("stream chunk7 %s len%u", n2[i], (unsigned)blen[k]));
        }
        /* reset-and-reuse after a finalize, and after an abandoned session */
        CHECK(OPS[i].init(c) == CRYPTO_OK &&
              OPS[i].update(c, msg, 200u) == CRYPTO_OK &&
              OPS[i].finalize(c, out, dgs[i]) == CRYPTO_OK,
              T("stream first pass %s", n2[i]));
        CHECK(memcmp(out, os2[i], dgs[i]) == 0, T("first pass value %s", n2[i]));
        CHECK(OPS[i].update(c, msg, 4u) == CRYPTO_ERR_CONTEXT,
              T("update after finalize %s", n2[i]));
        memset(ref, 0x5a, sizeof ref);
        /* A refusal that happens before the transform runs writes nothing, so
         * the sentinel has to survive; zeroizing here would be a write into the
         * caller's buffer (include/crypto.h, OUTPUT_TOO_SMALL/CONTEXT). */
        CHECK(OPS[i].finalize(c, ref, dgs[i]) == CRYPTO_ERR_CONTEXT &&
              ref[0] == 0x5au, T("double finalize %s", n2[i]));
        CHECK(OPS[i].reset(c) == CRYPTO_OK &&
              OPS[i].update(c, msg, 128u) == CRYPTO_OK &&
              OPS[i].update(c, msg + 128u, 72u) == CRYPTO_OK &&
              OPS[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              memcmp(out, os2[i], dgs[i]) == 0,
              T("reset and reuse %s", n2[i]));
        /* a session abandoned mid-way and reset must still hash correctly */
        CHECK(OPS[i].reset(c) == CRYPTO_OK &&
              OPS[i].update(c, msg, 3u) == CRYPTO_OK &&
              OPS[i].reset(c) == CRYPTO_OK &&
              OPS[i].update(c, msg, 200u) == CRYPTO_OK &&
              OPS[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              memcmp(out, os2[i], dgs[i]) == 0,
              T("reset mid-session %s", n2[i]));
        OPS[i].clear(c);
        CHECK(OPS[i].update(c, msg, 4u) == CRYPTO_ERR_CONTEXT &&
              OPS[i].finalize(c, out, dgs[i]) == CRYPTO_ERR_CONTEXT &&
              OPS[i].reset(c) == CRYPTO_ERR_CONTEXT,
              T("use after clear %s", n2[i]));
        CHECK(OPS[i].init(c) == CRYPTO_OK && OPS[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              eqhex(out, dgs[i], fips2[i][0]), T("empty stream %s", n2[i]));
        /* cross-instance reuse of a context is refused */
        if (i > 0u) {
            CHECK(OPS[i - 1u].update(c, msg, 4u) == CRYPTO_ERR_CONTEXT &&
                  OPS[i - 1u].finalize(c, out, dgs[i - 1u]) == CRYPTO_ERR_CONTEXT &&
                  OPS[i - 1u].reset(c) == CRYPTO_ERR_CONTEXT,
                  T("wrong instance %s", n2[i]));
        }
    }
    /* lengths that force 1 vs 2 padding blocks for both block sizes */
    for (i = 0u; i < 4u; i++) {
        for (k = 0u; k < 3u; k++) {
            fill_pat(msg, lens3[k]);
            CHECK(OPS[i].init(c) == CRYPTO_OK &&
                  OPS[i].update(c, msg, lens3[k]) == CRYPTO_OK &&
                  OPS[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
                  eqhex(out, dgs[i], bdig2[i][padix[k]]),
                  T("pad blocks %s len%u", n2[i], (unsigned)lens3[k]));
        }
    }
}

/* ------------------------------------------------------------------ */
/* S5: SHA-3 streaming over the raw Keccak state (cf_hacl_keccak.c)    */
/* ------------------------------------------------------------------ */

static const cf_ops OPS3[4] = {
    { cf_hacl_sha3_224_ctx_init, cf_hacl_sha3_224_ctx_update,
      cf_hacl_sha3_224_ctx_finalize, cf_hacl_sha3_224_ctx_reset,
      cf_hacl_sha3_224_ctx_clear },
    { cf_hacl_sha3_256_ctx_init, cf_hacl_sha3_256_ctx_update,
      cf_hacl_sha3_256_ctx_finalize, cf_hacl_sha3_256_ctx_reset,
      cf_hacl_sha3_256_ctx_clear },
    { cf_hacl_sha3_384_ctx_init, cf_hacl_sha3_384_ctx_update,
      cf_hacl_sha3_384_ctx_finalize, cf_hacl_sha3_384_ctx_reset,
      cf_hacl_sha3_384_ctx_clear },
    { cf_hacl_sha3_512_ctx_init, cf_hacl_sha3_512_ctx_update,
      cf_hacl_sha3_512_ctx_finalize, cf_hacl_sha3_512_ctx_reset,
      cf_hacl_sha3_512_ctx_clear },
};

/* feed [0,n) in chunks of chunk bytes (0 = one update), digest size given */
static int feed_at(const cf_ops *o, void *c, size_t n, size_t chunk, size_t dg)
{
    size_t off = 0u, step = chunk == 0u ? n : chunk;

    if (o->init(c) != CRYPTO_OK) return 0;
    if (step == 0u) step = 1u;
    while (off < n) {
        size_t take = n - off < step ? n - off : step;
        if (o->update(c, msg + off, take) != CRYPTO_OK) return 0;
        if (o->update(c, msg, 0u) != CRYPTO_OK) return 0;  /* empty update */
        off += take;
    }
    return o->finalize(c, out, dg) == CRYPTO_OK;
}

static void s5_sha3_stream(void)
{
    /* one- and multi-rate chunkings: 1 and 7 exercise the byte buffer, the
     * rest land on or across every absorb rate (144/136/104/72). */
    static const size_t chunks[5] = { 1u, 7u, 72u, 136u, 168u };
    static const size_t rates[4] = { 144u, 136u, 104u, 72u };
    unsigned i, k, u;
    void *c = kctx;

    SECTION("SHA-3 streaming vs one-shot");
    fill_pat(msg, 200u);
    for (i = 0u; i < 4u; i++)
        CHECK(fn3[i](os3[i], dgs[i], msg, 200u) == CRYPTO_OK,
              T("sha3 oneshot anchor %s", n3[i]));

    for (i = 0u; i < 4u; i++) {
        for (k = 0u; k < BLEN_N; k++) {
            fill_pat(msg, blen[k]);
            for (u = 0u; u < 5u; u++) {
                memset(out, 0xa5, sizeof out);
                CHECK(feed_at(&OPS3[i], c, blen[k], chunks[u], dgs[i]) &&
                      eqhex(out, dgs[i], bdig3[i][k]),
                      T("stream %s len%u chunk%u", n3[i], (unsigned)blen[k],
                        (unsigned)chunks[u]));
            }
            memset(out, 0xa5, sizeof out);
            CHECK(feed_at(&OPS3[i], c, blen[k], 0u, dgs[i]) &&
                  eqhex(out, dgs[i], bdig3[i][k]),
                  T("stream %s len%u whole", n3[i], (unsigned)blen[k]));
        }
        /* the absorb-rate boundary explicitly: rate-1, rate, rate+1 */
        for (u = 0u; u < 3u; u++) {
            size_t n = rates[i] + (size_t)u - 1u;
            fill_pat(msg, n);
            memset(out, 0xa5, sizeof out);
            memset(ref, 0x5a, sizeof ref);
            CHECK(fn3[i](ref, dgs[i], msg, n) == CRYPTO_OK,
                  T("rate boundary oneshot %s len%u", n3[i], (unsigned)n));
            CHECK(feed_at(&OPS3[i], c, n, rates[i], dgs[i]) &&
                  memcmp(out, ref, dgs[i]) == 0,
                  T("rate boundary %s len%u chunked", n3[i], (unsigned)n));
            /* the same message in one update must agree with the chunked run */
            CHECK(OPS3[i].init(c) == CRYPTO_OK &&
                  OPS3[i].update(c, msg, n) == CRYPTO_OK &&
                  OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
                  memcmp(out, ref, dgs[i]) == 0,
                  T("rate boundary %s len%u equals whole", n3[i], (unsigned)n));
        }
        /* lifecycle */
        fill_pat(msg, 200u);
        CHECK(OPS3[i].init(c) == CRYPTO_OK &&
              OPS3[i].update(c, msg, 200u) == CRYPTO_OK &&
              OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              memcmp(out, os3[i], dgs[i]) == 0, T("first pass %s", n3[i]));
        CHECK(OPS3[i].update(c, msg, 4u) == CRYPTO_ERR_CONTEXT,
              T("update after finalize %s", n3[i]));
        memset(ref, 0x5a, sizeof ref);
        CHECK(OPS3[i].finalize(c, ref, dgs[i]) == CRYPTO_ERR_CONTEXT &&
              ref[0] == 0x5au, T("double finalize keeps buffer %s", n3[i]));
        CHECK(OPS3[i].reset(c) == CRYPTO_OK &&
              OPS3[i].update(c, msg, 128u) == CRYPTO_OK &&
              OPS3[i].update(c, msg + 128u, 72u) == CRYPTO_OK &&
              OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              memcmp(out, os3[i], dgs[i]) == 0, T("reset and reuse %s", n3[i]));
        CHECK(OPS3[i].reset(c) == CRYPTO_OK &&
              OPS3[i].update(c, msg, 3u) == CRYPTO_OK &&
              OPS3[i].reset(c) == CRYPTO_OK &&
              OPS3[i].update(c, msg, 200u) == CRYPTO_OK &&
              OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              memcmp(out, os3[i], dgs[i]) == 0,
              T("reset mid-session %s", n3[i]));
        OPS3[i].clear(c);
        CHECK(OPS3[i].update(c, msg, 4u) == CRYPTO_ERR_CONTEXT &&
              OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_ERR_CONTEXT &&
              OPS3[i].reset(c) == CRYPTO_ERR_CONTEXT,
              T("use after clear %s", n3[i]));
        CHECK(OPS3[i].init(c) == CRYPTO_OK &&
              OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              eqhex(out, dgs[i], fips3[i][0]), T("empty stream %s", n3[i]));
        /* sizes and instances */
        memset(out, 0xa5, sizeof out);
        CHECK(OPS3[i].finalize(c, out, dgs[i] - 1u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL && out[0] == 0xa5u,
              T("short finalize keeps buffer %s", n3[i]));
        CHECK(OPS3[i].init(c) == CRYPTO_OK &&
              OPS3[i].finalize(c, out, dgs[i] + 1u) == CRYPTO_ERR_INVALID_ARG,
              T("long finalize %s", n3[i]));
        if (i > 0u) {
            CHECK(OPS3[i - 1u].update(c, msg, 4u) == CRYPTO_ERR_CONTEXT &&
                  OPS3[i - 1u].finalize(c, out, dgs[i - 1u]) ==
                      CRYPTO_ERR_CONTEXT &&
                  OPS3[i - 1u].reset(c) == CRYPTO_ERR_CONTEXT,
                  T("wrong instance %s", n3[i]));
        }
        /* a NULL input with a non-zero length is never dereferenced */
        CHECK(OPS3[i].init(c) == CRYPTO_OK &&
              OPS3[i].update(c, NULL, 5u) == CRYPTO_ERR_INVALID_ARG &&
              OPS3[i].update(c, NULL, 0u) == CRYPTO_OK &&
              OPS3[i].finalize(c, out, dgs[i]) == CRYPTO_OK &&
              eqhex(out, dgs[i], fips3[i][0]), T("null input probes %s", n3[i]));
    }
}

/* ------------------------------------------------------------------ */
/* S6: HMAC                                                            */
/* ------------------------------------------------------------------ */

typedef int (*mac_gen_fn)(uint8_t *tag, size_t tag_len, const uint8_t *key,
                          size_t key_len, const uint8_t *nonce,
                          size_t nonce_len, const uint8_t *msg, size_t msg_len);
/* verify() takes the tag read-only; same shape, different constness */
typedef int (*mac_ver_fn)(const uint8_t *tag, size_t tag_len,
                          const uint8_t *key, size_t key_len,
                          const uint8_t *nonce, size_t nonce_len,
                          const uint8_t *msg, size_t msg_len);

static const mac_gen_fn g2[4] = { cf_hacl_hmac_sha224_generate,
                                 cf_hacl_hmac_sha256_generate,
                                 cf_hacl_hmac_sha384_generate,
                                 cf_hacl_hmac_sha512_generate };
static const mac_ver_fn v2[4] = { cf_hacl_hmac_sha224_verify,
                                 cf_hacl_hmac_sha256_verify,
                                 cf_hacl_hmac_sha384_verify,
                                 cf_hacl_hmac_sha512_verify };
static const mac_gen_fn g3[3] = { cf_hacl_hmac_sha3_256_generate,
                                 cf_hacl_hmac_sha3_384_generate,
                                 cf_hacl_hmac_sha3_512_generate };
static const mac_ver_fn v3[3] = { cf_hacl_hmac_sha3_256_verify,
                                 cf_hacl_hmac_sha3_384_verify,
                                 cf_hacl_hmac_sha3_512_verify };
static const char *const n3h[3] = { "hmac-sha3-256", "hmac-sha3-384",
                                    "hmac-sha3-512" };
/* SHA-2 block sizes (FIPS 180-4): used only to build an over-block key. */
static const size_t blk2[4] = { 64u, 64u, 128u, 128u };

static void s6_hmac(void)
{
    unsigned i, c;
    size_t kn, dn;

    SECTION("HMAC RFC 4231 cases");
    for (i = 0u; i < 4u; i++) {
        for (c = 0u; c < 7u; c++) {
            kn = unhex(hmkey[c], kb);
            dn = unhex(hmdata[c], msg);
            CHECK(kn != (size_t)-1 && dn != (size_t)-1,
                  T("rfc4231 literals case%u", c));
            memset(out, 0xa5, sizeof out);
            CHECK(g2[i](out, dgs[i], kb, kn, NULL, 0u, msg, dn) == CRYPTO_OK &&
                  eqhex(out, dgs[i], hmtag2[i][c]),
                  T("hmac %s case%u", n2[i], c));
            CHECK(v2[i](out, dgs[i], kb, kn, NULL, 0u, msg, dn) == CRYPTO_OK,
                  T("hmac verify %s case%u", n2[i], c));
            out[0] ^= 0x01u;
            CHECK(v2[i](out, dgs[i], kb, kn, NULL, 0u, msg, dn) ==
                      CRYPTO_ERR_VERIFY, T("hmac tamper %s case%u", n2[i], c));
            out[0] ^= 0x01u;
            /* case 5 is published truncated to 16 octets */
            if (c == 4u) {
                uint8_t tr[16];
                CHECK(unhex(trunc5[i], tr) == 16u &&
                      memcmp(out, tr, 16u) == 0,
                      T("hmac %s case5 published prefix", n2[i]));
            }
        }
    }
    for (i = 0u; i < 3u; i++) {
        for (c = 0u; c < 7u; c++) {
            kn = unhex(hmkey[c], kb);
            dn = unhex(hmdata[c], msg);
            memset(out, 0xa5, sizeof out);
            CHECK(g3[i](out, dgs[i + 1u], kb, kn, NULL, 0u, msg, dn) ==
                      CRYPTO_OK &&
                  eqhex(out, dgs[i + 1u], hmtag3[i][c]),
                  T("hmac %s case%u", n3h[i], c));
            CHECK(v3[i](out, dgs[i + 1u], kb, kn, NULL, 0u, msg, dn) ==
                      CRYPTO_OK, T("hmac verify %s case%u", n3h[i], c));
            out[dgs[i + 1u] - 1u] ^= 0x80u;
            CHECK(v3[i](out, dgs[i + 1u], kb, kn, NULL, 0u, msg, dn) ==
                      CRYPTO_ERR_VERIFY,
                  T("hmac tamper %s case%u", n3h[i], c));
        }
    }

    SECTION("HMAC long key");
    /* RFC 4231 case 6 already exceeds the block; add a 4x-block key so the
     * "hash the key first" path is taken with a multi-block input. */
    for (i = 0u; i < 4u; i++) {
        fill_pat(kb, blk2[i] * 4u);
        fill_pat(msg, 64u);
        /* RFC 2104 reduction: an over-block key must give the tag of the
         * pre-hashed key zero-padded to the block. Checked against that
         * independently computed tag, so the sentinel byte below only has to
         * prove the buffer was armed, not that the path is correct. */
        memset(pb, 0xa5, dgs[i]);
        CHECK(fn2[i](pb, dgs[i], kb, blk2[i] * 4u) == CRYPTO_OK,
              T("hmac 4x-block key hashed %s", n2[i]));
        memset(out, 0xa5, sizeof out);
        CHECK(g2[i](out, dgs[i], kb, blk2[i] * 4u, NULL, 0u, msg, 64u) ==
                  CRYPTO_OK, T("hmac 4x-block key %s", n2[i]));
        memset(ref, 0xa5, sizeof ref);
        CHECK(g2[i](ref, dgs[i], pb, dgs[i], NULL, 0u, msg, 64u) ==
                  CRYPTO_OK && memcmp(out, ref, dgs[i]) == 0,
              T("hmac 4x-block key reduces to H(K) %s", n2[i]));
        CHECK(v2[i](out, dgs[i], kb, blk2[i] * 4u, NULL, 0u, msg, 64u) ==
                  CRYPTO_OK, T("hmac 4x-block verify %s", n2[i]));
    }

    SECTION("HMAC arguments");
    fill_pat(msg, 64u);
    fill_pat(kb, 20u);
    for (i = 0u; i < 4u; i++) {
        memset(out, 0xa5, sizeof out);
        CHECK(g2[i](out, 0u, kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL && out[0] == 0xa5u,
              T("tag_len 0 %s", n2[i]));
        CHECK(g2[i](out, dgs[i] - 1u, kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL, T("tag short %s", n2[i]));
        CHECK(g2[i](out, dgs[i] + 1u, kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("tag long %s", n2[i]));
        CHECK(g2[i](NULL, dgs[i], kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("null tag %s", n2[i]));
        CHECK(g2[i](out, dgs[i], NULL, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("null key %s", n2[i]));
        CHECK(g2[i](out, dgs[i], kb, 0u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("empty key %s", n2[i]));
        CHECK(g2[i](out, dgs[i], kb, 20u, NULL, 0u, NULL, 5u) ==
                  CRYPTO_ERR_INVALID_ARG, T("null msg len>0 %s", n2[i]));
        CHECK(g2[i](out, dgs[i], kb, 20u, msg, 0u, NULL, 0u) ==
                  CRYPTO_ERR_INVALID_ARG, T("nonce pair set %s", n2[i]));
        CHECK(g2[i](out, dgs[i], kb, 20u, kb, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("nonce ptr set %s", n2[i]));
        /* empty message is the documented "" case, not an error */
        memset(out, 0xa5, sizeof out);
        CHECK(g2[i](out, dgs[i], kb, 20u, NULL, 0u, NULL, 0u) == CRYPTO_OK,
              T("empty msg %s", n2[i]));
        CHECK(g2[i](msg, dgs[i], kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("tag overlaps msg %s", n2[i]));
        CHECK(g2[i](kb, dgs[i], kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("tag overlaps key %s", n2[i]));
        /* verify() accepts the same shapes and refuses the same set */
        CHECK(v2[i](out, dgs[i] - 1u, kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL, T("verify short %s", n2[i]));
        CHECK(v2[i](out, dgs[i], kb, 0u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("verify empty key %s", n2[i]));
    }
    for (i = 0u; i < 3u; i++) {
        CHECK(g3[i](out, dgs[i + 1u], kb, 0u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_INVALID_ARG, T("empty key %s", n3h[i]));
        CHECK(g3[i](out, 0u, kb, 20u, NULL, 0u, msg, 64u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL, T("tag_len 0 %s", n3h[i]));
    }
    /* the SHA-3 HMAC tags are anchored only to the published rows above: a
     * self-comparison against another code path here would prove nothing. */
}

/* ------------------------------------------------------------------ */
/* S7: HKDF (RFC 5869)                                                 */
/* ------------------------------------------------------------------ */

typedef int (*kdf_derive_fn)(uint8_t *out, size_t out_len,
                             const uint8_t *secret, size_t secret_len,
                             const uint8_t *salt, size_t salt_len,
                             const uint8_t *info, size_t info_len);
typedef int (*kdf_extract_fn)(uint8_t *prk, size_t prk_len,
                              const uint8_t *secret, size_t secret_len,
                              const uint8_t *salt, size_t salt_len);
typedef int (*kdf_expand_fn)(uint8_t *out, size_t out_len, const uint8_t *prk,
                             size_t prk_len, const uint8_t *info,
                             size_t info_len);

static const kdf_derive_fn kderive[3] = { cf_hacl_hkdf_sha256_derive,
                                         cf_hacl_hkdf_sha384_derive,
                                         cf_hacl_hkdf_sha512_derive };
static const kdf_extract_fn kextract[3] = { cf_hacl_hkdf_sha256_extract,
                                           cf_hacl_hkdf_sha384_extract,
                                           cf_hacl_hkdf_sha512_extract };
static const kdf_expand_fn kexpand[3] = { cf_hacl_hkdf_sha256_expand,
                                         cf_hacl_hkdf_sha384_expand,
                                         cf_hacl_hkdf_sha512_expand };
static const size_t khashlen[3] = { 32u, 48u, 64u };

static int hk_idx(const char *alg)
{
    if (strcmp(alg, "sha256") == 0) return 0;
    if (strcmp(alg, "sha384") == 0) return 1;
    return 2;
}

static void s7_hkdf(void)
{
    unsigned r;
    size_t in, sn, il;
    int k;

    SECTION("HKDF published rows");
    for (r = 0u; r < HK_N; r++) {
        k = hk_idx(hk_alg[r]);
        if (hk_ikm[r] == NULL) {
            /* the long-IKM row: 2222 octets of 0x02, materialised here because
             * a literal of that length is beyond what a conforming compiler is
             * required to accept. */
            memset(msg, 0x02u, 2222u);
            in = 2222u;
        } else {
            in = unhex(hk_ikm[r], msg);
        }
        sn = unhex(hk_salt[r], kb);
        il = unhex(hk_info[r], db);
        CHECK(in != (size_t)-1 && sn != (size_t)-1 && il != (size_t)-1,
              T("hkdf row%u literals", r));
        memset(out, 0xa5, sizeof out);
        CHECK(kderive[k](out, hk_len[r], msg, in, kb, sn, db, il) == CRYPTO_OK &&
              eqhex(out, hk_len[r], hk_okm[r]), T("hkdf derive %s row%u",
                                                  hk_alg[r], r));
        memset(pb, 0xa5, sizeof pb);
        CHECK(kextract[k](pb, khashlen[k], msg, in, kb, sn) == CRYPTO_OK &&
              eqhex(pb, khashlen[k], hk_prk[r]),
              T("hkdf extract %s row%u", hk_alg[r], r));
        memset(out, 0xa5, sizeof out);
        CHECK(kexpand[k](out, hk_len[r], pb, khashlen[k], db, il) == CRYPTO_OK &&
              eqhex(out, hk_len[r], hk_okm[r]),
              T("hkdf expand %s row%u", hk_alg[r], r));
        /* extract-then-expand must equal the single derive call */
        memset(ref, 0x5a, sizeof ref);
        CHECK(kextract[k](pb, khashlen[k], msg, in, kb, sn) == CRYPTO_OK &&
              kexpand[k](ref, hk_len[r], pb, khashlen[k], db, il) == CRYPTO_OK &&
              memcmp(ref, out, hk_len[r]) == 0,
              T("hkdf split equals derive row%u", r));
    }

    SECTION("HKDF arguments");
    memset(bigout, 0xa5, sizeof bigout);
    k = 0;
    fill_pat(msg, 32u);
    fill_pat(kb, 16u);
    fill_pat(db, 16u);
    CHECK(kderive[k](out, 0u, msg, 32u, kb, 16u, db, 16u) ==
              CRYPTO_ERR_OUTPUT_TOO_SMALL, "hkdf out 0");
    /* the over-255x probes address a buffer far larger than any digest: the
     * wrapper must refuse them before writing, and bigout is sized so that a
     * mistake would be visible rather than silent. */
    CHECK(kderive[k](bigout, CF_HACL_KDF_MAX_OUTPUT(32u) + 1u, msg, 32u, kb,
                     16u, db, 16u) == CRYPTO_ERR_INVALID_ARG &&
              bigout[0] == 0xa5u,
          "hkdf out over 255x");
    CHECK(kderive[k](NULL, 32u, msg, 32u, kb, 16u, db, 16u) ==
              CRYPTO_ERR_INVALID_ARG, "hkdf null out");
    CHECK(kderive[k](out, 32u, NULL, 5u, kb, 16u, db, 16u) ==
              CRYPTO_ERR_INVALID_ARG, "hkdf null ikm len>0");
    CHECK(kderive[k](out, 32u, msg, 0u, kb, 16u, db, 16u) == CRYPTO_OK,
          "hkdf empty ikm allowed");
    CHECK(kderive[k](msg, 32u, msg, 32u, kb, 16u, db, 16u) ==
              CRYPTO_ERR_INVALID_ARG, "hkdf out overlaps ikm");
    CHECK(kderive[k](out, 32u, msg, 32u, kb, 16u, inb,
                     CF_HACL_KDF_INFO_LIMIT + 1u) == CRYPTO_ERR_INVALID_ARG,
          "hkdf info over limit");
    /* RFC 5869: an absent salt and an all-zero salt of block length give the
     * same PRK, because HMAC pads the key with zeros either way. */
    memset(pb, 0xa5, sizeof pb);
    CHECK(kextract[k](pb, 32u, msg, 32u, zerob, 64u) == CRYPTO_OK &&
          kextract[k](ref, 32u, msg, 32u, NULL, 0u) == CRYPTO_OK &&
          memcmp(pb, ref, 32u) == 0, "hkdf zero salt equals absent salt");
    CHECK(kexpand[k](out, 32u, pb, 31u, db, 16u) == CRYPTO_ERR_INVALID_ARG,
          "hkdf expand short prk");
    CHECK(kexpand[k](out, 32u, pb, 33u, db, 16u) == CRYPTO_ERR_INVALID_ARG,
          "hkdf expand long prk");
    CHECK(kextract[k](pb, 31u, msg, 32u, kb, 16u) ==
              CRYPTO_ERR_OUTPUT_TOO_SMALL, "hkdf extract short prk buffer");
    CHECK(kextract[k](pb, 33u, msg, 32u, kb, 16u) == CRYPTO_ERR_INVALID_ARG,
          "hkdf extract long prk buffer");
    /* the 48- and 64-byte instances with their own block/limit shapes */
    for (k = 1; k < 3; k++) {
        memset(out, 0xa5, sizeof out);
        CHECK(kderive[k](out, khashlen[k], msg, 32u, kb, 16u, db, 16u) ==
                  CRYPTO_OK, T("hkdf %d-byte derive", (int)khashlen[k]));
        CHECK(kderive[k](bigout, CF_HACL_KDF_MAX_OUTPUT(khashlen[k]) + 1u, msg,
                         32u, kb, 16u, db, 16u) == CRYPTO_ERR_INVALID_ARG &&
                  bigout[0] == 0xa5u,
              T("hkdf %d-byte over 255x", (int)khashlen[k]));
        CHECK(kexpand[k](out, 32u, pb, khashlen[k] - 1u, db, 16u) ==
                  CRYPTO_ERR_INVALID_ARG, T("hkdf %d-byte prk length",
                                            (int)khashlen[k]));
    }
}

/* ------------------------------------------------------------------ */
/* S8: the registry surface of the 22 HACL* entries                     */
/* ------------------------------------------------------------------ */

struct id_row { const char *name; crypto_algorithm_type type; };

static const struct id_row ids[] = {
    { "sha224", CRYPTO_ALG_HASH }, { "sha256", CRYPTO_ALG_HASH },
    { "sha384", CRYPTO_ALG_HASH }, { "sha512", CRYPTO_ALG_HASH },
    { "sha3-224", CRYPTO_ALG_HASH }, { "sha3-256", CRYPTO_ALG_HASH },
    { "sha3-384", CRYPTO_ALG_HASH }, { "sha3-512", CRYPTO_ALG_HASH },
    { "shake128", CRYPTO_ALG_XOF }, { "shake256", CRYPTO_ALG_XOF },
    { "hmac-sha256", CRYPTO_ALG_MAC }, { "hmac-sha384", CRYPTO_ALG_MAC },
    { "hmac-sha512", CRYPTO_ALG_MAC }, { "hmac-sha3-256", CRYPTO_ALG_MAC },
    { "hmac-sha3-384", CRYPTO_ALG_MAC }, { "hmac-sha3-512", CRYPTO_ALG_MAC },
    { "poly1305", CRYPTO_ALG_MAC },
    { "hkdf-sha256", CRYPTO_ALG_KDF }, { "hkdf-sha384", CRYPTO_ALG_KDF },
    { "hkdf-sha512", CRYPTO_ALG_KDF },
    { "chacha20", CRYPTO_ALG_CIPHER },
    { "chacha20-poly1305", CRYPTO_ALG_AEAD },
};
#define IDS_N (sizeof ids / sizeof ids[0])

static void s8_registry(void)
{
    size_t i, n = 0u, want = 0u;
    const crypto_algorithm *a;

    SECTION("registry descriptors");
    for (i = 0u; i < IDS_N; i++) {
        want += (size_t)(tf_alg_present(ids[i].name) != 0);
    }
    CHECK(crypto_get_algorithms(&n) != NULL, "get_algorithms");
    CHECK(n >= want, "registry holds every hacl id of this composition");
    for (i = 0u; i < IDS_N; i++) {
        a = crypto_get_alg(ids[i].name);
        CHECK((a != NULL) == (tf_alg_present(ids[i].name) != 0),
              T("lookup %s", ids[i].name));
        if (a == NULL) continue;
        CHECK(a->type == ids[i].type, T("type %s", ids[i].name));
        CHECK(a->name == ids[i].name || strcmp(a->name, ids[i].name) == 0,
              T("name %s", ids[i].name));
        switch (ids[i].type) {
        case CRYPTO_ALG_HASH:
            CHECK(a->hash.digest_size == a->hash.min_output_size &&
                  a->hash.digest_size == a->hash.max_output_size &&
                  a->hash.digest_size != 0u && a->hash.block_size != 0u &&
                  (a->hash.capabilities & CRYPTO_CAP_ONESHOT) != 0u &&
                  a->hash.hash != NULL, T("hash shape %s", ids[i].name));
            /* streaming is claimed, so the whole lifecycle must be present */
            if ((a->hash.capabilities & CRYPTO_CAP_STREAMING) != 0u)
                CHECK(a->hash.context_size != 0u &&
                      a->hash.context_alignment != 0u &&
                      a->hash.ctx_init != NULL &&
                      a->hash.ctx_update != NULL &&
                      a->hash.ctx_finalize != NULL,
                      T("hash ctx %s", ids[i].name));
            break;
        case CRYPTO_ALG_XOF:
            CHECK(a->xof.xof != NULL && a->xof.ctx_init != NULL &&
                  a->xof.absorb != NULL && a->xof.finalize != NULL &&
                  a->xof.squeeze != NULL &&
                  a->xof.context_size != 0u &&
                  (a->xof.capabilities & CRYPTO_CAP_VARIABLE) != 0u,
                  T("xof shape %s", ids[i].name));
            /* plain SHAKE has no customization entry point (D-6: cSHAKE) */
            CHECK(a->xof.ctx_init_params == NULL,
                  T("xof no params %s", ids[i].name));
            break;
        case CRYPTO_ALG_MAC:
            CHECK(a->mac.tag_size != 0u && a->mac.min_key_size >= 1u &&
                  a->mac.max_key_size >= a->mac.min_key_size &&
                  a->mac.nonce_size == 0u && a->mac.generate != NULL &&
                  a->mac.verify != NULL, T("mac shape %s", ids[i].name));
            if (strcmp(ids[i].name, "poly1305") == 0)
                CHECK(a->mac.key_size == 32u && a->mac.tag_size == 16u,
                      "poly1305 sizes");
            break;
        case CRYPTO_ALG_KDF:
            CHECK(a->kdf.derive != NULL && a->kdf.extract != NULL &&
                  a->kdf.expand != NULL && a->kdf.max_output_size != 0u &&
                  a->kdf.min_secret_size == 0u, T("kdf shape %s", ids[i].name));
            break;
        case CRYPTO_ALG_CIPHER:
            CHECK(a->cipher.key_size == 32u && a->cipher.nonce_size == 12u &&
                  a->cipher.block_size == 0u && a->cipher.xor != NULL &&
                  a->cipher.ctx_init != NULL && a->cipher.ctx_xor != NULL &&
                  a->cipher.block_encrypt == NULL,
                  T("cipher shape %s", ids[i].name));
            break;
        case CRYPTO_ALG_AEAD:
            CHECK(a->aead.key_size == 32u && a->aead.nonce_size == 12u &&
                  a->aead.tag_size == 16u &&
                  a->aead.encrypt_detached != NULL &&
                  a->aead.decrypt_detached != NULL &&
                  a->aead.encrypt_combined != NULL &&
                  a->aead.decrypt_combined != NULL &&
                  a->aead.nonce_policy == CRYPTO_NONCE_UNIQUE_REQUIRED,
                  T("aead shape %s", ids[i].name));
            break;
        default:
            CHECK(0, T("unexpected type %s", ids[i].name));
            break;
        }
    }
    /* the descriptor's function pointers are the wrapper entry points, so a
     * call through the registry and a call through cf_hacl.h cannot diverge.
     * The wrapper units are per component, not per family, so a family switched
     * off leaves the symbol linked and the registry entry absent: check the
     * identity only where the registry claims the algorithm, since s8 above is
     * what asserts the absence itself. */
#define OPS_ID(entry, expr, what)                                              \
    do {                                                                       \
        const crypto_algorithm *o_ = crypto_get_alg(entry);                     \
        CHECK(!tf_alg_present(entry) || (o_ != NULL && (expr)), what);          \
    } while (0)
    OPS_ID("sha256", o_->hash.hash == cf_hacl_sha256_hash, "sha256 ops identity");
    OPS_ID("sha3-256", o_->hash.ctx_init == cf_hacl_sha3_256_ctx_init &&
           o_->hash.ctx_finalize == cf_hacl_sha3_256_ctx_finalize,
           "sha3-256 ctx identity");
    OPS_ID("shake128", o_->xof.squeeze == cf_hacl_shake128_squeeze,
           "shake128 ops identity");
    OPS_ID("hmac-sha256", o_->mac.generate == cf_hacl_hmac_sha256_generate,
           "hmac-sha256 ops identity");
    OPS_ID("hkdf-sha384", o_->kdf.derive == cf_hacl_hkdf_sha384_derive,
           "hkdf-sha384 ops identity");
#undef OPS_ID
    /* a public-path digest of the empty message, through crypto_get_alg */
    a = crypto_get_alg("sha3-512");
    if (a != NULL) {
        memset(out, 0xa5, sizeof out);
        CHECK(a->hash.hash(out, 64u, (const uint8_t *)"", 0u) == CRYPTO_OK &&
              eqhex(out, 64u, fips3[3][0]), "registry sha3-512 of empty");
    }
    CHECK(crypto_get_alg("") == NULL, "empty name resolves to nothing");
    CHECK(crypto_get_alg(NULL) == NULL, "NULL name resolves to nothing");
    /* lookup is exact, never a prefix match */
    CHECK(crypto_get_alg("sha2") == NULL && crypto_get_alg("hmac-sha") == NULL &&
          crypto_get_alg("sha255") == NULL, "no prefix resolution");
}

int main(void)
{
    printf("hacl hash/mac/kdf foundation tests\n");
    s1_published();
    s2_args();
    s3_boundary();
    s4_stream();
    s5_sha3_stream();
    s6_hmac();
    s7_hkdf();
    s8_registry();
    printf("checks=%d fails=%d\n", checks, fails);
    if (fails == 0) {
        printf("TEST_HACL_HASH_OK\n");
        return 0;
    }
    printf("TEST_HACL_HASH_FAIL=%d\n", fails);
    return 1;
}
