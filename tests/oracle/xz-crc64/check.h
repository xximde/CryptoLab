/* SPDX-License-Identifier: 0BSD */
/*
 * check.h -- CryptoLab-authored test shim for the XZ CRC64 differential
 * oracle (owner decisions D-3, RD-8). THIS FILE IS NOT UPSTREAM.
 *
 * crc64_small.c is XZ 5.8.2's own source, byte-identical, and it is built here
 * as an isolated module: the only thing it needs from liblzma is this header.
 * Importing upstream's check.h would drag in common.h, mythread.h, portability
 * macros and the whole SHA-256 state declaration, which is exactly the XZ
 * infrastructure RD-8 excludes. So this shim provides the four names the file
 * actually uses and nothing else:
 *
 *   stdint/stddef/stdbool  what common.h would have pulled in;
 *   LZMA_API(x)            upstream expands this to a visibility/export
 *                          attribute. The oracle is linked into one test
 *                          executable, so a plain declaration is equivalent
 *                          and keeps the build free of liblzma's export
 *                          machinery;
 *   mythread_once(f)       upstream's lazy one-shot guard for the runtime
 *                          table. It is replaced by an unconditional call to
 *                          f: crc64_init() is idempotent and writes the same
 *                          256 values every time, so the oracle needs no
 *                          static "already done" flag, no thread primitives
 *                          and no load-time constructor (whose firing on
 *                          Windows COFF would otherwise be a toolchain
 *                          question). The oracle runs single-threaded, and
 *                          recomputing 256 table entries per call costs nothing
 *                          next to the CRC itself.
 *
 * HAVE_FUNC_ATTRIBUTE_CONSTRUCTOR stays undefined, which is what selects the
 * mythread_once() path inside the unmodified upstream file.
 */
#ifndef CFLAB_ORACLE_XZ_CHECK_H
#define CFLAB_ORACLE_XZ_CHECK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LZMA_API(type) type

#define mythread_once(func) (func())

#endif /* CFLAB_ORACLE_XZ_CHECK_H */
