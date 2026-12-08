# CryptoLab Foundation — итоговый отчёт по интеграции (§23)

Дата: 2026-12-05. Источник всех чисел — живые файлы репозитория и прогоны
тестов в этом окружении; ни одно число не перенесено из отчётов предыдущих
этапов. Команды воспроизведения — раздел 28.

Обозначения статусов: PASS / FAIL / NOT RUN / NOT APPLICABLE / INHERITED /
BLOCKED / EXCLUDED. `EXCLUDED` — позиция выведена из планируемого состава
решением владельца (RD-3, RD-4); `BLOCKED` остаётся для позиций, где такая
позиция ещё не закрыта.

---

## 1. Executive summary

Foundation-слой CryptoLab собран, собирается и проходит полный набор
собственных проверок на Windows/MinGW в восьми конфигурациях матрицы.

- Импортировано 13 upstream-компонентов: 151 файл кода, 50 557 строк
  (раздел 33). Каждый закреплён манифестом `FOUNDATION_MANIFEST.json` с
  ревизией, лицензией и SHA-256 каждого файла; патчей к исходному коду
  upstream — 23 диффа, 24 из 170 закреплённых файлов (раздел 9). Из 13
  компонентов 12
  участвуют в сборке;
  `libcrc` импортирован как Development-time генератор таблицы (RD-7) и не
  входит ни в одну цель сборки, поэтому его исходники не создают объектов.
  Вне этих 13 компонентов, только в тестовой подсистеме, лежат 3 файла
  XZ-оракула (624 строки, из них 580 — upstream-код) как дифференциальный
  оракул RD-8, 4 файла Monocypher (3 952 строки) как оракул RD-1 и 15 файлов
  libsodium (2 045 строк) как оракул RD-5; ни один их символ не попадает в библиотеку
  (гейт `check_static_link`, разделы 35.3, 35.4, 35.5).
- Собственный код: 48 wrapper-файлов (10 197 строк), 2 файла common (220),
  публичный API и реестр (2 446), тесты (13 088), гейты (4 594) — раздел 34.
- В реестре 61 запись: 3 существующие PQ-записи и 58 Foundation ID.
  Ни одного неутверждённого алгоритма, ни одной классической асимметрии кроме
  AES/AES-GCM (D-4) и ни одного нового экспортируемого символа (D-10).
- 39 тестов CTest в `build-found` (пересчёт 2026-12-06 после раунда решений
  владельца 1–10): 15 наборов Foundation (`test_cf_util` + 14
  `test_foundation_*`, `test_foundation_libsodium` добавлен RD-6), четыре
  oracle-набора (`test_oracle_monocypher` и `test_oracle_libsodium_xchacha`
  оба при Monocypher-оракуле, `test_oracle_xz_crc64`,
  `test_oracle_libsodium_aegis`), `test_crypto`,
  2 PQ-KAT (`test_kat_mlkem`, `test_kat_mldsa`), `test_threads` и 16 гейтов
  (`check_crc_tables` — RD-7, `check_aegis_vectors` — RD-5,
  `check_libsodium_vectors` — RD-6). `CRYPTO_TEST_ORACLE_MONOCYPHER` с этой
  даты по умолчанию `ON` (решение 2): свежая конфигурация с
  `CRYPTO_FOUNDATION=ON` даёт `CRYPTO_TEST_ORACLE_MONOCYPHER:BOOL=ON`, а
  дерево, сконфигурированное до смены дефолта, сохраняет кэшированное `OFF`
  (`build-m-su` — 38 тестов вместо 40 при том же `CRYPTO_STACK_USAGE=ON`).
  В `build-off` — 14: оракулы драйвят Foundation-записи, поэтому без
  Foundation-слоя они не регистрируются.
  Замерено 2026-12-06
  полными прогонами: `build-found` (GCC) 38/39, `build-m-clang-rel` 38/39,
  `build-m-ubsan` 38/39, `build-m-asan` 38/39, `build-m-su2`
  (GCC Release + `CRYPTO_STACK_USAGE=ON`) 39/40. Снимок 2026-12-05
  (GCC-default 30/31, GCC Release 30/31, Clang Release 30/31, Clang UBSan
  30/31, Clang ASan 30/31, `CRYPTO_STACK_USAGE=ON` 30/31; GCC Debug 29/30,
  Clang Debug 29/30, `CRYPTO_TEST_RNG=ON` 29/30) остаётся в разделах 16 и 17.
  Единственный FAIL везде один и тот же —
  `check_portability` с 1140 находками в `src/kernels/sntrup1277/…/cryptoint`,
  то есть открытое решение владельца; ни импорт xxHash, ни импорт rapidhash,
  ни libcrc, ни XZ-оракул находки не добавляют (разделы 32, 35.2, 35.3, 35.4).
  `build-off` (PQ-only) — 13/14, тот же единственный FAIL.
- Локальные upstream-блокеры закрыты (отчёт
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md`), внешние блокеры вынесены в
  раздел 32 как решения владельца.
- Foundation НЕ объявляется завершённым: ни один утверждённый ID не остаётся
  BLOCKED — `aes-128-gcm-siv` и `aes-256-gcm-siv` выведены из планируемого
  состава решением RD-4 от 2026-12-06 (статус EXCLUDED в матрице §5 и в таблице
  статуса), `aegis-256` закрыт RD-5 и
  импортирован 2026-12-06 (раздел 35.5), `xchacha20` и `xchacha20-poly1305`
  закрыты RD-6 и импортированы 2026-12-06 (раздел 35.6), а sha512-224 и
  sha512-256
  исключены из планируемого состава по RD-3 (2026-12-05); из позиции
  стадии 3 закрыты crc32, crc32c (RD-7) и crc64-xz (RD-8); выбор
  источника SipHash открыт, а обязательная проверка CT для Foundation
  не выполнена (разделы 20, 21). Дифференциальный оракул закрывает
  шесть операций Monocypher и crc64-xz против XZ (разделы 35.3, 35.4), но не
  остальные строки реестра.
  Итоговый статус — PARTIAL.

---

## 2. Исходное состояние репозитория

Preflight зафиксирован в `audits/PREFLIGHT-FOUNDATION-2026-12-05.md`. На старт
работающего дерева:

- `src/kernels/**` — 171 файл PQ-ядер (mlkem1024, mldsa87, sntrup1277),
  байт-идентичность закреплена `src/kernels/EXTRACTION_MANIFEST.json`;
- публичный API — 3 записи (`kem_ml1024`, `sign_ml87`, `kem_sntrup1277`), два
  экспортa, `include/crypto.h`;
- каталога `src/foundation/` не существовало; `tests/foundation/` не
  существовало; гейтов Foundation не существовало;
- в рабочем дереве 14 изменённых файлов владельца (исправления контракта D-0 и
  предыдущих этапов), которые не откатывались;
- решения владельца D-0…D-13 зафиксированы, D-0 закрыто ранее: запрет
  динамических аллокаций связывает только собственный код.

---

## 3. Фактически интегрированный состав Foundation

| Компонент | upstream | код, файлов | код, строк | wrapper-файлов | тестовый набор |
|---|---|---|---|---|---|
| hacl | HACL* (KaRaMeL C) | 35 | 9 923 | 9 | hacl_hash, hacl_stream, hacl_keccak |
| bearssl | BearSSL 0.6 | 25 | 18 704 | 2 | aes |
| argon2 | P-H-C phc-wiki-libs | 12 | 3 256 | 3 | argon2 |
| xkcp | XKCP | 13 | 2 065 | 5 | xkcp |
| blake3 | BLAKE3-team/BLAKE3 | 4 | 1 217 | 4 | blake |
| blake2 | BLAKE2/BLAKE2 | 4 | 1 095 | 3 | blake |
| ascon | ascon-c | 9 | 561 | 2 | ascon |
| siphash | veorq/SipHash | 2 | 207 | 3 | blake |
| xxhash | Cyan4973/xxHash 0.8.4 | 2 | 7 570 | 2 | xxhash |
| rapidhash | Nicoshev/rapidhash v3 | 1 | 574 | 2 | rapidhash |
| libcrc | libcrc `7719e2112a9a` (Development-time, RD-7) + таблица XZ по значению (RD-8) | 5 | 473 | 5 | crc |
| aegis | aegis-bitsliced `1ac46c4868b749d6…` (RD-5) | 9 | 2 052 | 3 | aegis |
| libsodium | libsodium `77e1ce5d6dee871c49ef2112…` (RD-6, изолированный импорт) | 30 | 2 860 | 3 | libsodium |
| **итого** | 13 компонентов | **151** | **50 557** | **48** | 13 наборов + rng |

Собственный слой: `src/foundation/common/` (2 файла: `cf_util.c`, плюс
заголовки), `src/foundation/wrappers/<component>/`, обёртка системного RNG
`src/foundation/wrappers/rng/`. Всего под `src/foundation/` 197 файлов,
под `tests/foundation/` 43 файла (14 наборов тестов вместе с oracle + 29 файлов
dанных KAT и генераторов таблиц).

Группы интеграции и их параллельность — `audits/FOUNDATION-GROUPS-2026-12-05.md`.

---

## 4. Полный список registry ID

Из `src/crypto.c`, по факту сборки (61 запись, тип берётся из дескриптора):

- KEM/sign (PQ, без изменений): `kem_ml1024`, `sign_ml87`, `kem_sntrup1277`
- RNG: `system-rng`
- Hash: `sha224`, `sha256`, `sha384`, `sha512`, `sha3-224`, `sha3-256`,
  `sha3-384`, `sha3-512`, `blake2b`, `blake2s`, `blake3`
- XOF: `shake128`, `shake256`, `cshake128`, `cshake256`, `turboshake128`,
  `turboshake256`, `kt128`, `kt256`
- MAC: `hmac-sha256`, `hmac-sha384`, `hmac-sha512`, `hmac-sha3-256`,
  `hmac-sha3-384`, `hmac-sha3-512`, `poly1305`, `kmac128`, `kmac256`,
  `blake2b-keyed`, `blake2s-keyed`, `blake3-keyed`, `siphash-2-4`
- KDF: `hkdf-sha256`, `hkdf-sha384`, `hkdf-sha512`, `blake3-derive-key`,
  `argon2id` (pbkdf)
- Cipher: `aes-128`, `aes-192`, `aes-256`, `chacha20`, `xchacha20` (добавлен
  2026-12-06, RD-6)
- AEAD: `aes-128-gcm`, `aes-192-gcm`, `aes-256-gcm`, `chacha20-poly1305`,
  `ascon-aead128`, `aegis-256` (добавлен 2026-12-06, RD-5),
  `xchacha20-poly1305` (добавлен 2026-12-06, RD-6)
- Fast hash: `xxh32`, `xxh64`, `xxh3-64`, `xxh3-128` (добавлены 2026-12-05, RD-2),
  `rapidhash` (добавлен 2026-12-05, RD-9)
- Checksum: `crc32`, `crc32c` (добавлены 2026-12-05, RD-7; таблица CRC-32
  выведена генератором libcrc, таблица CRC-32C — собственным детерминированным
  генератором) и `crc64-xz` (добавлен 2026-12-05, RD-8; значения таблицы XZ,
  slice-by-4, собственный заголовок с символами `cf_*`)

Итого 58 Foundation ID из утверждённого списка §5.1–5.7 плюс 3 PQ-записи;
ни один не добавлен по собственной инициативе.

---

## 5. Неинтегрированные, заблокированные и исключённые позиции

| Позиция | Причина | Статус |
|---|---|---|
| `sha512-224`, `sha512-256` | наличие инстанса в выбранной ревизии HACL* не подтверждено; альтернативного portable-C источника с публичными IV нет (FOUNDATION-SOURCE-GAPS §3), а «усечь вывод SHA-512» — другой алгоритм с другими IV | **EXCLUDED по RD-3 (2026-12-05)** |
| `crc32`, `crc32c` | закрыто RD-7: таблица выведена генератором libcrc на пин-ревизии (только на этапе разработки), в библиотеке — собственный модуль C17 со `static const` таблицей; воспроизводимость подтверждена и `precalc`, и независимым Python-генератором, дайджесты слов закреплены (раздел 35.3) | INTEGRATED (2026-12-05) |
| `crc64-xz` | закрыто RD-8: собственный заголовок `cf_crc64_xz_table.h` несёт значения таблицы XZ (4 × 256 слов, slice-by-4) под символом `cf_*`; байт-идентичные `crc64_small.c` и `crc64_table_le.h` закреплены `ORACLE_MANIFEST.json` и служат только дифференциальным оракулом в `test_oracle_xz_crc64`; все 1 024 значения сверяются автоматически тремя независимыми путями, дайджест слов закреплён; инфраструктура XZ в производство не импортирована (раздел 35.4) | INTEGRATED (2026-12-05) |
| `xchacha20`, `xchacha20-poly1305` | закрыто RD-6 (вариант B): изолированный импорт libsodium `77e1ce5d6dee871c49ef211222ba18ef0c486bda` — 8 TU + 22 заголовка + `LICENSE` (31 файл, 2 878 строк в привозном виде), восемь патчей `CL-SODIUM-01…08` (28 хунков в 9 файлах) с воспроизводимостью `git apply -p1`; без `sodium_init()`, без runtime-dispatch, без аллокатора и без `randombytes` (D-13: `*_keygen` удалены); `sodium_misuse()` не заменён заглушкой — реальные коды ошибок; семантика подтверждена 968 побайтовыми сверками pristine↔patched и независимым оракулом Monocypher 4.0.3 (23 проверки, закреплены на draft-irtf-cfrg-xchacha-03 A.3); CT-аудит не выполнялся (раздел 35.6) | INTEGRATED (2026-12-06) |
| `aes-128/192/256-gcm-siv` | закрыто RD-4 (2026-12-06): переносимый источник с переносимым скалярным путём, без secret-dependent таблиц и с проверяемым происхождением не найден (10 семейств отвергнуты с доказательствами по файлам, STAGE4-RD456-RESEARCH §1); собственная реализация не разрешена; `aes-192-gcm-siv` к тому же не поддерживается кандидатом (`lib/src/aes_gcmsiv.c:163`); исходный блокер — FOUNDATION-BLOCKERS §8.1 | **EXCLUDED по RD-4 (2026-12-06)** |
| `aegis-256` | закрыто RD-5: импорт `aegis-aead/aegis-bitsliced` на полном SHA `1ac46c4868b749d6…`, 9 исходников / 2 052 строк, один патч `CL-AEGIS-01` (локализация `optblocker_u16`, свойства барьера проверены по машинному коду GCC и Clang, включая `-flto`), векторная S-box выключена `AEGIS_NO_VECTOR_SBOX` с двусторонним контролем гейта, независимый дифференциальный оракул — soft-бэкенд libsodium только в тестах; CT-аудит не выполнялся (раздел 35.5) | INTEGRATED (2026-12-06) |
| `xxh32`, `xxh64`, `xxh3-64`, `xxh3-128` | закрыто RD-2 и исправленной D-8: файл остаётся байт-идентичным, скалярная форма выбирается `-DXXH_VECTOR=XXH_SCALAR` | INTEGRATED (2026-12-05) |
| `rapidhash` | закрыто RD-9: импорт именно тега `rapidhash_v3` (`bc4b4baa48a15f…`), HEAD не используется; семантика, включая длину > 112 байт, зафиксирована 245 векторами (раздел 35.2) | INTEGRATED (2026-12-05) |
| SipHash как отдельный выбор источника | используется veorq/SipHash; альтернатива не утверждена | LANDED (источник зафиксирован) |
| классическая асимметрия (RSA/ECDSA/Ed25519) | вне области решения | NOT APPLICABLE |
| FrodoKEM, HQC, Falcon, другие PQ | прямой запрет §25 | NOT APPLICABLE |

---

## 6. Выбранные upstream и точные commits

Из манифестов `src/foundation/upstream/*/FOUNDATION_MANIFEST.json` (схема v3,
RD-14; значения взяты из файлов 2026-12-05):

| Компонент | upstream | url | revision (git) | version | archive_sha256 | импортир. файлов | патч-записей |
|---|---|---|---|---|---|---|---|
| argon2 | P-H-C/phc-winner-argon2 | github.com/P-H-C/phc-winner-argon2 | `f57e61e19229e23c4445b85494dbf7c07de721cb` | — | `ac8c1d819a3b…` | 13 | 2 |
| ascon | ascon/ascon-c | github.com/ascon/ascon-c | `446347f21b209f3921c65ece70027c366cbe1693` | — | `f6a277c38ebe…` | 10 | 0 |
| bearssl | BearSSL | bearssl.org | нет (архивный релиз) | 0.6 | `6705bba17149…` | 26 | 1 |
| blake2 | BLAKE2/BLAKE2 | github.com/BLAKE2/BLAKE2 | `ed1974ea83433eba7b2d95c5dcd9ac33cb847913` | — | `e1d1194cde9f…` | 5 | 2 |
| blake3 | BLAKE3-team/BLAKE3 | github.com/BLAKE3-team/BLAKE3 | `3d2992d47ca48a023da9f20dd458d1dadc3ab895` | 1.8.9 | `969b47fbfc84…` | 7 | 1 |
| hacl | hacl-star/hacl-star | github.com/hacl-star/hacl-star | `f557259007db9933442dde10aa995c1b00bd3446` | — | `194ea0fe7e79…` | 36 | 8 |
| siphash | veorq/SipHash | github.com/veorq/SipHash | `32d067603b93b47828700880649198e0bfbbcffa` | — | `6f2894aec513…` | 5 | 0 |
| xkcp | XKCP/XKCP | github.com/XKCP/XKCP | `d789b57c26dd7d5f628f7527c2bd006bc33b6a93` | — | `46089d678147…` | 16 | 0 |

Лицензии: argon2 — CC0-1.0 OR Apache-2.0; ascon — CC0-1.0; bearssl — MIT;
blake2 — CC0-1.0; blake3 — CC0-1.0 OR Apache-2.0 OR Apache-2.0 WITH
LLVM-exception; hacl — Apache-2.0 WITH LLVM-exception; siphash — CC0-1.0 OR MIT
OR Apache-2.0 WITH LLVM-exception; xkcp — CC0-1.0.

Исправление от 2026-12-06 (устранение аудита, IA-018): строка «hacl — Apache-2.0
WITH LLVM-exception» была неверной. Импортированные `Hacl_*.c`/`Hacl_*.h` несут
MIT-grant в собственных заголовках, заголовки `krml/internal` — «Apache 2.0 and
MIT», а приложенный `LICENSE` — текст Apache-2.0 без LLVM-exception; ни один
импортированный файл exception не содержит. Методические поля
(`src/foundation/upstream/hacl/FOUNDATION_MANIFEST.json`,
`THIRD_PARTY_NOTICES.md`) исправлены, сам upstream не редактировался, а
`tests/verify_foundation.py` теперь проверяет такое утверждение по байтам импорта.
Текст выше оставлен как есть: это дата-фиксированный отчёт этапа интеграции.

Итого 118 импортированных файлов и 14 патч-записей = 132 записи; каждая
подтверждена по содержимому соответствующего архива
(`tests/verify_foundation.py --provenance <dir>`: 118/118 совпадений, 0
расхождений, все 8 дайджестов архивов совпали).

Поправки к прежней редакции этого раздела: upstream argon2 — `phc-winner-argon2`
(не «phc-wiki-libs»), hacl — `hacl-star/hacl-star` (звёздочка в имени репозитория
отсутствует); BearSSL не имеет git-ревизии, и в схеме v3 его прежнее поле
`revision: "0.6"` перенесено в `version`, потому что хэш архива и номер релиза не
может служить коммитом; архив ascon снят со снапшота ветки `main`, поэтому для
него авторитетна именно полная ревизия, а дайджест помечен как
невоспроизводимый по URL.

Число файлов в манифесте больше числа файлов кода: манифест учитывает
заголовки, таблицы и README/лицензии, которые импортированы целиком и
проверяются по SHA-256 гейтом `verify_foundation`.

---

## 7. Перечень импортированных файлов

Полный перечень — в манифестах (175 файлов под `src/foundation/`, из них 104
— код `.c`/`.h`). Группами:

- `src/foundation/upstream/hacl/` — KaRaMeL-вывод: SHA-2, SHA-3/Keccak,
  SHAKE, HMAC, HKDF, Poly1305, ChaCha20, а также вспомогательные
  `Hacl_Streaming_Types`/`Spec_Hash_Definitions` заголовки;
- `src/foundation/upstream/xkcp/` — `CircleSequencer.c`,
  `DataStructures.c`, `KeccakP-1600*`, `PKC-Shake.c`, `KangarooTwelve.c`,
  `TurboSHAKE*` и соответствующие заголовки;
- `src/foundation/upstream/bearssl/` — портящееся ядро AES
  (`aes_ct*.c`), `aesgcm.c`, `hash/ghash_ctmul.c` и заголовки `inc/`;
- `src/foundation/upstream/{blake2,blake3,ascon,siphash,argon2}/` —
  эталонные реализации соответствующих семейств;
- `src/foundation/upstream/*/FOUNDATION_MANIFEST.json` — по одному на
  компонент.

Ни один импортный файл не изменен: совпадение байт-в-байт проверяет
`tests/verify_foundation.py`, и он же требует, чтобы каждый файл лежал в
манифесте.

---

## 8. Лицензии

- Собственный код CryptoLab — Apache-2.0 (`LICENSE` в корне, D-1).
- Импортированные компоненты — лицензии из таблицы раздела 6; полные тексты
  и attribution собраны в `THIRD_PARTY_NOTICES.md`.
- Двойные лицензии (CC0-1.0 OR Apache-2.0 у argon2/blake3/siphash)
  используются в сторону CC0-1.0 там, где это снимает обязанность по notices;
  Apache-2.0 у HACL* совместима с Apache-2.0 самого CryptoLab.
- BearSSL (MIT) и ascon-c (CC0) — permissive, без copyleft.
- Monocypher (differential oracle, D-3) не линкуется в поставляемую
  библиотеку; если оракул будет добавлен, его MIT-лицензия попадает в notices
  только как тестовая зависимость.

## 9. Применённые патчи

Механизм D-7: приоритет у namespace upstream, затем compile definitions, и
только затем минимальный документированный патч. Фактическое состояние:

| Компонент | файлов в манифесте | с status "patched" | идентификаторы |
|---|---|---|---|
| argon2 | 13 | 2 | CL-ARGON2-01 (clear-memory flag), CL-ARGON2-02 (переносимость wipe) |
| ascon | 10 | 0 | — |
| bearssl | 26 | 1 | CL-BE-01 (отключение не-портящейся ветки, D-4) |
| blake2 | 5 | 2 | CL-BLAKE2-01, CL-BLAKE2-02 |
| blake3 | 7 | 1 | CL-BLAKE3-01 |
| hacl | 36 | 8 | diff на Hacl_Hash_SHA2.c, Hacl_Hash_SHA3.c, Hacl_HMAC.c, Hacl_HKDF.c, Hacl_MAC_Poly1305.c и три krml-заголовка |
| libcrc | 6 | 0 | — (только Development-time, в сборку не входит) |
| rapidhash | 2 | 0 | — |
| siphash | 5 | 0 | — |
| xkcp | 16 | 0 | — |
| xxhash | 3 | 0 | — |
| **итого** | **129** | **14** | диффы лежат в `src/foundation/upstream/*/PATCHES/` |

Пересчитано 2026-12-05 прямо из `files`-массивов манифестов (то же множество
файлов, что проверяет `verify_foundation.py`: «checked 11 foundation
components, 129 pinned files (14 locally patched)»); таблица до этого
пересчёта содержала устаревшие 132.

Гейт `verify_foundation.py` требует для каждого patched-файла: ненулевой patch
id, причину, различающиеся `sha256_upstream` и `sha256_final` и совпадение
`sha256_final` с тем, что лежит на диске. Остальные 115 файлов обязаны быть
байт-идентичными upstream.

Собственный код под `src/kernels/**` не затрагивался: ни один из 171 файла PQ
не изменён (§29).

---

## 10. Compile definitions

Только флаги сборки, никаких `#define` внутри импортных файлов:

| Компонент | определения | зачем |
|---|---|---|
| blake2, blake3, siphash, argon2, xkcp, hacl | `-include cf_<компонент>_namespace.h` | D-7: переименование видимых на линковке символов без правки исходников |
| blake3 | `BLAKE3_NO_SSE2 BLAKE3_NO_SSE41 BLAKE3_NO_AVX2 BLAKE3_NO_AVX512 BLAKE3_USE_NEON=0` | D-8: только portable C, SIMD-ветки исключены на этапе сборки |
| ascon | `crypto_aead_encrypt=cf_ascon_aead128_encrypt`, `crypto_aead_decrypt=cf_ascon_aead128_decrypt` | имена upstream collide-proof не имели, переименованы определением |
| argon2 | `ARGON2_NO_THREADS` | запрет потоков (§rules), при этом аллокации upstream разрешены D-0 |
| bearssl | `-fno-sanitize=function` (только в конфигурации ASan) | обход ложного срабатывания ASan на table-driven AES, а не отключение проверки |

Флаг собственной кода — `-Wall -Wextra -pedantic-errors` при `C_EXTENSIONS OFF`
(D-2); для импортных целей — `-Wall -Wextra -O2` без `-pedantic-errors`, что
зафиксировано как документированное исключение по классу файлов.

---

## 11. Изменения публичного API

`include/crypto.h` (единый публичный заголовок, D-10):

- добавлены перечисления типов `CRYPTO_ALG_HASH/XOF/MAC/KDF/PBKDF/CIPHER/AEAD/
  FAST_HASH/CHECKSUM/RNG` и соответствующие ops-структуры;
- добавлены биты capabilities: `ONESHOT`, `STREAMING`, `RESET`, `CLONE`,
  `SEEDED`, `DETACHED`, `COMBINED`, `INPLACE`, `VARIABLE`, `CUSTOM`, `PHC`;
- добавлены контекстные entry-точки (`ctx_init`, `update`/`absorb`,
  `finalize`, `ctx_reset`, `ctx_clear`, `ctx_init_params`) — контекст всегда
  принадлежит вызывающему (D-13);
- коды ошибок: `CRYPTO_OK 0`, `INVALID_ARG -1`, `RANDOM -2`, `VERIFY -3`,
  `INTERNAL -4`, `OUTPUT_TOO_SMALL -5`, `CONTEXT -6`, `MEMORY -7`,
  `UNSUPPORTED -8`;
- экспорт остался ровно два символа — `crypto_get_alg`,
  `crypto_get_algorithms` (проверяет `check_exports.py`).

---

## 12. ABI compatibility

Библиотека не выпускалась ни в одной версии, поэтому ABI-история отсутствует;
ломать совместимость не с чем. Что важно для воспроизводимости:

- `crypto_algorithm` — неизменяемый статический массив в `src/crypto.c`,
  указатели на него валидны всё время жизни образа; никакой инициализации не
  требуется (ни init, ни deinit);
- размер и выравнивание контекстов задаёт дескриптор
  (`context_size`, `context_alignment`), вызывающий резервирует память сам;
  ни один путь не возвращает указатель на внутреннюю память;
- все `cf_*`-символы интерны: в архе они присутствуют, но не экспортируются
  (D-10), публичный контракт — только строковый ID.

---

## 13. Модель владения памятью

- Библиотека не выделяет, не расширяет и не освобождает память, видимую
  вызывающему; вызывающий не вызывает `free()` вообще.
- Входные и выходные буферы — всегда caller-owned; NULL допускается только при
  длине 0 (кроме случаев, когда описание требует буфер фиксированного
  размера).
- Контексты — caller-owned (D-13). `ctx_clear()` обнуляет контекст, но не
  освобождает его.
- Буферы, которые библиотека сама заполняет на пути ошибки, обнуляются в
  объёме, который операция успела бы записать (`cf_fail(out, out_len,
  would_write, status)`); это зафиксировано в тестах отдельными проверками
  canary-байтов.

---

## 14. Allocation policy

Действует решение владельца D-0: запрет динамических аллокаций связывает
компоненты CryptoLab — `src/crypto.c`, `src/adapters/`, `src/random.c`,
`src/foundation/common/`, `src/foundation/wrappers/` и `tests/`. Импортированный
upstream (`src/foundation/upstream/**`, `src/kernels/**`) аллоцировать вправе;
это не свойство транзитивного замыкания библиотеки.

`tests/check_noalloc.py` классифицирует объекты по пути исходника: own (строгие
правила), upstream (аллокации разрешены, показываются как NOTE, рантайм-правила
строгие), harness (аллокации строгие, рантайм-правила неприменимы),
unattributable (строжайший класс). Пустой, неизвестный или усечённый набор
объектов — FAIL. Negative-контроли — `tests/test_infra_negative.py`.

Специально ничего не переносилось в "псевдо-upstream" и не слайсилась
реализация ради обхода гейта: аллоцирующие пути upstream (если они есть)
остаются внутри компонентов и документированы в разделе 15.

---

## 15. OOM handling

- Собственный код не аллоцирует, поэтому собственных путей OOM нет: ни одна
  ветка не возвращает `CRYPTO_ERR_MEMORY` из-за malloc.
- `CRYPTO_ERR_MEMORY` (-7) остаётся в контракте для записей, где память —
  аргумент вызывающего, и для будущих upstream-компонентов, чей аллоцирующий
  путь реально достижим.
- Из проверенных путей поставки аллокации в рантайме не происходит: HACL*-стрим
  для SHA-3/SHAKE реализован поверх raw-state ядер именно чтобы не вызывать
  `Hacl_Hash_SHA3_state_malloc`; Argon2 использует выделенный стек и
  `posix_memalign`-путь только в тех API, которые не обёрнуты (PBKDF-обёртка
  передаёт рабочую память сама). Подтверждение — в разделах 19 и 26.
- Если вызывающий передал слишком маленький буфер, это
  `CRYPTO_ERR_OUTPUT_TOO_SMALL`, а не OOM; такие пути покрыты тестами и
  обнуляют записанное.

---

## 16. Результаты GCC и Clang

Матрица stage 4, все конфигурации собраны с нуля (`sh .scratch/matrix.sh`,
`CRYPTO_FOUNDATION=ON`), прогон `ctest` целиком. Показания ниже сняты до
импорта xxHash, когда CTest содержал 23 теста; после импорта набор — 27
тестов, и таблица пересчитывается на стадии 5 (что там уже известно — в
абзаце под таблицей и в разделе 1).

| Конфигурация | компилятор | тип | тесты |
|---|---|---|---|
| build-m-gcc-debug | GCC 16.2.0 (MinGW-w64 UCRT) | Debug | 23/23 PASS |
| build-m-gcc-rel | GCC 16.2.0 | Release | 23/23 PASS |
| build-m-clang-debug | clang 23.1.5, `--target=x86_64-w64-mingw32` | Debug | 23/23 PASS |
| build-m-clang-rel | clang 23.1.5 | Release | 23/23 PASS |
| build-m-ubsan | clang 23.1.5 | Debug + `-DCRYPTO_SANITIZE_UNDEFINED=ON` | 23/23 PASS |
| build-m-asan | clang 23.1.5 | Debug + `-DCRYPTO_SANITIZE_ADDRESS=ON` | 23/23 PASS |
| build-m-su | GCC 16.2.0 | Release + `-DCRYPTO_STACK_USAGE=ON` | 24/24 PASS |
| build-m-testrng | GCC 16.2.0 | Release + `-DCRYPTO_TEST_RNG=ON` | 23/23 PASS |

Предупреждений `-Wall -Wextra` в собственной коде нет; `-pedantic-errors`
включён для всех `*_own` и test-целей (D-2).

После импорта xxHash (2026-12-05, набор 27 тестов) пересчитаны три
конфигурации: `build-foundation` (GCC, тип сборки по умолчанию) — 26 PASS /
1 FAIL, `build-m-clang-rel` (clang, Release) — 26 PASS / 1 FAIL и
`build-m-su` (GCC, Release, `-DCRYPTO_STACK_USAGE=ON`, теперь тоже 27 тестов,
`stack_analysis` проходит) — 26 PASS / 1 FAIL. Единственный FAIL во всех трёх
— `check_portability` из-за 1140 находок в
`src/kernels/sntrup1277/src-libntruprime/cryptoint/crypto_int32.h`:
предыстория, границы и варианты решения — открытое решение владельца
(`audits/D8-PORTABILITY-GATE-2026-12-05.md`); xxHash не добавляет ни одной
находки. UBSan- и ASan-дерева пересобраны с новым компонентом, в них прогнаны
`test_foundation_xxhash` (586 проверок) и `test_crypto`; полные прогоны
остальных конфигураций относятся к стадии 5.

Пересчёт 2026-12-06 после раунда решений владельца 1–10 (свежие конфигурации,
`CRYPTO_TEST_ORACLE_MONOCYPHER=ON` по умолчанию, состав сюиты 39 тестов):
`build-found` (GCC) — 38 PASS / 1 FAIL, `build-m-clang-rel` — 38/39,
`build-m-ubsan` — 38/39, `build-m-asan` — 38/39, `build-off` — 13/14,
`build-m-su2` (GCC Release + `CRYPTO_STACK_USAGE=ON`, свежая конфигурация) —
39/40, где `stack_analysis` проходит. Строки таблицы выше — снимок
2026-12-05 и не перезаписаны: они остаются доказательством того, что матрица
собиралась в перечисленных составах; нынешние числа — в разделе 24.

## 17. Результаты Debug и Release

Оба типа собираются полностью и дают 23/23 и для GCC, и для clang (таблица в
разделе 16). Отличий в поведении не наблюдалось: наборы KAT, граничные и
стриминг-проверки идентичны, потому что ни один тест не зависит от `-O` уровня
и в собственном коде нет UB-зависимых условий. В Debug-сборках включены
assert-гейты самого теста; в Release все проверки тоже выполняются, `NDEBUG`
не отключает ни одну проверку suites (они не используют `assert()`).

Отдельная конфигурация Release + `CRYPTO_STACK_USAGE=ON` даёт 24 теста:
добавляется `stack_analysis` (статический анализ стека библиотечных целей), и
он проходит.

---

## 18. Результаты ASan/UBSan

- UBSan (clang, trap-режим): 23/23 PASS, ни одного отчёта.
- ASan (clang, `allocator_may_return_null=1`, `detect_leaks=0` — LSan на
  Windows отсутствует): 23/23 PASS.
- При первом прогоне ASan падал `test_foundation_hacl_stream`:
  `global-buffer-overflow` в самом тестовом хarness
  (`stream_runs`, вызов с одноэлементной таблицей размеров чанков, переданный
  как `nchunks = sizeof вектора`). Причина — ошибка harness, не wrapper:
  чтение за пределы глобала в тесте. Исправлено: обход `while (pos < len)` с
  циклическим индексом `chunks[i % nchunks]`, в трёх byte-at-a-time вызовах
  `nchunks = 1`. Количество проверок в suite после исправления не изменилось
  (1010), то есть ослабления не произошло.
- GCC-сборки ASan не проверялись: в этом MinGW нет рантайма
  (`-fsanitize=address` нелинкуется) — NOT RUN по причине окружения.
- Утечек в собственном коде по построению нет (аллокаций нет); проверка утечек
  в upstream-путях не включалась (`detect_leaks=0` обязателен на Windows).

---

## 19. Результаты KAT

Все наборы — опубликованные векторы, лежащие рядом с тестами; количество
проверок считается самим suite и печатается в строке `checks=`.

| Suite | проверок | статус | первичный источник ожиданий |
|---|---|---|---|
| test_cf_util | PASS-строки | PASS | собственные границы `cf_util` |
| test_foundation_rng | PASS-строки | PASS | системный RNG через реестр |
| test_foundation_blake | 112 | PASS | RFC 7693 (BLAKE2), vectors BLAKE3, SipHash-канон |
| test_foundation_argon2 | PASS-строки | PASS | RFC 9106 + PHC-каталог, PHC-кодирование |
| test_foundation_ascon | 54 | PASS | официальный набор ascon-c `LWC_AEAD_KAT_128_128` |
| test_foundation_aegis | 231 | PASS | RFC 10032 приложение A.3 (9 векторов AEGIS-256: 5 положительных с обоими тегами, 4 must-fail), срез закреплён дайджестом и воспроизводится гейтом `check_aegis_vectors` (2026-12-06, §35.5) |
| test_foundation_aes | PASS-строки | PASS | FIPS-197 / NIST CAVP AES-GCM |
| test_foundation_xkcp | 148 | PASS | NIST CAVP SHA3/SHAKE, cSHAKE/KMAC/Kangaroo samples, SP 800-185 |
| test_foundation_hacl_hash | 1 331 | PASS | FIPS 180-4, FIPS 202, RFC 4231, RFC 5869 |
| test_foundation_hacl_stream | 1 010 | PASS | RFC 8439 (2.3.2/2.4.2/2.5.2/2.8.2), RFC 7539 A.5 |
| test_foundation_hacl_keccak | 7 738 | PASS | NIST CAVP SHAKE ShortMsg/VariableOut + SP 800-185 6.2 кросс-чек |
| PQ: test_crypto, test_kat_mlkem, test_kat_mldsa | — | PASS | ACVP/KAT, без изменений |

Кросс-чек HACL* SHAKE ↔ XKCP cSHAKE (пустые N/S) выполнен на 288 парах
(длина/выход) и на 324 опубликованных векторах — это независимость двух
upstream друг от друга (D-6).

---

## 20. Результаты differential testing

- PQ-слой: `test_differential` в конфигурации `CRYPTO_TEST_RNG=ON` — PASS
  (сверка дайджестов с объектами, собранными на P1 FINAL). Это единственный
  реально работающий дифференциальный oracle в репозитории.
- Foundation-слой: NOT RUN. Дифференциальный oracle по D-3 (Monocypher,
  тестовая зависимость, никогда не линкуется в поставляемую библиотеку) не
  добавлен: исходник Monocypher в это окружение не загружался, отдельного
  разрешения на загрузку третьей стороны не было. В
  `tests/foundation/test_hacl_stream.c` в конце файла зафиксирован точный
  список проверок, которые появятся вместе с оракулом.
  Статус по всем Foundation ID в колонке дифференциальных проверок — NOT RUN,
  а не PASS.

Поправка 2026-12-05 (после RD-1 и RD-8). Раздел написан до импорта оракулов и
оставлен как запись того момента. Фактическое состояние сейчас:
`test_oracle_monocypher` — `ORACLE_MONOCYPHER_ALL_PASS checks=3 644` (шесть
операций: blake2b, blake2b-keyed, poly1305, chacha20, chacha20-poly1305,
argon2id derive), `test_oracle_xz_crc64` — `ORACLE_XZ_CRC64_PASS checks=130`
(одна операция: crc64-xz). Оба — только тестовая подсистема, ни один их символ
не попадает в библиотеку (§35.3, §35.4).

Поправка 2026-12-06 (RD-5): добавлен третий оракул —
`test_oracle_libsodium_aegis`, `checks=22 fails=0`,
`TEST_ORACLE_LIBSODIUM_AEGIS_OK` (GCC и Clang): soft-бэкенд AEGIS-256 из
libsodium, 340 дифференциальных пар, 896 однобитных подделок и сверка
нулевого тега (§35.5). Он тоже только тестовая подсистема. Остальные
Foundation ID в этой колонке по-прежнему NOT RUN, и именно поэтому статус §24
остаётся PARTIAL.

---

## 21. Результаты CT validation

- Отдельного constant-time аудита Foundation-слоя не проводилось: NOT RUN.
  Локальные тесты не являются аудитом и не заявляются как аудит (D-3, §25).
- Что проверено структурно (PASS как свойство кода, а не как измерение):
  сравнение тегов идёт только через `cf_ct_eq`; ни одна ветка ошибок не зависит
  от содержимого секрета; AES только bitsliced (D-4); HACL*-ядра — эталонный
  portable C без data-dependent обращений к таблице в выбранных институтах.
- Пограничные проверки, которые всё-таки есть в тестах: одинаковость результата
  при повреждении тега, отказ `verify` без утечки количества различающихся
  байт (структурно), и проверка того, что путь ошибки обнуляет ровно то, что
  было бы записано.
- PQ-слой: CT-аудиты существуют отдельно (`audits/CT-AUDIT-P2.1.md` и
  отчёты кампании SLH-DSA); к Foundation они не применяются и не
  распространяются.

---

## 22. Результаты static linking

- `check_static_link.py` + `check_static_link_selftest.py` — PASS.
- Замер 2026-12-06 после решений 1–10 (`build-found`): `checked 109 objects
  (coff 109, elf 0, unknown 0), 877 defined globals, 196 вне префиксов
  CryptoLab, 67 oracle symbols excluded, problems: 0`. Снимок того же дня до
  RD-6: 100 объектов и 819 глобалов. Из 67 исключений 17 — имена
  libsodium-оракула AEGIS-256 (`aegis256_soft_implementation`, `softaes_*`,
  `_aes_lut`, `crypto_verify_*`), перечисленные в
  `tests/oracle/libsodium-aegis/ORACLE_MANIFEST.json`; `llvm-nm` по
  `static/libcryptolab.a` и `shared/cryptolab.dll` не находит ни одного.
  Исключение возможно только по имени из манифеста, поэтому оракул не может
  «проскочить» в библиотеку молча.
- Статическая сборка (`static/libcryptolab.a`) линкуется у потребителя и
  требует `-lbcrypt` (путь системного RNG на Windows); это документировано в
  README и подтверждено прогоном.
- Динамическая сборка и `cmake --install` проверены на стороннем потребителе
  (заголовок, архив, import library, DLL).
- Отдельного гейта "внутренние символы не экспортируются" нет; он покрыт
  `check_exports.py` (раздел 23).

---

## 23. Результаты export validation

`check_exports.py` — PASS: ровно два экспортируемых символа,
`crypto_get_alg` и `crypto_get_algorithms`; никаких `cf_*`, `pq_*`, `Hacl_*`,
`Keccak_*`, `crypto_*` лишних символов. Проверка выполняется по объектам
реальной сборки, классификация — по пути исходника, поэтому переименование
цели не может перевести объект в более слабый класс.

Поиск по строке ID: `crypto_get_alg("shake128")` и т. п. возвращает дескриптор
без какой-либо инициализации; неизвестное имя даёт NULL (проверяется
`test_foundation_rng` и registry-секциями suites).

---

## 24. Результаты инфраструктурных гейтов

Пересчёт 2026-12-06 после раунда решений владельца 1–10. Замер в `build-found`
(GCC, `CRYPTO_FOUNDATION=ON`, `CRYPTO_BUILD_TESTS=ON`,
`CRYPTO_TEST_ORACLE_MONOCYPHER=ON` по умолчанию); сюита — 38 PASS / 1 FAIL из
39. Те же прогоны в других деревьях: `build-m-clang-rel` 38/39,
`build-m-ubsan` 38/39, `build-m-asan` 38/39, `build-off` 13/14, `build-m-su2`
(GCC Release + `CRYPTO_STACK_USAGE=ON`) 39/40. Числа в таблице — из прямых
запусков гейтов на этом дереве, а не перенос из предыдущих разделов.

| Гейт | что проверяет | результат |
|---|---|---|
| verify_sha256 | байт-идентичность `src/kernels/**` и всех тестовых оракулов | PASS — `checked 158 original repo files + 13 patched files, 0 P1 source files cross-checked, 25 test-only oracle files verified, mismatches: 0` (кросс-чек с деревом P1 включается отдельным аргументом или `CRYPTOLAB_P1_KERNELS`) |
| verify_foundation | 13 компонентов, 170 манифестных записей, 24 локально пропатченных файла, происхождение, D-0 | PASS — `problems: 0`, 17 `FOUNDATION_NOTE` (текст платформы; вердикт не здесь) |
| check_portability | D-8 по активной конфигурации: препроцесс по записанной команде compile + дизассемблирование объектов + счётчик закрытия hardware-имён | **FAIL — 1 140 находок, все в byte-identical `src/kernels/sntrup1277/…/cryptoint/crypto_int{8,16,32,64}.h`** (скалярный x86-ассемблер upstream). Открытое решение владельца (`audits/D8-PORTABILITY-GATE-2026-12-05.md`). Итог замера: `checked 139 translation unit(s) in the active configuration (433 project source file(s) reached), 32 permitted assembler barrier(s), 109 library object(s), problems: 1140`; по Foundation-слою находок 0 |
| check_portability_selftest | двусторонние контроли D-8: живой intrinsics-branch обязан падать, выключенный сборкой — проходить; контроли `REAL_BUILD_CONTROLS` на реальном aegis; контроли закрытия на реальном libsodium (решение 1) | PASS — включая `CLOSURE 3 hardware-named include(s) in imported sources: 3 absent from the tree (unreachable), 0 present` |
| gate_artifacts (preflight, решение 6) | ошибка очистки/подготовки дерева останавливает проверку: устаревшие объекты, устаревший план сборки, отсутствующая база компиляции | PASS на свежих деревьях; на спровоцированной порче (`touch src/crypto.c`) даёт `STALE OBJECTS` + `STALE BUILD PLAN` и `PREFLIGHT_FAIL=2` с кодом возврата 1. Подключён к `check_noalloc`, `check_globals`, `check_static_link`, `stack_analysis`, `check_portability`; контроли — в `check_infra_negative` |
| check_noalloc | аллокации по классам (own / upstream / harness) | PASS — `checked 139 objects (coff 139, elf 0): harness 30, kernel 82, own 27` |
| check_globals | отсутствие изменяемых глобалов в библиотечных объектах | PASS — `checked 109 objects (coff 109, elf 0)` |
| check_exports | ровно два экспорта | PASS — `exports (2): crypto_get_alg, crypto_get_algorithms` (замер на `build-found/shared/cryptolab.dll`) |
| check_static_link | символы оракулов не попадают в поставку | PASS — `checked 109 objects (coff 109, elf 0, unknown 0), 877 defined globals, 196 outside the CryptoLab prefixes, 67 oracle symbols excluded, problems: 0`. Архив `static/libcryptolab.a` содержит те же 109 объектов и ни одного оракульного: `ar t` даёт единственное совпадение по слову «sodium» — собственный wrapper `cf_libsodium.c.obj` |
| check_static_link_selftest | negative-контроль предыдущего | PASS |
| check_foundation_selftest | negative-контроли классификации Foundation | PASS |
| check_infra_negative | negative-контроли самих гейтов, включая свежесть артефактов | PASS |
| stack_analysis | статический анализ стека библиотечных целей | NOT APPLICABLE в рабочих деревьях (`CRYPTO_STACK_USAGE:BOOL=OFF` в кэшах `build-found`, `build-off`, `build-m-clang-rel`, `build-m-ubsan`, `build-m-asan`); PASS в `build-m-su2` (`40/40 Test #40: stack_analysis ... Passed`, 3.88 с) |

Единственный FAIL — `check_portability` — объяснён и не закрыт решением
владельца по D-8 (sntrup1277). Он не ослабляется: гейт продолжает падать, а
находки перечисляться. Остальные FAIL-ы, которые встречались на промежуточных
этапах (ASan в harness, раздел 18), закрыты.

Числа этого раздела заменяют снимки 2026-12-05 и середины 2026-12-06 в разделах
16, 17, 22 и 35.5: там перечислены прогоны соответствующих этапов, а не текущее
состояние.

### 24.1 Пересчёт после уточнения D-5/D-8 (2026-12-06, вечером того же дня)

Владелец закрыл открытый вопрос по `check_portability` (см.
`audits/OWNER-DECISIONS-RD-2026-12-05.md`, пополнение 2026-12-06). Ядро
`sntrup1277/cryptoint` не изменялось; изменён только гейт — точная
классификация ASM-участков против пина
`tests/PQ_KERNEL_ASM_ALLOWANCE.json` — и добавлен независимый контроль
целостности ядер. Ни одно число таблицы 24 выше не «починено» задним числом:
оно было верным на момент замера.

| Гейт | результат после адаптации |
|---|---|
| check_portability | **PASS** — `checked 139 translation unit(s) in the active configuration (433 project source file(s) reached), 32 permitted assembler barrier(s), 200 permitted kernel assembler region(s) across 8 kernel file(s), 109 library object(s), problems: 0` |
| check_portability_selftest | **PASS** — добавлены контроли политики ядра: закреплённый скальный участок разрешён; незакреплённый → `KERNEL ASM REGION NOT PINNED`; файл без записи → `KERNEL ASM WITHOUT ALLOWANCE`; изменённый файл → `KERNEL ALLOWANCE REVOKED`; превышение кратности → `KERNEL ASM REGION COUNT`; вручную закрепленный SIMD-участок → `KERNEL ASM NOT SCALAR`; плюс контроли правила формы (все 57 закреплённых мнемоник принимаются, `movdqa`/`vpaddd`/`kmovq`/`.arch`/`vpclmulqdq`/`lock cmpxchg` отклоняются), самосогласованность пина и fail-closed на отсутствующем/пустом пине |
| check_kernel_integrity | **PASS** (новый) — `KERNEL_INTEGRITY_OK 176 file(s) under src/kernels byte-identical to 1efa11b8312e (tree e5b07dda2a147cc28b00e231eea9a6da3cc1ff68)` |
| check_kernel_integrity_selftest | **PASS** (новый) — контроли: чистое дерево; добавленный байт; подмена, скрытая `git commit --amend`; удалённый файл; добавленный untracked-файл; несовпадающий tree-id пина |
| verify_sha256 | **PASS** — без изменений (манифестные контрольные суммы ядер по-прежнему сходятся; ни один файл `src/kernels/**` не правился) |

Прогоны сюит после адаптации (те же деревья, `ctest -j 12`): `build-found`
41/41, `build-m-clang-rel` 41/41, `build-m-ubsan` 41/41, `build-m-asan` 41/41,
`build-m-su2` 42/42 (добавлен `stack_analysis`), `build-off` 16/16. Прирост
против таблицы 24 — две новые регистрации CTest плюс снимок, снятый после
`cmake -B` с актуальным `CMakeLists.txt`. Единственный FAIL раздела 24
(`check_portability`) снят не ослаблением гейта, а решением владельца о политике
плюс двумя новыми обязательными контролями.

## 25. Trust lock

Что закреплено и чем именно:

- Происхождение каждого импортного файла — `sha256` в
  `src/foundation/upstream/*/FOUNDATION_MANIFEST.json` (170 записей на
  2026-12-06, из них 13 компонентов слоя плюс оракульные манифесты в
  `tests/oracle/*/ORACLE_MANIFEST.json`) плюс ревизия upstream; проверяется
  `verify_foundation.py` на каждой сборке, а `--provenance` пересчитывает
  upstream-хэши из закреплённого архива, а не из манифеста.
- PQ-ядро — `src/kernels/EXTRACTION_MANIFEST.json`: дерево FINAL, 559 файлов,
  SHA-256 списка `c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164`;
  в проде 171 файл (mlkem1024 35, mldsa87 35, sntrup1277 101); проверяется
  `verify_sha256.py`.
- Патчи — `src/foundation/upstream/*/PATCHES/*` (23 диффа на 2026-12-06: 18
  `.diff` и 5 `.patch`; последние — `CL-SODIUM-01…08` для RD-6) с парой хэшей `sha256_upstream`/`sha256_final` и
  воспроизведением через `git apply -p1` на непропатченной копии из архива.
- Собственный код — фиксированный набор целей сборки; никаких runtime-
  подключений, `dlopen`, auto-dispatch (гейт `verify_foundation` ловит и
  SIMD/`__attribute__((target))`/диспетчеризацию по CPU).
- Тесты — публичные векторы лежат рядом с тестами, а исходные `.rsp`/`.pdf`
  — в `tests/foundation/data/*/`; хэши оригиналов записаны в шапках
  заголовков.

Границы trust lock: он закрепляет происхождение кода, но не утверждения о
стойкости и не CT-свойства upstream-реализаций.

---

## 26. Матрица применимости тестов

| Класс проверок | собственный код | импортный код | PQ-ядро |
|---|---|---|---|
| KAT/векторы через реестр | PASS | PASS (через wrapper) | PASS |
| границы аргументов, scrub, error-paths | PASS | PASS на границе wrapper↔ядро | PASS |
| streaming vs one-shot эквивалентности | PASS | PASS | NOT APPLICABLE |
| запрет аллокаций | гейт (строгий) | NOTE (разрешено D-0) | NOTE |
| запрет потоков/abort/exit/setjmp/dlopen | гейт | гейт | гейт |
| отсутствие изменяемых глобалов/TLS | гейт | гейт | гейт |
| два экспорта | гейт | гейт | гейт |
| ASan/UBSan | PASS | PASS | PASS |
| CT-аудит | NOT RUN | NOT RUN | INHERITED (отчёты кампании) |
| дифференциальный oracle | PASS для 7 записей реестра (6 операций через Monocypher, RD-1; `crc64-xz` через XZ, RD-8), NOT RUN для остальных | — | PASS (65 проверок) |
| stack usage | PASS (`stack_analysis`) | PASS | PASS |

---

## 27. Триггеры ревалидации

Повторный прогон обязателен при:

- изменении любого файла `src/foundation/**`, `include/crypto.h`,
  `src/crypto.c`, `src/adapters/**`, `src/random.c` — полная матрица раздела 16;
- смене ревизии любого upstream — `verify_foundation` + KAT-набор этого
  компонента + ASan/UBSan;
- появлении нового patch-файла — тот же набор плюс ручная вычитка диффа;
- изменении классификации в `check_noalloc.py` или путей сборки —
  `check_infra_negative` и `check_foundation_selftest` как первые;
- добавлении любой записи в реестр — её suite + `check_exports` + `check_globals`;
- переходе на другой компилятор/платформу — матрица целиком, и отдельно
  подтверждение `-lbcrypt`/пути RNG;
- загрузке Monocypher (D-3) — раздел 20 переходит из NOT RUN в PASS только
  после прогона дифференциальных проверок.

---

## 28. Команды выборочного тестирования

```sh
cmake -S . -B build-found -G Ninja -DCMAKE_C_COMPILER=F:/System/mingw64/bin/gcc.exe \
      -DCRYPTO_FOUNDATION=ON
cmake --build build-found
ctest --test-dir build-found -L foundation              # 18 тестов Foundation
ctest --test-dir build-found -L crc                     # 3 теста (набор, гейт, оракул)
ctest --test-dir build-found -L oracle                  # 2 теста (Monocypher, XZ CRC-64)
ctest --test-dir build-found -L hacl_keccak             # один компонент
ctest --test-dir build-found -L tier0                   # инфраструктура и гейты
ctest --test-dir build-found -L pq                      # только PQ, без Foundation
ctest --test-dir build-found -R "check_noalloc|verify_foundation" --output-on-failure
ctest --test-dir build-found -L foundation -L tier2     # тяжёлые проверки
sh .scratch/matrix.sh                                   # полная матрица раздела 16
```

Ручной прогон одного файла без CMake (для отладки):

```sh
F:/System/mingw64/bin/gcc.exe -std=c17 -Wall -Wextra -pedantic-errors -O1 \
  -Iinclude -Isrc -Isrc/foundation/wrappers/hacl -Isrc/foundation/wrappers/xkcp \
  -Itests/foundation/data/xkcp tests/foundation/test_hacl_keccak.c \
  build-found/static/libcryptolab.a -lbcrypt -o .scratch/regw/t_kk.exe
```

---

## 29. Влияние на существующий PQ-слой

- `src/kernels/**` не тронут ни на один байт (171 файл, PASS гейта
  `verify_sha256`);
- ни один из 23 диффов не относится к PQ;
- `src/crypto.c` вырос массивом реестра: 3 PQ-записи остались на своих местах
  и с теми же дескрипторами, добавлены 58 Foundation-записей;
- `src/random.c` изменён в объёме, который не меняет поведение PQ-ядер
  (системный RNG как запись реестра + тот же OS-путь);
- три PQ-suite (`test_crypto`, `test_kat_mlkem`, `test_kat_mldsa`) и
  `test_differential` (65 проверок) проходят в тех же конфигурациях, что и до
  начала работ;
- кампания SLH-DSA не затрагивалась: ни один её скрипт, артефакт или запуск не
  менялся и не запускался.

---

## 30. Изменения документации

- `README.md` — область действия контракта (D-0), список
  «Verified configurations» (включая Foundation-матрицу), требования
  статической линковки;
- `AGENTS.md` — правила репозитория: скоуп контракта, классификация гейтов по
  пути, что НЕ было пересмотрено;
- `LICENSE` (Apache-2.0, D-1), `THIRD_PARTY_NOTICES.md` — тексты лицензий и
  attribution по всем 12 импортированным компонентам Foundation плюс три
  тестовых оракула (Monocypher, XZ CRC-64, libsodium AEGIS-256); в
  §2 добавлено разделение «imported / planned» и исправлено описание того, что
  именно решает `verify_foundation.py` по D-8 (текстовый флаг против вердикта
  `check_portability.py` на активной конфигурации);
- 2026-12-06, RD-5: в `THIRD_PARTY_NOTICES.md` строки `libsodium` и `AEGIS`
  переписаны на полные 40-символьные SHA и дайджесты коммит-архивов (раньше
  AEGIS-строка называла отвергнутый кандидат `jedisct1/libaegis@f26dfc4abaf3`,
  теперь — импортированный `aegis-aead/aegis-bitsliced@1ac46c4868b749d6…`),
  лицензия libsodium исправлена на ISC (в тексте было Apache-2.0 по памяти),
  добавлены абзацы про aegis-оракул и про импортированный aegis-bitsliced;
  в `README.md` `aegis-256` добавлен в строку `aead`, из «Still BLOCKED» снят,
  и зафиксировано, что набор принимаемых длин тега замкнут `{16, 32}`;
в `audits/STAGE4-RD456-RESEARCH-2026-12-05.md` §2.2 добавлена поправка про
  реальное include-замыкание;
- 2026-12-06, RD-6: `README.md` — `xchacha20` добавлен в строку `cipher`,
  `xchacha20-poly1305` — в `aead`, снят «Still BLOCKED», добавлен абзац про
  64-битный блочный счётчик, единственный размер тега и отказ
  overlap; `THIRD_PARTY_NOTICES.md` — строка libsodium переписана на два
  измеренных архива (один коммит, 120 байт разницы) с объяснением,
  почему пин — blob-идентичность, добавлен абзац привозного
  компонента; шесть 12-символьных сокращений SHA в таблице заменены
  полными значениями из манифестов; в `tests/oracle/libsodium-aegis/ORACLE_MANIFEST.json`
  исправлен перевернутый дайджест архива и `collision_note` переписан
  на измерение после RD-6; в `tests/oracle/monocypher/ORACLE_MANIFEST.json`
  обновлены вторая сторона линковки, строка `chacha20-extended-nonce`
  и `owner_decision`; в `tests/foundation/test_oracle_monocypher.c` снято
  устаревшее утверждение, что варианты `djb`/`x` не нужны реестру;
- `include/crypto.h` — contract-комментарии, в том числе формулировка
  caller-owning и отсутствия аллокаций со стороны API;
- отчёты этапа: `audits/PREFLIGHT-FOUNDATION-2026-12-05.md`,
  `audits/FOUNDATION-GROUPS-2026-12-05.md`,
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md`,
  `audits/FOUNDATION-SOURCE-GAPS-2026-12-05.md`, этот отчёт.

---

## 31. Известные ограничения

- CT-утверждения для Foundation не измерены: есть только структурные
  аргументы (раздел 21).
- Дифференциальный oracle покрывает 10 записей реестра (из 58 Foundation-ID,
  61 всего): восемь через
  Monocypher (шесть по RD-1 и `xchacha20` с `xchacha20-poly1305` по RD-6),
  `crc64-xz` через XZ (RD-8) и `aegis-256` через soft-бэкенд libsodium (RD-5) —
  раздел 20 с поправкой, разделы 35.5 и 35.6. Остальные 48 Foundation ID
  остаются без внешней сверки; это главная брешь в покрытии.
- Проверка утечек не выполняется (LSan на Windows нет); OOM-пути собственного
  кода не существует, но upstream-пути с аллокациями под утечки не проверялись.
- Linux-путь (`getrandom`) не исполнялся: нет WSL/Docker на хосте, только
  компиляция по конструкции `#error`-страховки.
- Производительность не измерялась: битслайс AES, portable BLAKE3 и raw-state
  Keccak-стрим заведомо медленнее SIMD-вариантов; это сознательная цена D-8.
- Формат `argon2id`-кодирования — v19; v16 совместимость только на чтение
  (проверяется тестом).
- Реестр неизменяемый: добавление алгоритма всегда пересобирает библиотеку.

---

## 32. Оставшиеся решения владельца

Ничего из этого не реализовано по собственной инициативе:

1. ~~`sha512-224`, `sha512-256` — подтверждение наличия инстансов~~ — закрыто
   RD-3 и исполнено на стадии 4 (2026-12-05): обе позиции исключены из
   планируемого состава, и изменение внесено в матрицу §5, в таблицу статуса по
   registry ID, в §1, в «Итог», в `README.md`, в
   `audits/FOUNDATION-BLOCKERS-2026-12-05.md` (§8.3) и в
   `audits/FOUNDATION-SOURCE-GAPS-2026-12-05.md` (§3). Остальные SHA-2 и SHA-3
   не тронуты: `sha224`, `sha256`, `sha384`, `sha512`, `sha3-*`, `shake*`
   остаются INTEGRATED как прежде.
2. ~~`crc32c` — выбор источника~~ — закрыто RD-7: таблица получается
   собственным детерминированным генератором с фиксацией параметров и
   SHA-256 результата; реализация выполнена (стадия 3, раздел 35.3). Источник
   значений `crc64-xz` закрыт тем же этапом по RD-8 (раздел 35.4).
3. ~~`xchacha20`, `xchacha20-poly1305`~~ — закрыто RD-6 (вариант B, решение
   владельца 2026-12-06): изолированный импорт выполнен без `sodium_init()`,
   без скрытой глобальной инициализации и без runtime-dispatch (раздел 35.6).
   Собственная реализация не писалась. Открытым по этой позиции
   остаётся только CT-аудит (раздел 35.6).
4. SipHash — оставить veorq/SipHash или взять другой источник. Открыто,
   RD-решения нет.
5. ~~`xxh32`, `xxh64` — guarded-SIMD против байт-идентичности (конфликт D-7/D-8)~~ —
   закрыто 2026-12-05: RD-2 утверждает импорт, исправленная D-8 требует портативный
   скалярный путь в активной конфигурации, а не правку upstream-файла;
   `-DXXH_VECTOR=XXH_SCALAR` даёт именно это. Остаётся открытый лицензионный
   вопрос о происхождении KAT-чисел (FOUNDATION-BLOCKERS, заметка про xxHash).
6. ~~`aes-*-gcm-siv` — RD-4 утверждает исследование upstream (переносимый
   скалярный путь, отсутствие secret-dependent table lookups, RFC 8452,
   проверяемое происхождение); вариант «реализовать на уже импортированных
   AES+GCM» RD-4 запрещает. Не найдено — исключить оба.~~ — закрыто решением
   владельца RD-4 от 2026-12-06: источник не найден, `aes-128-gcm-siv` и
   `aes-256-gcm-siv` исключены, собственной реализации нет; статусы матрицы §5
   и таблицы статуса переведены в EXCLUDED; полный KAT RFC 8452 зафиксирован
   как невоспроизведённый (STAGE4-RD456-RESEARCH §1, BLOCKERS §8.1).
7. ~~`aegis256` — RD-5 утверждает исследование существующих переносимых
   constant-time реализаций~~ — закрыто RD-5 (2026-12-06): импорт
   `aegis-aead/aegis-bitsliced`, собственной реализации нет; уточнение владельца
   про NIST SP 800-232 сохранено (он относится к Ascon, а не к AEGIS). Открытым
   по этой позиции остаётся только CT-аудит (раздел 35.5).
8. ~~Monocypher (D-3) — разрешение на загрузку исходника~~ — закрыто RD-1:
   импорт выполнен как тестовый oracle (`tests/oracle/monocypher/`,
   `ORACLE_MANIFEST.json`, коммит `e6f7224`), в поставляемую библиотеку
   символы не попадают.
9. `rapidhash` — закрыто RD-9 (2026-12-05): импорт тега `rapidhash_v3`, HEAD
   не используется, семантика зафиксирована векторами (раздел 35.2).
10. Push — по-прежнему запрещён и не выполнялся. Коммиты разрешены RD-12 и
   выполнены: `1efa11b` (baseline), `27f35f9` (RD-14), `9297797` (гейт D-8),
   `e6f7224` (RD-1), `e0bd1db` (RD-2), `20b0ee1` (RD-9), `f3796b4` (RD-7),
   `567e3dc` (RD-8), `35619a4` (RD-3, документально),
   `2292077`/`600cb57` (стадия 4, исследование RD-4 и пробы),
   `62f64cc` (отметка о решениях RD-4…RD-6),
   `5cdb906`/`db6aa67` (RD-5, код и документация). RD-6 оформляется двумя
   отдельными логическими коммитами той же схемы: код+манифесты, затем
   документация.
11. ~~`CRYPTO_TEST_ORACLE_MONOCYPHER` по умолчанию `OFF` (наследие RD-1)~~ —
   закрыто решением владельца 2 (2026-12-06): дефолт `ON` при включённой
   тестовой инфраструктуре. Проверено свежими конфигурациями:
   `cmake -B .scratch/g4/probe-on -DCRYPTO_FOUNDATION=ON` даёт
   `CRYPTO_TEST_ORACLE_MONOCYPHER:BOOL=ON` и регистрирует
   `test_oracle_monocypher` вместе с `test_oracle_libsodium_xchacha`, а
   конфигурация без Foundation печатает
   `CRYPTO_TEST_ORACLE_MONOCYPHER=ON has no effect without CRYPTO_FOUNDATION=ON
   (its suites drive Foundation registry entries); the oracle is not built in
   this configuration.` и не регистрирует ни одного oracle-теста (`build-off` —
   14 тестов). Оракулы остаются только в тестовой подсистеме: в
   `static/libcryptolab.a` нет ни одного оракульного объекта (раздел 24).
   Существующие деревья, сконфигурированные до смены дефолта, сохраняют
   кэшированное `OFF` — это замечено на `build-m-su` и не является дефектом
   гейтов.

---

## 33. Количество импортированных строк

`.c` + `.h` под `src/foundation/upstream/`: **50 557 строк в 151 файле**
(пересчёт 2026-12-06 после RD-6 физическими строками; License-файлы и манифесты
не входят в подсчёт кода; до RD-5 было 45 645 в 112, после RD-5 — 47 697 в 121).

| Компонент | файлов | строк |
|---|---|---|
| libsodium | 30 | 2 860 |
| bearssl | 25 | 18 704 |
| hacl | 35 | 9 923 |
| xxhash | 2 | 7 570 |
| argon2 | 12 | 3 256 |
| xkcp | 13 | 2 065 |
| aegis | 9 | 2 052 |
| blake3 | 4 | 1 217 |
| blake2 | 4 | 1 095 |
| rapidhash | 1 | 574 |
| ascon | 9 | 561 |
| libcrc | 5 | 473 |
| siphash | 2 | 207 |

`libcrc` — 5 файлов (precalc.c, precalc.h, crc32_table.c, crc64_table.c,
checksum.h), импортированные RD-7 как Development-time генератор таблицы; ни
один не компилируется в состав библиотеки, поэтому в `build-foundation` нет ни
одного libcrc-объекта, а `check_portability` перечисляет их как «imported
source(s) not part of this configuration» (3 файла, находок 0).

Отдельно PQ-импорт (без изменений, для полноты картины): 171 файл в
`src/kernels/**`.

RD-6 добавляет компонент `libsodium`: 8 `.c` (1 216 строк после восьми патчей,
1 238 до них) + 22 заголовка include-замыкания (1 644) = 30 файлов / 2 860 строк
кода плюс `LICENSE` (18 строк) вне подсчёта. Это первый случай, когда libsodium
попадает в `src/foundation/upstream/`: раньше он лежал только как тестовый оракул
AEGIS-256. RD-8 не добавляет ни одного компонента в `src/foundation/upstream/`. RD-5
добавляет: `aegis` — 9 исходников / 2 052 строки (2 `.c` + 7 заголовков), плюс
`LICENSE` 23 строки, не входящая в подсчёт кода. Исходники libsodium для
AEGIS-256 лежат только в тестовой подсистеме, `tests/oracle/libsodium-aegis/`
(3 `.c` + 12 заголовков = 2 045 строк плюс `LICENSE`), в таблицу выше не входят и
ни в одну цель сборки библиотеки не попадают (раздел 35.5).
Исходники XZ для CRC-64 лежат только в тестовой подсистеме,
`tests/oracle/xz-crc64/`: `crc64_small.c` (57 строк) и `crc64_table_le.h`
(523 строки) — байт-идентичные upstream-файлы, 580 строк кода upstream; рядом
лежат собственный шим `check.h` (44 строки), `COPYING.0BSD` и
`ORACLE_MANIFEST.json`. Ни один из этих файлов не входит ни в одну цель сборки
библиотеки. В счётчиках §34 они не учтены: копия upstream — не собственный код,
а `check.h` лежит вне пяти перечисленных там слоёв; из RD-8 в §34 попадают
только `tests/foundation/test_oracle_xz_crc64.c` (163 строки) и рост
wrapper/API-слоёв.

---

## 34. Количество собственных строк

Пересчёт 2026-12-06 после решений владельца 1–10 физическими строками;
`tests/foundation/*.c` —
это 14 Foundation-наборов плюс `test_cf_util` плюс четыре oracle-набора
(Monocypher, XZ CRC-64, libsodium AEGIS-256 и libsodium XChaCha).

| Слой | файлов | строк |
|---|---|---|
| `src/foundation/wrappers/**` | 48 | 10 197 |
| `src/foundation/common/**` | 2 | 220 |
| `include/crypto.h`, `src/crypto.c`, `src/random.c`, `src/adapters/**` | 8 | 2 446 |
| `tests/foundation/*.c` | 19 | 13 088 |
| `tests/*.py` (гейты) | 10 | 4 594 |
| **итого собственного кода** | **87** | **30 545** |

Строка гейтов выросла с 9 файлов / 3 861 строк до 10 / 4 594: добавлен
`tests/gate_artifacts.py` (решение 6 — проверка свежести объектов и плана
сборки), а `tests/check_portability.py` вырос из-за контроли закрытия
(решение 1).

Вне этих пяти слоёв лежат собственные генераторы данных под
`tests/foundation/data/`: `crc/gen_crc_tables.py` (387 строк, RD-7/RD-8),
`rapidhash/gen_rapidhash_vectors.py` (282 строки, RD-9) и
`aegis/gen_aegis_vectors.py` (339 строк, RD-5) — 3 файла, 1 008 строк.
Они не компилируются и не входят ни в один из перечисленных слоёв;
`check_crc_tables` запускает первый из них как гейт CTest.

Прирост RD-8 к таблице выше: wrapper +1 файл / +414 строк (`cf_crc64_xz_table.h`
301 новый, `cf_crc.c` 219 → 321, `cf_crc.h` 73 → 84; всего 8 712 → 9 126),
реестр +20 (`src/crypto.c`), тесты +294 (`test_crc.c` 561 → 692,
`test_oracle_xz_crc64.c` 163 новый). Итог собственного кода: 74 → 76 файлов,
25 346 → 26 074 строк.

Прирост RD-5: wrapper +3 файла / +443 строки (`cf_aegis.c` 229, `cf_aegis.h` 162,
`cf_aegis_namespace.h` 52; 9 126 → 9 569), реестр +20 (`src/crypto.c`, запись
`aegis-256`), тесты +1 168 (`test_aegis.c` 726 и
`test_oracle_libsodium_aegis.c` 442), гейты +41 (`check_portability.py`,
`REAL_BUILD_CONTROLS`), отдельно генератор векторов 339 строк. Итог собственного
кода: 76 → 81 файл, 26 074 → 27 746 строк.
Прирост RD-6: wrapper +3 файла / +628 строк (`cf_libsodium.c` 317,
`cf_libsodium.h` 156, `cf_libsodium_namespace.h` 155; 9 569 → 10 197), реестр
+50 (`src/crypto.c`, две записи), тесты +1 385 (`test_libsodium.c` 1 019 и
`test_oracle_libsodium_xchacha.c` 366; 11 700 → 13 088), гейты +0: RD-6 не
потребовал ни новой проверки в гейтах, ни новой классификации —
существующих `check_globals` / `check_noalloc` / `check_static_link` /
`check_portability` хватило, и все они проходят. Итог собственного
кода: 81 → 86 файл, 27 746 → 29 812 строк; после раунда решений владельца
1–10 — 87 файл / 30 545 строк (раздел 34). Вне пяти слоёв
остаются артефакты векторов `tests/foundation/data/libsodium/`:
собственный генератор `gen_xchacha_vectors.py` (435 строк),
сгенерированный `kat_xchacha.h` (88 строк) и два текста
спецификации (1 025 + 194 строк, перенесены дословно).

---

## 35. Полный список изменённых файлов

Изменённые (14, все — правка собственного кода и документации):
`.gitignore`, `CMakeLists.txt`, `README.md`, `include/crypto.h`,
`src/crypto.c`, `src/random.c`, `tests/check_globals.py`,
`tests/check_noalloc.py`, `tests/test_crypto.c`, `tests/test_infra_negative.py`,
`tests/test_kat_mldsa.c`, `tests/test_kat_mlkem.c`, `tests/test_rng_fail.c`,
`tests/test_threads.c`.

Новые (не отслеживаются Git, потому что commit не делался):
`AGENTS.md`, `LICENSE`, `THIRD_PARTY_NOTICES.md`,
`tests/check_static_link.py`, `tests/verify_foundation.py`,
`tests/static_link_baseline.json`, `audits/*FOUNDATION*` (4 файла + этот
отчёт), весь `src/foundation/` (175 файлов), весь `tests/foundation/`
(35 файлов). Всего новых файлов: 223 с учётом каталогов документации.

### 35.1 Состояние дерева после baseline-коммита (импорт xxHash, RD-2)

Разделы 35 и 36 выше описывают состояние на момент написания отчёта (до
коммита `1efa11b`) и оставлены как историческая запись. Для импорта xxHash
замерено заново 2026-12-05:

- новые файлы (8): `src/foundation/upstream/xxhash/FOUNDATION_MANIFEST.json`,
  `LICENSE`, `xxhash.c`, `xxhash.h`; `src/foundation/wrappers/xxhash/cf_xxhash.c`,
  `cf_xxhash.h`; `tests/foundation/data/xxhash/cf_xxh_vectors.h`;
  `tests/foundation/test_xxhash.c`;
- изменённые файлы (10): `CMakeLists.txt`, `README.md`, `THIRD_PARTY_NOTICES.md`,
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md`, этот отчёт, `src/crypto.c`,
  `tests/check_portability.py`, `tests/static_link_baseline.json`,
  `tests/test_crypto.c`, `tests/verify_foundation.py`;
- счётчики разделов 1, 3, 33 и 34 пересчитаны скриптом по живым файлам, а не
  увеличены арифметически.

### 35.2 Импорт rapidhash v3 (RD-9, 2026-12-05)

- новые файлы (8): `src/foundation/upstream/rapidhash/FOUNDATION_MANIFEST.json`,
  `LICENSE`, `rapidhash.h`; `src/foundation/wrappers/rapidhash/cf_rapidhash.c`,
  `cf_rapidhash.h`; `tests/foundation/data/rapidhash/gen_rapidhash_vectors.py`,
  `cf_rapidhash_vectors.h`; `tests/foundation/test_rapidhash.c`;
- изменённые файлы (7): `CMakeLists.txt`, `README.md`, `THIRD_PARTY_NOTICES.md`,
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md`, этот отчёт, `src/crypto.c`,
  `tests/test_crypto.c`.

Пин и происхождение (RD-9 требует именно v3, не HEAD): тег `rapidhash_v3`,
коммит `bc4b4baa48a15ff52ff4725e1ccdcda62815221c`, bundle
`rapidhash-v3.tar.gz` (119 356 байт, SHA-256
`b5cfa9d75466acae11704504852b752da2789732cdcfb0666999b2d1a53e97ff`), корень
архива `rapidhash-bc4b4baa…`. `verify_foundation.py --provenance` пересчитывает
файлы из bundle: «PROVENANCE rapidhash: bundle verified, 2 upstream file(s)
match», `provenance problems: 0`. Импортированы `rapidhash.h` (21 391 байт,
574 строки, SHA-256 `807874ee…`) и `LICENSE` (1 056 байт, `66bd6460…`); и то и
другое байт-в-байт. `secret.h`, `old_version/rapidhashV1.h`, `bench/`,
`collisions/` не импортированы.

D-8 (исправленная): в файле нет ни одного токена `__asm`, `_mm*`, `__AVX*`,
`immintrin`, `arm_neon`, `altivec`, `target("` и ни одного запроса CPU —
замер grep'ом по импортированному файлу даёт 0; `<intrin.h>` и `_umul128`
стоят под `#if defined(_MSC_VER)` и ветка отбрасывается препроцессором.
Заголовок компилируется внутри wrapper-TU без предупреждений при
`-std=c17 -O2 -Wall -Wextra -pedantic-errors` на GCC 16.2 и clang 23.1.5,
поэтому отдельного upstream-объекта нет. `compile_commands.json` в
`build-foundation` и `build-m-clang-rel` не содержит ни одного `RAPIDHASH_*`
определения: активная конфигурация — ветка дефолтов заголовка
(FAST + COMPACT). `check_portability` после импорта: 116 транслируемых
единиц, 96 объектов, 31 разрешённый барьер, 1140 находок — ровно то же число
и те же файлы, что до импорта; rapidhash добавляет 0 находок и 0 барьеров.

D-7: не требуется. `RAPIDHASH_INLINE` = `static RAPIDHASH_ALWAYS_INLINE`,
`RAPIDHASH_CONSTEXPR` = `static const`, поэтому `nm --extern-only
--defined-only` по `cf_rapidhash.c.obj` перечисляет только
`cf_rapidhash_hash` и `cf_rapidhash_hash_seeded`; `cf_` уже в
`allowed_prefixes`, новая запись в `tests/static_link_baseline.json` не нужна.

D-0: в заголовке нет токенов `malloc`/`calloc`/`realloc`/`free(`/`aligned`
(замер: 0). Единственная библиотечная зависимость — `memcpy`.

Векторы (RD-9: «семантика результатов, включая сообщения длиннее 112 байт,
зафиксирована в тестовых векторах»). Upstream-корпуса KAT нет — ни в
`rapidhash.h`, ни в README, ни в `bench/`, ни в `collisions/` не встречается
ни одного ожидаемого значения (проверено поиском по всем членам bundle),
поэтому векторы порождены собственным генератором
`gen_rapidhash_vectors.py` — чистой целочисленной реализацией
`rapidhash_internal` по импортированному заголовку. Corpus: 49 длин × 5 сидов
= 245 строк, SHA-256 файла `b77886d5a755059867459abc0fb56b65b4809d9d94eab2d5798f7bfd79b02e50`.
Независимость проверки: те же 245 пар посчитаны импортированным заголовком в
четырёх конфигурациях — GCC с `__int128`, GCC с определённым
`__SIZEOF_INT128__` (то есть 32-битная декомпозиция умножения), clang с
`__int128`, clang с fallback; расхождений 0, и все четыре совпадают с Python.
Границы в наборе: 112/113 (вход в блок-цикл, хвост читается через границу
блока), 224/225 и 336/337 (границы выхода цикла), до 2367 байт.
Замер против HEAD (`1ae7842f…`, файл 21 261 байт / 568 строк, SHA-256
`de0a6acd…`): дайджесты совпадают на всём корпусе, включая >112 байт;
отличия HEAD — `#pragma once`, guard-обёртки вокруг аккумуляторов и
перестроенный unrolled-блок. Пин v3 остаётся требованием происхождения, а не поведенческим;
это записано в `license`-поле манифеста, а не подано как различие результатов.

Тест `test_foundation_rapidhash`: 654 проверки, секции descriptor, anchors,
known-answer table (245 строк), 112-byte boundary, bounds, negative cases,
aliasing. Проходит во всех восьми деревьях проверки: GCC default
(`build-foundation`), GCC Release, GCC Debug, Clang Release, Clang Debug,
Clang UBSan, Clang ASan и GCC stack-usage — в каждом 654/654. `bounds` проверяет инвариант ширины чтения поведенчески (байты вокруг
сообщения меняются, дайджест стоит) на 39 длинах, потому что harness-класс не
может аллоцировать, и точных по размеру кучных буферов ASan не даёт.
Stack-usage по `cf_rapidhash.c.su` в `build-m-su`: `cf_rapidhash_hash` 112
байт, `cf_rapidhash_hash_seeded` 128 байт, обе `static`; гейт `stack_analysis`
в этом дереве проходит.

Что не проверено: независимого аудита upstream нет; внешних KAT нет; CT-аудит
для класса N не проводился; Linux-конфигурация не собиралась.

---

### 35.3 Контрольные суммы crc32/crc32c (RD-7, 2026-12-05)

Уточнения владельца к RD-7 выполнены в той формулировке, в которой были
утверждены: таблица CRC-32 получена исходной программой `precalc` из libcrc на
пин-ревизии, но только на этапе разработки; в состав библиотеки входит
собственный модуль C17 со `static const` таблицей; воспроизводимость доказывается
двумя независимыми путями (запуск `precalc` и собственный детерминированный
генератор на Python); объекты генератора в продуктовую библиотеку не попадают.

- новые файлы (9): `src/foundation/upstream/libcrc/` (6 файлов: `precalc.c`,
  `precalc.h`, `crc32_table.c`, `crc64_table.c`, `checksum.h`, `LICENSE`) +
  `FOUNDATION_MANIFEST.json`; `src/foundation/wrappers/crc/cf_crc.c` (219
  строк), `cf_crc.h` (73), `cf_crc32_table.h` (65), `cf_crc32c_table.h`
  (61);
  `tests/foundation/data/crc/gen_crc_tables.py` (337) и
  `tests/foundation/test_crc.c` (561).
- изменённые файлы (6): `CMakeLists.txt`, `src/crypto.c`,
  `tests/test_crypto.c`, `README.md`, `THIRD_PARTY_NOTICES.md` + этот отчёт и
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md`.

Происхождение: `lammertb/libcrc`, ревизия
`7719e2112a9a960b1bba130d02bebdf58e8701f1` (`git describe` = `v2.0-34-g7719e21`,
2021-04-21), лицензия MIT, bundle `.scratch/g3/crc/libcrc.tar.gz` (27 297 байт,
SHA-256 `7132970cbf93b36b…`). `verify_foundation.py --provenance` перечитывает
файлы из bundle: «PROVENANCE libcrc: bundle verified, 6 upstream file(s)
match», `provenance problems: 0`. Все 6 файлов байт-в-байт равны blob'ам
`git cat-file -p <rev>:<path>` (архивные пути `precalc/*`, `include/checksum.h`).
Важная поправка, записанная в манифест: рабочее дерево клона на этой машине имеет
CRLF из-за глобального `core.autocrlf=true`, поэтому сверка по клону даёт
другие дайджесты; источником байт-идентичности является архив GitHub и blob
репозитория, а не checkout.

Генератор `gen_crc_tables.py` (режимы `write|check|selftest`): `selftest`
воспроизводит каталожные check-значения `123456789` для CRC-32 (`0xCBF43926`),
CRC-32C (`0xE3069283`) и CRC-64/XZ (`0x995DC9BBDF1939FA`), а также
`crc64-xz` slice0[1] = `0xB32E4CBE03A75F6F`; `check` сравнивает заголовки на
диске с перегенерированными (байт-в-байт) и с внешней эвиденцией:
`--precalc .scratch/g3/crc/gentab32.inc` → «PRECALC ok: 256/256 CRC-32 values
equal the imported generator», `--xz-table tests/oracle/xz-crc64/crc64_table_le.h`
→ «XZTABLE ok: 1024/1024 CRC-64/XZ values equal the pinned file».
Канонический дайджест значения (то, что RD-7 называет «SHA-256 результата») —
SHA-256 по little-endian сериализации слов таблицы: crc32
`12f3e0576d447eb37b36d82b…29d4c86`, crc32c
`80e69247cbc7e738ecdb10a5…ffb212f`. Оба записаны в шапке соответствующего
заголовка и повторно проверяются из C (см. ниже).

Гейт зарегистрирован в CTest как `check_crc_tables` (метки
`foundation;crc;tier1`) и вызывает `gen_crc_tables.py check --only crc32,crc32c`
(в RD-8 суффикс `--only` убран, гейт покрывает все три таблицы — §35.4)
без внешних файлов-эвиденций, поэтому падает на любом дрейфе заголовка; физическая
проверка сделана — в `cf_crc32c_table.h` изменён регистр одного слова в шапке,
гейт `FAILED` (текст шапки входит в сравнение), после восстановления `CHECK_PASS`.
CRC-32C в libcrc отсутствует (замер по пин-дереву: `castagnoli|crc32c|0x82f63b78|1EDC6F41`
— 0 совпадений; единственный 32-битный полином `CRC_POLY_32 = 0xEDB88320`,
`include/checksum.h:52`), поэтому таблица crc32c выводится только генератором, а её
происхождение — параметры в шапке заголовка (poly `0x1EDC6F41`, reflected
`0x82F63B78`, init = xorout = all-ones, refin = refout = 1) плюс дайджест.
Отдельно зафиксировано, что `crc64_table.c` libcrc реализует CRC-64/WE, а не
CRC-64/XZ: файл нужен только чтобы `precalc` собирался (ссылка на
`init_crc64_tab`), и он не является источником таблицы RD-8.

Wrapper (`cf_crc.c`): один общий reflected-ход `(reg >> 8) ^ tab[(reg ^ byte) &
0xFF]`, две таблицы, один-шот и потоковый режим. Потоковое состояние хранит
*финализированное* значение (`crc = ~fold(~crc, part) ^ all_ones`), поэтому
произвольная нарезка равна одному вызову; тот же контракт, что у
`lzma_crc64(buf, size, crc)`. Контекст 16 байт, выравнивание 4, `_Static_assert`
на размере и на длине таблицы; тег `magic` (`"CRCR"` + вариант алгоритма)
отделяет чужой контекст (`CRYPTO_ERR_CONTEXT`), флаг `FINALIZED` запрещает
update/finalize после финализации. Алокаций, глобалов, потоков и `exit()` нет;
`ctx_clear` затирает CF_*_CTX_SIZE байт. Код собственный, C17,
`-pedantic-errors`, собирается без предупреждений GCC 16.2 и clang 23.1.5.

Реестр: две записи `crc32`, `crc32c` типа `CRYPTO_ALG_CHECKSUM`,
`.capabilities = ONESHOT | STREAMING`, пять ops; `crypto_crc_params` — полиномы
`0x04C11DB7`/`0x1EDC6F41`, init = xorout = `0xFFFFFFFF`, width 32,
refin = refout = 1, check `0xCBF43926`/`0xE3069283`. Записи защищены
`CRYPTO_FOUNDATION`; `CRYPTO_FOUNDATION_ALGS` 52 → 54, всего в реестре 57.

Проверка таблиц вшиты в набор, а не вынесены в отдельный скрипт: `test_crc.c`
включает оба заголовка (они `static const`, символа не появляется), заново
выводит все 256 слов каждого из полинома дескриптора и хеширует little-endian
сериализацию *лежащих в заголовке* слов через `sha256` из самого реестра,
сравнивая с закреплённым дайджестом. Отрицательная контрольная проверка
выполнена физически: в `cf_crc32c_table.h` изменён один младший разряд слова
`[1]` → набор падает на 23 проверках, среди них
`crc32c table[1] = F26B8302, polynomial gives F26B8303` и
`crc32c table digest 511cbb53… != pinned`; после восстановления файла
`gen_crc_tables.py check` снова даёт `OK`, а `ctest` — зелёный результат.
Счёт набора: 1 666 проверок, секции descriptors / anchors / bitwise cross-check
/ frozen tables / streaming / negative; проходит во всех девяти
Foundation-деревьях (GCC default, GCC Rel/Debug, Clang Rel/Debug, UBSan, ASan,
stack-usage, RNG-fail) и в 29/30 CTest везде единственный FAIL — прежний
`check_portability` (1140 находок sntrup1277, открытое решение владельца).
`check_noalloc`: 118 объектов, own-класс 25, находок 0. `check_portability`:
118 транслируемых единиц, libcrc добавляет 0 находок и 0 барьеров, 3 файла —
NOTE «not part of this configuration». `verify_foundation.py`: 11 компонентов,
129 файлов, problems 0.

Что не проверено: прогонов на Debian нет (стадия 6, RD-13); CT-анализ для
класса N не проводился — контрольные суммы не являются секретом и не имеют
секретных входов; `crc64-xz` в этом коммите отсутствует (RD-8 закрыт следующим
коммитом, раздел 35.4).

### 35.4 Контрольная сумма crc64-xz (RD-8, 2026-12-05)

Решение владельца утверждает: собственный заголовок CryptoLab несёт значения
таблицы XZ под символами `cf_*`, байт-идентичный upstream-файл остаётся
источником происхождения и сверяется автоматически по всем 1 024 значениям,
реализация — портативный C17 с полным slice-by-4, дифференциал против
изолированного оригинального модуля с документированными зависимостями,
инфраструктура XZ в производство не импортируется.

Импорт (только тестовая подсистема, `tests/oracle/xz-crc64/`):
tukaani-project/xz@`4ff438ec456af147cd881dc2e168c7d555ef5b51`, лицензия 0BSD,
текст `COPYING.0BSD` лежит рядом. Файлы закреплены `ORACLE_MANIFEST.json`
(схема v3, scope test-only, digest архива `ba57fb50…`):
`src/liblzma/check/crc64_small.c` → `crc64_small.c` (57 строк,
`61b3959c…`), `src/liblzma/check/crc64_table_le.h` → `crc64_table_le.h`
(523 строки, `f1144cf1…`), `COPYING.0BSD` (`0b01625d…`). Четвёртый файл
каталога — `check.h` (`4f2b04e4…`) — собственный шим CryptoLab
(`upstream_path: null`). `crc64_small.c` включает ровно один заголовок
(`#include "check.h"`), и шим даёт ему только то, что модуль действительно
использует: `stdint/stddef/stdbool` вместо `common.h`, `LZMA_API(x)` как пустое
объявление вместо механизма видимости/экспорта liblzma и `mythread_once(f)` как
безусловный вызов `f` вместо `mythread.h`;
`HAVE_FUNC_ATTRIBUTE_CONSTRUCTOR` остаётся неопределённым, что и выбирает в
неизменённом upstream-файле путь `mythread_once`. Никаких
`common.h`/`portability.h`/`sha256.h`/`mythread.h` в дерево не попадает.
Важно для смысла дифференциала: `crc64_small.c` строит собственную таблицу из
256 слов в рантайме и идёт побайтно, то есть это независимая реализация той же
функции, а не копия нашего slice-by-4; `crc64_table_le.h` в оракул не
компилируется — его `#include`-ит `test_crc.c` для потабличного сверления 1 024
слов. `not_imported` в манифесте перечисляет
`crc64_fast.c` (`9e2604c8…`, аппаратный путь с `pclmulqdq`), `crc64_x86.S`,
внутренний `check.h` upstream (`531ebc42…`) и `api/lzma/check.h` (`a6954d5e…`)
— ни один не попадает в дерево. `crc64_tablegen.c` (`04069813…`) упомянут как
upstream-генератор значений и тоже не импортирован: происхождение закреплённых
значений доказано совпадением, а не воспроизведением генератора.

Библиотечная часть: `cf_crc.c` (219 → 321 строка), `cf_crc.h` (73 → 84) и новый
`cf_crc64_xz_table.h` (301 строка) — `static const uint64_t
cf_crc64_xz_tab[4][256]`, ни одного символа наружу, дайджест слов
`099e9f85a09f5a71641905e3214ac565b63647049baa2dc362102fb16fb0bf77`
(SHA-256 по little-endian сериализации 1 024 слов по 8 байт, срез за срезом).
Ядро — `cf_crc64_slice4` (4 байта за шаг, остаток побайтно), один-шот и
потоковый режим с тем же контрактом, что у `lzma_crc64(buf, size, crc)`:
состояние хранит финализированное значение, поэтому произвольная нарезка равна
одному вызову. Контекст 16 байт, выравнивание 8, `_Static_assert` на размер
контекста и на обе размерности таблицы. Алокаций, глобалов, потоков, `exit()`
нет; `ctx_clear` затирает `CF_CRC64_XZ_CTX_SIZE` байт. Дескриптор
`CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING`, выход 8 байт.

Находка, исправленная в ходе работы (не косметика). Изначально в
`PARAMS["crc64-xz"]` был записан полином нормальной формы `0x42F0B113DF78E16E`
— это число гуляет по CRC-каталогам для строки CRC-64/XZ. Он не является
обратным к константе, которой реально шагает регистр (`0xC96C5795D7870F42`):
`rev64(0x42F0B113DF78E16E) = 0x76871EFBC88D0F42`. Первое же собранное
утверждение `reflect_bits(polynomial, width) == reflected` в `test_crc.c`
упало с `CRC_FAIL=347 of 4290` на проверке `crc64-xz reflected poly`, тогда как
дифференциал против XZ проходил — то есть реализация была верна, а неверна
запись происхождения. Перебор пар (полином × init/xorout) в Python показал, что
опубликованное контрольное значение `0x995DC9BBDF1939FA` даёт только
`rev64(0xC96C5795D7870F42) = 0x42F0E1EBA9EA3693`, и это тот самый ECMA-182
многочлен, на который ссылается сам XZ в `src/liblzma/api/lzma/check.h`
(«CRC64 using the polynomial from the ECMA-182 standard»). Третье независимое
подтверждение — сам пин libcrc: `CRC_POLY_64` в
`src/foundation/upstream/libcrc/checksum.h:53` равен ровно
`0x42F0E1EBA9EA3693ull`, а `init_crc64_tab()` (`crc64_table.c:48-71`) строит по
нему **прямую** таблицу (`crc << 1`, тест по старшему биту), то есть
CRC-64/WE-семейство. Полином у XZ и у WE один и тот же; различаются отражение и
init/xorout — что и объясняет, почему строки каталога с одинаковым полиномом
дают разные таблицы. Исправлено в
`gen_crc_tables.py`, `cf_crc64_xz_table.h` (шапка), `src/crypto.c`
(`cf_crc64_xz_params.polynomial`), `test_crc.c` (строка таблицы) и
`ORACLE_MANIFEST.json`. Постоянный контроль добавлен в генератор:
`selftest()` теперь для каждой строки каталога требует
`rev_bits(poly, width) == rev_poly`, поэтому подобная ошибка транскрипции
ловится на генерации, а не в поставленном дескрипторе; на пин-ревизии контроль
проходит для всех трёх строк, с ошибочным значением он падал.

Реестр: запись `crc64-xz` типа `CRYPTO_ALG_CHECKSUM`, пять ops,
`CRYPTO_FOUNDATION_ALGS` 54 → 55, всего в реестре 58 записей (55 Foundation +
3 PQ). Тип `checksum` и публичный API не менялись (§11 остаётся верен).

Проверки (замерено 2026-12-05, логи `.scratch/g3/crc/negctl8.log`,
`.scratch/g3/crc/gates.log`, `.scratch/g3/crc/matrix.log`):

- `test_foundation_crc` — `CRC_ALL_PASS checks=4290` (было 1 666 до RD-8) во
  всех девяти Foundation-деревьях; новая секция `test_table64()` сверяет все
  1 024 слова тремя независимыми путями: повторный вывод из полинома
  дескриптора, сравнение с `lzma_crc64_table[w][i]` из включённого
  байт-идентичного upstream-заголовка и SHA-256 от лежащих в заголовке слов
  против закреплённого дайджеста.
- `test_oracle_xz_crc64` — `ORACLE_XZ_CRC64_PASS checks=130`: 32 длины
  один-шот, 18 точек реза на буфере 1 023 байта против
  `lzma_crc64(buf+cut, n-cut, lzma_crc64(buf, cut, 0))`, потайтовая цепочка по
  одному байту против одного вызова, оба каталожных вектора. Объект оракула
  собирается с `CRYPTO_FOUNDATION_UPSTREAM_FLAGS` (без `-pedantic-errors`, как и
  остальные импортированные файлы — D-8 в исправленной формулировке), а
  портативность выбирается не флагами, а самим составом импорта: взят
  `crc64_small.c`, а не `crc64_fast.c` с `pclmulqdq`, и это записано в
  `not_imported`.
- Гейт `check_crc_tables` больше не сужается флагом `--only`: проверяются все
  три таблицы, `CHECK_PASS` при совпадении байт в байт.
- Внешние сверки генератора прогнаны вручную после исправления полинома:
  `gen_crc_tables.py check --repo . --precalc .scratch/g3/crc/gentab32.inc
  --xz-table tests/oracle/xz-crc64/crc64_table_le.h` даёт `SELFTEST ok: three
  catalogue check values reproduced`, `PRECALC ok: 256/256 CRC-32 values equal
  the imported generator`, `XZTABLE ok: 1024/1024 CRC-64/XZ values equal the
  pinned file`, три `OK` и `CHECK_PASS`. Это четвёртый независимый путь к 1 024
  значениям: значения XZ подтверждены совпадением с закреплённым upstream-файлом
  на уровне самого генератора, а не только из C.
- Матрица: 31 тест зарегистрирован в `build-foundation`, `build-m-gcc-rel`,
  `build-m-clang-rel`, `build-m-ubsan`, `build-m-asan` и (с `stack_analysis`
  вместо Monocypher) в `build-m-su`; 30 — в `build-m-gcc-debug`,
  `build-m-clang-debug`, `build-m-testrng`; 14 — в `build-off`. Результат:
  30/31, 30/31, 30/31, 30/31, 30/31, 30/31 и 29/30, 29/30, 29/30; `build-off`
  13/14. Единственный FAIL везде — прежний `check_portability` (1 140 находок
  sntrup1277, открытое решение владельца); RD-8 к ним не добавляет ничего.
- Гейты свойств: `check_noalloc` — 120 объектов (coff 120): harness 23,
  kernel 72, own 25, `CHECK_NOALLOC_OK`; `check_globals` — 97 объектов, OK;
  `check_exports` — ровно 2 экспорта; `check_static_link` — 97 объектов,
  805 определённых глобалов, 196 вне префиксов CryptoLab, **50 oracle-символов
  исключено**, problems 0; `verify_sha256` — 158 оригинальных файлов +
  13 патченных, **9 test-only oracle-файлов проверено**, mismatches 0;
  `verify_foundation` — 11 компонентов, 129 закреплённых файлов (14 патченных),
  problems 0, d-8 текстовых NOTE 6; `check_infra_negative` — OK;
  `check_portability` — 120 транслируемых единиц активной конфигурации, 367
  досягнутых файлов проекта, 31 разрешённый барьер, 97 библиотечных объектов,
  problems 1 140 (все — sntrup1277; libcrc по-прежнему 3 файла NOTE «not part of
  this configuration»).
- Изоляция подтверждена напрямую: `llvm-nm --extern-only --defined-only` по
  `build-foundation/static/libcryptolab.a` и
  `build-foundation/shared/cryptolab.dll` даёт 0 совпадений по `lzma` и ровно
  15 символов `cf_crc*` (5 ops × 3 алгоритма); `lzma_crc64` определён только в
  `test_oracle_xz_crc64.exe`.
- Стёк (`build-m-su`, `-fstack-usage`): максимум по `cf_crc.c` — 96 байт у
  `cf_crc64_slice4`; остальные записи 80 (`*_checksum`, `cf_crc64_xz_ctx_update`),
  64 (`cf_crc32_ctx_update`, `cf_crc32_ctx_finalize` и аналоги), 48
  (`ctx_init`), 8 (`ctx_clear`). Три статических helper-а
  (`cf_crc32_reflected`, `cf_crc_check_ctx`, `cf_crc_check_out`) в `.su`
  отсутствуют — они инлайнятся, что и объясняет 16 записей при 19 определениях
  в файле.

Отрицательные контроля (физические инъекции, полный вывод в
`.scratch/g3/crc/negctl8.log`; после каждого файла восстанавливались из
абсолютных копий, финальный прогон — снова `CRC_ALL_PASS` /
`ORACLE_XZ_CRC64_PASS` / `CHECK_PASS`):

| Контроль | Что изменено | suite | oracle | гейт `check_crc_tables` |
|---|---|---|---|---|
| A | одна шестнадцатеричная цифра последнего слова среза 3 | `CRC_FAIL=59 of 4290` | `ORACLE_XZ_CRC64_FAIL=9 of 130` | `CHECK_FAIL` |
| B | только текст шапки (регистр слова «TABLE») | `CRC_ALL_PASS checks=4290` | `ORACLE_XZ_CRC64_PASS checks=130` | `CHECK_FAIL` |
| C | в цикле срез `3` заменён на `0` (значения таблицы не тронуты) | `CRC_FAIL=110 of 4290` | `ORACLE_XZ_CRC64_FAIL=47 of 130` | `CHECK_PASS` |
| D | хвостовой байт подаётся в срез `1` вместо `0` | `CRC_FAIL=295 of 4290` | `ORACLE_XZ_CRC64_FAIL=41 of 130` | `CHECK_PASS` |

B доказывает, что гейт сравнивает файл байт в байт, а не только числа; C и D —
что ошибки цикла (правильные значения, неверный срез) гейту невидны и ловятся
именно перекрёстной сверкой вывода с реализацией и живым дифференциалом; A
ловится всеми тремя путями сразу.

Изменённые файлы RD-8 (`git diff --numstat` на момент коммита, 9 изменённых и
3 новых пути):
`CMakeLists.txt` (+69/−4), `.gitattributes` (+2/−2, комментарий: правило
`tests/oracle/** -text` теперь действует и для RD-8), `src/crypto.c` (+20/−0),
`src/foundation/wrappers/crc/cf_crc.c` (+112/−10),
`src/foundation/wrappers/crc/cf_crc.h` (+13/−2),
`tests/foundation/data/crc/gen_crc_tables.py` (+31/−1),
`tests/foundation/test_crc.c` (+157/−26), `tests/test_crypto.c` (+2/−2);
новые `src/foundation/wrappers/crc/cf_crc64_xz_table.h` (301 строка),
`tests/foundation/test_oracle_xz_crc64.c` (163 строки), `tests/oracle/xz-crc64/`
(2 upstream-файла + шим + лицензия + манифест). Документация в том же коммите:
`README.md`, `THIRD_PARTY_NOTICES.md`, этот отчёт и
`audits/FOUNDATION-BLOCKERS-2026-12-05.md`.

Что не проверено: прогонов на Debian нет (стадия 6, RD-13); CT-анализ класса N
не проводился (контрольные суммы не являются секретом и секретных входов не
имеют); сверка 1 024 значений с upstream-генератором `crc64_tablegen.c` не
делалась — файл не импортирован, а происхождение закреплённых значений закрыто
совпадением с опубликованным заголовком XZ и независимым выводом из полинома;
дифференциал против собранного `liblzma` (вместо изолированного модуля) не
выполнялся — утверждённая формулировка допускает обе формы, выбрана
изолированная, чтобы не тянуть сборочную систему XZ.

---

### 35.5 AEGIS-256 (RD-5, 2026-12-06)

**Импорт.** `aegis-aead/aegis-bitsliced` @ `1ac46c4868b749d67221ef8bc76977705a333389`
— полный 40-символьный SHA (требование 4; сокращённый SHA и `master` в реестре
происхождения не участвуют), коммит-архив `aegis.tar.gz` (28 206 байт, SHA-256
`465ba480e2dc224443ec5f1277e1021abbd2d432c5ec62beaf742615e825858c`), корень
`aegis-bitsliced-1ac46c4868b749d67221ef8bc76977705a333389`. Манифест
`src/foundation/upstream/aegis/FOUNDATION_MANIFEST.json` (RD-14 схема,
`schema_version: 3`) закрепляет 10 файлов: 9 исходников (2 `.c` + 7 заголовков,
**2 052 строки**) плюс `LICENSE` (23 строки, MIT). `--provenance` пересчитывает
`sha256_upstream` из архива, а не из манифеста.

Исправление к `audits/STAGE4-RD456-RESEARCH-2026-12-05.md` §2.2: там замыкание
для одного AEGIS-256 было оценено как «6 файлов / 1 679 строк» (в таблице пять
строк), и утверждалось, что `src/include/aegis.h` импортировать не нужно, потому
что он тянет заголовки трёх других вариантов. Это неверно: `src/aegis256.c`
включает `include/aegis.h`, а `aegis.h:21-24` включает `aegis128l.h`,
`aegis128x2.h` и `aegis256x2.h`. Реальное include-замыкание — 9 исходников /
2 052 строки; 163 строки неиспользуемых деклараций вариантов оставлены как есть
по D-8 («keep the original upstream sources») — вырезание части файла дороже, чем
мёртвые прототипы, и ломает байт-идентичность.

**Патч CL-AEGIS-01** (требование RD-5 «точный diff и обоснование»).
`PATCHES/CL-AEGIS-01-optblocker-local.diff`, 18 строк, SHA-256 патч-записи
`fbbd4fc392f932478753d4d3e1022080d39ee2dd42d7b8f4381c79c6f0fec3ff`, один файл
(`src/common.c`): файловый `static volatile uint16_t optblocker_u16;` (`:6`)
становится локальным `const volatile uint16_t optblocker_u16 = 0U;` внутри
`aegis_verify_n()`. Причина: `tests/check_globals.py` запрещает любой
записываемый определённый символ в объекте библиотеки, и по классификации
AGENTS.md это правило действует и на imported upstream; этот символ — единственный
во всём дереве. Воспроизводимость патча проверена: `git apply -p1` на
непропатченную копию из архива даёт байт-идентичный `src/common.c`
(`b1d3afd55fe5e7c9…`).

**Сохранение защитных свойств по машинному коду (требование 1).** Исследование
`.scratch/g4/research/ctprobe/` (`.s`-выводы компиляторов в `asm/`, скрипты
`build_asm.sh`, `build_lto.sh`, `analyze3.py`, логи `asm/analyze2.log`,
`asm/analyze3.log`), GCC 16.2 (MinGW-w64 UCRT) и Clang (LLVM) на
`-O1/-O2/-O3/-Os`, плюс `-flto` для обоих (GCC через ltrans-объект, Clang с
`-fuse-ld=lld`), плюс слитый TU (`common.c` + `aegis256.c` + driver) как верхняя
граница того, что способен инлайниться:

| факт | измерение |
|---|---|
| барьер не свёрнут | GCC `-O2`, `aegis_verify_16`: `subw $1, 12(%rsp)` → `shrw $13, %ax` → `xorw 14(%rsp), %ax` → `shrw $2, %ax`; операнд XOR — обращение к памяти, а не известный нуль. В ltrans-объекте GCC — та же форма (`xorw 12(%rsp), %ax`) |
| Clang | раскладывает `((d >> 13) ^ b) >> 2` как `(d >> 15) ^ (b >> 2)` (законно: логический сдвиг распределяется по XOR) и так же читает `b` из памяти (`movzwl 6(%rsp), %ecx`) |
| нет ветви по секрету | единственный jcc в телах `aegis_verify_16/32` — граница цикла (`cmpq $16/$32` против регистра-счётчика); на `-O3` циклы развёрнуты и jcc нет вовсе; в LTO-вариантах — только `jne` по границе указателя |
| записываемых данных нет | `nm --defined-only`: pristine — `b optblocker_u16`; patched — два текстовых символа, `.bss`/`.data` пусты |
| семантика не изменилась | транскрипт KAT RFC 10032 (105 строк: ct, tag128, tag256, отрицательные случаи, стирание) побайтно идентичен между pristine и patched (`diff` пуст) |

Анализ зафиксирован и как текст манифеста (`patches[0].reason`), чтобы вывод
остался вместе с патчем, а не только в `.scratch/`.

**D-8 и векторная S-box (требование 3).** `AEGIS_NO_VECTOR_SBOX` задаётся в
`CMakeLists.txt:402` (`DEFINES` компонента `aegis`), то есть векторная S-box
(`src/aes-bs8.h:25-31`, `__attribute__((vector_size(16)))` +
`__builtin_shufflevector`) выключена конфигурацией сборки, а не комментарием.
Проверено на самом импортированном файле, а не на синтетическом фикстуре:
ручной прогон гейта на команде компиляции без define даёт
`PORTABILITY_PROBLEM NON-PORTABLE (hardware intrinsic in the active code)
src/foundation/upstream/aegis/src/aes-bs8.h:35 :: __attribute__((vector_size`
(2 находки), с define — 0. Двусторонний контроль закреплён в
`tests/check_portability.py` (`REAL_BUILD_CONTROLS`, +41 строка) и выполняется
тестом `check_portability_selftest` — так удаление define из CMake не сможет
пройти сборку молча.

**Имена (D-7 шаг b).** собственного механизма неймспейсинга у варианта нет,
поэтому `src/foundation/wrappers/aegis/cf_aegis_namespace.h` (52 строки, десять
`-D` переименований: восемь `aegis256_*` + `aegis_verify_16/32` →
`cf_aegis_upstream_*`) подключается `-include` только к upstream-цели. Проверено
`nm --defined-only -g` по объектам сборки: `cf_aegis_upstream_{keybytes,npubbytes,
abytes_min,abytes_max,encrypt,encrypt_detached,decrypt,decrypt_detached}` и
`cf_aegis_upstream_verify_{16,32}`, ни одного data-символа.

**Реестр.** запись `aegis-256` (`src/crypto.c:281`), тип `CRYPTO_ALG_AEAD`,
`CRYPTO_CAP_ONESHOT`, 32-байтные ключ и nonce, производимый тег 32, принимаемые
16 и 32, `max_plaintext_size`/`max_ad_size` = `CF_AEGIS256_MAX_DATA`.
`CRYPTO_FOUNDATION_ALGS` 55 → 56, всего в реестре 59 записей (56 Foundation +
3 PQ); `test_crypto` проверяет счётчик (`TEST_CRYPTO_ALL_PASS`).

**Обвязка.** `cf_aegis.c` (229 строк) + `cf_aegis.h` (162): четыре one-shot
операции, вся валидация до входа в ядро, ядро — единственный проход по данным.
Замкнутый набор длин тега `{16, 32}` реализован множеством, а не диапазоном:
при `maclen = 20` ядро пишет вслепую нулевой тег и возвращает успех
(`src/aegis256.c:400-402`), поэтому другая длина — ошибка аргумента, а не
результат аутентификации. Перекрытия: строгий in-place (`ct == pt`,
`pt_out == ct`) разрешён, частичное пересечение любого входа с любым выходом —
отказ; неудачная верификация стирает диапазон plaintext и возвращает
`CRYPTO_ERR_VERIFY`. Соответствие upstream-описаниям закреплено
`_Static_assert` по `include/aegis256.h`, а не комментарием.

**KAT (требование 6, оба размера тега).** `tests/foundation/data/aegis/` —
`gen_aegis_vectors.py` (339 строк) извлекает девять векторов AEGIS-256 из
побайтно закреплённого среза приложения A.3 RFC 10032
(`rfc10032-aegis256.txt`, 4 973 байта, SHA-256 `5a674c5db62466db24e20a822a1a4935d77af7a81a3bc1ffe2a90b091b7af49f`;
полный документ 85 598 байт / SHA-256 `3c11210d…`): 5 положительных и 4
must-fail, каждый с обоими тегами. Гейты `check_aegis_vectors` (сгенерированный
`kat_aegis256.h` обязан совпасть с тем, что даёт срез) и
`check_aegis_vectors_selftest` (искажённый вектор обязан быть пойман). Оба —
CTest, метки `foundation;aegis;tier1`.

**Независимый дифференциальный оракул (требование 5).**
`tests/oracle/libsodium-aegis/` — soft-бэкенд AEGIS-256 из libsodium
@ `77e1ce5d6dee871c49ef211222ba18ef0c486bda` (архив коммита `ls-pin.tar.gz`,
2 269 372 байта, SHA-256 `58cb82cc07e45e296cd9c02446452d82dd2a5c5ecba9ff10a23ed8ee183d55b0`),
16 файлов (3 `.c` + 12 заголовков = 2 045 строк) + `LICENSE` (18 строк, ISC),
структура каталогов upstream сохранена, `#include` не правились. Только для
тестов (D-3): собственная `OBJECT`-цель `crypto_oracle_libsodium_aegis`,
единственный потребитель — `tests/foundation/test_oracle_libsodium_aegis.c`
(442 строки); 17 имён из `usage_constraints.symbols` проверяются
`check_static_link.py` (в поставляемых объектах — ноль). Доверие к оракулу не
по ссылке на RFC, а прогоном тех же девяти векторов до первого сравнения (иначе
`ORACLE_SELFTEST_FAILED`). Результат: 340 пар (34 длины сообщения × до 10 длин
AD) — совпадение шифротекста и 256-битного тега, взаимная верификация в обе
стороны, genuine 128-битный тег оракула принимается нашей дешифровкой, а первые
16 байт 256-битного тега (усечённый, а не сложенный тег) не аутентифицируют;
896 однобитных подделок (112 позиций × 8 бит) — оба отказа, у нашей обязательно
обнуление выхода; демонстрация нулевого тега на оракуле (`maclen = 20` → rc 0 и
всё нули) и отказ нашей обвязки на той же длине.

**Измеренные проверки (замерено 2026-12-06, `build-found` GCC и
`build-m-clang-rel` Clang Release).**

| проверка | результат |
|---|---|
| `test_foundation_aegis` | `checks=231 fails=0`, `TEST_AEGIS_OK` — GCC и Clang |
| `test_oracle_libsodium_aegis` | `checks=22 fails=0`, `TEST_ORACLE_LIBSODIUM_AEGIS_OK` — GCC и Clang |
| `check_aegis_vectors` / `_selftest` | Passed / Passed — GCC и Clang |
| `test_crypto` | `TEST_CRYPTO_ALL_PASS` (реестр 59) |
| `verify_foundation.py` | `checked 12 foundation components, 139 pinned files (15 locally patched), problems: 0, d-8 text notes: 10` |
| `verify_sha256.py` | `158 original + 13 patched, 25 test-only oracle files verified, mismatches: 0` |
| `check_globals.py` | `checked 100 objects (coff 100)`, `CHECK_GLOBALS_OK` |
| `check_noalloc.py` | `checked 125 objects: harness 25, kernel 74, own 26`, `CHECK_NOALLOC_OK` |
| `check_static_link.py` | `819 defined globals, 196 вне префиксов CryptoLab, 67 oracle-символов исключено, problems: 0` |
| `check_exports.py` | `exports (2): crypto_get_alg, crypto_get_algorithms` |
| `ctest -R aegis` | 4/4 Passed — GCC и Clang |
| полная сюита GCC | 33/34 Passed; единственная неудача — `check_portability` |
| `check_portability.py` | FAIL, 1 140 находок, все `src/kernels/sntrup1277/src-libntruprime/cryptoint/crypto_int{8,16,32,64}.h`; **0 находок по aegis и libsodium**. Это открытый вопрос владельца по D-8 (`audits/D8-PORTABILITY-GATE-2026-12-05.md`), RD-5 его не изменяет и не обходит |
| `check_portability_selftest` | Passed, включая новые двусторонние контроли `REAL_BUILD_CONTROLS` |

**Счётчики этой таблицы — снимок момента RD-5.** Та же сюита после RD-6
(перезамер 2026-12-06 в `build-found`, GCC) даёт: реестр **61** (3 PQ + 58
Foundation), `verify_foundation.py` — **13 компонентов, 170 закреплённых файлов
(24 локально пропатченных), problems: 0, d-8 text notes: 17**, `check_globals.py` —
**109 объектов**, `check_noalloc.py` — **139 объектов (harness 30, kernel 82, own
27)**, `check_static_link.py` — **109 объектов, 877 определённых глобалов, 196 вне
префиксов CryptoLab, 67 оракульных имён исключено, problems: 0**,
`test_foundation_libsodium` — `checks=145 fails=0`,
`test_oracle_libsodium_xchacha` — `checks=23 fails=0`, `ctest` — 38/39 в
`build-found`, `build-m-clang-rel`, `build-m-ubsan` и `build-m-asan` и 13/14 в
`build-off`; `verify_sha256.py` (158 + 13 + 25,
mismatches 0) и `check_exports.py` (два экспорта) не изменились, потому что импорт
Foundation проверяется манифест-гейтом, а не списком ядер. `test_foundation_aegis`
и `test_oracle_libsodium_aegis` перевыполнены без изменений: `checks=231` и
`checks=22`, оба `fails=0`.

**Что осталось незакрытым по этой позиции.** (1) Проверка постоянного времени
(dudect/тайминги) для `aegis-256` не выполнялась — колонка CT в таблице статуса
`NOT RUN`; вывод о битслизовом ядре опирается на структуру кода (нет обращений к
таблицам по секретному индексу) и на upstream-классификацию, а не на локальный
измеренный аудит. (2) LTO в поставляемой конфигурации не включена
(`INTERPROCEDURAL_OPTIMIZATION` в `CMakeLists.txt` отсутствует); конфигурация
`-flto` проверена как исследование, а не как собираемый вариант поставки.
(3) Четыре upstream-предупреждения `-Wunused-*` остаются в логе сборки
(`-Werror` в флагах нет) — они следуют из отключённой векторной ветки.
(4) 128-битный тег принимается, но не производится: публичный API описывает один
размер тега на шифровании, так что требование 6 выполнено проверкой обоих
размеров на прием и одного на производство; если владелец захочет выпускать
128-битный тег, это изменение публичного API и требует отдельного решения.
(5) `collision_note` манифеста оракула: собственный импорт libsodium для RD-6
может определить `crypto_verify_*`, и тогда оракул потребуется переименовать или
снять — решение принимается на шаге RD-6.

**Команды воспроизведения.**

```sh
cmake -B build-found -G Ninja -DCRYPTO_FOUNDATION=ON -DCRYPTO_BUILD_TESTS=ON
cmake --build build-found
ctest --test-dir build-found -R aegis        # 4/4
ctest --test-dir build-found                 # 38/39, см. check_portability
F:/System/Python/python.exe tests/verify_foundation.py .
F:/System/Python/python.exe tests/check_portability.py --selftest build-found
```

---

### 35.6 XChaCha20 и XChaCha20-Poly1305 (RD-6, 2026-12-06)

**Импорт.** `jedisct1/libsodium` @ `77e1ce5d6dee871c49ef211222ba18ef0c486bda` —
полный 40-символьный SHA (требование 4). Это master-снапшот после 1.0.22
(ChangeLog дерева — «Version 1.0.22», `configure.ac` — library 26.4); тег не
используется, потому что нужного замыкания ни в одном теге нет. Корень архива —
`libsodium-77e1ce5d6dee/`. Замыкание — восемь translation units:
`crypto_stream/xchacha20/stream_xchacha20.c`, `crypto_stream/chacha20/stream_chacha20.c`,
`crypto_stream/chacha20/ref/chacha20_ref.c`,
`crypto_aead/xchacha20poly1305/aead_xchacha20poly1305.c`,
`crypto_onetimeauth/poly1305/onetimeauth_poly1305.c`,
`crypto_onetimeauth/poly1305/donna/poly1305_donna.c`,
`crypto_core/hchacha20/core_hchacha20.c`, `crypto_verify/verify.c` — плюс 22
заголовка include-замыкания и `LICENSE` (ISC, 18 строк). Всего 31 файл: в TU до
патчей 1 238 строк, после патчей 1 216 (CL-SODIUM-07 удаляет `*_keygen`,
CL-SODIUM-06 и CL-SODIUM-08 добавляют), заголовки — 1 644, итого 2 878 строк в
привозном дереве.

**Почему в отчёте два архива, а не один.** Локально лежат две загрузки одного и
того же коммита: `libsodium.tar.gz` — 2 269 252 байта, SHA-256
`035b97fbbe06cc477a5c192f16f056f4a06bb1d17ba0f150cf7ba8eefbffae87` (закреплён в
манифесте как `archive_sha256`), и `ls-pin.tar.gz` — 2 269 372 байта, SHA-256
`58cb82cc07e45e296cd9c02446452d82dd2a5c5ecba9ff10a23ed8ee183d55b0` (использовался
на этапе RD-5 для оракула). 120 байт разницы при идентичном содержимом дерева —
измеренное подтверждение того, что архивный эндпоинт GitHub не байт-стабилен.
Поэтому обязательным доказательством происхождения в манифесте объявлено
совпадение `git hash-object` каждого пути с blob-идентичностью того же пути в
дереве пин-коммита (`.scratch/g4/rd6/verify_upstream.py` по списку дерева из
GitHub API: восемь TU и LICENSE — ноль расхождений), а дайджест архива — только
локальный факт. `tests/verify_foundation.py . --provenance .scratch/g4/research`
пересчитывает `sha256_upstream` из самого bundle: «PROVENANCE libsodium: bundle
verified, 31 upstream file(s) match».

**Патчи: восемь идентификаторов, 28 хунков, девять файлов.**
`PATCHES/CL-SODIUM-01…08-*.diff`, схема RD-14 (`schema_version: 3`, закрытый
набор полей), привязка patch↔file в обе стороны, каждый `sha256_patch`
пересчитан. Воспроизводимость: `git apply -p1` всех восьми на непропатченную
копию даёт байт-идентичное дерево — `.scratch/g4/rd6/check_apply.py`:
«applied 8 patch files → 31 files compared, 0 mismatches» (перезапущено
2026-12-06 после последней правки текстов, тот же результат). Требование 7
(сверить манифест с фактом) проверено независимо от манифеста: diff дерева
`snap/00` и `src/foundation/upstream/libsodium` даёт ровно те девять изменённых
файлов, которые помечены `status: patched`, а подсчёт `^@@` по файлам патчей
даёт те же 28 хунков; записей с устаревшим дайджестом — ноль.

| патч | файлы | хунков | содержание |
|---|---|---|---|
| CL-SODIUM-01 | `crypto_verify/verify.c` | 2 | `optblocker_u16` из файлового `static volatile` — в локальный `const volatile … = 0U` (единственный записываемый определённый символ в замыкании; `check_globals.py` действует и на imported upstream) |
| CL-SODIUM-02 | `chacha20_ref.c/.h` | 2 | дескриптор `crypto_stream_chacha20_ref_implementation` становится `const` |
| CL-SODIUM-03 | `poly1305_donna.c/.h` | 2 | дескриптор donna становится `const` |
| CL-SODIUM-04 | `stream_chacha20.c` | 2 | диспетчер без записываемого указателя: выбор константен на этапе компиляции |
| CL-SODIUM-05 | `onetimeauth_poly1305.c` | 2 | то же для Poly1305 |
| CL-SODIUM-06 | `aead_xchacha20poly1305.c`, `stream_chacha20.c` | 10 | десять length-охран `sodium_misuse()` превращены в возвраты кодов |
| CL-SODIUM-07 | четыре файла | 4 | удалены пять `*_keygen` — единственные пользователи `randombytes_buf` (D-13) |
| CL-SODIUM-08 | `stream_xchacha20.c` | 4 | стирание HChaCha20-подключа на stream-стороне (`stream_xchacha20.c:44`, `:60`) |

**Требование 1 — `const volatile optblocker_u16` против оптимизированного кода
(GCC и Clang, включая LTO).** Вывод читается из машинного кода, а не из
рассуждения о семантике. В слитом whole-program объекте GCC `-Os -flto` функция по-прежнему
материализует барьер в собственном стековом слоте (`movw $0x0,0xc(%rsp)`) и
по-прежнему сворачивает его через память: `xor 0xc(%rsp),%ax` стоит между
`shr $0xd,%ax` и `shr $0x2,%ax`, то есть операнд XOR — обращение к памяти, а не
известный нуль. Единственная ветвь в теле — граница цикла (`cmp %eax,%r8d` /
`jg`) по публичной длине. По каждому объекту и каждому `-O` обоих компиляторов
сохраняется 2–3 volatile-чтения из стека, операнды `cmp` — только константы
`0x10`/`0x20`/`0x40` публичных длин, на `-O3` цикл развёрнут полностью (ноль
условных переходов), а драйвер с инвертированным байтом печатает `-3`
одинаково в pristine и patched дереве. `nm --defined-only` по объекту
патченного `verify.c` даёт только текстовые символы: `.bss` и `.data` пусты. SSE2
альтернатива того же файла (`verify.c:27-56`) не спасала положение и не
использовалась: её охрана требует `HAVE_EMMINTRIN_H`, который
`include/sodium/private/common.h:240-272` определяет только внутри блока
`_MSC_VER`. Тот же разбор зафиксирован текстом манифеста
(`patches[0].reason`), чтобы доказательство жило вместе с патчем.

**Требование 2 — noreturn `sodium_misuse()` не заменён заглушкой.**
`abort()` в объекте библиотеки запрещён, а «заглушка, которая возвращает»,
пустила бы операцию дальше после отвергнутой длины. Сделано в два слоя: обёрта
сама проверяет те же условия и возвращает `CRYPTO_ERR_INVALID_ARG`, а десять
upstream-охран CL-SODIUM-06 превращены в возвраты кодов, которые обёрта маппит
в `CRYPTO_ERR_INVALID_ARG`, `CRYPTO_ERR_VERIFY` либо `CRYPTO_ERR_INTERNAL`
(последний — для возврата upstream, который валидация должна делать
недостижимым). Измерено в A/B-прогоне: счётчик вызовов `sodium_misuse` равен нулю на всех 968 проверках, а `test_libsodium.c` проверяет именно коды возврата
и отсутствие записи в выходной буфер, а не «не аварийное завершение».

**Требование 3 — векторная S-box AEGIS.** К RD-6 отношения не имеет (другой
компонент) и остаёт как было: `AEGIS_NO_VECTOR_SBOX` задаётся в `CMakeLists.txt`,
двусторонний контроль закреплён в `tests/check_portability.py`
(`REAL_BUILD_CONTROLS`) и выполняется тестом `check_portability_selftest`. Для
libsodium такой контроль сознательно НЕ добавлен, и причина измерена: живой
направления там не существует ни при каких `-D`. Препроцессинг
`stream_chacha20.c` с `HAVE_EMMINTRIN_H`, `HAVE_TMMINTRIN_H`, `HAVE_SMMINTRIN_H`
и `HAVE_AVX2INTRIN_H` падает на `stream_chacha20.c:13` с
«dolbeau/chacha20_dolbeau-avx2.h: No such file or directory», потому что
SIMD-исходники не импортированы, а не выключены флагом. Двустороннее требование
D-8 для этого компонента закрывают чистый скан реального препроцессированного
вывода плюс синтетические контроли `intrinsic_avx.c` и `dispatch.c` того же
selftest.

**Требование 4 — полные SHA.** Закрыто на уровне манифестов: `revision` в
`src/foundation/upstream/libsodium/FOUNDATION_MANIFEST.json` и в обоих
oracle-манифестах libsodium/Monocypher — 40-символьные. Попутно расширены были
сокращения в `THIRD_PARTY_NOTICES.md`: шесть строк таблицы (ascon, blake2,
blake3, siphash, xkcp, Monocypher) содержали 12-символьные префиксы вместо SHA
из манифеста; теперь в таблице полные значения, кроме `62eea479dc2c` (AES-GCM-SIV
из RD-4 — ничего не импортировано, пин не нужен).

**Требование 5 — независимый дифференциальный оракул строго в тестовой
подсистеме.** Для XChaCha это Monocypher 4.0.3
(`ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f`), уже импортированный по RD-1:
`tests/foundation/test_oracle_libsodium_xchacha.c` (366 строк) линкует объекты
`crypto_oracle_monocypher` в себя и больше никуда, что проверяют
`tests/oracle/monocypher/ORACLE_MANIFEST.json` и `check_static_link.py`. Смысл
выбора именно Monocypher в том, что это другая по форме реализация той же
конструкции: `crypto_chacha20_x` собирает XChaCha20 из HChaCha20 по
`nonce[0:16]` и djb-ChaCha20 по `nonce[16:24]` с 64-битным счётчиком
(`monocypher.c:288-298`), а AEAD пересобран в тесте из `crypto_chacha20_h` +
`crypto_chacha20_ietf` + `crypto_poly1305` по фреймингу RFC 7539. Третий столбец
— опубликованные векторы: `draft-irtf-cfrg-xchacha-03` A.3 сверяется с обеих
сторон до любого дифференциального свипа, поэтому согласие означает соответствие
спецификации, а не совпадение двух реализаций. Результат: `ORACLE_XCHACHA_ALL_PASS checks=23` — оракул собран и пройден во
всех трёх деревьях матрицы, где `CRYPTO_TEST_ORACLE_MONOCYPHER=ON` (Clang
Release, Clang UBSan Debug, Clang ASan Debug), и не собран в дереве с опциями по умолчанию
(`build-found`, 37 тестов): Monocypher-оракул включён только явным флагом
(наследие RD-1). С 2026-12-06 это не так: решение владельца 2 сделало
`CRYPTO_TEST_ORACLE_MONOCYPHER` включённым по умолчанию, и `build-found` даёт 39
тестов вместе с `test_oracle_monocypher` и `test_oracle_libsodium_xchacha`
(раздел 24). Это отличие вынесено ниже как открытое решение владельца (закрыто
тем же решением 2, раздел 32 пункт 11). В отличие от RD-5, где libsodium-AEGIS-оракул сделан ON по
умолчанию именно ради того, чтобы не было «формально пройденной» проверки без
содержания. Это отличие вынесено ниже как открытое решение владельца. Отдельно зафиксировано, что строки
«dispatcher» в матрице нет: CL-SODIUM-04/05 убрали записываемый указатель
upstream, поэтому сравнивать выбор реализации не с чем.

**Требование 6 — оба поддерживаемых размера тега.** Это требование RD-5 (AEGIS:
`{16, 32}`); у XChaCha20-Poly1305 один размер тега, и это тоже проверено, но в
другую сторону: `tag_size == min_tag_size == max_tag_size == 16`, принятое
множество — не диапазон, а одно значение, и любая другая длина отвергается до
ядра (`test_libsodium.c`).

**Сохранение криптографической семантики (главное требование RD-6).** Кроме KAT и
оракула собран прямой эксперимент pristine ↔ patched в одном процессе:
`.scratch/g4/rd6/ab_pristine/` компилирует непропатченные версии восьми TU с
флагами реальной цели (`build-found/compile_commands.json`, цель
`crypto_foundation_libsodium_up`; снят только `-include
cf_libsodium_namespace.h`, который и переименовывает патченную сторону) и
линкует их рядом с `libcryptolab.a`. 968 побайтовых сверок: keystream — 21 длина
× 6 счётчиков, detached AEAD — 21 длина × 8 длин AD, включая взаимное
расшифрование (обёрта читает вывод pristine и наоборот) в обеих формах, combined
— 21 длина; итоговые FNV-1a-дайджесты обеих сторон совпадают
(`181082e8ffa4d580`), счётчики `sodium_misuse`, `randombytes_buf` и
`sodium_runtime_has_*` — нули. Диспетчерский вопрос закрыт в том же прогоне
положительно: между двумя одинаковыми зондами вызывается
`_crypto_stream_chacha20_pick_best_implementation()` и
`_crypto_onetimeauth_poly1305_pick_best_implementation()`, вывод не меняется, а
в этой конфигурации все SIMD-ветви внутри них выключены препроцессором, то есть
pristine выбирает те же ref/donna — сравнение честно. Чувствительность самого
эксперимента проверена отрицательным контролем: изменённый зонд после вызова
pick даёт «PRISTINE_VS_PATCHED_FAIL cases=968 fails=2», после возврата файла —
снова PASS.

**Имена (D-7).** Собственного механизма неймспейсинга у libsodium нет, поэтому
`src/foundation/wrappers/libsodium/cf_libsodium_namespace.h` (155 строк)
подключается `-include` только к upstream-цели и переименовывает внешние имена
замыкания в `cf_libsodium_upstream_*`. Побочный, но важный эффект: bare
`crypto_verify_16/32/64` в библиотеке не появляются, и тестовый оракул AEGIS
(`tests/oracle/libsodium-aegis/`, который определяет именно bare-имена) остаётся
бесколлизийным. Это переизмерено после приземления RD-6: `nm --defined-only` по
129 не-оракульным объектам каждого дерева даёт ноль совпадений с 17 именами
оракула; единственный bare `crypto_verify_*` в библиотеке — `crypto_verify_1847`
из ядра sntrup1277, старше Foundation-слоя. Записи оракула обновлены:
исправлен перевёрнутый дайджест архива (`035b97fbee06…` → `035b97fbbe06…`) и
`usage_constraints.collision_note` переписан с предположения на измерение.

**Найденный при проверках реальный дефект обёрты (не тестовый).** В
`cf_libsodium_encrypt_detached` не было отказа при пересечении `tag` и
`ct`: `_encrypt_detached` потребляет `ct` в состояние Poly1305
(`aead_xchacha20poly1305.c:48-51`) и только потом пишет `mac` (`:59`), поэтому
перекрывающийся тег затирал часть шифртекста, который просил вызывающий, —
молчаливое повреждение вывода при успешном возврате. Добавлен
`cf_spans_overlap(tag, TAG_SIZE, ct, pt_len)`, отказ — `CRYPTO_ERR_INVALID_ARG`;
прототип в заголовке теперь называет шифртекст среди буферов, с которыми тег не
может пересекаться. Тест, который это ловит, переписан из «сдвинутый указатель»
в настоящий overlap-случай, потому что первоначальная версия падала не из-за
дефекта, а из-за неверного предположения, что сдвиг входного указателя сдвигает
keystream.

**Проверки и гейты (2026-12-06, все четыре дерева).** `test_foundation_libsodium`
— 145 проверок, ноль отказов, GCC и Clang, без предупреждений;
`check_libsodium_vectors` и его selftest — 4/4; `test_oracle_libsodium_xchacha` —
23 проверки; `test_oracle_libsodium_aegis` не затронут (`checks=22`). Полные
прогоны CTest: GCC `build-found` 36/37, Clang Release `build-m-clang-rel`
38/39, Clang UBSan `build-m-ubsan` 38/39, Clang ASan `build-m-asan` 38/39 —
единственный отказ во всех четырёх `check_portability` с прежними 1 140 находками
sntrup1277 (открытое решение владельца по D-8); libsodium не добавляет ни одной
находки (`0` упоминаний `foundation/upstream/libsodium` в выводе гейта,
проверено отдельным прогоном). Объектные гейты: `verify_foundation` —
13 компонентов / 170 закрепленных файлов / 24 патченных, ноль проблем;
`verify_sha256` — ноль расхождений, 25 test-only файлов оракулов сверены;
`check_globals`, `check_noalloc`, `check_static_link` (+ selftest),
`check_exports` — OK; `check_portability_selftest` — PASS, включая контроль coverage (135 TU в активной
конфигурации, 308 импортных файлов, 32 разрешённых барьера, 109 объектов) и
двусторонний контроль реального файла aegis. Реестр: 58 Foundation ID
(61 с тремя PQ). Собственные строки RD-6: обёрта 317 + 156 + 155, тесты 1 019 +
366, генератор векторов 435 и два текстовых артефакта спецификации.

**Ограничения.** CT-аудит для `xchacha20` и `xchacha20-poly1305` не выполнялся
(`NOT RUN`), как и для остального Foundation-слоя; константность времени
подтверждена только структурно (патчи CL-SODIUM-01…05 не вводят ветвей по
секрету, `crypto_verify_16` вызывается до ветви, пропускающей запись
plaintext, а барьер `ACQUIRE_FENCE` в этом дереве существует благодаря
`HAVE_GCC_MEMORY_FENCES`, но на x86-64 не меняет ни одной инструкции —
`.scratch/g4/rd6/fence_check.py`). Остаточный стек внутри кадров ядра
(аргументы, скопированные в регистры, и собственный plaintext вызывающего при
успехе) — документированное ограничение upstream; обёрта стирает всё, за что
отвечает сама, на всех путях отказа.

## 36. Итоговый git diff summary

```
$ git status --porcelain
 14 изменённых файлов (M)
 12 новых путей      (??)

$ git diff --stat
 14 files changed, 2330 insertions(+), 79 deletions(-)
```

Commit и push не выполнялись — разрешения владельца не было (§25, §32).
История Git не изменялась, существовавшие незакоммиченные правки владельца не
откатывались.

Что произошло после этого замера (решение RD-12 разрешает коммиты, push
по-прежнему запрещён): `e6f7224` (оракул Monocypher, RD-1), `20b0ee1`
(rapidhash, RD-9), `f3796b4` (crc32/crc32c, RD-7). RD-8 — отдельный
логический коммит. Его код-часть измерена по `git diff --numstat`:
+404/−45 в семи существующих файлах (`CMakeLists.txt`, `src/crypto.c`,
`cf_crc.c`, `cf_crc.h`, `gen_crc_tables.py`, `test_crc.c`, `test_crypto.c`)
плюс три новых пути (`cf_crc64_xz_table.h` 301 строка,
`test_oracle_xz_crc64.c` 163, `tests/oracle/xz-crc64/` — 2 upstream-файла,
шим, лицензия и манифест). Документация (`README.md`,
`THIRD_PARTY_NOTICES.md`, этот отчёт, `audits/FOUNDATION-BLOCKERS-2026-12-05.md`)
входит в тот же коммит. Push не выполнялся.

RD-5 (AEGIS-256, 2026-12-06) — код-часть одним логическим коммитом `5cdb906`
`feat(foundation): add AEGIS-256 with an isolated libsodium oracle (RD-5)`;
замер по `git diff --cached --numstat` перед коммитом: **41 путь, +6 900 / −2**.
Внутри: 10 файлов импорта `src/foundation/upstream/aegis/` (включая манифест и
дифф), 3 файла обвязки `src/foundation/wrappers/aegis/` (52 + 162 + 229 строк),
16 файлов + манифест оракула `tests/oracle/libsodium-aegis/`, 3 файла
`tests/foundation/data/aegis/` (генератор 339 строк, срез RFC 10032
`rfc10032-aegis256.txt` 4 973 байта, сгенерированный `kat_aegis256.h`), `test_aegis.c` (726),
`test_oracle_libsodium_aegis.c` (442), правки `CMakeLists.txt` (+110),
`src/crypto.c` (+20), `tests/test_crypto.c` (+2/−1) и
`tests/check_portability.py` (+41, двусторонний контроль `REAL_BUILD_CONTROLS`).
Отрицательных изменений в существующем коде нет, кроме счётчика реестра.
Документация (этот отчёт, `README.md`, `THIRD_PARTY_NOTICES.md`,
`audits/STAGE4-RD456-RESEARCH-2026-12-05.md`,
`audits/OWNER-DECISIONS-RD-2026-12-05.md`) — отдельным коммитом ниже.
Push не выполнялся; `src/kernels/**` и PQ-репозиторий не изменялись.

RD-6 (XChaCha20 и XChaCha20-Poly1305, 2026-12-06) — код-часть одним
логическим коммитом `b9dcd0a`
`feat(foundation): import XChaCha20 and XChaCha20-Poly1305 (RD-6)`; замер по
`git diff --cached --numstat` перед коммитом: **55 путей, +7 458 / −13**.
Внутри: 40 путей `src/foundation/upstream/libsodium/` (31 файл привозного вида —
8 TU / 1 216 строк, 22 заголовка / 1 644, `LICENSE` — плюс `FOUNDATION_MANIFEST.json`
и восемь `PATCHES/CL-SODIUM-0*.diff`), 3 файла обвязки
`src/foundation/wrappers/libsodium/` (317 + 156 + 155 строк), `test_libsodium.c`
(1 019) и `test_oracle_libsodium_xchacha.c` (366), 4 файла
`tests/foundation/data/libsodium/` (генератор 435 строк, `xchacha-a3-vectors.txt`
как байт-закреплённый вход, `draft-irtf-cfrg-xchacha-03.txt` целиком как
справочник, сгенерированный `kat_xchacha.h`), правки `CMakeLists.txt` (+89/−2),
`src/crypto.c` (+50), `tests/test_crypto.c` (+4/−3),
`tests/foundation/test_oracle_monocypher.c` (+5/−2) и двух `ORACLE_MANIFEST.json`
(aegis 2/2, monocypher 4/4). Отрицательные изменения в существующем коде — только
счётчик реестра, комментарий в RD-1-оракуле и исправленные provenance-строки
манифестов.

Замеры четырёх деревьев на тех же исходниках, что вошли в коммит (последняя
правка кода — 07:03, логи `ctest_*.log` от 07:11–07:17 того же дня; лежат в
`.scratch/g4/rd6/`, который в Git не входит): `build-found` (GCC, опции по умолчанию) — 36/37,
`build-m-clang-rel`, `build-m-ubsan`, `build-m-asan` — по 38/39. Единственный
FAIL во всех четырёх — `check_portability` со стоящими 1 140 находками
`src/kernels/sntrup1277` (открытое решение по D-8); вклад RD-6 в это число —
ноль находок, RD-6 не добавляет и ни одного объекта библиотеки вне своей цели.
`test_oracle_libsodium_xchacha` собран и пройден в трёх деревьях матрицы
(`checks=23`), в `build-found` он не собирается из-за `CRYPTO_TEST_ORACLE_MONOCYPHER=OFF`
по умолчанию (§32, пункт 11). Документация RD-6 — отдельным коммитом ниже.
Push не выполнялся; `src/kernels/**` и PQ-репозиторий не изменялись.

---

## 37. Подтверждение дополнительных требований RD-5 и RD-6 (решение 8)

Перечитаны и переизмерены 2026-12-06 на `build-found` (GCC, Foundation ON,
оракулы ON). Ничего из этого не принято на веру из разделов 35.5–35.6: каждая
строка — прямое измерение текущей сборки. Скрипт замера —
`.scratch/g4/verify_rd56.py`.

| Требование | чем подтверждается | живой замер |
|---|---|---|
| AEGIS собирается в скалярной конфигурации | флаг из реально записанной команды компиляции + двусторонний гейт-контроль `REAL_BUILD_CONTROLS` | `-DAEGIS_NO_VECTOR_SBOX` присутствует во всех трёх единицах AEGIS (`aegis256.c`, `common.c`, `cf_aegis.c`); `check_portability_selftest` PASS, находок по aegis 0 |
| барьер `optblocker_u16` локализован и не стал глобальной переменной | исходник + таблица внешних символов объектов + `check_globals` | `src/foundation/upstream/aegis/src/common.c:12` — `const volatile uint16_t optblocker_u16 = 0U;`, использование в `:22`; `nm` по всем восьми объектам со словом «aegis» не находит ни одного внешнего символа `optblocker`; `check_globals` — `checked 109 objects`, `CHECK_GLOBALS_OK` |
| `sodium_misuse()` не заменён заглушкой, `abort()` отсутствует | таблица неразрешённых внешних ссылок объектов libsodium | 8 объектов ядра libsodium, неразрешённых ссылок на `sodium_misuse`, `abort`, `randombytes`, `sodium_init` — нет; негативные пути проверяются тестами (`test_foundation_libsodium` → `TEST_LIBSODIUM_OK`) |
| полные upstream-идентификаторы в манифестах | схема v3, поле `revision` / `provenance` | 12 из 13 компонентов и все три оракула закреплены 40-символьным SHA-коммитом; `bearssl` — `revision: null` осознанно (RD-14): у импорта нет git-ревизии, закреплены `version: 0.6`, `archive_sha256 6705bba1…` и `sha512 f9ed2568…` из зеркала distfile, метод и обоснование записаны в `provenance.method` |
| дифференциальные проверки выполнены | выходы соответствующих наборов | `ORACLE_MONOCYPHER_ALL_PASS checks=3644`, `ORACLE_XCHACHA_ALL_PASS checks=23`, `ORACLE_XZ_CRC64_PASS checks=130`, `TEST_ORACLE_LIBSODIUM_AEGIS_OK`, `TEST_AEGIS_OK`, `TEST_LIBSODIUM_OK` |
| оракулы не попадают в поставку | содержимое архива + `check_static_link` + `check_exports` | `ar t static/libcryptolab.a` — 109 объектов, оракульных нет (единственное совпадение по слову «sodium» — собственный wrapper `cf_libsodium.c.obj`); `67 oracle symbols excluded, problems: 0`; `exports (2)` |

Ни одно требование не закрыто формально: там, где измерение невозможно на этом
хосте (CT-тайминги, Linux-путь `getrandom`), позиция в таблице статуса остаётся
`NOT RUN`, а не `PASS`.

---

## Таблица статуса по registry ID

Обозначения колонок проверок: PASS — выполнено и прошло в этом окружении;
NOT RUN — проверка не выполнялась; NOT APPLICABLE — проверки для этого класса
не существует; INHERITED — гарантия принята из внешнего источника с указанием
границ; BLOCKED — позиция не реализована; EXCLUDED — позиция выведена из планируемого
состава решением владельца, это не разрыв покрытия.

| Registry ID | Upstream | Revision | Implementation | Functional | Sanitizers | CT | Status |
|---|---|---|---|---|---|---|---|
| sha224 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha256 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha384 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha512 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha512-224 | — | — | — | NOT APPLICABLE | NOT APPLICABLE | NOT APPLICABLE | EXCLUDED (RD-3, 2026-12-05) |
| sha512-256 | — | — | — | NOT APPLICABLE | NOT APPLICABLE | NOT APPLICABLE | EXCLUDED (RD-3, 2026-12-05) |
| sha3-224 | HACL* | f557259007db99… | cf_hacl_hash + cf_hacl_keccak | PASS | PASS | NOT RUN | LANDED |
| sha3-256 | HACL* | f557259007db99… | cf_hacl_hash + cf_hacl_keccak | PASS | PASS | NOT RUN | LANDED |
| sha3-384 | HACL* | f557259007db99… | cf_hacl_hash + cf_hacl_keccak | PASS | PASS | NOT RUN | LANDED |
| sha3-512 | HACL* | f557259007db99… | cf_hacl_hash + cf_hacl_keccak | PASS | PASS | NOT RUN | LANDED |
| blake2b | BLAKE2/BLAKE2 | ed1974ea83433e… | cf_blake2 | PASS | PASS | NOT RUN | LANDED |
| blake2s | BLAKE2/BLAKE2 | ed1974ea83433e… | cf_blake2 | PASS | PASS | NOT RUN | LANDED |
| blake3 | BLAKE3-team/BLAKE3 | 3d2992d47ca48a… | cf_blake3 | PASS | PASS | NOT RUN | LANDED |
| shake128 | HACL* | f557259007db99… | cf_hacl_keccak | PASS | PASS | NOT RUN | LANDED |
| shake256 | HACL* | f557259007db99… | cf_hacl_keccak | PASS | PASS | NOT RUN | LANDED |
| cshake128 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| cshake256 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| turboshake128 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| turboshake256 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| kt128 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| kt256 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| hmac-sha256 | HACL* | f557259007db99… | cf_hacl_mac | PASS | PASS | NOT RUN | LANDED |
| hmac-sha384 | HACL* | f557259007db99… | cf_hacl_mac | PASS | PASS | NOT RUN | LANDED |
| hmac-sha512 | HACL* | f557259007db99… | cf_hacl_mac | PASS | PASS | NOT RUN | LANDED |
| hmac-sha3-256 | HACL* | f557259007db99… | cf_hacl_mac | PASS | PASS | NOT RUN | LANDED |
| hmac-sha3-384 | HACL* | f557259007db99… | cf_hacl_mac | PASS | PASS | NOT RUN | LANDED |
| hmac-sha3-512 | HACL* | f557259007db99… | cf_hacl_mac | PASS | PASS | NOT RUN | LANDED |
| kmac128 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| kmac256 | XKCP | d789b57c26dd7d… | cf_xkcp | PASS | PASS | NOT RUN | LANDED |
| poly1305 | HACL* | f557259007db99… | cf_hacl_aead | PASS | PASS | NOT RUN | LANDED |
| blake2b-keyed | BLAKE2/BLAKE2 | ed1974ea83433e… | cf_blake2 | PASS | PASS | NOT RUN | LANDED |
| blake2s-keyed | BLAKE2/BLAKE2 | ed1974ea83433e… | cf_blake2 | PASS | PASS | NOT RUN | LANDED |
| blake3-keyed | BLAKE3-team/BLAKE3 | 3d2992d47ca48a… | cf_blake3 | PASS | PASS | NOT RUN | LANDED |
| siphash-2-4 | veorq/SipHash | 32d067603b93b4… | cf_siphash | PASS | PASS | NOT RUN | LANDED |
| hkdf-sha256 | HACL* | f557259007db99… | cf_hacl_kdf | PASS | PASS | NOT RUN | LANDED |
| hkdf-sha384 | HACL* | f557259007db99… | cf_hacl_kdf | PASS | PASS | NOT RUN | LANDED |
| hkdf-sha512 | HACL* | f557259007db99… | cf_hacl_kdf | PASS | PASS | NOT RUN | LANDED |
| blake3-derive-key | BLAKE3-team/BLAKE3 | 3d2992d47ca48a… | cf_blake3 | PASS | PASS | NOT RUN | LANDED |
| argon2id | P-H-C phc-wiki-libs | f57e61e19229e2… | cf_argon2 | PASS | PASS | NOT RUN | LANDED |
| aes-128 | BearSSL | 0.6 | cf_bearssl | PASS | PASS | INHERITED¹ | LANDED |
| aes-192 | BearSSL | 0.6 | cf_bearssl | PASS | PASS | INHERITED¹ | LANDED |
| aes-256 | BearSSL | 0.6 | cf_bearssl | PASS | PASS | INHERITED¹ | LANDED |
| aes-128-gcm | BearSSL | 0.6 | cf_bearssl | PASS | PASS | INHERITED¹ | LANDED |
| aes-192-gcm | BearSSL | 0.6 | cf_bearssl | PASS | PASS | INHERITED¹ | LANDED |
| aes-256-gcm | BearSSL | 0.6 | cf_bearssl | PASS | PASS | INHERITED¹ | LANDED |
| chacha20 | HACL* | f557259007db99… | cf_hacl_stream | PASS | PASS | NOT RUN | LANDED |
| chacha20-poly1305 | HACL* | f557259007db99… | cf_hacl_aead | PASS | PASS | NOT RUN | LANDED |
| ascon-aead128 | ascon-c | 446347f21b209f… | cf_ascon | PASS | PASS | NOT RUN | LANDED |
| xchacha20 | jedisct1/libsodium | `77e1ce5d6dee871c…` (ISC) | `src/foundation/upstream/libsodium/` (8 TU, патчи CL-SODIUM-01…08) + `src/foundation/wrappers/libsodium/cf_libsodium.c`; дифференциальный оракул Monocypher 4.0.3 и векторы draft-irtf-cfrg-xchacha-03 A.3 только в тестах | PASS | PASS | NOT RUN | INTEGRATED (2026-12-06) |
| xchacha20-poly1305 | jedisct1/libsodium | `77e1ce5d6dee871c…` (ISC) | тот же импорт, `cf_libsodium_aead_*`; дифференциальный оракул Monocypher 4.0.3 и векторы draft-irtf-cfrg-xchacha-03 A.3 только в тестах | PASS | PASS | NOT RUN | INTEGRATED (2026-12-06) |
| aes-128-gcm-siv | — | — | — | NOT APPLICABLE | NOT APPLICABLE | NOT APPLICABLE | **EXCLUDED (RD-4, 2026-12-06)** |
| aes-256-gcm-siv | — | — | — | NOT APPLICABLE | NOT APPLICABLE | NOT APPLICABLE | **EXCLUDED (RD-4, 2026-12-06)** |
| aes-192-gcm-siv | — | — | — | NOT APPLICABLE | NOT APPLICABLE | NOT APPLICABLE | **EXCLUDED (RD-4, 2026-12-06: источник не поддерживает размер)** |
| aegis-256 | aegis-aead/aegis-bitsliced | `1ac46c4868b749d6…` (MIT) | `src/foundation/upstream/aegis/` + `src/foundation/wrappers/aegis/cf_aegis.c` (патч CL-AEGIS-01) | PASS | PASS | NOT RUN | INTEGRATED (2026-12-06) |
| xxh32, xxh64, xxh3-64, xxh3-128 | xxHash | c87183a77d67f7… (v0.8.4) | `src/foundation/wrappers/xxhash/cf_xxhash.c` | PASS | PASS | NOT RUN | INTEGRATED (2026-12-05) |
| rapidhash | Nicoshev/rapidhash | bc4b4baa48a15f… (tag rapidhash_v3) | `src/foundation/wrappers/rapidhash/cf_rapidhash.c` | PASS | PASS | NOT RUN | INTEGRATED (2026-12-05) |
| crc32 | libcrc (только генератор таблицы, RD-7) | `7719e2112a9a…` (v2.0-34), импорт байт-в-байт, в сборку не входит | `src/foundation/wrappers/crc/cf_crc.c` + `cf_crc32_table.h` | PASS | PASS | NOT RUN | INTEGRATED (2026-12-05) |
| crc32c | собственный детерминированный генератор (RD-7) | upstream-источника нет | `src/foundation/wrappers/crc/cf_crc.c` + `cf_crc32c_table.h` | PASS | PASS | NOT RUN | INTEGRATED (2026-12-05) |
| crc64-xz | таблица XZ (RD-8) | xz@`4ff438ec456af147…` (5.8.2beta), импорт байт-в-байт только как тестовый оракул; значения таблицы в собственном `cf_crc64_xz_table.h` | `src/foundation/wrappers/crc/cf_crc.c` + `cf_crc64_xz_table.h` | PASS | PASS | NOT RUN | INTEGRATED (2026-12-05) |
| system-rng | собственный код | — | `src/random.c` | PASS | PASS | NOT APPLICABLE | LANDED |
| kem_ml1024 | P1 FINAL | c27bb9afef9257… (список 559 файлов) | `src/kernels/mlkem1024` | PASS | PASS | INHERITED² | LANDED (без изменений) |
| sign_ml87 | P1 FINAL | тот же пин | `src/kernels/mldsa87` | PASS | PASS | INHERITED² | LANDED (без изменений) |
| kem_sntrup1277 | P1 FINAL | тот же пин | `src/kernels/sntrup1277` | PASS | PASS | INHERITED² | LANDED (без изменений) |

¹ Граница гарантии: D-4 принимает bitsliced-AES BearSSL как
constant-time по опубликованной классификации самого BearSSL, а не по местному
аудиту; локально подтверждено только отсутствие data-dependent ветвлений в
wrapper-слое и отсутствие не-портящейся ветки в сборке (патч CL-BE-01, гейт
`verify_foundation`). GCM-часть (`ghash_ctmul`) — таблично-умножаемая, её CT
статус локально не проверялся.
² Граница гарантии: `audits/CT-AUDIT-P2.1.md` и отчёты кампании по ML-DSA;
условия (`CONDITIONAL` / `NEEDS_INVESTIGATION`) перенесены как есть, заново не
перемерялись и этой работой не изменялись.

---

## Итог

Foundation собран, воспроизводится и проходит собственные проверки; реализовано
58 утверждённых ID из реестра (61 запись вместе с тремя PQ). Разрывов в составе
среди утверждённых ID не осталось: `aegis-256` закрыт RD-5 и импортирован
2026-12-06 (раздел 35.5), `xchacha20` и `xchacha20-poly1305` закрыты RD-6 и
импортированы 2026-12-06 (раздел 35.6); sha512-224 и sha512-256 выведены из
планируемого состава решением RD-3 (2026-12-05), AES-GCM-SIV — решением RD-4
(2026-12-06), и то и другое больше не считается разрывом: строки матрицы §5 и
таблицы статуса переведены BLOCKED → EXCLUDED. Дифференциальный оракул
закрывает десять операций: шесть по RD-1 и
`xchacha20` с `xchacha20-poly1305` по RD-6 против Monocypher, `crc64-xz` против
XZ (RD-8) и `aegis-256` против soft-бэкенда libsodium (RD-5), но не остальные
48 строк реестра; обязательная проверка CT для Foundation не выполнена ни для
одного компонента слоя.
По критерию §24 статус — **PARTIAL**:
завершённым Foundation объявлять нельзя.
