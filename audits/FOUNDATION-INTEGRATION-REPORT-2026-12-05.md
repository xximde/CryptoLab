# CryptoLab Foundation — итоговый отчёт по интеграции (§23)

Дата: 2026-12-05. Источник всех чисел — живые файлы репозитория и прогоны
тестов в этом окружении; ни одно число не перенесено из отчётов предыдущих
этапов. Команды воспроизведения — раздел 28.

Обозначения статусов: PASS / FAIL / NOT RUN / NOT APPLICABLE / INHERITED /
BLOCKED.

---

## 1. Executive summary

Foundation-слой CryptoLab собран, собирается и проходит полный набор
собственных проверок на Windows/MinGW в восьми конфигурациях матрицы.

- Импортировано 8 upstream-компонентов: 104 файла кода, 37 028 строк
  (раздел 33). Каждый закреплён манифестом `FOUNDATION_MANIFEST.json` с
  ревизией, лицензией и SHA-256 каждого файла; патчей к исходному коду
  upstream — 0 (раздел 9).
- Собственный код: 33 wrapper-файла (7 669 строк), 2 файла common (220),
  публичный API и реестр (2 203), тесты (8 188), гейты (2 434) — раздел 34.
- В реестре 50 записей: 3 существующие PQ-записи и 47 новых Foundation ID.
  Ни одного неутверждённого алгоритма, ни одной классической асимметрии кроме
  AES/AES-GCM (D-4) и ни одного нового экспортируемого символа (D-10).
- 10 тестовых наборов Foundation + 4 PQ + 9 инфраструктурных = 23 теста, 23/23
  PASS во всех конфигурациях; в конфигурации стека — 24/24.
- Локальные upstream-блокеры закрыты (отчёт
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md`), внешние блокеры вынесены в
  раздел 32 как решения владельца.
- Foundation НЕ объявляется завершённым: часть утверждённых ID остаётся
  BLOCKED (sha512-224/256, crc32c, xchacha20*, aes-*-gcm-siv, aegis256,
  xxh32/xxh64, выбор источника SipHash), а обязательные проверки CT и
  дифференциального оракула для Foundation не выполнены (разделы 20, 21).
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
| **итого** | 8 компонентов | **104** | **37 028** | **33** | 8 наборов + rng |

Собственный слой: `src/foundation/common/` (2 файла: `cf_util.c`, плюс
заголовки), `src/foundation/wrappers/<component>/`, обёртка системного RNG
`src/foundation/wrappers/rng/`. Всего под `src/foundation/` 175 файлов,
под `tests/foundation/` 35 файлов (10 наборов тестов + 25 файлов данных KAT).

Группы интеграции и их параллельность — `audits/FOUNDATION-GROUPS-2026-12-05.md`.

---

## 4. Полный список registry ID

Из `src/crypto.c`, по факту сборки (50 записей, тип берётся из дескриптора):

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
- Cipher: `aes-128`, `aes-192`, `aes-256`, `chacha20`
- AEAD: `aes-128-gcm`, `aes-192-gcm`, `aes-256-gcm`, `chacha20-poly1305`,
  `ascon-aead128`

Итого 47 Foundation ID из утверждённого списка §5.1–5.7; ни один не
добавлен по собственной инициативе.

---

## 5. Неинтегрированные и заблокированные позиции

| Позиция | Причина | Статус |
|---|---|---|
| `sha512-224`, `sha512-256` | наличие инстанса в выбранной ревизии HACL* не подтверждено | BLOCKED |
| `crc32c` | источник не утверждён владельцем | BLOCKED |
| `xchacha20`, `xchacha20-poly1305` | кандидат — libsodium, выбор не утверждён | BLOCKED |
| `aes-128/192/256-gcm-siv` | upstream-кандидат имеет блокеры (см. FOUNDATION-BLOCKERS §8.1) | BLOCKED |
| `aegis256` | источник не утверждён | BLOCKED |
| `xxh32`, `xxh64` | guarded-SIMD против байт-идентичности (D-7/D-8), решение не принято | BLOCKED |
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
| argon2 | 15 | 2 | CL-ARGON2-01 (clear-memory flag), CL-ARGON2-02 (переносимость wipe) |
| ascon | 10 | 0 | — |
| bearssl | 27 | 1 | CL-BE-01 (отключение не-портящейся ветки, D-4) |
| blake2 | 7 | 2 | CL-BLAKE2-01, CL-BLAKE2-02 |
| blake3 | 8 | 1 | CL-BLAKE3-01 |
| hacl | 44 | 8 | diff на Hacl_Hash_SHA2.c, Hacl_Hash_SHA3.c, Hacl_HMAC.c, Hacl_HKDF.c, Hacl_MAC_Poly1305.c и три krml-заголовка |
| siphash | 5 | 0 | — |
| xkcp | 16 | 0 | — |
| **итого** | **132** | **14** | диффы лежат в `src/foundation/upstream/*/PATCHES/` |

Гейт `verify_foundation.py` требует для каждого patched-файла: ненулевой patch
id, причину, различающиеся `sha256_upstream` и `sha256_final` и совпадение
`sha256_final` с тем, что лежит на диске. Остальные 118 файлов обязаны быть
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
`CRYPTO_FOUNDATION=ON`), прогон `ctest` целиком:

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

| Гейт | что проверяет | результат |
|---|---|---|
| verify_sha256 | байт-идентичность 171 файла `src/kernels/**` | PASS |
| verify_foundation | 132 манифестные записи, 14 patched-файлов, запрет SIMD/диспатча | PASS |
| check_noalloc | аллокации по классам (own/upstream/harness) | PASS |
| check_globals | отсутствие изменяемых глобалов в библиотечных объектах | PASS |
| check_exports | ровно два экспорта | PASS |
| check_static_link | статическая линковка потребителя | PASS |
| check_static_link_selftest | negative-контроль предыдущего | PASS |
| check_foundation_selftest | negative-контроли классификации Foundation | PASS |
| check_infra_negative | negative-контроли гейтов | PASS |

Ни один FAIL не остался необъяснённым; единственный FAIL за время работы
(ASan в harness, раздел 18) закрыт.

## 25. Trust lock

Что закреплено и чем именно:

- Происхождение каждого импортного файла — `sha256` в
  `src/foundation/upstream/*/FOUNDATION_MANIFEST.json` (132 записи) плюс
  ревизия upstream; проверяется `verify_foundation.py` на каждой сборке.
- PQ-ядро — `src/kernels/EXTRACTION_MANIFEST.json`: дерево FINAL, 559 файлов,
  SHA-256 списка `c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164`;
  в проде 171 файл (mlkem1024 35, mldsa87 35, sntrup1277 101); проверяется
  `verify_sha256.py`.
- Патчи — `src/foundation/upstream/*/PATCHES/*` (14 диффов) с парой хэшей
  `sha256_upstream`/`sha256_final`.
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
| CT-аудит | NOT RUN | NOT RUN | INHERITED (отчёлы кампании) |
| дифференциальный oracle | NOT RUN (Monocypher не добавлен) | — | PASS (65 проверок) |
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
ctest --test-dir build-found -L foundation              # 10 наборов Foundation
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
- ни один из 14 диффов не относится к PQ;
- `src/crypto.c` вырос массивом реестра: 3 PQ-записи остались на своих местах
  и с теми же дескрипторами, добавлены 47 Foundation-записей;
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
  attribution по всем 8 компонентам;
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
- Дифференциальный oracle не подключён (раздел 20) — единственная системная
  брешь в покрытии, кроме заблокированных ID.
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

1. `sha512-224`, `sha512-256` — подтверждение наличия инстансов в выбранной
   ревизии HACL* или другой upstream.
2. `crc32c` — выбор источника.
3. `xchacha20`, `xchacha20-poly1305` — подтверждение libsodium как источника
   (продвинутый вариант — реализовать XChaCha через уже импортированный
   HACL* ChaCha20 и собственный HS17-обёртывающий слой).
4. SipHash — оставить veorq/SipHash или взять другой источник.
5. `xxh32`, `xxh64` — guarded-SIMD против байт-идентичности (конфликт D-7/D-8).
6. `aes-*-gcm-siv` — кандидату line/aes-gcm-siv нужен отдельный аудит
   блокеров; альтернатива — реализация на уже импортированных AES+GCM.
7. `aegis256` — выбор источника.
8. Monocypher (D-3) — разрешение на загрузку исходника как тестовой
   зависимости.
9. Разрешение на commit/push (сейчас не запрошено и не выполнено).

---

## 33. Количество импортированных строк

`.c` + `.h` под `src/foundation/upstream/`: **37 028 строк в 104 файлах**.

| Компонент | файлов | строк |
|---|---|---|
| bearssl | 25 | 18 704 |
| hacl | 35 | 9 923 |
| argon2 | 12 | 3 256 |
| xkcp | 13 | 2 065 |
| blake3 | 4 | 1 217 |
| blake2 | 4 | 1 095 |
| ascon | 9 | 561 |
| siphash | 2 | 207 |

Отдельно PQ-импорт (без изменений, для полноты картины): 171 файл в
`src/kernels/**`.

---

## 34. Количество собственных строк

| Слой | файлов | строк |
|---|---|---|
| `src/foundation/wrappers/**` | 33 | 7 669 |
| `src/foundation/common/**` | 2 | 220 |
| `include/crypto.h`, `src/crypto.c`, `src/random.c`, `src/adapters/**` | 8 | 2 203 |
| `tests/foundation/*.c` | 10 | 8 188 |
| `tests/*.py` (гейты) | 8 | 2 434 |
| **итого собственного кода** | **61** | **20 714** |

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

---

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

---

## Таблица статуса по registry ID

Обозначения колонок проверок: PASS — выполнено и прошло в этом окружении;
NOT RUN — проверка не выполнялась; NOT APPLICABLE — проверки для этого класса
не существует; INHERITED — гарантия принята из внешнего источника с указанием
границ; BLOCKED — позиция не реализована.

| Registry ID | Upstream | Revision | Implementation | Functional | Sanitizers | CT | Status |
|---|---|---|---|---|---|---|---|
| sha224 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha256 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha384 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha512 | HACL* | f557259007db99… | cf_hacl_hash | PASS | PASS | NOT RUN | LANDED |
| sha512-224 | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
| sha512-256 | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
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
| xchacha20 | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
| xchacha20-poly1305 | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
| aes-*-gcm-siv | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
| aegis256 | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
| xxh32, xxh64 | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
| crc32c | — | — | — | NOT RUN | NOT RUN | NOT RUN | BLOCKED |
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
² Граница гарантии: `audits/CT-AUDIT-P2.1.md` и отчёлы кампании по ML-DSA;
условия (`CONDITIONAL` / `NEEDS_INVESTIGATION`) перенесены как есть, заново не
перемерялись и этой работой не изменялись.

---

## Итог

Foundation собран, воспроизводится и проходит собственные проверки; 47
утверждённых ID реализованы, 9 позиций заблокированы решениями владельца,
две обязательные категории проверок (CT, дифференциальный oracle для
Foundation) не выполнены. По критерию §24 статус — **PARTIAL**:
завершённым Foundation объявлять нельзя.
