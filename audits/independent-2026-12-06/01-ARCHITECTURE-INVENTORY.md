# Независимая карта архитектуры и инвентарь

Дата: 2026-12-06; HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Фаза A; итоговую консолидацию локального scope и ограничения фаз A–H см. в 00 и 14.

## 1. Архитектура и границы доверия

- Публичный контракт: единственный `include/crypto.h:43–589`; descriptors неизменяемы, ops находятся в tagged union. Lookup по строке `src/crypto.c:1223–1237`, без регистрации в runtime и обязательного init.
- Четыре PQ adapter → четыре закреплённых kernel subtree. ML-KEM-1024 и sntrup1277 — KEM; ML-DSA-87 и SLH-DSA-SHA2-256f — подписи. HQC в production-реестре отсутствует. Отсутствие HQC не подменяется классификацией ML-DSA как KEM.
- Foundation включается `CRYPTO_FOUNDATION=ON` (`CMakeLists.txt:27,52–60`); default OFF. Поэтому 62 — состав ON-сборки, а не любой сборки по умолчанию. OFF по исходнику имеет четыре PQ entry, не три (устаревший README:213–215).
- Foundation wrappers/common — собственная валидация, контексты и scrub; `upstream` — импортированные реализации с манифестами. libcrc — инструмент генерации таблицы, не production kernel; XZ/Monocypher и libsodium-AEGIS oracle — отдельные тестовые импорты.
- `src/random.c` — общая OS randomness boundary. Ключи/nonce/messages и memory spans приходят извне; дескриптор не подтверждает фактическую ёмкость указателя.
- Объектные библиотеки объединяются в static/shared (`CMakeLists.txt:623–714`). Два DLL-экспорта не означают двух глобальных символов static archive.
- D-0: собственные компоненты и harness не аллоцируют; imported upstream может. D-8 в актуальной редакции допускает upstream extensions, baseline autovectorization и pinned scalar sntrup ASM, но не hardware computation backends/CPU dispatch. RD-10 допускает только SHA2 SLH, статус не повышен до VERIFIED.

## 2. Пересчёт, а не принятие ожидаемой таблицы

Извлечено regex-списком и независимо через свежую production-библиотеку: **62 уникальных ID**. Одинаковый результат GCC/Clang consumers × static/shared. Полные поля и нулевые указатели сохранены в `reproductions/main-registry-gcc-static.tsv`; источник — `main-source-registry.json`.

| Тип C API | Количество |
|---|---:|
| CRYPTO_ALG_KEM | 2 |
| CRYPTO_ALG_SIGN | 2 |
| CRYPTO_ALG_RNG | 1 |
| CRYPTO_ALG_HASH | 10 |
| CRYPTO_ALG_XOF | 9 |
| CRYPTO_ALG_MAC | 13 |
| CRYPTO_ALG_KDF | 4 |
| CRYPTO_ALG_AEAD | 7 |
| CRYPTO_ALG_PBKDF | 1 |
| CRYPTO_ALG_CIPHER | 5 |
| CRYPTO_ALG_FAST_HASH | 5 |
| CRYPTO_ALG_CHECKSUM | 3 |

Отличия от таблицы задания: BLAKE3 принадлежит XOF (hash 10 / XOF 9, не 11/8); KDF 4 + PBKDF 1; cipher 5 означает AES×3 + ChaCha20 + XChaCha20, а не пять потоковых шифров; KEM 2 / SIGN 2, не 3/1. Итог 62 при этом совпадает.

## 3. Источники и заявленные pins

Пины ниже лично извлечены из файлов, но пока не означают независимо подтверждённую provenance; результаты сравнения оригиналов должны быть в отчёте 04. Для ранних трёх PQ точный Git pin в shipped manifest отсутствует (`THIRD_PARTY_NOTICES.md:32–36`); выдумывать его по названию/внешнему HEAD нельзя.

| Компонент | Версия | Полный revision / архив |
|---|---|---|
| aegis | release version не записана | `1ac46c4868b749d67221ef8bc76977705a333389` |
| argon2 | release version не записана | `f57e61e19229e23c4445b85494dbf7c07de721cb` |
| ascon | release version не записана | `446347f21b209f3921c65ece70027c366cbe1693` |
| bearssl | 0.6 | `archive SHA-256 6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14` |
| blake2 | release version не записана | `ed1974ea83433eba7b2d95c5dcd9ac33cb847913` |
| blake3 | 1.8.9 | `3d2992d47ca48a023da9f20dd458d1dadc3ab895` |
| hacl | release version не записана | `f557259007db9933442dde10aa995c1b00bd3446` |
| libcrc | v2.0-34-g7719e21 (34 commits after the only tag in the repository, v2.0 of 2016-11-27; the pinned commit is dated 2021-04-21 and carries no release tag of its own) | `7719e2112a9a960b1bba130d02bebdf58e8701f1` |
| libsodium | release version не записана | `77e1ce5d6dee871c49ef211222ba18ef0c486bda` |
| rapidhash | v3 | `bc4b4baa48a15ff52ff4725e1ccdcda62815221c` |
| siphash | release version не записана | `32d067603b93b47828700880649198e0bfbbcffa` |
| xkcp | release version не записана | `d789b57c26dd7d5f628f7527c2bd006bc33b6a93` |
| xxhash | 0.8.4 | `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0` |
| SLH | slhdsa-c | `dbfe42e6b0268ba31d568166550ee5bffa3be67d` |
| ML-KEM / ML-DSA | mlkem-native / mldsa-native; версия в shipped provenance не закреплена | file-hash/baseline binding, не эквивалент upstream revision |
| sntrup1277 | libntruprime 20260717 согласно notices | точный upstream Git pin не представлен |

## 4. Все 62 дескриптора

Все перечисленные записи фактически **INTEGRATED**; VERIFIED данным аудитом ни одной не присваивается. Для Foundation CT-кампания не выполнена; fast-hash/checksum не требуют CT по текущему контракту. Для PQ прошлые условные/ограниченные решения не заменяют интеграционный аудит. Пооперационное тестовое покрытие: итоговая матрица 09; параметры CT/threat model и границы локального review: отчёт 05.

Размеры — байты; context = size/alignment; 0 означает отсутствие caller context. k/n/t = key/nonce/tag, pk/sk/ct/ss/sig = PQ размеры. Хэши не имеют размера ключа. Output limits — не оценка криптографической стойкости. Полный набор min/max/flags во вложенном TSV.

| Registry ID / строка src/crypto.c | Тип | Реализация | Размеры и ограничения descriptor | Context | Публичные операции |
|---|---|---|---|---|---|
| `kem_ml1024` :57 | KEM | PQ | pk=1568, sk=3168, ciphertext_size=1568, shared_secret_size=32 | 0/0 | keygen, encaps, decaps |
| `sign_ml87` :70 | SIGN | PQ | pk=2592, sk=4896, signature_size=4627 | 0/0 | keygen, sign, verify |
| `kem_sntrup1277` :82 | KEM | PQ | pk=2067, sk=3059, ciphertext_size=1847, shared_secret_size=32 | 0/0 | keygen, encaps, decaps |
| `slh-dsa-sha2-256f` :98 | SIGN | PQ | pk=64, sk=128, signature_size=49856 | 0/0 | keygen, sign, verify |
| `system-rng` :115 | RNG | OS RNG | max_request_size=4294967295 | 0/0 | random |
| `blake2b` :124 | HASH | blake2 | digest_size=64, min_output_size=1, max_output_size=64 | 288/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `blake2s` :144 | HASH | blake2 | digest_size=32, min_output_size=1, max_output_size=32 | 160/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `blake3` :164 | XOF | blake3 |  | 2048/8 | xof, ctx_init, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `blake2b-keyed` :181 | MAC | blake2 | key_size=64, nonce_size=0, tag_size=64 | 288/8 | generate, verify, ctx_init, ctx_update, ctx_generate, ctx_verify, ctx_clear |
| `blake2s-keyed` :205 | MAC | blake2 | key_size=32, nonce_size=0, tag_size=32 | 160/8 | generate, verify, ctx_init, ctx_update, ctx_generate, ctx_verify, ctx_clear |
| `blake3-keyed` :229 | MAC | blake3 | key_size=32, nonce_size=0, tag_size=32 | 2048/8 | generate, verify, ctx_init, ctx_update, ctx_generate, ctx_verify, ctx_clear |
| `siphash-2-4` :253 | MAC | siphash | key_size=16, nonce_size=0, tag_size=8 | 0/0 | generate, verify |
| `blake3-derive-key` :269 | KDF | blake3 | max_output_size=1048576 | 0/0 | derive |
| `ascon-aead128` :280 | AEAD | ascon | key_size=16, nonce_size=16, tag_size=16, max_plaintext_size=18446744073709551615, max_ad_size=18446744073709551615 | 0/0 | encrypt_combined, decrypt_combined |
| `aegis-256` :297 | AEAD | aegis | key_size=32, nonce_size=32, tag_size=32, max_plaintext_size=18446744073709551615, max_ad_size=18446744073709551615 | 0/0 | encrypt_detached, decrypt_detached, encrypt_combined, decrypt_combined |
| `argon2id` :316 | PBKDF | argon2 | min_output_size=4, max_output_size=1024, max_memory_kib=4194304, max_iterations=64, max_lanes=8, phc_string_capacity=512 | 0/0 | derive, encode, verify_string |
| `aes-128` :340 | CIPHER | bearssl | key_size=16, nonce_size=0, max_data_size=0 | 0/1 | block_encrypt, block_decrypt |
| `aes-192` :355 | CIPHER | bearssl | key_size=24, nonce_size=0, max_data_size=0 | 0/1 | block_encrypt, block_decrypt |
| `aes-256` :370 | CIPHER | bearssl | key_size=32, nonce_size=0, max_data_size=0 | 0/1 | block_encrypt, block_decrypt |
| `aes-128-gcm` :385 | AEAD | bearssl | key_size=16, nonce_size=12, tag_size=16, max_plaintext_size=68719476704, max_ad_size=2305843009213693951 | 0/0 | encrypt_detached, decrypt_detached, encrypt_combined, decrypt_combined |
| `aes-192-gcm` :405 | AEAD | bearssl | key_size=24, nonce_size=12, tag_size=16, max_plaintext_size=68719476704, max_ad_size=2305843009213693951 | 0/0 | encrypt_detached, decrypt_detached, encrypt_combined, decrypt_combined |
| `aes-256-gcm` :425 | AEAD | bearssl | key_size=32, nonce_size=12, tag_size=16, max_plaintext_size=68719476704, max_ad_size=2305843009213693951 | 0/0 | encrypt_detached, decrypt_detached, encrypt_combined, decrypt_combined |
| `cshake128` :452 | XOF | xkcp |  | 448/8 | xof, ctx_init, ctx_init_params, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `cshake256` :471 | XOF | xkcp |  | 448/8 | xof, ctx_init, ctx_init_params, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `turboshake128` :490 | XOF | xkcp |  | 256/8 | xof, ctx_init, ctx_init_params, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `turboshake256` :509 | XOF | xkcp |  | 256/8 | xof, ctx_init, ctx_init_params, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `kt128` :528 | XOF | xkcp |  | 768/8 | xof, ctx_init, ctx_init_params, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `kt256` :547 | XOF | xkcp |  | 768/8 | xof, ctx_init, ctx_init_params, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `kmac128` :566 | MAC | xkcp | key_size=32, nonce_size=0, tag_size=64 | 288/8 | generate, verify, generate_ext, verify_ext, ctx_init, ctx_update, ctx_generate, ctx_verify, ctx_clear |
| `kmac256` :592 | MAC | xkcp | key_size=32, nonce_size=0, tag_size=64 | 288/8 | generate, verify, generate_ext, verify_ext, ctx_init, ctx_update, ctx_generate, ctx_verify, ctx_clear |
| `sha224` :625 | HASH | hacl | digest_size=28, min_output_size=28, max_output_size=28 | 216/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha256` :645 | HASH | hacl | digest_size=32, min_output_size=32, max_output_size=32 | 216/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha384` :665 | HASH | hacl | digest_size=48, min_output_size=48, max_output_size=48 | 216/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha512` :685 | HASH | hacl | digest_size=64, min_output_size=64, max_output_size=64 | 216/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha3-224` :705 | HASH | hacl | digest_size=28, min_output_size=28, max_output_size=28 | 392/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha3-256` :725 | HASH | hacl | digest_size=32, min_output_size=32, max_output_size=32 | 392/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha3-384` :745 | HASH | hacl | digest_size=48, min_output_size=48, max_output_size=48 | 392/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `sha3-512` :765 | HASH | hacl | digest_size=64, min_output_size=64, max_output_size=64 | 392/8 | hash, ctx_init, ctx_update, ctx_finalize, ctx_reset, ctx_clear |
| `shake128` :789 | XOF | hacl |  | 392/8 | xof, ctx_init, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `shake256` :806 | XOF | hacl |  | 392/8 | xof, ctx_init, absorb, finalize, squeeze, ctx_reset, ctx_clear |
| `hmac-sha256` :829 | MAC | hacl | key_size=32, nonce_size=0, tag_size=32 | 0/0 | generate, verify |
| `hmac-sha384` :845 | MAC | hacl | key_size=48, nonce_size=0, tag_size=48 | 0/0 | generate, verify |
| `hmac-sha512` :861 | MAC | hacl | key_size=64, nonce_size=0, tag_size=64 | 0/0 | generate, verify |
| `hmac-sha3-256` :877 | MAC | hacl | key_size=32, nonce_size=0, tag_size=32 | 0/0 | generate, verify |
| `hmac-sha3-384` :893 | MAC | hacl | key_size=48, nonce_size=0, tag_size=48 | 0/0 | generate, verify |
| `hmac-sha3-512` :909 | MAC | hacl | key_size=64, nonce_size=0, tag_size=64 | 0/0 | generate, verify |
| `poly1305` :925 | MAC | hacl | key_size=32, nonce_size=0, tag_size=16 | 0/0 | generate, verify |
| `hkdf-sha256` :941 | KDF | hacl | max_output_size=8160 | 0/0 | derive, extract, expand |
| `hkdf-sha384` :954 | KDF | hacl | max_output_size=12240 | 0/0 | derive, extract, expand |
| `hkdf-sha512` :967 | KDF | hacl | max_output_size=16320 | 0/0 | derive, extract, expand |
| `chacha20` :980 | CIPHER | hacl | key_size=32, nonce_size=12, max_data_size=4294967295 | 64/8 | xor, ctx_init, ctx_xor, ctx_clear |
| `chacha20-poly1305` :1004 | AEAD | hacl | key_size=32, nonce_size=12, tag_size=16, max_plaintext_size=4294967295, max_ad_size=4294967295 | 0/0 | encrypt_detached, decrypt_detached, encrypt_combined, decrypt_combined |
| `xchacha20` :1034 | CIPHER | libsodium | key_size=32, nonce_size=24, max_data_size=18446744073709551615 | 0/0 | xor |
| `xchacha20-poly1305` :1054 | AEAD | libsodium | key_size=32, nonce_size=24, tag_size=16, max_plaintext_size=18446744073709551599, max_ad_size=18446744073709551615 | 0/0 | encrypt_detached, decrypt_detached, encrypt_combined, decrypt_combined |
| `xxh32` :1079 | FAST_HASH | xxhash | output_size=4 | 56/4 | hash, hash_seeded, ctx_init, ctx_init_seeded, ctx_update, ctx_finalize, ctx_clear |
| `xxh64` :1097 | FAST_HASH | xxhash | output_size=8 | 96/8 | hash, hash_seeded, ctx_init, ctx_init_seeded, ctx_update, ctx_finalize, ctx_clear |
| `xxh3-64` :1115 | FAST_HASH | xxhash | output_size=8 | 640/64 | hash, hash_seeded, ctx_init, ctx_init_seeded, ctx_update, ctx_finalize, ctx_clear |
| `xxh3-128` :1133 | FAST_HASH | xxhash | output_size=16 | 640/64 | hash, hash_seeded, ctx_init, ctx_init_seeded, ctx_update, ctx_finalize, ctx_clear |
| `rapidhash` :1154 | FAST_HASH | rapidhash | output_size=8 | 0/0 | hash, hash_seeded |
| `crc32` :1173 | CHECKSUM | own CRC | output_size=4 | 16/4 | checksum, ctx_init, ctx_update, ctx_finalize, ctx_clear |
| `crc32c` :1189 | CHECKSUM | own CRC | output_size=4 | 16/4 | checksum, ctx_init, ctx_update, ctx_finalize, ctx_clear |
| `crc64-xz` :1205 | CHECKSUM | own CRC | output_size=8 | 16/8 | checksum, ctx_init, ctx_update, ctx_finalize, ctx_clear |

## 5. Параметры безопасности и операционные ограничения

- ML-KEM-1024, ML-DSA-87, SLH-DSA-SHA2-256f — соответствующие параметрические наборы уровня NIST category 5, не доказательство CT конкретного бинаря. sntrup1277 — фиксированный NTRU Prime набор, не FIPS ML-KEM и не HQC.
- AES ключи 128/192/256 бит; AES block API не предоставляет режим/аутентификацию. GCM nonce 96 бит, tag 128 бит, ограничение plaintext 2^36−32 байта; никакой nonce allocator внутри API.
- ChaCha/XChaCha: 256-битные ключи, nonce 96/192 бит. XChaCha случайный nonce снижает вероятность коллизии, но НЕ разрешает повтор nonce под одним ключом. Для AEAD требуется уникальность; CAP_INPLACE не разрешает произвольный partial overlap.
- AEGIS ключ/nonce 256 бит, генерируется 256-битный tag, decrypt принимает {128,256} бит, не весь промежуток min..max (`README.md:190–197`). Ascon-AEAD128 ключ/nonce/tag по 128 бит.
- Hash collision strength не равна digest length: generic bound обычно половина выходных бит. BLAKE2 сокращённый digest и сокращённые MAC tags дополнительно ослабляют границу. У variable XOF стойкость зависит от capacity/длины выдачи, не только от выбранного числа байт.
- SipHash-2-4: 128-битный ключ, 64-битный tag. Poly1305: one-time 256-битный ключ, не reusable MAC key; descriptor nonce_size=0. HKDF не является password hashing; Argon2id отдельно, с caller-selected параметрами и верхними пределами.
- CRC/xxHash/rapidhash — не криптографическая аутентификация и не collision-resistant digest.
- Context lifetime принадлежит вызывающему; для xxh3 alignment=64, поэтому обычный byte-array/max_align_t не всегда достаточен. API не содержит version/size поля структуры для negotiation ABI.

## 6. Исключённые/отложенные позиции

`sha512-224`, `sha512-256`, `aes-128-gcm-siv`, `aes-256-gcm-siv` — EXCLUDED по действующим RD-3/RD-4, не дефекты отсутствующего покрытия. `slh-dsa-shake-256f` — отложен/BLOCKED до решения R-1, в production registry не присутствует. HQC не входит в найденный состав; переименования других примитивов в HQC не обнаружены в реестре.

## 7. Граница результата фазы A

Состав и значения дескрипторов установлены самостоятельно. Полнота provenance, корректность каждой операции, CT assurance и production readiness из этого инвентаря не следуют. Итог доступного локального исследования B–H представлен в 02–14; непроверенные внешние условия перечислены в 00/14.
