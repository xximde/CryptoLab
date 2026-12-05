/*
 * cf_siphash_namespace.h -- symbol namespacing for the imported SipHash
 * reference file (D-7 mechanism (b): compile definitions supplied by this
 * project). Only the one function this import provides is renamed; the
 * upstream halfsiphash / 128-bit entry points are not imported.
 */
#ifndef CF_SIPHASH_NAMESPACE_H
#define CF_SIPHASH_NAMESPACE_H

#define siphash cf_siphash_reference

#endif /* CF_SIPHASH_NAMESPACE_H */
