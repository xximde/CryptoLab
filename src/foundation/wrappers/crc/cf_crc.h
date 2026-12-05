/*
 * cf_crc.h -- CryptoLab Foundation wrapper for the CRC checksum family
 * (Group H, owner decisions RD-7, RD-8, D-0, D-8). Own code: this is not a
 * wrapper of imported sources. It is a CryptoLab-written C17 module whose
 * lookup tables carry upstream-approved values, so the shipped object contains
 * no libcrc and no XZ code at all.
 *
 * Surface (registry IDs crc32, crc32c, crc64-xz): one-shot checksumming plus a
 * streaming lifecycle over caller-owned memory. Output is written
 * little-endian over output_size bytes (4, 4, 8) and the state is the bare
 * register value, so arbitrary update splits equal a single one-shot call.
 *
 * Table provenance, fixed by the owner:
 *   crc32    -- the 256 values libcrc's own precalc program produces at
 *               lammertb/libcrc@7719e2112a9a (MIT). That program is kept under
 *               src/foundation/upstream/libcrc/ as a development-time tool
 *               only; it is not part of any build target.
 *   crc32c   -- the 256 values of this repository's deterministic generator
 *               tests/foundation/data/crc/gen_crc_tables.py. libcrc has no
 *               CRC-32C; the parameters in the table headers are the record.
 *   crc64-xz -- the 1024 values of XZ's crc64_table_le.h at
 *               tukaani-project/xz@4ff438ec456a (0BSD), kept byte-identically
 *               in tests/oracle/xz-crc64/ as provenance and as the reference
 *               for the differential test. Only the symbol name and the
 *               formatting of the table CryptoLab uses are ours. The loop is
 *               slice-by-4, which is the layout that table is written in.
 * The CTest gate check_crc_tables runs the generator in check mode, which
 * re-derives every value and compares the header byte for byte;
 * tests/foundation/test_crc.c re-derives the same words in C and hashes them
 * against the digest recorded in each header.
 *
 * SECURITY POSITION: CRCs are error-detection codes, not MACs and not
 * integrity protection against an adversary. They are unkeyed and their
 * inputs are public by contract, which places them outside the constant-time
 * rules (class N, see README.md). The table lookups are indexed by public
 * message bytes; the table itself is public.
 *
 * Contexts are opaque byte buffers of CF_*_CTX_SIZE bytes with alignment
 * CF_*_CTX_ALIGN. Use-before-init and double-finalize return
 * CRYPTO_ERR_CONTEXT, detected through an in-band magic and a finalized flag.
 * There is no initialization function and nothing to deinitialize: the tables
 * are compile-time constants.
 *
 * All functions return crypto_status values; see include/crypto.h.
 */
#ifndef CF_CRC_H
#define CF_CRC_H

#include <stddef.h>
#include <stdint.h>

#define CF_CRC32_OUT_SIZE 4u
#define CF_CRC32C_OUT_SIZE 4u
#define CF_CRC64_XZ_OUT_SIZE 8u

#define CF_CRC32_CTX_SIZE 16u
#define CF_CRC32_CTX_ALIGN 4u
#define CF_CRC32C_CTX_SIZE 16u
#define CF_CRC32C_CTX_ALIGN 4u
#define CF_CRC64_XZ_CTX_SIZE 16u
#define CF_CRC64_XZ_CTX_ALIGN 8u

int cf_crc32_checksum(uint8_t *out, size_t out_len, const uint8_t *in,
                      size_t in_len);
int cf_crc32_ctx_init(void *ctx);
int cf_crc32_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_crc32_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_crc32_ctx_clear(void *ctx);

int cf_crc32c_checksum(uint8_t *out, size_t out_len, const uint8_t *in,
                       size_t in_len);
int cf_crc32c_ctx_init(void *ctx);
int cf_crc32c_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_crc32c_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_crc32c_ctx_clear(void *ctx);

int cf_crc64_xz_checksum(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len);
int cf_crc64_xz_ctx_init(void *ctx);
int cf_crc64_xz_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_crc64_xz_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_crc64_xz_ctx_clear(void *ctx);

#endif /* CF_CRC_H */
