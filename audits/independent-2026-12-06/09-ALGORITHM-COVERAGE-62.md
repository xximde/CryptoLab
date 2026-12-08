# Матрица покрытия 62 registry ID

2026-12-06; HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Порядок совпадает с runtime inventory 01. Это матрица **свидетельств**, не таблица 62 security PASS.

## Обозначения и проверяемая область

- **E** — лично исполнены ограниченные проверки; VERIFIED только факт результата на перечисленных входах. Не exhaustive.
- **R** — прочитан соответствующий существующий тест/исходный путь, новое исполнение именно этого свойства не заявляется; PARTIAL.
- **U** — новое свидетельство не установлено / UNEXAMINED. Не означает, что в проекте теста нет.
- **—** — операция не предоставляется или свойство неприменимо к данной поверхности.
- **Fnn** — подтверждённая находка IA-0nn; статус свойства не PASS.
- **P** в CT — source review / локальный codegen, только PARTIAL, без новой timing/taint кампании; **T** — прежнее условное PQ evidence, не новая аттестация; **A** — Argon2id data-dependent addressing по конструкции; **N** — public-data fast/checksum, не обещание CT.
- KAT: **Rп** — опубликованные/стандартные векторы рассмотрены в тесте; **Rу** — upstream/common-lineage fixtures; **Rг** — generated reference vectors, НЕ официальный KAT; **U** — независимая официальность не установлена. Это ни в одном случае не новый запуск полного KAT suite.
- Oracle: **Eр** — внешняя реализация/референс, **Eл** — внешний пакет общей lineage (Argon2), **Rл** — существующий oracle общей lineage, **Rи** — source-reviewed иной код. Eр для CRC — собственная bitwise recurrence; не внешний сертифицирующий сервис.
- Differential — отдельное сравнение реализаций/исторического baseline; streaming/self-roundtrip отражены отдельно и не считаются независимым differential.
- «Ноль» — нулевой input/password/IKM в релевантной операции, НЕ все нулевые параметры/размер output.
- «Invalid», «Negative» и «Failure» различаются: неверные параметры; tamper/wrong key/message; наблюдаемое поведение после отказа. E не означает все возможные ошибки.
- «Memory E» — путь исполнялся в bounded ASan/trap-UBSan probe, не memory safety proof и не LSan.

Источники E: main_boundary_probe.c (37 длин 0..8193), main_kdf_block_probe.c, main_reference_check.py, main_extended_reference.py; отдельные main_contract_cases/main_failure_alias/main_oom_probe/main_slh_mode_probe/main_turbo_domain_probe. 1 483 reference comparisons относятся к 45 уникальным ID (main-vector-checks-results.json). Runtime registry dump всех 62 не считается криптографическим исполнением всех 62.

## Пооперационная матрица

| ID | KAT | Oracle | Differential | Границы | Ноль | Invalid | Overlap | Streaming | Negative | Failure | Memory | CT |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| kem_ml1024 | Rп | U | R | R | — | R | R | — | R | R | U | T |
| sign_ml87 | Rп | U | R | R | R | R | R | — | R | R | U | T |
| kem_sntrup1277 | U | U | R | R | — | R | R | — | R | R | U | T |
| slh-dsa-sha2-256f | Rп/internal | U | E/domain | R | R | R | R | — | E/F14 | R | U | T/pending |
| system-rng | — | — | — | R | R | R | — | — | — | R | U | R/OS |
| blake2b | Rу | Eр | U | E | E | E | R | E/F02 | — | E/context | E | P |
| blake2s | Rу | Eр | U | E | E | E | R | E/F02 | — | E/context | E | P |
| blake3 | Rу | U | U | E | E | E | R | E | — | E/context | E | P |
| blake2b-keyed | Rу | Eр | U | E | E | R | R | E/F02 | E | E/verify | E | P |
| blake2s-keyed | Rу | Eр | U | E | E | R | R | E/F02 | E | E/verify | E | P |
| blake3-keyed | Rу | U | U | E | E | R | R | E/F02 | E | E/verify | E | P |
| siphash-2-4 | Rу | U | U | E | E | R | R | — | E | E/verify | E | P |
| blake3-derive-key | Rу | U | U | R | R | R | R | — | R | R | U | P |
| ascon-aead128 | Rу | U | U | E | E | R | E/exact | — | E | E/scrub | E | P |
| aegis-256 | Rп | Rл | R | E | E | R | E/F01 | — | E | E/scrub | E | P |
| argon2id | Rп | Eл | U | E | E/password | E | R | — | E | E/F03/OOM | E | A |
| aes-128 | Rп | Eр | U | E/block | — | R | E | — | — | E/overlap | E | P |
| aes-192 | Rп | Eр | U | E/block | — | R | E | — | — | E/overlap | E | P |
| aes-256 | Rп | Eр | U | E/block | — | R | E | — | — | E/overlap | E | P |
| aes-128-gcm | Rп | Eр | U | E | E | R | E/exact | — | E | E/scrub | E | P |
| aes-192-gcm | Rп | Eр | U | E | E | R | E/exact | — | E | E/scrub | E | P |
| aes-256-gcm | Rп | Eр | U | E | E | R | E/exact | — | E | E/scrub | E | P |
| cshake128 | Rп | Eр | U | E | E | E/context | R | E | — | E/context | E | P |
| cshake256 | Rп | Eр | U | E | E | E/context | R | E | — | E/context | E | P |
| turboshake128 | Rп | Eр | U | E | E | E/F16 | R | E | — | E/context | E | P |
| turboshake256 | Rп | Eр | U | E | E | E/F16 | R | E | — | E/context | E | P |
| kt128 | Rп | Eр | U | E | E | E/context | R | E | — | E/context | E | P |
| kt256 | Rп | U | U | E | E | E/context | R | E | — | E/context | E | P |
| kmac128 | Rп | Eр | U | E | E | R | R | E | E | E/verify | E | P |
| kmac256 | Rп | Eр | U | E | E | R | R | E | E | E/verify | E | P |
| sha224 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| sha256 | Rп | Eр | U | E | E | E/F03 | R | E/F03 | — | E/F03 | E | P |
| sha384 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| sha512 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| sha3-224 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| sha3-256 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| sha3-384 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| sha3-512 | Rп | Eр | U | E | E | E/context | R | E/F03-source | — | E/context | E | P |
| shake128 | Rп | Eр | U | E | E | E/context | R | E | — | E/context | E | P |
| shake256 | Rп | Eр | U | E | E | E/context | R | E | — | E/context | E | P |
| hmac-sha256 | Rп | Eр | U | E | E | R | R | — | E | E/verify | E | P |
| hmac-sha384 | Rп | Eр | U | E | E | R | R | — | E | E/verify | E | P |
| hmac-sha512 | Rп | Eр | U | E | E | R | R | — | E | E/verify | E | P |
| hmac-sha3-256 | Rг | Eр | U | E | E | R | R | — | E | E/verify | E | P |
| hmac-sha3-384 | Rг | Eр | U | E | E | R | R | — | E | E/verify | E | P |
| hmac-sha3-512 | Rг | Eр | U | E | E | R | R | — | E | E/verify | E | P |
| poly1305 | Rп | Eр | R/Monocypher | E | E | R | R | — | E | E/verify | E | P |
| hkdf-sha256 | Rп | Eр | U | E/255blocks | E/IKM | E | R | — | R | E/reject | E | P |
| hkdf-sha384 | Rг | Eр | U | E/255blocks | E/IKM | E | R | — | R | E/reject | E | P |
| hkdf-sha512 | Rг | Eр | U | E/255blocks | E/IKM | E | R | — | R | E/reject | E | P |
| chacha20 | Rп | Eр | R/Monocypher | E | E | R | R | E | — | R | E | P |
| chacha20-poly1305 | Rп | Eр | R/Monocypher | E | E | E/F03 | E/F04 | — | E | E/F03/scrub | E | P |
| xchacha20 | Rп/draft | Eр | R/oracle | E | E | R | R | — | — | R | E | P |
| xchacha20-poly1305 | Rп/draft | Eр | R/oracle | E | E | R | E/exact | — | E | E/scrub | E | P |
| xxh32 | Rу | U | U | E | E | R | R | E | — | R | E | N |
| xxh64 | Rу | U | U | E | E | R | R | E | — | R | E | N |
| xxh3-64 | Rу | U | U | E | E | R | R | E | — | R | E | N |
| xxh3-128 | Rу | U | U | E | E | R | R | E | — | R | E | N |
| rapidhash | Rу/translation | U | U | E | E | R | R | — | — | R | E | N |
| crc32 | Rп/catalogue | Eр | U | E | E | R | R | E | — | R | E | N |
| crc32c | Rп/catalogue | Eр | U | E | E | R | R | E | — | R | E | N |
| crc64-xz | Rп/catalogue | Eр | R/XZ | E | E | R | R | E | — | R | E | N |

## Что таблица намеренно не скрывает

1. Для 17 ID нет нового внешнего reference comparison из серии 1 483. Это не тождественно отсутствию тестов или доказанному дефекту; среди них PQ, BLAKE3, AEGIS, Ascon, SipHash, KT256, fast hashes, RNG.
2. Official KAT provenance не равна publisher authentication: опубликованные anchors рассмотрены, все оригинальные публикации заново не аутентифицированы. XChaCha — expired draft; SLH — internal interface. Статус Rп не повышает эти ограничения.
3. Ни один CT столбец не равен VERIFIED для всего алгоритма. Source review wrappers не охватывает все inlined upstream paths. Для AES/GHASH/HChaCha есть конкретные machine-code наблюдения; для остальных масштаб уже, см. 05.
4. Authentication negative controls не применяются к неаутентифицирующему AES block/stream/hash. Их отсутствие не записано как отсутствующий криптографический механизм.
5. Exact in-place E не покрывает все partial/read-only aliases. Context-invalid E для hash/XOF — конкретно update/absorb после finalize/squeeze; это не все NULL/length ошибки.
6. ASan не запускает ветви PQ и BLAKE3 derive только потому, что probe перечисляет весь registry. Для них Memory U оставлено намеренно.
7. Новое систематическое измерение concurrency, guard pages, 32-bit bounds, Linux runtime, exhaustive allocator/RNG failures и timing/taint отсутствует. Планирование не считается исполнением.

Итог: покрытие **PARTIAL**, 62 строки инвентаризированы; алгоритмы не переименованы в VERIFIED. Существующая зелёная матрица не использована как самостоятельное доказательство.
