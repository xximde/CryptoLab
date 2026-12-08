# IA-002 replay of the auditor's own probes

sources (verbatim copies, originals untouched):
  audits\independent-2026-12-06\reproductions/main_contract_cases.c
  audits\independent-2026-12-06\reproductions/main_registry_probe.c
HEAD baseline: registry object compiled from `git show HEAD:src/crypto.c`
  and swapped into a copy of the fixed archive (ar d crypto.c.obj).
FIXED: build-matrix-win/gcc-release as shipped after the metadata fix.

## main_contract_cases.c against the head registry (rc=0)
```
AEAD aegis-256 baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AEAD aes-128-gcm baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AEAD chacha20-poly1305 baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AEAD xchacha20-poly1305 baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AES aes-128 separate=0 out_equals_key=-1 same_ciphertext=0
AES aes-192 separate=0 out_equals_key=-1 same_ciphertext=0
AES aes-256 separate=0 out_equals_key=-1 same_ciphertext=0
HASH blake2b cap_variable=0 one16=0 init=0 update=0 stream16=-1
HASH blake2s cap_variable=0 one16=0 init=0 update=0 stream16=-1
BLAKE3 init=0 squeezed=1114112 next_squeeze=0
```

## main_contract_cases.c against the fixed registry (rc=0)
```
AEAD aegis-256 baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AEAD aes-128-gcm baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AEAD chacha20-poly1305 baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AEAD xchacha20-poly1305 baseline=0 tag_equals_ct_rc=-1 ciphertext_unchanged=0 decrypt=999
AES aes-128 separate=0 out_equals_key=-1 same_ciphertext=0
AES aes-192 separate=0 out_equals_key=-1 same_ciphertext=0
AES aes-256 separate=0 out_equals_key=-1 same_ciphertext=0
HASH blake2b cap_variable=1 one16=0 init=0 update=0 stream16=-1
HASH blake2s cap_variable=1 one16=0 init=0 update=0 stream16=-1
BLAKE3 init=0 squeezed=1114112 next_squeeze=0
```

## main_registry_probe.c against the head registry (rc=0)
```
ABI sizeof (line 1) — see full file
```
```

blake2b  capabilities=capabilities=7
blake2s  capabilities=capabilities=7
blake2b-keyed  capabilities=capabilities=7
blake2s-keyed  capabilities=capabilities=7
blake3-keyed  capabilities=capabilities=7
kmac128  capabilities=capabilities=515
kmac256  capabilities=capabilities=515
```

## main_registry_probe.c against the fixed registry (rc=0)
```
ABI sizeof (line 1) — see full file
```
```

blake2b  capabilities=capabilities=263
blake2s  capabilities=capabilities=263
blake2b-keyed  capabilities=capabilities=259
blake2s-keyed  capabilities=capabilities=259
blake3-keyed  capabilities=capabilities=3
kmac128  capabilities=capabilities=771
kmac256  capabilities=capabilities=771
```
