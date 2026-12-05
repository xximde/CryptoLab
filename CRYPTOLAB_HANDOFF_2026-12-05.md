# CryptoLab — состояние проекта и handoff (2026-12-05)

Документ составлен в режиме **read-only**: ни одна сборка, тест, Git-операция,
загрузка или правка исходников в ходе его подготовки не выполнялись. Все числа и
статусы ниже извлечены из рабочего дерева, из записанных логов и из манифестов;
там, где отчёт расходится с файлом, приведён факт из файла и указано расхождение.

Всё, что нужно новому сеансу, чтобы продолжить работу без повторного анализа,
собрано здесь. Ссылки на первоисточники — в конце документа.

---

## 0. Сводка

**Окончательно утверждено и не пересматривается**

- Архитектура: один публичный заголовок `include/crypto.h`, неизменяемый
  реестр `crypto_registry[]` в `src/crypto.c`, ровно два экспортируемых символа
  (`crypto_get_alg`, `crypto_get_algorithms`), буферы и контексты принадлежат
  вызывающему (D-13).
- C17, `-pedantic-errors` для собственного кода; для импортируемого upstream —
  документированные per-target исключения (D-2). Только переносимый
  reference C: без ассемблера, интринсиков, target-атрибутов и CPU-dispatch (D-8).
- **D-0 (закрыто владельцем 2026-12-05): запрет динамических аллокаций связывает
  только собственный код CryptoLab** — `src/crypto.c`, `src/adapters/`,
  `src/random.c`, `src/foundation/common/`, `src/foundation/wrappers/`, `tests/`.
  Импортированный upstream (`src/kernels/**`, `src/foundation/upstream/**`)
  аллоцировать может. Возвращаться к глобальному запрету нельзя.
- Лицензирование: Apache-2.0 на собственный код + `LICENSE` / `THIRD_PARTY_NOTICES.md` (D-1).
- Состав реестра Foundation: **62 утверждённых Registry ID** (§5 спецификации),
  разбивка 13 hash + 8 XOF + 13 MAC + 5 KDF + 5 cipher + 9 AEAD + 5 fast-hash +
  3 checksum + 1 RNG.

**Фактически интегрировано (проверено по дереву)**

- В `src/crypto.c` — **50 строк реестра**: 47 Foundation + 3 PQ
  (`kem_ml1024`, `sign_ml87`, `kem_sntrup1277`).
- Foundation-слой: **8 upstream-компонентов**, 132 пропиннованных файла
  (37 028 строк импортированного C), 8 `FOUNDATION_MANIFEST.json`,
  **14 записей со статусом `patched`**; собственный слой — 15 wrapper-файлов
  и `cf_util`, 7 889 строк.
- Тесты Foundation: `tests/foundation/` — 35 файлов, 8 189 строк C,
  10 suite-бинарей; гейты `verify_foundation.py`, `check_static_link.py`
  (+ selftest), отрицательные контроли в `test_infra_negative.py`.
- Матрица Stage 4 записана в `.scratch/matrix.log`: 8 конфигураций,
  GCC Debug/Release, Clang Debug/Release, UBSan, ASan, stack-usage, test-RNG.

**Что реально верифицировано**

- Функциональная корректность 47 интегрированных ID — да (KAT/известные векторы,
  суммарно `checks=1331`, `1010`, `7738`, `148`, `112`, `54`, fails=0 в записанных
  логах).
- Целостность импорта, портативность, экспорт, отсутствие мутабельных глобалов,
  отсутствие аллокаций в собственном коде — да (гейты в той же матрице).
- **Constant-time — нет. Ни одного CT-аудита Foundation-слоя не запускалось.**
  Дифференциальный oracle на Monocypher — не запускался (источник уже скачан
  локально, но не импортирован; нужен п. «решения владельца»).

**Что осталось**

- 15 из 62 ID не в реестре. По фактическому составу дерева: **9 BLOCKED**
  (нет утверждённого источника либо источник противоречит D-4/D-8) и
  **6 NOT STARTED** (источники лежат в staging, но группа H не выполнялась).
- Незакрытое расхождение: `matrix.log` фиксирует провал
  `test_foundation_hacl_stream` в ASan-конфиге, а `LastTest.log` этого же
  каталога сборки (запись позднее по времени) — 23/23 pass. Конфигурацию нужно
  перезапустить.
- Стек, размер и время жизни: CT-кампания Foundation, Group H, 9 заблокированных
  позиций, коммит (запрещён без отдельного разрешения владельца).

**С какого конкретной задачи начинать новому сеансу**

1. Уточнить у владельца решения §11 (в первую очередь RD-1 — Monocypher-oracle,
   RD-2 — Gate D-8 vs xxHash/rapidhash, RD-3 — источник для SHA-512/224-256).
2. Затем — **перезапуск одной конфигурации `build-m-asan`** (только ctest, без
   пересборки) для закрытия расхождения §6.3. Это единственная незакрытая
   функциональная нестыковка.
3. После — Group H (fast-hash + checksum), потому что API
   (`CRYPTO_ALG_FAST_HASH`, `CRYPTO_ALG_CHECKSUM`, `crypto_crc_params`) в
   заголовке уже описан, а ни одна строка реестра его не использует.

---

## 1. Источники истины и метод проверки

Приоритет при расхождении: проверяемый факт из файла > записанный лог > отчёт.

| Что проверялось | Чем подтверждено |
|---|---|
| Состав реестра, имена, типы | `src/crypto.c`, блок `crypto_registry[]`, 50 инициализаторов `.name =` (посчитано regexp-извлечением, не по отчёту) |
| Публичный API | `include/crypto.h` (592 строки), структуры ops `hash/xof/mac/kdf/pbkdf/cipher/aead/fast_hash/checksum/rng/kem/sign` |
| Присутствие источников и патчей | `src/foundation/upstream/*/FOUNDATION_MANIFEST.json` (8 шт., 132 записи `path`, 14 `status: "patched"`) |
| Сборочная привязка | `CMakeLists.txt`: опции стр. 15-21, наборы флагов 31-41, `_up`/`_own` цели 230-254, регистрация тестов 535-634, регистрация гейтов 660-747 |
| Результаты прогонов | `.scratch/matrix.log` (итог по 8 конфигурациям) и `build-m-*/Testing/Temporary/LastTest.log` (построчные протоколы) |
| Состояние Git | `git rev-parse`, `git status --porcelain=v1` (без `-uall`) |
| Staging upstream | `F:\proj\pq\upstream-refs\foundation\dl\` — 14 каталогов: argon2, ascon, bearssl, blake2, blake3, hacl, libcrc, monocypher, rapidhash, rapidhash-v3, siphash, xkcp, xxhash, xz |
| Решения владельца | спецификация интеграции Foundation §2 (D-0…D-13) и `AGENTS.md` репозитория |

Проверенные утверждения «этого нет в источнике» всегда подтверждались двумя
способами — поиском токена в `src/foundation/upstream/**` и сверкой с локальной
копией upstream (см. §4). Никакие «результаты субагентов» и неподтверждённые
отчёты в документ не перенесены.

## 2. Зафиксированная архитектура и решения владельца D-0…D-13

### 2.1 Каркас

- Назначение: единая статическая библиотека переносимых reference-реализаций
  (PQ + Foundation) с ровно двумя экспортируемыми символами и lookup по строковому ID.
- Разделение дерева:
  - `src/crypto.c`, `src/adapters/`, `src/random.c` — публичный слой CryptoLab;
  - `src/kernels/**` — PQ-ядра (byte-identical import, `EXTRACTION_MANIFEST.json`);
  - `src/foundation/upstream/**` — импортированный upstream (8 компонентов, манифесты v2);
  - `src/foundation/wrappers/**` + `src/foundation/common/**` — собственный валидирующий слой;
  - `tests/**` — харнесс и гейты.
- Граница Foundation/PQ: Foundation не трогает `src/kernels/**`, PQ-работа не
  переносится в Foundation-отчёты и наоборот (D-5: никакой рефакторинг ради PQ).
- Research-часть живёт вне библиотеки: `F:\proj\pq\upstream-refs\` (staging и
  замеры) и `F:\proj\pq\*.md` (отчёты). В репозиторий она не импортируется.

### 2.2 Решения владельца (перенесены полностью, повторному обсуждению не подлежат)

| ID | Решение | Что связывает на практике |
|---|---|---|
| **D-0** | Запрет динамических аллокаций действует **только на собственный код** CryptoLab. Формулировка «в том числе внутри ядер» была ошибочной и исправлена в `README.md`, `include/crypto.h`, `tests/check_noalloc.py`. | Импорт может malloc/free/calloc сколько угодно. Гарантира вызывающему: API не создаёт и не расширяет видимый буфер и не просит ничего освобождать. Аллокации upstream в гейте — `NOTE`, не `FAIL`. |
| **D-1** | Лицензирование: собственный код Apache-2.0; `LICENSE` + `THIRD_PARTY_NOTICES.md` перечисляют все импорты и их лицензии. | Каждый манифест обязан нести `license`; файл уведомлений обязателен и существует. |
| **D-2** | Строгий C17, `CMAKE_C_EXTENSIONS OFF`, `-pedantic-errors` на собственный код; для upstream-целей — документированные per-target исключения. | Отклоняются `-fms-extensions`, GNU-расширения, `-std=gnu17`. Любая расслабленная цель должна быть названа в отчёте. |
| **D-3** | Monocypher — **только тестовый oracle**, никогда не линкуется в библиотеку. | Флаг `CRYPTO_TEST_ORACLE_MONOCYPHER=ON`, guard в `CMakeLists.txt:197-205`, путь `tests/oracle/monocypher/monocypher.c`. В shipped-объектах символа Monocypher быть не может. |
| **D-4** | BearSSL: AES/AES-GCM брать только в bitsliced-варианте; table-driven AES, зависящий от секрета, запрещён. | Отсюда блокеры AES-GCM-SIV и AEGIS-256: единственный переносимый путь в BearSSL — T-таблицы (`_aes_lut`), что решению противоречит. |
| **D-5** | PQ-часть изолирована; рефакторингов ради PQ не делать. | `src/kernels/**` не трогать без утверждённого patch manifest. |
| **D-6** | Использовать **оба** источника: HACL* и XKCP. | SHA-2/HMAC/HKDF/Poly1305/ChaCha20 — HACL*; cSHAKE/TurboSHAKE/KMAC/KT — XKCP. Дублирование SHA-3/SHAKE (HACL* и XKCP) осознанно. |
| **D-7** | Namespacing: (a) штатный механизм upstream → (b) compile definitions → (c) минимальный документированный патч. Собственный префикс — `cf_`. | Ascon решён шагом (b) (`-Dcrypto_aead_encrypt=cf_ascon_aead128_encrypt`), Argon2/BLAKE2/BLAKE3/SipHash/HACL*/XKCP — своими заголовками-прослойками `*_namespace.h`. |
| **D-8** | Только переносимый reference C: запрет ASM, AVX2/AVX-512, AES-NI, NEON, GFNI, скрытого dispatch, динамической загрузки. | Технически исполняется `tests/verify_foundation.py` (BANNED-регуляры по байтам файла, см. §4.6 — именно он конфликтует с xxHash/rapidhash). |
| **D-9** | Отдельный гейт статической линковки. | `tests/check_static_link.py` + `tests/static_link_baseline.json`: разрешённые префиксы `crypto_`, `cf_` и шаблоны `^mlkem_` (25), `^mld` (91), `^br_` (31) = 147 измеренных символов вне префиксов. |
| **D-10** | Один заголовок, статический реестр, два экспорта. | `tests/check_exports.py` держит ровно эти два символа. |
| **D-11** | Argon2 — официальный P-H-C reference (`phc-winner-argon2`), не альтернативы. | Ревижия зафиксирована в манифесте, лицензия CC0-1.0 OR Apache-2.0. |
| **D-12** | Argon2id: raw-формат + PHC-кодирование + verify через upstream `encoding.c`. | В реестре capabilities `CRYPTO_CAP_PHC`; тест `test_foundation_argon2.c` покрывает кодирование/verify (в логе — 8× «verify rejects a wrong password» и т. п.). |
| **D-13** | Контекст обёртки принадлежит вызывающему. | Все `ctx_init/ctx_update/ctx_finalize/ctx_clear` работают на `void *ctx` из памяти вызывающего; библиотека ничего не аллоцирует и не освобождает. |

### 2.3 Прочие зафиксированные свойства (не D-решения, но проверяются гейтами)

- Нет потоков и примитивов синхронизации (исключение — `tests/test_threads.c`,
  намеренно негативный контроль); нет `abort()`/`exit()`/`signal()`/`setjmp()`;
  нет `dlopen()`/`LoadLibrary()`; нет мутабельных глобалов
  (`tests/check_globals.py`, только библиотечные объекты); нет TLS, скрытых
  контекстов, обязательных init/deinit.
- Коды ошибок: OK 0, INVALID_ARG -1, RANDOM -2, VERIFY -3, INTERNAL -4,
  OUTPUT_TOO_SMALL -5, CONTEXT -6, MEMORY -7, UNSUPPORTED -8.
- Capability bits: ONESHOT 0x1 … PHC 0x400; `capabilities` сверяются с
  непустыми указателями ops на каждой строке реестра (тест `test_crypto`).
- Классификация в гейтах — **по пути исходника** (path-first): неизвестная или
  переименованная цель попадает в самый строгий класс, а не в льготный.
  Пустое множество объектов, неизвестный формат или обрезанный объект — жёсткий FAIL.

## 3. Реестр: 62 утверждённых Registry ID

**Фактическое число зарегистрированных алгоритмов: 50 строк в `crypto_registry[]`**
(`src/crypto.c`, посчитано по инициализаторам `.name =`). Из них
**47 — позиции Foundation** из утверждённых 62, и **3 — PQ** (`kem_ml1024`,
`sign_ml87`, `kem_sntrup1277`), относящиеся к исходной задаче, а не к Foundation-реестру.
Не совпадающих с утверждённым списком имён в реестре нет: 62 − 47 = 15 позиций
отсутствуют, они перечислены в концах групп и разобраны в §4.

Обозначения колонок: **ИСТ** — файлы upstream в `src/foundation/upstream/<компонент>/`;
**МАН** — `FOUNDATION_MANIFEST.json`; **ОБР** — файл собственной обёртки;
**ДЕС** — публичный дескриптор/ops в `include/crypto.h`; **РЕЕ** — строка в реестре;
**СБОР** — сборка в данной конфигурации; **ФУНК** — suite с нулевым `fails`;
**САН** — ASan и UBSan прогнаны над этим suite; **CT** — constant-time-проверка.

Suite-ключи: H = `test_foundation_hacl_hash` (checks=1331), K =
`test_foundation_hacl_keccak` (7738), S = `test_foundation_hacl_stream` (1010),
X = `test_foundation_xkcp` (148), B = `test_foundation_blake` (112),
A = `test_foundation_aes`, G = `test_foundation_argon2`, C = `test_foundation_ascon` (54),
R = `test_foundation_rng`, U = `test_cf_util`; плюс во всех случаях `test_crypto`
(5×50 проверок реестра: имя, тип, самосогласованность, соответствие capabilities
и указателям ops, размеры ключей).

Для всех 47 интегрированных строк одинаково: ИСТ ✓, МАН ✓, ОБР ✓, ДЕС ✓, РЕЕ ✓,
СБОР ✓ (GCC/Clang, Debug/Release), САН ✓ (UBSan 23/23; ASan — см. расхождение §6.3),
CT = **NOT RUN**, статус = **INTEGRATED**. Ни одна позиция не может быть помечена
VERIFIED: утверждённая функциональная матрица не является CT-аудитом.
В колонках групп ниже приведены только отличающиеся значения.

### 3.1 Криптографические хэши (5.1, 13 ID)

| ID | Тип | Upstream @ rev | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| sha224 | HASH | hacl @ f5572590 | `wrappers/hacl/cf_hacl_hash.c` | H | INTEGRATED |
| sha256 | HASH | hacl @ f5572590 | `cf_hacl_hash.c` | H | INTEGRATED |
| sha384 | HASH | hacl @ f5572590 | `cf_hacl_hash.c` | H | INTEGRATED |
| sha512 | HASH | hacl @ f5572590 | `cf_hacl_hash.c` | H | INTEGRATED |
| sha512-224 | HASH | — | — | — | **BLOCKED** (§4.1) |
| sha512-256 | HASH | — | — | — | **BLOCKED** (§4.1) |
| sha3-224 | HASH | hacl @ f5572590 (дубль с xkcp по D-6) | `cf_hacl_keccak.c` | K | INTEGRATED |
| sha3-256 | HASH | hacl @ f5572590 | `cf_hacl_keccak.c` | K | INTEGRATED |
| sha3-384 | HASH | hacl @ f5572590 | `cf_hacl_keccak.c` | K | INTEGRATED |
| sha3-512 | HASH | hacl @ f5572590 | `cf_hacl_keccak.c` | K | INTEGRATED |
| blake2b | HASH | blake2 @ ed1974ea | `wrappers/blake2/cf_blake2.c` | B | INTEGRATED |
| blake2s | HASH | blake2 @ ed1974ea | `cf_blake2.c` | B | INTEGRATED |
| blake3 | XOF | blake3 @ 3d2992d4 | `wrappers/blake3/cf_blake3.c` | B | INTEGRATED |

Замечание: в реестре `blake3` объявлен как `CRYPTO_ALG_XOF`, а не HASH — при том что
спецификация §5.1 относит его к хэшам. Расхождение оформлено как документированное:
тип в реестре соответствует тому, что BLAKE3-ключевой режим и derive-key вынесены в
MAC/KDF, а базовая операция даёт произвольную длину.

### 3.2 XOF (5.2, 8 ID)

| ID | Тип | Upstream @ rev | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| shake128 | XOF | hacl @ f5572590 | `cf_hacl_keccak.c` | K | INTEGRATED |
| shake256 | XOF | hacl @ f5572590 | `cf_hacl_keccak.c` | K | INTEGRATED |
| cshake128 | XOF | xkcp @ d789b57c | `wrappers/xkcp/cf_xkcp.c` | X | INTEGRATED |
| cshake256 | XOF | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |
| turboshake128 | XOF | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |
| turboshake256 | XOF | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |
| kt128 | XOF | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |
| kt256 | XOF | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |

### 3.3 MAC (5.3, 13 ID)

| ID | Тип | Upstream @ rev | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| blake2b-keyed | MAC | blake2 @ ed1974ea | `cf_blake2.c` | B | INTEGRATED |
| blake2s-keyed | MAC | blake2 @ ed1974ea | `cf_blake2.c` | B | INTEGRATED |
| blake3-keyed | MAC | blake3 @ 3d2992d4 | `cf_blake3.c` | B | INTEGRATED |
| siphash-2-4 | MAC | siphash @ 32d06760 | `wrappers/siphash/cf_siphash.c` | B | INTEGRATED |
| hmac-sha256 | MAC | hacl @ f5572590 | `wrappers/hacl/cf_hacl_mac.c` | H | INTEGRATED |
| hmac-sha384 | MAC | hacl @ f5572590 | `cf_hacl_mac.c` | H | INTEGRATED |
| hmac-sha512 | MAC | hacl @ f5572590 | `cf_hacl_mac.c` | H | INTEGRATED |
| hmac-sha3-256 | MAC | hacl @ f5572590 | `cf_hacl_mac.c` | H | INTEGRATED |
| hmac-sha3-384 | MAC | hacl @ f5572590 | `cf_hacl_mac.c` | H | INTEGRATED |
| hmac-sha3-512 | MAC | hacl @ f5572590 | `cf_hacl_mac.c` | H | INTEGRATED |
| kmac128 | MAC | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |
| kmac256 | MAC | xkcp @ d789b57c | `cf_xkcp.c` | X | INTEGRATED |
| poly1305 | MAC | hacl @ f5572590 | `wrappers/hacl/cf_hacl_aead.c` | S | INTEGRATED (только one-shot: upstream-стриминг `Hacl_MAC_Poly1305_malloc/_copy/_update/_digest/_free` намеренно не вызывается) |

### 3.4 KDF / PBKDF (5.4, 5 ID)

| ID | Тип | Upstream @ rev | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| hkdf-sha256 | KDF | hacl @ f5572590 | `wrappers/hacl/cf_hacl_kdf.c` | H | INTEGRATED |
| hkdf-sha384 | KDF | hacl @ f5572590 | `cf_hacl_kdf.c` | H | INTEGRATED |
| hkdf-sha512 | KDF | hacl @ f5572590 | `cf_hacl_kdf.c` | H | INTEGRATED |
| blake3-derive-key | KDF | blake3 @ 3d2992d4 | `cf_blake3.c` | B | INTEGRATED |
| argon2id | PBKDF | argon2 @ f57e61e1 | `wrappers/argon2/cf_argon2.c` | G | INTEGRATED (raw + PHC encode/verify по D-12; ограничения памяти — §4.7) |

### 3.5 Симметричные шифры (5.5, 5 ID)

| ID | Тип | Upstream @ rev | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| aes-128 | CIPHER | bearssl @ 0.6 | `wrappers/bearssl/cf_bearssl.c` | A | INTEGRATED (bitsliced, D-4) |
| aes-192 | CIPHER | bearssl @ 0.6 | `cf_bearssl.c` | A | INTEGRATED |
| aes-256 | CIPHER | bearssl @ 0.6 | `cf_bearssl.c` | A | INTEGRATED |
| chacha20 | CIPHER | hacl @ f5572590 | `wrappers/hacl/cf_hacl_stream.c` | S | INTEGRATED (`Hacl_Chacha20_chacha20_encrypt/_decrypt`, nonce 12 байт) |
| xchacha20 | CIPHER | libsodium (по §5.5) | — | — | **BLOCKED** (§4.3) |

### 3.6 AEAD (5.6, 9 ID)

| ID | Тип | Upstream @ rev | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| aes-128-gcm | AEAD | bearssl @ 0.6 | `cf_bearssl.c` | A | INTEGRATED |
| aes-192-gcm | AEAD | bearssl @ 0.6 | `cf_bearssl.c` | A | INTEGRATED |
| aes-256-gcm | AEAD | bearssl @ 0.6 | `cf_bearssl.c` | A | INTEGRATED |
| aes-128-gcm-siv | AEAD | «подобрать» | — | — | **BLOCKED** (§4.2) |
| aes-256-gcm-siv | AEAD | «подобрать» | — | — | **BLOCKED** (§4.2) |
| chacha20-poly1305 | AEAD | hacl @ f5572590 | `cf_hacl_aead.c` | S | INTEGRATED |
| xchacha20-poly1305 | AEAD | libsodium | — | — | **BLOCKED** (§4.3) |
| aegis256 | AEAD | «подобрать» | — | — | **BLOCKED** (§4.4) |
| ascon-aead128 | AEAD | ascon @ 446347f2 (v1.3.0, SP 800-232) | `wrappers/ascon/cf_ascon.c` | C | INTEGRATED |

### 3.7 Некриптографические хэши (5.7, 5 ID)

| ID | Тип | Upstream | ИСТ | МАН | ОБР | РЕЕ | ФУНК | Статус |
|---|---|---|---|---|---|---|---|---|
| xxh32 | FAST_HASH | xxHash 0.8.4 | ✗ (только staging) | ✗ | ✗ | ✗ | ✗ | **NOT STARTED** (§4.5) |
| xxh64 | FAST_HASH | xxHash 0.8.4 | ✗ | ✗ | ✗ | ✗ | ✗ | **NOT STARTED** (§4.5) |
| xxh3-64 | FAST_HASH | xxHash 0.8.4 | ✗ | ✗ | ✗ | ✗ | ✗ | **NOT STARTED** (§4.5) |
| xxh3-128 | FAST_HASH | xxHash 0.8.4 | ✗ | ✗ | ✗ | ✗ | ✗ | **NOT STARTED** (§4.5) |
| rapidhash | FAST_HASH | rapidhash (2 варианта: v3 и HEAD) | ✗ | ✗ | ✗ | ✗ | ✗ | **NOT STARTED** (§4.6) |

### 3.8 Контрольные суммы (5.8, 3 ID)

| ID | Тип | Источник по §5.8 | ИСТ | РЕЕ | Статус |
|---|---|---|---|---|---|
| crc32 | CHECKSUM | libcrc (CRC32/ISO-HDLC) | ✗ (staging есть: `dl/libcrc/src/crc32.c`) | ✗ | **NOT STARTED** (§4.8) |
| crc32c | CHECKSUM | таблица, воспроизводимо генерируемая | ✗ | ✗ | **BLOCKED** (§4.8) |
| crc64-xz | CHECKSUM | XZ Utils | ✗ (staging есть: `dl/xz/src/liblzma/check/`) | ✗ | **BLOCKED** (§4.8) |

### 3.9 RNG (5.9, 1 ID)

| ID | Тип | Источник | ОБР | ФУНК | Статус |
|---|---|---|---|---|---|
| system-rng | RNG | `src/random.c` (BCrypt/GetRandom, собственный код) | `wrappers/rng/cf_rng.c` | R | INTEGRATED (CT вне области применимости: источник энтропии — ОС) |

### 3.10 Сводка по статусам

| Статус | Кол-во | Комментарий |
|---|---:|---|
| VERIFIED | **0** | Требуется закрытый CT-аудит (§7) |
| INTEGRATED | **47** | Собрано, зарегистрировано, функционально проверено, санитайзеры прогнаны; CT не делался |
| PARTIAL | **0** | Формально нет ни одной: все 47 дошли до реестра и тестов целиком |
| BLOCKED | **9** | §4.1–§4.4, §4.8 |
| NOT STARTED | **6** | §4.5–§4.8 (группа H не выполнялась) |
| **Итого утверждённых** | **62** | 50 = 47 + 3 PQ в самом реестре |

## 4. Заблокированные и незапущенные позиции: фактический состав

Состав установлен по рабочему дереву, а не по отчёту: для каждой позиции из §3,
не имеющей строки в реестре, проверено (а) есть ли файл в
`src/foundation/upstream/**`, (б) есть ли локальная staging-копия, (в) содержит ли
утверждённый upstream нужный примитив (поиск токена по исходникам). Расхождение с
`audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` только одно и оно количественное:
в отчёте «9 заблокированы» — это те же 9 BLOCKED, но 6 позиций группы H в отчёте
не разложены, и ниже они названы явно.

### 4.1 `sha512-224`, `sha512-256` — BLOCKED, нет утверждённого источника

- Проверено: в `src/foundation/upstream/hacl/**` токены `Sha512_224|Sha512_256`
  не встречаются (0 совпадений), в `src/foundation/upstream/bearssl/**`
  `br_sha512_(224|256)` также 0 совпадений. То есть оба утверждённых источника
  (§5.1 → HACL*/BearSSL) этих вариантов не содержат.
- Утверждённого альтернативного источника нет: кандидаты рассматривались в
  `audits/FOUNDATION-SOURCE-GAPS-2026-12-05.md`, LibreSSL не подтверждён
  (404 на проверенных путях; загрузка запрещена в этом сеансе).
- Варианты: **A** — импортировать отдельный маленький portable-файл из нового
  upstream (нужен выбор + проверка лицензии и byte-identity); **B** — написать
  собственный `cf_sha512_224/256` поверх уже импортированного SHA-512 ядра
  (законно: это собственный код, тот же IV-табличный сдвиг, ~40 строк, но
  выходит за модель «только импорт» и требует нового гейта differential-теста);
  **C** — вывести ID из реестра и пересмотреть §5.1.
- Рекомендация: **B** — минимальный риск, нулевой новый upstream, собственный код
  подпадает под уже действующие строгие гейты; обязательна поддержка владельца.
- Нужен ответ владельца: **да** (это изменение состава исходников и модели импорта).

### 4.2 `aes-128-gcm-siv`, `aes-256-gcm-siv` — BLOCKED, конфликт с D-4

- Проверено: BearSSL 0.6 в дереве GCM-SIV не содержит (`siv` встречается только в
  словах `inclusive/successive/…`, 0 реализаций). Spec §5.6 помечает источник как
  «подобрать».
- Единственные известные portable-реализации: (i)/libsodium (использует
  table-driven AES — прямое противоречие D-4), (ii) BearSSL c25519-layer AES-GCM-SIV
  в более новых ветках (не проверен, требует загрузки), (iii) собственный SIV-слой
  (двойной шифрование/CTR + Polyval) поверх **уже принятого** bitsliced AES и
  GHASH из BearSSL.
- Варианты: **A** — GCM-SIV как собственный construction-слой над `cf_bearssl_aes`
  (D-4 соблюдён, но это crypto-код собственные, требует полноценного CT-аудита);
  **B** — импорт (i) с принудительным bitsliced AES — несовместимо с (i) без патча
  ядра; **C** — вывод ID из реестра.
- Рекомендация: **A**, если позиции нужны; иначе **C**. Оба варианта — решение владельца.

### 4.3 `xchacha20`, `xchacha20-poly1305` — BLOCKED, отложенное решение владельца

- В коде это зафиксировано явно, а не как забытая работа:
  `src/foundation/wrappers/hacl/cf_hacl_stream.c:7-9` — «XChaCha20 and
  XChaCha20-Poly1305 are deliberately absent: cf_hacl.h declares no
  extended-nonce entry point, and the owner decision on that variant is still
  open»; `src/foundation/wrappers/hacl/cf_hacl_aead.c:5-8` — то же и
  «the spec forbids taking the extended-nonce construction from HACL*».
- Проверено: HACL*-дерево даёт только `Hacl_Chacha20_chacha20_encrypt/_decrypt`
  (nonce 12 байт) — XChaCha-варианта нет. Утверждённый источник §5.5/§5.6 —
  libsodium, который в Foundation не импортировался ни одним группы.
- Варианты: **A** — импорт libsodium-only `stream/chacha20`+`aead_xchacha20`
  (тянет `sodium_*` зависимости и требует обхода `sodium_init()`, что является
  отдельным блокером по модели «no mandatory init»); **B** — construction-слой
  HKDF-подобного H-HMAC-предподчисления над уже принятым `chacha20` (собственный код,
  24-байтный nonce → subkey 16 байт, классическая XChaCha-конструкция);
  **C** — вывод ID.
- Рекомендация: **B** (собственный код над принятым ядром, никаких новых upstream,
  никакого mandatory init). Нужен ответ владельца: **да**.

### 4.4 `aegis256` — BLOCKED, тот же конфликт с D-4

- Проверено: `aegis` не встречается ни в одном файле `src/foundation/upstream/**`
  (0 совпадений). Spec §5.6: источник «подобрать».
- Известные portable-реализации завязаны на T-таблицы AES
  (`softaes.c:51 static const uint32_t _aes_lut[1024]` в варианте libsodium) —
  противоречие D-4; либо на SIMD (противоречие D-8).
- Варианты: **A** — найти или принять bitsliced-реализацию AEGIS (на данный момент не
  найдена); **B** — собственный portable AEGIS-256 (значительный объём криптокода
  и полноценный CT-аудит); **C** — вывести ID из реестра и зафиксировать отказ.
- Рекомендация: **C** — цена/польза неблагоприятна для reference-библиотеки.
  Нужен ответ владельца: **да**.

### 4.5 xxHash (4 ID) — NOT STARTED; можно ли использовать неизменённый upstream со scalar-бэкендом?

Ответ по фактам: **собрать — можно, принять через действующие гейты — нельзя.**

- Стадия: файлы лежат только в staging (`F:\proj\pq\upstream-refs\foundation\dl\xxhash\`,
  v0.8.4: `xxhash.h`, `xxhash.c` 1 855 B, `xxh3.h` 2 394 B — редирект-заглушка,
  `xxh_x86dispatch.c` 32 134 B). В `src/foundation/upstream/` каталога `xxhash` нет.
- Штатная конфигурация сборки действительно позволяет зафиксировать scalar-путь:
  `xxhash.h:4004` — `#ifndef XXH_VECTOR /* can be defined on command line */`,
  далее цепочка автовыбора 4005-4034 (`__SSE2__ || _M_X64` → `XXH_SSE2`,
  иначе `XXH_SCALAR` на 4033). То есть `-DXXH_VECTOR=XXH_SCALAR` +
  `-DXXH_FORCE_MEMORY_ACCESS=0` (строки 2295-2301: по умолчанию 1 при `__GNUC__`,
  что ломает `-pedantic-errors`) даёт полностью скалярный, C17-чистый код, и
  `xxh_x86dispatch.c` просто не добавляется в цель. Namespacing решается штатно
  (D-7 шаг a): `XXH_NAMESPACE`/`XXH_IPREF`, строки 322-328.
- **Но** гейт `tests/verify_foundation.py` сканирует файлы как байты и отбраковывает
  сам текст, даже недостижимый при выбранной конфигурации: паттерн
  «hardware intrinsic header» (строки 56-59) ловит `#include <immintrin.h>` на
  `xxhash.h:3882` и `#include <emmintrin.h>` на 3884, а паттерн
  «hardware-specific macro» (66-68) ловит `_MSC_VER` на 3895-3897. Проверка
  выполняется для всех `.c/.h` компонента (143-159) независимо от флагов сборки.
- Вывод: **ручное вырезание SIMD продолжать не нужно** — оно противоречит и
  byte-identity, и документированной модели патчей. Нужен один из двух честных
  вариантов:
  - **A (рекомендую)** — расширить гейт декларативным полем манифеста
    (`portability: "portable-c-with-declared-inert-dispatch"` + обязательный
    compile-definition `-DXXH_VECTOR=XXH_SCALAR`), т. е. отличить
    «текст есть, но недостижим при зафиксированной конфигурации» от реального
    dispatch. Это решение об изменении гейта → нужно согласие владельца, плюс
    отрицательный контроль в `test_infra_negative.py`.
  - **B** — минимальный документированный патч (D-7 шаг c): удалить три
    `#if`-блока; нарушает byte-identity и требует `PATCH_MANIFEST`-записей, хуже
    по проверяемости.
  - **C** — отказаться от 4 ID.

### 4.6 `rapidhash` — NOT STARTED, тот же конфликт гейта + не зафиксирована ревизия

- Staging: `dl/rapidhash-v3/rapidhash.h` (574 строки) и `dl/rapidhash/rapidhash.h`
  (568 строк, вариант HEAD). Это два разных файла; byte-identity нельзя обеспечить,
  пока не выбран один. В `PREFLIGHT`-отчёте расхождение зафиксировано.
- Текст содержит `#if defined(_MSC_VER)` / `# include <intrin.h>` /
  `# pragma intrinsic(_umul128)` (строки 33-38) → тот же отказ гейта, что и в §4.5.
- Варианты те же A/B/C + обязательный выбор ревизии (рекомендую v3, как
  версионированный релиз). Нужен ответ владельца: **да** (и ревизия, и гейт).

### 4.7 `argon2id` — INTEGRATED, но с зафиксированными ограничениями

- Ограничение OOM-канала: `ARGON2_MAX_MEMORY` = `UINT32_MAX` ⇒ теоретический
  запрос до ~4.4 ТБ через `malloc` upstream. По D-0 это допустимо (код upstream),
  но для вызывающего это означает, что `CRYPTO_ERR_MEMORY` приходит из
  `posix_memalign`/`aligned_alloc`-пути, а не из собственной проверки. Проверено по
  исходникам и по §8.4 отчёта о блокерах; формулировка «posix_memalign» в
  `FOUNDATION-INTEGRATION-REPORT` §15 требует уточнения, потому что в дереве
  канал выделения — `aligned_alloc`/`malloc` c fallback (см. патч CL-ARGON2-02).
- Локальные патчи: 2 (`include/argon2.h`, `src/core.c`) — `clear-memory` флаг и
  переносимость wipe. Оба в манифесте с `patch` + `reason`, hashes различаются (гейт ✓).
- CT — не делался; Argon2 по построению зависит от секрета (пароль) в
  адресациях блоков, поэтому попадает в обязательную категорию §7.

### 4.8 Контрольные суммы: `crc32` (NOT STARTED), `crc32c` и `crc64-xz` (BLOCKED)

- `crc32` — источник есть локально: `dl/libcrc/src/crc32.c` (плюс crc8/16/64_ecma/
  crc64_we/ccitt/kermit/dnp/sick/nmea). Ничего не импортировано, потому что группа H
  не выполнялась. Это **не блокер**, а объём работы: нужно завести компонент,
  манифест v2, обёртку `cf_libcrc_*`, строку реестра и KAT.
- `crc32c` — проверено: в `libcrc` Castagnoli нет (0 совпадений по `castagnoli|crc32c|
  0x82f63b78`), в HACL*/BearSSL/XKCP нет, в XZ Utils — только в `crc32_x86.S`
  (ассемблер → запрещено D-8). Утверждённый §5.8 путь «воспроизводимо генерируемая
  таблица» означает генератор в собственном коде, что ломает модель
  byte-identical-импорта. Нужен ответ владельца (собственный код с таблицей,
  сгенерированной детерминированно, vs вывод ID).
- `crc64-xz` — источник есть (`dl/xz/src/liblzma/check/`), но portable-путь
  `crc64_small.c:15` объявляет `static uint64_t crc64_table[256];` (мутабельный
  глобал) и инициализирует его через `__attribute__((__constructor__))`
  (`crc64_init`, строки 19-24, poly `0xC96C5795D7870F42`). Это нарушает два
  неизменных правила гейтов («no mutable global state», «no mandatory init») и
  требует либо D-7-шаг-c патча на const-таблицу `crc64_table_le.h`, которая в
  дереве есть (523 строки), либо отказа. Рекомендую патч-вариант с const-таблицей
  (такой же, как у `crc32_table_le.h`, 527 строк) — он убирает и глобал, и конструктор.

### 4.9 Итог по §4

| Позиция | Класс | Причина одного уровня | Решение владельца |
|---|---|---|---|
| sha512-224, sha512-256 | BLOCKED | нет источника в утверждённых upstream | да |
| aes-128-gcm-siv, aes-256-gcm-siv | BLOCKED | единственный portable-путь — table AES (D-4) | да |
| aegis256 | BLOCKED | table AES (D-4) или SIMD (D-8) | да |
| xchacha20, xchacha20-poly1305 | BLOCKED | libsodium не импортирован; конструкция по spec запрещена из HACL* | да (уже откладывалось) |
| crc32c | BLOCKED | источника нет нигде, генерация таблицы = собственный код | да |
| crc64-xz | BLOCKED | мутабельный глобал + constructor в portable-пути XZ | да (патч) |
| xxh32, xxh64, xxh3-64, xxh3-128 | NOT STARTED | группа H не выполнялась + гейт D-8 отвергает текст upstream | да (по гейту) |
| rapidhash | NOT STARTED | то же + не выбрана ревизия (v3 vs HEAD) | да |
| crc32 | NOT STARTED | группа H не выполнялась | нет (обычная работа) |

## 5. Состояние интеграционных групп

Постановка групп — `audits/FOUNDATION-GROUPS-2026-12-05.md` §4 (B…I; отдельного
заголовка «Group A» в брифе нет, под «группой A» в отчётах понимается базовый слой
гейтов и сцены stage 0/1). Ниже — что по каждой группе подтверждается деревом.

### 5.1 Группа A / база (гейты, манифест-схема, статическая линковка)

- Задача: создать проверяемую сцену, на которую опираются все импорты.
- Сделано: `tests/verify_foundation.py` (схема манифеста v2 + байтовый
  D-8-скан + completeness-проверка + `--selftest` с 8 контролируемыми дефектами),
  `tests/check_static_link.py` + `tests/static_link_baseline.json` (+ selftest),
  `src/foundation/common/cf_util.{c,h}` (проверки указателей/длины,
  `cf_ct_eq`/`cf_ct_cpy`, арифметика без переполнения), регистрация 4-х
  гейтов в `CMakeLists.txt:660-747`, отрицательные контроли в
  `tests/test_infra_negative.py`.
- Незакрытое: поле манифеста для «декларативного, но недостижимого dispatch»
  (нужно для §4.5/§4.6) отсутствует; схемы `url` vs `upstream` в 4 манифестах
  разошлись (argon2/bearssl/hacl/xkcp кладут URL в `upstream`, остальные — в `url`);
  `verify_foundation.py` это не ловит, потому что требует лишь наличия поля.
- Результат проверок: `check_foundation_selftest` и
  `check_static_link_selftest` — PASS во всех 8 конфигурациях матрицы;
  `verify_foundation` — PASS (132 файла, 14 патчей, 0 проблем).

### 5.2 Группа B — HACL* (`upstream/hacl/`, 44 файла, 8 патчей)

- Задача: импорт portable C-ядер HACL* (SHA-2, SHA-3/SHAKE, HMAC, HKDF, ChaCha20,
  Poly1305, ChaCha20-Poly1305) с обёртками и KAT RFC 4231/5869.
- Сделано: 44 файла с ревизией `f557259007db…`, 8 пропатченных (P-B1…P-B9:
  `Hacl_HKDF.c`, `Hacl_HMAC.c`, `Hacl_Hash_SHA2.c`, `Hacl_Hash_SHA3.c`,
  `Hacl_MAC_Poly1305.c`, `krml/internal/target.h`, `krml/internal/types.h`,
  `krml/lowstar_endianness.h`); обёртки `cf_hacl_hash.c`, `cf_hacl_keccak.c`,
  `cf_hacl_mac.c`, `cf_hacl_kdf.c`, `cf_hacl_stream.c`, `cf_hacl_aead.c`,
  `cf_hacl.h`, `cf_hacl_kernels.h`, `cf_hacl_namespace.h`; suite H/K/S.
  23 ID реестра (sha2-*, sha3-*, shake*, hmac-*, hkdf-*, chacha20,
  chacha20-poly1305, poly1305).
- Незакрытое: XChaCha20/XChaCha20-Poly1305 (§4.3), HMAC-over-SHA3 через
  XKCP не делается (закрыто решением не вводить вариант), HKDF над SHA-3 в
  HACL* отсутствует как API — ни одной записи об этом в реестре нет.
- Известные дефекты: все исправлены (см. §6.4); malloc-стриминг HACL*
  (`Hacl_*_malloc/_copy/_free`) в обёртках не вызывается, что подтверждено grep
  по `cf_hacl_aead.c` и `cf_hacl_mac.c`.
- Проверки: `checks=1331` (H), `7738` (K), `1010` (S), fails=0; UBSan 23/23.

### 5.3 Группа C — XKCP (`upstream/xkcp/`, 16 файлов, 0 патчей)

- Задача: cSHAKE/KMAC/ TupleHash (kt*)/TurboSHAKE по SP 800-185.
- Сделано: 16 файлов @ `d789b57c26dd…`, без патчей; обёртки `cf_xkcp.c/.h`,
  `cf_xkcp_namespace.h`, плюс два служебных заголовка `align.h` и `config.h`
  (последний — компромисс по D-2, отмечен в отчёте о блокерах как finding);
  suite X = `checks=148`, fails=0; 8 ID (cshake×2, turboshake×2, kt×2, kmac×2).
- Незакрытое: нет.

### 5.4 Группа D — BLAKE2 + BLAKE3 + SipHash (20 файлов, 3 патча)

- Задача: blake2b/s (+keyed), blake3 (+keyed, derive-key), siphash-2-4.
- Сделано: blake2 7 файлов @ `ed1974ea8343…` (2 патча), blake3 8 файлов
  @ `3d2992d47ca4…` (1 патч — `blake3_impl.h`), siphash 5 файлов
  @ `32d067603b93…` (0 патчей); обёртки `cf_blake2.c`, `cf_blake3.c`,
  `cf_blake3_dispatch_portable.c`, `cf_siphash.c` + namespace-заголовки;
  suite B = `checks=112`, fails=0; 7 ID.
- Незакрытое: BLAKE3-путь `cf_blake3_dispatch_portable.c` — собственный файл,
  заглушающий dispatch (это законный «own code», но он должен быть упомянут в
  CT-плане как код, окружающий секретный ключевой режим).
- Известный дефект (закрыт): widening canary в тесте Poly1305 до 24 байт,
  чтобы корректно детектировать перезапись за концом тега.

### 5.5 Группа E — BearSSL AES (`upstream/bearssl/`, 27 файлов, 1 патч)

- Задача: AES-128/192/256 (CTR/ECB-CBC surface по API) и AES-GCM в portable
  bitsliced-виде (D-4).
- Сделано: bearssl 27 файлов, revision `0.6`, лицензия MIT, 1 патч —
  `src/inner.h` (CL-BE-01); обёртка `cf_bearssl.c/.h`; suite A;
  6 ID (aes-128/192/256, aes-128/192/256-gcm).
- Особое: в брифе группа E была помечена «Deferred: bearssl-0.6.tar.gz
  не удалось получить, не начинать». Фактически группа **выполнена**: архив был
  взят из зеркала `distfiles.macports.org` с контрольной суммой pkgsrc
  SHA-512 `f9ed25683cfc…` / SHA-256 `6705bba1714961b4…`
  (`audits/PREFLIGHT-FOUNDATION-2026-12-05.md` §7.1), и в дереве лежат 27
  пропиннованных файлов с манифестом. Это расхождение формулировки брифа и
  факта — приоритет у дерева.
- Незакрытое: AES-GCM-SIV (§4.2) и AEGIS (§4.4) — в 0.6 отсутствуют.

### 5.6 Группа F — Ascon (`upstream/ascon/`, 10 файлов, 0 патчей)

- Задача: Ascon-AEAD128 v1.3.0 (NIST SP 800-232), AEAD-часть.
- Сделано: 10 файлов @ `446347f21b20…` только из
  `crypto_aead/asconaead128/ref/`; namespacing шагом (b) D-7 — компайл-дефиниции
  `-Dcrypto_aead_encrypt=cf_ascon_aead128_encrypt`,
  `-Dcrypto_aead_decrypt=cf_ascon_aead128_decrypt` (никто из `static inline`
  символов не выходит наружу); обёртка `cf_ascon.c/.h`; suite C = `checks=54`,
  fails=0 + сверка со 1089 векторами `LWC_AEAD_KAT_128_128.txt`
  (`tests/foundation/data/ascon/`, 2 файла).
- Незакрытое: вариант 128-bit-rate (Ascon-128) в ревизии отсутствует полностью —
  в реестре его нет, и это корректно.

### 5.7 Группа G — Argon2 (`upstream/argon2/`, 15 файлов, 2 патча)

- Задача: Argon2id по D-11/D-12 (raw + PHC encode + verify через `encoding.c`).
- Сделано: 15 файлов @ `f57e61e19229…`, лицензии CC0-1.0 OR Apache-2.0,
  патчи CL-ARGON2-01 (`include/argon2.h`, clear-memory flag) и CL-ARGON2-02
  (`src/core.c`, переносимость wipe); каталог `PATCHES/` в компоненте;
  обёртка `cf_argon2.c/.h`, `cf_argon2_namespace.h`; suite G — в логе видны
  8× «verify rejects a wrong password», «encode reproduces the string» и т. п.
- Незакрытое: ограничение OOM-канала (§4.7) и CT-аудит (§7).

### 5.8 Группа H — non-crypto hashes + checksums: **не выполнялась**

- Задача по брифу §4 Group H: xxHash @ `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0`
  (`xxhash.c/.h` + `xxh3.h`, `xxh_x86dispatch` **excluded**, флаги
  `-DXXH_NAMESPACE=CFLAB_ -DXXH_FORCE_MEMORY_ACCESS=0`), rapidhash @
  `bc4b4baa48a15ff52ff4725e1ccdcda62815221c` (tag `rapidhash_v3`, header-only;
  HEAD `1ae7842f59f2…` **не эквивалентен** — добавлен второй 224-байтный lane для
  длинных входов, поэтому дайджесты сообщений длиннее 112 байт расходятся),
  libcrc @ `7719e2112a9a960b1bba130d02bebdf58e8701f1` (`src/crc32.c`),
  xz @ `4ff438ec456af147cd881dc2e168c7d555ef5b51` (`crc64_small.c` +
  tablegen), с IDs xxh32/xxh64/xxh3-64/xxh3-128, seeded-вариантами и стримингом
  там, где upstream его даёт.
- Фактически сделано: **ничего**. Проверено: в `src/foundation/upstream/` нет
  каталогов `xxhash`, `rapidhash`, `libcrc`, `xz`; в `src/foundation/wrappers/` нет
  соответствующих обёрток; в `src/crypto.c` нет ни одной строки типа
  `CRYPTO_ALG_FAST_HASH` или `CRYPTO_ALG_CHECKSUM`; в `tests/foundation/data/`
  нет каталогов группы H. При этом публичный API уже описан в заголовке
  (`crypto_fast_hash_ops` со `hash`/`hash_seeded`/`ctx_*` и
  `crypto_checksum_ops` с `params`-структурой `crypto_crc_params`
  {polynomial, init_value, xor_value, width_bits, refin, refout, check_value}) —
  то есть блок не в API, а в импорте и обёртках.
- Известные дефекты: отсутствуют (кода нет). Единственная реальная преграда —
  конфликт D-8-гейта с текстом upstream-заголовков (§4.5, §4.6), который надо
  закрыть решением владельца до начала работы, иначе импорт будет отбракован
  гейтом на же первом запуске.
- Ручное вырезание SIMD из xxHash, начатое ранее, **продолжать не нужно**:
  штатный `-DXXH_VECTOR=XXH_SCALAR` даёт тот же эффект на уровне кодогенерации,
  а вопрос сводится к тому, принимает ли гейт неизменный файл с недостижимыми
  ветками (см. вариант A в §4.5).

### 5.9 Группа I — RNG

- Задача: открыть существующий `crypto_randombytes` дескриптором, без новой
  реализации; детерминированный test-RNG остаётся test-only.
- Сделано: `wrappers/rng/cf_rng.c/.h`, строка `system-rng` в реестре
  (`CRYPTO_ALG_RNG`), suite R, отдельная сборка `-DCRYPTO_TEST_RNG=ON`
  (23/23 в матрице).
- Незакрытое: нет.

## 6. Состояние тестирования Foundation

### 6.1 Что запускалось и как именно

Сценарий сохранён в `.scratch/matrix.sh`, протокол — в `.scratch/matrix.log`
(mtime 2026-12-05 12:24:35, 222 150 байт). Каждая конфигурация конфигурируется
с нуля (`rm -rf <dir>` → `cmake -G Ninja` → `cmake --build` → `ctest --test-dir`),
поэтому «переиспользованный» кэш в результатах не участвует. Ровно те команды:

```sh
export ASAN_OPTIONS=allocator_may_return_null=1:detect_leaks=0
export UBSAN_OPTIONS=print_stacktrace=1
GCC=F:/System/mingw64/bin/gcc.exe
CLANG=F:/System/LLVM/bin/clang.exe
CLANG_TARGET=-DCMAKE_C_FLAGS=--target=x86_64-w64-mingw32
ASAN_DLL_DIR=$(ls -d /f/System/LLVM/lib/clang/*/lib/windows | head -1)

BUILD_TYPE=Debug   cmake -S . -B build-m-gcc-debug   -G Ninja -DCMAKE_C_COMPILER=$GCC   -DCRYPTO_FOUNDATION=ON
BUILD_TYPE=Release cmake -S . -B build-m-gcc-rel     -G Ninja -DCMAKE_C_COMPILER=$GCC   -DCRYPTO_FOUNDATION=ON
BUILD_TYPE=Debug   cmake -S . -B build-m-clang-debug -G Ninja -DCMAKE_C_COMPILER=$CLANG $CLANG_TARGET -DCRYPTO_FOUNDATION=ON
BUILD_TYPE=Release cmake -S . -B build-m-clang-rel   -G Ninja -DCMAKE_C_COMPILER=$CLANG $CLANG_TARGET -DCRYPTO_FOUNDATION=ON
BUILD_TYPE=Debug   cmake -S . -B build-m-ubsan       -G Ninja -DCMAKE_C_COMPILER=$CLANG $CLANG_TARGET -DCRYPTO_FOUNDATION=ON -DCRYPTO_SANITIZE_UNDEFINED=ON
BUILD_TYPE=Debug   PATH=$PATH:$ASAN_DLL_DIR ctest --test-dir build-m-asan    # -DCRYPTO_SANITIZE_ADDRESS=ON
BUILD_TYPE=Release cmake -S . -B build-m-su          -G Ninja -DCMAKE_C_COMPILER=$GCC   -DCRYPTO_FOUNDATION=ON -DCRYPTO_STACK_USAGE=ON
BUILD_TYPE=Release cmake -S . -B build-m-testrng     -G Ninja -DCMAKE_C_COMPILER=$GCC   -DCRYPTO_FOUNDATION=ON -DCRYPTO_TEST_RNG=ON
```

Ключевые особенности, воспроизводящие результат: `clang.exe` на этом хосте по
умолчанию целируется на MSVC и не находит import-библиотеки, поэтому обязателен
`--target=x86_64-w64-mingw32`; ASan-runtime — DLL в ресурсном каталоге компилятора,
его нужно добавить в `PATH` только для ASan-конфигурации (иначе `STATUS_DLL_NOT_FOUND`);
`detect_leaks=0`, потому что LSan на Windows отсутствует.

### 6.2 Записанные результаты

| Конфигурация | `matrix.log` | `LastTest.log` (построчно) |
|---|---|---|
| GCC Debug | 100 %, 23/23, failing=[] | 23 запущено / 23 Passed / 0 Failed (12:22:34) |
| GCC Release | 100 %, 23/23 | 23 / 23 / 0 (12:22:50) |
| Clang Debug | 100 %, 23/23 | 23 / 23 / 0 (12:23:07) |
| Clang Release | 100 %, 23/23 | 23 / 23 / 0 (12:23:22) |
| Clang UBSan | 100 %, 23/23 | 23 / 23 / 0 (12:23:39) |
| Clang ASan | **96 %, 1 провал — `test_foundation_hacl_stream`** | 23 / 23 / 0 (12:25:17) — см. §6.3 |
| GCC stack-usage | 100 %, **24/24** | лог пуст (0 записей, 12:28:53) — см. §6.3 |
| GCC test-RNG | 100 %, 23/23 | 23 / 23 / 0 (12:24:35) |

Набор из 23 тестов (одинаков во всех конфигурациях, кроме одной оговорки): `test_crypto`, `test_cf_util`,
`test_foundation_{aes,argon2,ascon,blake,hacl_hash,hacl_keccak,hacl_stream,rng,xkcp}`,
`test_kat_mlkem`, `test_kat_mldsa`, `test_threads`, гейты `check_exports`,
`check_globals`, `check_noalloc`, `check_static_link`,
`check_static_link_selftest`, `check_foundation_selftest`, `check_infra_negative`,
`verify_foundation`, `verify_sha256`. В stack-usage-конфигурации ожидается
24-й тест (стек-гейт) — по логам не подтверждён (см. §6.3.2).

Оговорка к «одинаковому» набору: в `build-m-testrng` состав тех же 23 отличается —
в нём есть `test_differential` и `test_rng_fail` (PQ-дифференциальный тест и
инъекция RNG-отказа регистрируются только при `CRYPTO_TEST_RNG`,
`CMakeLists.txt:574-592`), но **нет `check_exports` и `check_globals`**. То есть
аттестация экспорта и отсутствия мутабельных глобалов опирается на остальные
7 конфигураций, а эквивалентность production-библиотеки и FINAL- ядер подтверждена
только в test-RNG-сборке (6/23 `test_differential`, PASSED).

Количества проверок в Foundation-suite (из `LastTest.log`, fails=0 во всех):
`hacl_hash` 1331, `hacl_keccak` 7738, `hacl_stream` 1010, `xkcp` 148, `blake` 112,
`ascon` 54; плюс 5×50 проверок реестра в `test_crypto` (50 строк) и 47×
«registry foundation key sizes unused».

### 6.3 Два незакрытых расхождения (обязательно перепроверить)

1. **ASan.** `.scratch/matrix.log` записал провал `test_foundation_hacl_stream`
   (строка `RESULT build-m-asan 96% tests passed, 1 tests failed out of 23
   failing=[13 - test_foundation_hacl_stream (Failed);]`), а
   `build-m-asan/Testing/Temporary/LastTest.log` для того же каталога показывает
   23/23 Passed, `checks=1010 fails=0`, `TEST_HACL_STREAM_OK`. Мtime лога теста
   (12:25:17) **позже** последней записи в `matrix.log` (12:24:35), что согласуется
   с точечным перезапуском `ctest` после исправления харнесса (см. §6.4, дефект 1),
   но это вывод из времён файлов, а не доказательство. Статус: **ASan-конфигурация
   не аттестована**; нужен перезапуск `ctest --test-dir build-m-asan` (или всей
   строки матрицы) — в этом сеансе запуск запрещён.
2. **Stack-usage.** `build-m-su/Testing/Temporary/LastTest.log` содержит только
   заголовок («Start testing… / End testing…», 142 байта, 0 записей), тогда как
   `matrix.log` утверждает 24/24. Буфер 09:36 (`build-su`) относится к более
   раннему 13-тестовому прогону Foundation до полной матрицы и не является
   подтверждением. Статус: **результат stack-гейта зафиксирован только суммарной
   строкой**, поштучных записей нет.

### 6.4 Дефекты харнесса, найденные и исправленные в ходе кампании

Все пять — дефекты тестового слоя, не библиотеки (библиотечные объекты не менялись):

1. `stream_runs` в `tests/foundation/test_hacl_stream.c`: `global-buffer-overflow`
   под ASan — `nchunks` трактовалось как количество байт, из-за чего `chunks[i]`
   читался за массивом. Исправлено на `while (pos < len)` + `chunks[i % nchunks]`
   и явным `nchunks = 1` в трёх местах вызова; число проверок не изменилось (1010),
   то есть ослабления теста нет.
2. Выход на 1 байт за конец буфера в straddle-проверке (длинное межстраничное
   чтение) — границы исправлены.
3. Canary в тесте Poly1305 расширен до 24 байт, чтобы перезапись за тегом
   детектировалась, а не попадала в padding.
4. Три вакуальных assertion'а (всегда истинных) удалены — они создавали ложное
   покрытие.
5. Убран «протухший» advance локального clone в staging, из-за которого
   cross-check мог сравнивать не с той ревизией.

### 6.5 Гейты: что именно проверяется и с каким результатом

| Гейт | Проверяет | Результат в матрице |
|---|---|---|
| `check_noalloc.py` | отсутствие аллокаций: own/harness — жёстко, upstream (`src/kernels/**`, `src/foundation/upstream/**`) — `NOTE`, runtime-правила — для всех | PASS (классификация path-first, пустое/неизвестное множество объектов = FAIL) |
| `check_globals.py` | нет мутабельных глобалов в библиотечных объектах | PASS |
| `check_exports.py` | ровно `crypto_get_alg`, `crypto_get_algorithms` | PASS |
| `check_static_link.py` (+ `--selftest`) | символы вне `crypto_`/`cf_` только по 3 шаблонам baseline (`^mlkem_` 25, `^mld` 91, `^br_` 31 = 147) | PASS во всех 8 |
| `verify_foundation.py` | 8 манифестов, 132 файла, 14 патчей, schema v2, byte-identity, completeness, D-8-скан | PASS, 0 проблем |
| `verify_sha256.py` | 171 файл `src/kernels/**`, все `byte_identical: true`, `sha256_final == sha256_production` для всех 171 | PASS (в дереве 176 файлов: 171 пропиннованных + манифест + 3 patch-JSON sntrup1277 + `mldsa87/SECURITY_CLASSIFICATION.md`) |
| `check_infra_negative.py` | отрицательные контроли классификации и гейтов | PASS |
| `check_foundation_selftest` | 8 дефектных деревьев `verify_foundation.py --selftest` | PASS |

### 6.6 Разделение: прогнано / не прогнано никогда / прогнано частично

**Прогнано (есть поштучные протоколы):** GCC Debug, GCC Release, Clang Debug,
Clang Release, Clang UBSan, GCC test-RNG — 23/23 каждый; все 8 гейтов;
все 6 Foundation-suite с ненулевыми `checks=`.

**Прогнано частично / протокол неполный:** Clang ASan (§6.3.1), GCC stack-usage
(§6.3.2).

**Никогда не прогнано:**

- Linux/Debian-ветка сборки (на хосте нет WSL/Docker/Podman — проверка только
  через CI или сервер, в этом сеансе недоступно);
- сборка со **статической** линковкой как отдельная сценой-проверка (гейт символов
  проходил, но отдельного «static-only» прогона тестов в матрице нет);
- дифференциальный oracle против Monocypher (`CRYPTO_TEST_ORACLE_MONOCYPHER`
  выключен; см. §7.4);
- любой CT-прогон Foundation (dudect/taint/strict) — 0 запусков;
- `-DCRYPTO_FOUNDATION=OFF` как полный ctest-прогон ( existed `build-off` с
  логом 11:04, но это baseline до включения слоя, не конфигурация матрицы);
-musan/fuzz-кампании, многопоточные прогоны (противоречат контракту по определению).

### 6.7 Ограничения тестовой среды

- Только Windows x64 (10.0.26300), GCC 16.2.0 MinGW-w64 UCRT и Clang 23.1.5,
  cmake 4.4.2, ninja 1.13.2, Python 3.14.4.
- У GCC на этом хосте санитайзеров нет → ASan/UBSan возможны только через Clang;
  LSan отсутствует физически (`detect_leaks=0` обязателен, иначе фатал).
- Clang при `-O1` и выше на LLP64 может генерировать код, чувствительный к UB,
  которого нет у GCC; все прогоны матрицы шли в Debug/Release без ручных `-O`.
- Поток вывода через pipe скрывает факт crash'а процесса; в матрице используется
  перехват кода возврата ctest'ом, это корректно, но отдельные ручные прогоны надо
  проверять по `STATUS_DLL_NOT_FOUND`/коду выхода.
- Тесты PQ (`test_kat_mlkem`, `test_kat_mldsa`, sntrup) в Foundation-матрице
  запускаются как часть набора и проходят, но глубокие PQ-прогоны намеренно не
  запускались (запрет на многочасовые PQ deep-тесты без необходимости).

### 6.8 Что требует пере-верификации после любого следующего шага

1. Перезапуск `build-m-asan` (полный цикл configure→build→ctest) — закрывает §6.3.1.
2. Перезапуск `build-m-su` и сохранение `LastTest.log` — закрывает §6.3.2.
3. Если принято решение по §4.5/§4.6 (поле манифеста или патч) — расширить
   `verify_foundation.py --selftest` новым отрицательным контролем и перегнать
   `check_infra_negative.py`, затем всю матрицу заново.
4. Любое изменение в `tests/check_noalloc.py`-классификации — обязательный
   перезапуск `test_infra_negative.py` (правило из `AGENTS.md`).
5. Импорт группы H — добавляет минимум 2 новых теста и 4 новых строки реестра,
   значит `test_crypto`-счётчики (50 → 56+) и `static_link_baseline.json`
   требуют пересчёта, а не ручного правления цифр.

## 7. Незавершённая constant-time валидация Foundation

Ни одна CT-проверка Foundation-слоя не запускалась: **0 прогонов dudect/taint/strict
над `cf_*` и над импортированными ядрами.** Зелёная функциональная матрица (§6)
покрытия по времени не даёт и не должна читаться как завершённый аудит.

Инфраструктура есть, но относится к PQ-дереву, а не к CryptoLab:
`F:\proj\pq\CT_AUDIT_REWORKED\run_ct_audit.sh` с режимами `quick|full|deep` и
ключами `--algorithm --compiler --scenario --tool dudect|taint|strict|perf --seed
--rounds --measurements --batches --model standard|neutral --threat-model
unspecified|local-trace|isolated-keygen --swap-classes --taint-source --dry-run
--timeout --output`, плюс адаптеры `harness/ops_<impl>.c`. Для Foundation такие
адаптеры (`ops_cf_blake2.c`, `ops_cf_hacl_hash.c`, …) **не написаны ни для одного
компонента** — это первый фактический блокёр запуска.

### 7.1 Категории обязательности

| Категория | Что попадает | CT обязателен? | Обоснование |
|---|---|---|---|
| A. Собственные обёртки | все 15 `src/foundation/wrappers/**/*.c`, `cf_util.c` | **да** | в них живут секретозависимые решения: сравнение тегов/MAC, `ctx_clear`/scrub, ранние выходы по кодам ошибок, поточные state machines |
| B. Импортированные ядра с секретом | HACL* (chacha, poly1305, hmac, hkdf, argon2), BLAKE2/3 keyed, SipHash, XKCP kmac/kt/cshake, BearSSL bitsliced AES/GCM, Ascon | **да** | byte-identical импорт переносит код, чей CT-статус мы не подтверждали на этом компиляторе; D-0/D-8 ничего про время не утверждают |
| C. Секретозависимые операции в публичном API | AEAD-decrypt, MAC-verify, PBKDF (пароль), keygen | **да** | здесь секрет попадает в адресации и/или в сравнения |
| D. Операции только с публичными данными | plain-hash (sha2/sha3/blake2/blake3 без ключа), XOF без ключа (shake/cshake без N/S/kt-секрета), fast-hash (xxh*, rapidhash), checksum (crc*) | **нет** | входа, скрытого от атакующего, у операции нет; требовать CT-тест бессмысленно. Вместо него — дифференциальный/KAT-тест и, для стриминга, проверка отсутствия секретного состояния в контексте |
| E. RNG | `system-rng` | **нет** (в этом смысле) | источник энтропии — ОС; проверяется только отсутствие утечки буфера и корректность обработки ошибок |

Практическое следствие для §3: статус `VERIFIED` возможен только после A+B+C по
всем 47 ID; для D-категорий по мере появления (группа H) CT-строка будет
«N/A (no secret input)» — это не пробел, а корректная граница применимости.

### 7.2 Методы, инструменты и что они доказывают

| Метод | Инструмент | Что доказывает | Когда применять |
|---|---|---|---|
| Timing (dudect) | dudect-подобный t-test над парами «публичный вход, варьируемый бит секрета» | отсутствие статистически различимого времени | все категории A/B/C |
| Taint / DFT | динамический тинт по памяти и ветвлениям (в PQ-харнессе — `--tool taint --taint-source`) | секрет не влияет на адреса и условия, даже если время не измерить | ядра с таблицами и условными переходами: AES, GCM GHASH, Argon2, BLAKE3 dispatch |
| Strict | формализованная проверка «секрет → branch/address» с изоляцией канала | подтверждение/опровержение находок dudect, разделение на `REJECTED`/`ACCEPTABLE` | только после первых двух, по каждой находке |
| Perf | профилирование числа обращений к памяти и ветвлений | косвенная оценка, только для приоритизации | вспомогательно |

Модели: `standard` (реалистичный вызов через публичный API) и `neutral`
(выровненные буферы, без аллокаций харнесса) — расхождение между моделями само
по себе является находкой. Threat model выбирается до запуска и фиксируется в
отчёте: `local-trace` или `isolated-keygen`; для keyed-режимов без изолированного
keygen корректный ответ по находке может быть только `ACCEPTABLE при публикации
подписи/контекста`, и это решение требует записи в `security_reviews.json`
(см. урок SLH-аудита: без такого файла `ACCEPTABLE` недостижим).

### 7.3 План по компонентам

Обозначения объёма: `R` — rounds, `M` — measurements на раунд, `P` — пар
(секрет-бит × операция). Абсолютное время **не измерено** в этом сеансе (запрещено
запускать), поэтому столбец «оценка» — арифметика от `R×M×P` и от пропускной
способности ядра, которую нужно откалибровать одним коротким `--dry-run` + perf
прогоном на 1 примитиве. Урок SLH: бюджет 14 400 с при реальной стоимости операции
180–240 мс вместо ожидавшихся 94.6 мс даёт недоделанный прогон; оценку надо
умножать на запас ≥1.8.

| Компонент | ID | Категория | Обязательность | Методы | Инструмент | Объём | Оценка | Критерий завершения |
|---|---|---|---|---|---|---|---|---|
| HACL* SHA-2 | sha224/256/384/512 | D (plain) + A (обёртка) | обёртка — да, ядро — нет | strict на обёртке, dudect только на compare-пути | strict, dudect | 4 ID × 2 режима | часы, не дни | 0 находок в A; в D — запись «no secret input» |
| HACL* HMAC | hmac-sha256/384/512, hmac-sha3-* | C | **да** | dudect + taint | dudect, taint | 6 ID × R=20, M=10⁴ × P≈key+tag | ~0.5 дня/ID при 1 µs/op | ключ и tag не влияют на ветвления/время |
| HACL* HKDF | hkdf-sha256/384/512 | C | **да** | dudect + taint (IKM в адресациях) | dudect, taint | 3 ID | ~день | extract/expand не зависят от IKM |
| HACL* Keccak | sha3-*, shake* | D | обёртка — да | strict | strict | 10 ID | часы | ctx не содержит секрета |
| HACL* ChaCha20 | chacha20 | C | **да** | dudect + taint + perf | dudect, taint | 1 ID × блоки 64 B и 16 KiB | ~0.5 дня | нет секретозависимых rot/адресов |
| HACL* Poly1305 | poly1305 | C | **да** | dudect + taint (сворачивание, carry) | dudect, taint | 1 ID + verify | ~день | tag-compare constant-time |
| HACL* ChaCha20-Poly1305 | chacha20-poly1305 | C | **да** | dudect + strict | dudect, strict | 1 ID, encrypt+decrypt | ~1–2 дня | decrypt не протекает через VERIFY-путь |
| XKCP | cshake*, turboshake*, kt*, kmac* | D + C (kmac — ключ) | kmac×2 **да**, остальное — обёртка | dudect + taint для kmac; strict для остальных | dudect, taint, strict | 8 ID | ~2 дня | ключ kmac не влияет на absorb/squeeze |
| BLAKE2 | blake2b/s, *-keyed | D + C (keyed) | keyed ×2 **да** | dudect + taint | dudect, taint | 4 ID | ~1.5 дня | — |
| BLAKE3 | blake3, keyed, derive-key | D + C | keyed **да**; `cf_blake3_dispatch_portable.c` — да (A) | dudect + taint + strict | все | 3 ID | ~2 дня | dispatch не читает ключ в индексах |
| SipHash | siphash-2-4 | C | **да** | dudect + taint | dudect, taint | 1 ID | ~день | — |
| BearSSL AES/GCM | aes-128/192/256, aes-*-gcm | C (D-4 мотив) | **да, в первую очередь** | taint (обязательно) + dudect | taint, dudect | 6 ID | ~3–5 дней | bitsliced-путь подтверждён; 0 обращений к table AES |
| Ascon | ascon-aead128 | C | **да** | dudect + taint | dudect, taint | 1 ID | ~1 день | permutation без секретных индексов |
| Argon2 | argon2id | C (пароль) | **да, объёмно** | dudect + taint (блок-адресация от H', memory-access) | dudect, taint | 1 ID × параметры (t,m,p) сеткой | **самый дорогой**: ~1 неделя при полном покрытии | адресация блоков не зависит от пароля; scrub подтверждён |
| RNG | system-rng | E | нет | — | — | — | — | N/A + тест обработки ошибок |
| Собственный слой | `cf_util.c`, все `*_namespace.h` | A | **да** | strict + taint | strict | ~35 файлов | ~2 дня | ни одного секретозависимого условия в валидации |

Приоритет (по риску, а не по удобству): **BearSSL AES/GCM → Argon2 → HACL*
ChaCha20-Poly1305/Poly1305 → HMAC/HKDF → XKCP kmac → BLAKE*-keyed/SipHash → Ascon →
обёртки → N/A-категории**.

Отдельно: `--swap-classes` (перестановка аргументов) и `--scenario` должны
покрывать streaming-эквивалентность, потому что потоковые контексты — собственный
код, а не upstream; для них A-категория обязательна в обоих режимах.

### 7.4 Дифференциальный oracle на Monocypher: состояние

- Решение владельца есть (D-3): Monocypher — **только** тестовый oracle, в
  библиотеку не линкуется. Сборочный guard — `CMakeLists.txt:197-205`, опция
  `CRYPTO_TEST_ORACLE_MONOCYPHER=ON`, ожидаемый путь
  `tests/oracle/monocypher/monocypher.c`.
- Фактическое состояние: **опция выключена, файла в дереве нет, ни один
  дифференциальный тест не запускался** (`FOUNDATION-INTEGRATION-REPORT` §20 —
  NOT RUN, и это подтверждается отсутствием цели в build-директориях матрицы).
- Источник **уже скачан** локально: `F:\proj\pq\upstream-refs\foundation\dl\monocypher\`
  — дерево 4.0.3 (`CHANGELOG.md` заголовок «4.0.3», 2026-06-15), ревизия
  `ab2b16dd619a`, в staging это **repo-вид** (`src/monocypher.c`, `src/monocypher.h`,
  `src/optional/monocypher-ed25519.*`), а не амальгамированный релизный файл, который
  ожидает CMake. То есть нужен не «скачать», а «импортировать и уложить по пути
  guard'а» — решение об импорте, не об операции загрузки.
- Покрытие, которое реально даёт oracle (пересечение API Monocypher 4.0.3 с
  принятыми ID): `crypto_blake2b`/`_keyed` → blake2b, blake2b-keyed;
  `crypto_chacha20_ietf` → chacha20; `crypto_poly1305` → poly1305;
  `crypto_lock/_aead_ietf` → chacha20-poly1305; `crypto_argon2` (Argon2_id) →
  argon2id; `crypto_verify16/32/64` → независимая сверка сравнения тегов.
  **Не покрывает** (нет в Monocypher): SHA-2 (кроме косвенно), весь SHA-3/SHAKE/
  cSHAKE/KMAC/TurboSHAKE, BLAKE2s, BLAKE3, SipHash, HKDF, AES/GCM, Ascon,
  XOF-стриминг.
- Полезный побочный факт: `crypto_chacha20_x` и `crypto_aead_init_x` в Monocypher
  есть — если будет принято решение по §4.3 делать XChaCha собственным слоем,
  diff-орacle для него готов сразу.
- Нужные решения: (1) разрешить импорт staging-копии в
  `tests/oracle/monocypher/` (test-only классификация: `check_noalloc.py` должен
  считать её harness'ем, D-0 для харнесса действует); (2) подтвердить, что
  символы oracle не попадают в `static_link_baseline.json` (библиотека не
  линкуется — проверять после импорта); (3) задать объём diff-тестов (об recommended:
  6 покрытых ID × one-shot + streaming × 3 размера входа + 1 негативный кейс).

### 7.5 Критерий «VERIFIED» для Foundation

Позиция становится `VERIFIED` только при одновременном: (1) functional matrix
PASS в актуальной конфигурации; (2) все гейты PASS; (3) CT-план A/B/C по категории
закрыт с 0 `REJECTED` и с задокументированными `ACCEPTABLE` (с записью в
`security_reviews.json`, а не в тексте отчёта); (4) diff-орacle либо выполнен, либо
явно признан неприменимым с обоснованием; (5) зафиксированы ревизия, хэши манифеста
и время прогона. До выполнения (1)–(5) корректный статус — `INTEGRATED`, и в §3
сейчас именно он у всех 47.

## 8. PQ-часть (отдельно от Foundation)

Граница информации: PQ-работа живёт в **двух** местах. В репозитории CryptoLab —
только ядра и их регистрация. Вся кампания CT-аудита, deep-тесты и отчёты PQ —
в рабочем дереве `F:\proj\pq\` (`CT_AUDIT_REWORKED`, `FINAL`, `FINAL_REWORKED`,
`SLH_*.md`, `PQ_SECURITY_RESEARCH_2026-11-06.md`). В этом сеансе туда только
читали; ни один PQ-лог не был перезапущен, поэтому PQ-вердикты ниже — цитаты из
датированных отчётов, а не перепроверенные факты.

### 8.1 Интегрировано в CryptoLab

| ID | Ядро | Файлов в `src/kernels` | Тесты |
|---|---|---|---|
| `kem_ml1024` | mlkem_native, `mlkem1024/` | 35 | `test_kat_mlkem` (KAT ACVP + self-test) |
| `sign_ml87` | ML-DSA-87, `mldsa87/` | 35 | `test_kat_mldsa` |
| `kem_sntrup1277` | hardened `sntrup1277/` | 101 | размеров+round-trip+implicit-rejection в `tests/test_crypto.c:468-510`, **отдельного KAT-suite нет** |

- Все 171 файл пропиннованы в `src/kernels/EXTRACTION_MANIFEST.json`
  (`manifest_version: 1`, created_utc 2026-11-26T18:27:50Z,
  `byte_identity_verified: true`); у всех 171 `byte_identical: true` и
  `sha256_final == sha256_production`. В каталоге физически 176 файлов:
  171 пропиннованных + сам манифест + 3 записи патчей
  (`sntrup1277/SECRET_SCRUB_PATCH.json`, `EXTENDED_SCRUB_PATCH.json`,
  `RNG_ERROR_PATCH.json`) + `mldsa87/SECURITY_CLASSIFICATION.md`.
  Числа «171/166» в `README.md:273` второй цифрой в манифесте не подтверждаются.
- Флаги ядер: `-Wall -Wextra -O3`, для sntrup — `-Wall -Wextra -O2`
  (`CMakeLists.txt:31-32`); определения целей на строках 102/123/178.
- Дифференциальная эквивалентность production-библиотеки и FINAL-ядер
  (`tests/test_differential.c`, референсы в `tests/data/p1_reference.h`)
  подтверждена **только** в `CRYPTO_TEST_RNG`-сборке: 6/23 `test_differential`
  PASSED, и там же PASSED `test_rng_fail`.

### 8.2 Под аудитом (вне репозитория, по датированным отчётам)

- ML-KEM-1024 и ML-DSA-87 — deep-кампания E4 (2026-11-20): вердикты
  `CONDITIONAL` (mlkem) и `NEEDS_INV` (mldsa); E5 не выполнен. Эти вердикты
  относятся к PQ-ядрам в том виде, в каком они были в FINAL на 2026-11-20, и
  не были пересмотрены после P1-экстракции.
- `sntrup1277` — hardened-версия, подготовка полного аудита зафиксирована
  коммитами PQ-дерева (`9a1b5d8 Prepare full security audit of hardened
  sntrup1277`, `c98e05c`, `c139ab7` — taint-контроли RHO и адресации памяти).
  В CryptoLab HEAD (`60aff19`) — «Implement secure zeroization of sntrup1277
  secret temporaries», то есть scrub-часть уже в основном коде.

### 8.3 SLH-DSA: обе реализации и последний глубокий CT-аудит

- Состав: `F:\proj\pq\FINAL\slh-dsa-shake-256f\slhdsa-c` и
  `F:\proj\pq\FINAL\slh-dsa-sha2-256f\slhdsa-c` (upstream `slhdsa-c`,
  staging `F:\proj\pq\upstream-refs\slhdsa-c`), пин `dbfe42e6b0268ba31d568166550ee5bffa3be67d`,
  ядра **без патчей**.
- В реестр CryptoLab SLH-DSA **не добавлен** (в `src/`, `include/`,
  `CMakeLists.txt` совпадений по `slh` — 0). Это осознанное состояние:
  интеграция описана в `F:\proj\pq\SLH_INTEGRATION_REPORT_2026-12-04.md` как
  работа в PQ-дереве, не в библиотеке.
- Итог deep-аудита (`F:\proj\pq\SLH_CT_DEEP_AUDIT_FINAL_2026-12-05.md`):
  **SLH-DSA-SHAKE-256f — CONDITIONAL PASS; SLH-DSA-SHA2-256f — CONDITIONAL PASS.**
  41 strict-контекст дали 3 причины (`slh_dsa.c:452`, `slh_dsa.c:272` и цепочка
  `s`), все классифицированы `ACCEPTABLE` при условии публикации подписи; ядра чистые.
- Открытые блокеры (не закрыты — **объявлять SLH полностью проверенным нельзя**):
  1. формальные правила атрибуции и `security_reviews.json` — файла в дереве нет,
     а `ACCEPTABLE` достижим только через него (правила в `security.py:39-108`);
  2. два dudect-шага SHAKE не доделаны из-за бюджета (14 400 с против требуемых
     18–24 тыс.; расчёт базировался на 94.6 мс/op из бенчмарка при фактических
     180–240 мс/op — блокёр B-1);
  3. B-2 (изоляция selective-audit) и B-8/B-9 (порядок VERDICTS) — из того же отчёта.
  Команды добора в отчёте записаны и **не выполнялись**.
- `REPEATABILITY = REPEATED` в этом аудите — не дефект, а ожидаемое свойство.

### 8.4 Запланировано, но не начато

- HQC, FrodoKEM, Falcon и любые другие PQ-кандидаты — старт запрещён текущими
  ограничениями. По HQC есть отдельный research-трек 2026-11-20 (PR #2692,
  issue #55, CRYPTO 2026 cache-атака на AVX2) — это research, не интеграция.
- E5-этап PQ-кампании не выполнен.

## 9. Upstream-источники и локальные изменения

Все 8 Foundation-компонентов (counts из манифестов, сверено с деревом):

| Компонент | URL | Ревизия | Лицензия | Метод импорта | Файлов | Патчей |
|---|---|---|---|---|---:|---:|
| argon2 | github.com/P-H-C/phc-winner-argon2 | `f57e61e19229…` | CC0-1.0 OR Apache-2.0 | tarball → tree | 15 | 2 |
| ascon | github.com/ascon/ascon-c | `446347f21b20…` | CC0-1.0 | только `crypto_aead/asconaead128/ref/` | 10 | 0 |
| bearssl | bearssl.org | `0.6` | MIT (полный текст в файле) | зеркало `distfiles.macports.org`, SHA-512 `f9ed25683cfc…` / SHA-256 `6705bba1714961b4…` | 27 | 1 |
| blake2 | github.com/BLAKE2/BLAKE2 | `ed1974ea8343…` | CC0-1.0 | tarball | 7 | 2 |
| blake3 | github.com/BLAKE3-team/BLAKE3 | `3d2992d47ca4…` | CC0-1.0 OR Apache-2.0 | tarball, portable-ветка | 8 | 1 |
| hacl | github.com/hacl-star/hacl-star | `f557259007db…` | Apache-2.0 WITH LLVM-exception | tarball + krml-runtime | 44 | 8 |
| siphash | github.com/veorq/SipHash | `32d067603b93…` | CC0-1.0 OR MIT OR Apache-2.0 | tarball | 5 | 0 |
| xkcp | github.com/XKCP/XKCP | `d789b57c26dd…` | CC0-1.0 | срез `KeccakInit`/`MarkSHAKE`-подмножества | 16 | 0 |
| **Итого** | | | | | **132** | **14** |

- Импортированный объём: 37 028 строк C (`.c`/`.h` под `src/foundation/upstream/**`);
  собственный Foundation-слой: 7 889 строк (15 wrapper-файлов + `cf_util`).
- Манифест-схема v2, обязательные поля: `manifest_version`(=2), `component`,
  `upstream`, `revision`, `license`, `namespace_mechanism`, `portability`,
  `allocation` (8 полей контракта), `files` (`path`, `sha256_upstream`,
  `sha256_final`, `status`). Для `patched` обязателны `patch` + `reason`, и хэши
  upstream/final обязаны различаться — гейт это проверяет.
- Compile-definitions на `_up`-цели: blake3 — `BLAKE3_NO_SSE2 BLAKE3_NO_SSE41
  BLAKE3_NO_AVX2 BLAKE3_NO_AVX512 BLAKE3_USE_NEON=0`; ascon —
  `crypto_aead_encrypt=cf_ascon_aead128_encrypt
  crypto_aead_decrypt=cf_ascon_aead128_decrypt`; argon2 — `ARGON2_NO_THREADS`;
  blake2, siphash, bearssl, xkcp, hacl — **без определений** (namespacing своими
  `*_namespace.h`).
- Исключения по C17 (D-2) оформлены наборами флагов, а не глобально:
  собственный код `CRYPTO_FOUNDATION_FLAGS = -Wall -Wextra -pedantic-errors`,
  импорт `CRYPTO_FOUNDATION_UPSTREAM_FLAGS = -Wall -Wextra -O2` без pedantic;
  `CMAKE_C_EXTENSIONS OFF` в проекте, `CMAKE_BUILD_TYPE` по умолчанию пустой
  (чтобы не добавлять `-DNDEBUG` ко всему дереву).
- Политика аллокаций по D-0: в upstream разрешены и задокументированы в каждом
  манифесте (`alloc_policy`, `oom_channel`, `ownership`, `lifecycle`, `freeing`,
  `partial_init_handling`, `secret_scrubbing`, `resource_limits`); в собственном
  коде — запрещены, что держит `check_noalloc.py`.
- Локальные патчи (14): Argon2 — CL-ARGON2-01 (clear-memory flag в
  `include/argon2.h`), CL-ARGON2-02 (переносимость wipe в `src/core.c`);
  BearSSL — CL-BE-01 (`src/inner.h`); BLAKE2 — 2; BLAKE3 — 1 (`blake3_impl.h`);
  HACL* — P-B1…P-B9 (8 файлов: `Hacl_HKDF.c`, `Hacl_HMAC.c`, `Hacl_Hash_SHA2.c`,
  `Hacl_Hash_SHA3.c`, `Hacl_MAC_Poly1305.c`, `krml/internal/target.h`,
  `krml/internal/types.h`, `krml/lowstar_endianness.h`). Каждый с id + reason в
  манифесте; `PATCH_MANIFEST` для ядер ведётся отдельно (PQ).
- Известные лимиты: Argon2 OOM-канал (§4.7); Poly1305 без стриминга (§3.3);
  HACL* streaming-API (`*_malloc/_copy/_free`) не используется; у XKCP —
  собственный `config.h` в обёртке; у BearSSL revision указана строкой `0.6`,
  а не commit SHA (отличие от остальных манифестов).

## 10. Незакоммиченные изменения

Ни одна Git-операция, меняющая состояние, в этом сеансе не выполнялась
(commit/push/pull/stash/reset/clean — не запускались).

### 10.1 `H:\code\Projects\CryptoLab`

- Ветка `main`, HEAD `60aff19ed48e768da25e68fd7d9817383caa2ec4`
  (2026-11-27 03:12:22 +0300) — «Implement secure zeroization of sntrup1277
  secret temporaries».
- **14 изменённых отслеживаемых файла, 2 348 добавленных / 83 удалённых строк**:

| Файл | Δ строк | Отнесение |
|---|---|---|
| `src/crypto.c` | +917 | Foundation (47 строк реестра, флаги capabilities) |
| `include/crypto.h` | +443 | Foundation (ops-структуры FAST_HASH/CHECKSUM/RNG, enum-ы) |
| `CMakeLists.txt` | +415 | Foundation + инфраструктура (опция слоя, helper целей, регистрация тестов и гейтов) |
| `README.md` | +98 | docs (формулировка D-0, матрица verified-configurations) |
| `tests/check_noalloc.py` | +110 | инфраструктура гейтов (path-first классификация, upstream-класс) |
| `tests/test_infra_negative.py` | +130 | инфраструктура (отрицательные контроли скоупинга) |
| `tests/test_crypto.c` | +207 | Foundation (проверки реестра по 50 строкам) |
| `tests/check_globals.py` | +32 | инфраструктура |
| `src/random.c` | +9 | Foundation/RNG (мост к `system-rng`) |
| `tests/test_kat_mlkem.c`, `tests/test_kat_mldsa.c` | +13/+13 | PQ (адаптация харнесса к тест-RNG и реестру) |
| `tests/test_rng_fail.c`, `tests/test_threads.c` | +28/+13 | PQ-инфраструктура харнесса |
| `.gitignore` | +3 | инфраструктура (build-каталоги матрицы) |

- **13 неотслеживаемых записей**: `src/foundation/` (175 файлов),
  `tests/foundation/` (35), `tests/verify_foundation.py`,
  `tests/check_static_link.py`, `tests/static_link_baseline.json`, `LICENSE`,
  `THIRD_PARTY_NOTICES.md`, `AGENTS.md` и 5 отчётов в `audits/`
  (PREFLIGHT, GROUPS, BLOCKERS, SOURCE-GAPS, INTEGRATION-REPORT).
  Каталоги сборок `build-*` и `.scratch/` не отслеживаются по `.gitignore`.
- Пересечений с параллельными задачами в этом репозитории не обнаружено:
  изменённые файлы полностью объясняются Foundation-слоем и PQ-адаптацией
  харнесса; `src/kernels/**` в рабочем дереве не тронут (что и требовалось:
  патчи ядер идут только через манифест патчей).

### 10.2 `F:\proj\pq` (другой репозиторий, тот же владелец)

- Ветка `main`, HEAD `6f1a2c6` («fix(pq): resolve SLH smoke portability and
  selective audit isolation»).
- 1 изменённый отслеживаемый файл — `CT_AUDIT_REWORKED/security.py`
  (правки правил вердиктов, связанные с закрытием SLH-аудита).
- 26 неотслеживаемых записей, в том числе `SLH_CT_DEEP_AUDIT_FINAL_2026-12-05.md`,
  `CRYPTOLAB_FOUNDATION_RESEARCH_2026-12-05.md`,
  `CT_AUDIT_REWORKED/tools/check_slh_kernel_integrity.py`,
  `CT_AUDIT_REWORKED/review/ml-dsa87/`, 7 архивов `investigation/run-*.tar.gz`,
  `upstream-refs/foundation/` (staging 14 компонентов) и `upstream-refs/slhdsa-c/`.
- Это и есть граница параллельной работы: Foundation-репозиторий и PQ-репозиторий
  разведены, общий у них только `AGENTS.md`-контракт и политика D-решений.

## 11. Оставшиеся решения владельца

Утверждённые D-0…D-13 и состав 62 ID сюда не включены. Каждое решение ниже
блокирует конкретный кусок работы.

| ID | Контекст | Варианты | Последствия | Рекомендация | Что блокирует |
|---|---|---|---|---|---|
| **RD-1** | Дифференциальный oracle на Monocypher (D-3 уже разрешает, но импорт не сделан) | A: импортировать 4.0.3 из staging в `tests/oracle/monocypher/`; B: отложить; C: отказаться от oracle | A даёт независимую сверку 6 ID (blake2b(+keyed), chacha20, chacha20-poly1305, poly1305, argon2id) и почти нулевую цену; C оставляет эти 6 только на KAT | **A** | §7.4, стадия 4 плана |
| **RD-2** | Гейт D-8 отвергает неизменный `xxhash.h`/`rapidhash.h` из-за недостижимых intrinsic-блоков (§4.5, §4.6) | A: поле манифеста + обязательный `-DXXH_VECTOR=XXH_SCALAR`; B: документированный патч с вырезанием блоков; C: отказаться от 5 ID | A сохраняет byte-identity и требует нового отрицательного контроля; B нарушает byte-identity; C уменьшает реестр на 5 | **A** | группа H, 5 ID |
| **RD-3** | SHA-512/224 и SHA-512/256 без источника | A: новый upstream; B: собственные ~40 строк поверх принятого SHA-512; C: убрать ID | B — собственный криптокод, подпадает под строгие гейты и CT-обязательство; A — новый лицензионный след | **B** | 2 ID |
| **RD-4** | AES-GCM-SIV (128/256) | A: собственный SIV-слой над принятым bitsliced AES; B: импорт table-AES-реализации; C: убрать ID | B противоречит D-4; A требует полноценного CT и PV/GHASH-кода | **A или C** | 2 ID |
| **RD-5** | AEGIS-256 | A: искать bitsliced-реализацию; B: собственный portable-код; C: убрать ID | цена/польза неблагоприятна | **C** | 1 ID |
| **RD-6** | XChaCha20 и XChaCha20-Poly1305 (решение уже откладывалось) | A: импорт libsodium-путей; B: собственный extended-nonce слой над принятым chacha20; C: убрать ID | A тянет mandatory-init и зависимости; B — 30–50 строк собственного кода, для него уже есть oracle (Monocypher `crypto_chacha20_x`) | **B** | 2 ID |
| **RD-7** | crc32c: источника нет нигде, spec предлагает генерируемую таблицу | A: собственная детерминированная генерация таблицы; B: новый upstream; C: убрать ID | A ломает модель «только импорт» для одной позиции | **A** | 1 ID |
| **RD-8** | crc64-xz: portable-путь XZ имеет мутабельный глобал и `__constructor__` | A: патч на const-таблицу `crc64_table_le.h` (она в том же каталоге); B: собственный crc64; C: убрать ID | A — D-7 шаг (c) с документированным патчем, минимальный | **A** | 1 ID |
| **RD-9** | rapidhash: v3 (`bc4b4baa…`) против HEAD (`1ae7842f…`), дайджесты >112 байт расходятся | A: зафиксировать v3; B: HEAD | по §5.7 нужна версия; HEAD меняет семантику длинных входов | **A** | 1 ID |
| **RD-10** | SLH-DSA: вводить ли в реестр CryptoLab и как закрывать формальные блокеры CT | A: интегрировать + завести `security_reviews.json`; B: оставить в PQ-дереве; C: интегрировать с пометкой CONDITIONAL | без `security_reviews.json` статус `ACCEPTABLE` недостижим, аудит не закроется корректно | **A**, но только после закрытия B-1/B-2 | §8.3 |
| **RD-11** | Два dudect-шага SHAKE не доделаны из-за бюджета (14 400 с) | A: разрешить добор 18–24 тыс. с; B: формально сузить claim | без решения отчёт остаётся CONDITIONAL | **A** | §8.3 |
| **RD-12** | Коммит 2 348 строк Foundation-дельты | A: закоммитить после закрытия §6.3; B: держать незакоммиченным до CT | незакоммиченное состояние — риск потери работы при любой сборке с `rm -rf` | **A после двух перезапусков матрицы** | всё |
| **RD-13** | Linux/CI-ветка (на хосте нет WSL/Docker) | A: прогон в CI; B: признать Windows-only baseline | все current-вердикты привязаны к MinGW/LLVM-хосту | **A** | §6, §7 |
| **RD-14** | Схема манифеста: `url` vs `upstream` разошлась (4 компонента кладут URL в `upstream`) | A: нормализовать схему + контроль в гейте; B: оставить | B оставляет риск, что источник пропиннован неверно и гейт это не заметит | **A** | §5.1 |

## 12. Последовательный план доведения Foundation до конца

Обязательное (M), опциональное (O), отложенное (D). Зависимости указаны явно.

| # | Стадия | Зависимости | Критерий завершения | Владелец | M/O/D |
|---|---|---|---|---|---|
| 1 | **Решения RD-1…RD-14** | — | все ответы зафиксированы в этом документе/`AGENTS.md` | решает владелец | **M** |
| 2 | **Закрытие двух расхождений матрицы**: перезапуск `build-m-asan` и `build-m-su` полными циклами | RD-12 (чтобы не потерять текущее состояние) | `matrix.log` и `LastTest.log` согласованы: ASan 23/23, su 24/24 | нет | **M** |
| 3 | **Добор недостающих алгоритмов без блокеров**: группа H в объёме, который разрешён после RD-2/RD-9, `crc32` из libcrc | RD-2, RD-9, RD-13 не нужен | 6 ID (xxh32/64/3-64/3-128, rapidhash, crc32) получают манифест, обёртку, строку реестра, KAT; матрица перегнана | нет (кроме RD-2/RD-9) | **M** |
| 4 | **Независимые дифференциальные тесты** через Monocypher-oracle (6 ID) + ACVP-векторы там, где они есть | RD-1 | `CRYPTO_TEST_ORACLE_MONOCYPHER=ON` сборка и ctest PASS, сравнение побайтовое, oracle не попадает в shipped-объекты | нет | **M** |
| 5 | **Первичный CT-аудит** по плану §7.3 в порядке приоритета (AES/GCM → Argon2 → chacha20-poly1305/poly1305 → HMAC/HKDF → kmac → keyed BLAKE/SipHash → Ascon → обёртки) | RD-1 (нужен oracle-baseline), написание `ops_cf_*.c` адаптеров | по каждой категории A/B/C — зафиксированные прогоны, 0 `REJECTED`, все `ACCEPTABLE` оформлены записями; N/A-категории помечены с обоснованием | только калибровка бюджета времени | **M** |
| 6 | **Закрытие найденных CT-дефектов** | стадия 5 | каждая находка либо исправлена с перевыполнением теста, либо классифицирована и обоснована; ни одной «известной, но не закрытой» | решения по спорным классам | **M** |
| 7 | **Финальная проверка целостности и API**: полный гейт-набор + пересчёт `static_link_baseline.json`, контроль схемы манифеста | стадии 3–6 | все гейты PASS; 132+N файлов пропиннованы; схема манифеста единообразна | RD-14 | **M** |
| 8 | **Доверенный baseline**: коммит состояния, тега не требуется | стадия 7 + RD-12 | чистое дерево, хэш baseline записан, все артефакты воспроизводимы по команде из §6.1 | разрешение на коммит | **M** |
| 9 | **Правила селективной ревалидации**: что и когда перепроверять при изменении ядра/обёртки/флага | стадия 8 | матрица триггеров (rev→file→suite→CT-контекст) в `AGENTS.md`; инструмент `check_slh_kernel_integrity.py`-подобной проверки для Foundation | нет | **M** |
| 10 | **Foundation закрыт, фокус переходит на PQ** (SLH-интеграция по RD-10/RD-11, E5, HQC/Frodo/Falcon — только по отдельному разрешению) | все предыдущие | в реестре Foundation-позиции имеют статус `VERIFIED`; PQ-блок явно отделён | решения по PQ | **M/O** |

Отдельно, не входящее в 10 стадий: Linux/CI-прогон (RD-13) — необходим, чтобы
вердикты не были привязаны к одному хосту; помечен как **D** только потому, что
требует внешних ресурсов, а не потому, что он необязателен по смыслу.

## 13. Границы документа и ссылки

### 13.1 Что в этом документе не является доказанным

- CT-вердикты Foundation отсутствуют как класс: ни одного запуска нет, поэтому
  ни одна позиция не может называться проверенной по времени (§7).
- ASan- и stack-usage-результаты опираются на суммарную строку `matrix.log`
  и частично на противоречащий/пустой `LastTest.log` (§6.3) — это единственный
  незакрытый вопрос о самом состоянии сборки.
- PQ-вердикты (ML-KEM CONDITIONAL, ML-DSA NEEDS_INV, оба SLH CONDITIONAL PASS)
  процитированы из датированных отчётов PQ-дерева и в этом сеансе не перепроверялись.
- Оценки объёма и времени CT-кампании (§7.3) — арифметика от параметров прогонов,
  откалибровать одним `--dry-run`+perf перед полными запусками.
- Никаких «результатов субагентов» и неподтверждённых отчётов сюда не перенесено;
  всё, что не удалось проверить по файлам, помечено как непроверенное явно.

### 13.2 Отчёты и решения

- `H:\code\Projects\CryptoLab\audits\PREFLIGHT-FOUNDATION-2026-12-05.md` — baseline
  stage 0, инструментальные версии, все upstream-пины с полными SHA.
- `H:\code\Projects\CryptoLab\audits\FOUNDATION-GROUPS-2026-12-05.md` — постановка
  групп B…I, схема манифеста, требования к тестам.
- `H:\code\Projects\CryptoLab\audits\FOUNDATION-BLOCKERS-2026-12-05.md` — §8.1–§8.5
  и 12 дополнительных находок.
- `H:\code\Projects\CryptoLab\audits\FOUNDATION-SOURCE-GAPS-2026-12-05.md` — позиции
  без утверждённого источника.
- `H:\code\Projects\CryptoLab\audits\FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` —
  отчёт об интеграции (785 строк); в тексте отмечены три устаревших места:
  «патчей 0» в §1, URL-строка argon2 в §6, формулировка `posix_memalign` в §15,
  счётчики файлов в §35/§36.
- `F:\proj\pq\CRYPTOLAB_FOUNDATION_RESEARCH_2026-12-05.md` — research-часть (Ревизия 2),
  обоснование D-0 и переоценка кандидатов.
- `F:\proj\pq\SLH_INTEGRATION_REPORT_2026-12-04.md`,
  `F:\proj\pq\SLH_SMOKE_INFRA_FIX_2026-12-04.md`,
  `F:\proj\pq\SLH_CT_DEEP_AUDIT_FINAL_2026-12-05.md` — PQ/SLH-статус (§8.3).
- `H:\code\Projects\CryptoLab\AGENTS.md` — действующий контракт репозитория
  (скоупинг D-0, правила гейтов, запрет коммита без разрешения).

### 13.3 Код, манифесты, артефакты

- Публичный API: `H:\code\Projects\CryptoLab\include\crypto.h`.
- Реестр: `H:\code\Projects\CryptoLab\src\crypto.c` (50 строк `.name =`).
- Обёртки: `H:\code\Projects\CryptoLab\src\foundation\wrappers\` (15 `.c`),
  `H:\code\Projects\CryptoLab\src\foundation\common\cf_util.{c,h}`.
- Манифесты: `H:\code\Projects\CryptoLab\src\foundation\upstream\*\FOUNDATION_MANIFEST.json`
  (8 шт., 132 записи, 14 patched) и
  `H:\code\Projects\CryptoLab\src\kernels\EXTRACTION_MANIFEST.json` (171 записей).
- Гейты: `H:\code\Projects\CryptoLab\tests\verify_foundation.py`,
  `check_static_link.py`, `check_noalloc.py`, `check_globals.py`,
  `check_exports.py`, `check_infra_negative.py`, `verify_sha256.py`.
- Тесты Foundation: `H:\code\Projects\CryptoLab\tests\foundation\` (35 файлов),
  данные `tests\foundation\data\{ascon,blake,xkcp}`.
- Сценарий и протокол матрицы: `H:\code\Projects\CryptoLab\.scratch\matrix.sh`,
  `.scratch\matrix.log`; поштучные протоколы —
  `H:\code\Projects\CryptoLab\build-m-*\Testing\Temporary\LastTest.log`.
- Staging upstream (только чтение, в репозиторий не входит):
  `F:\proj\pq\upstream-refs\foundation\dl\` — argon2, ascon, bearssl, blake2,
  blake3, hacl, libcrc, monocypher, rapidhash, rapidhash-v3, siphash, xkcp,
  xxhash, xz.
- CT-инфраструктура (PQ-дерево): `F:\proj\pq\CT_AUDIT_REWORKED\run_ct_audit.sh`,
  `harness\ops_*.c`, `tools\check_slh_kernel_integrity.py`.

### 13.4 С чего начинается следующий сеанс

Ответить на RD-1…RD-14 (§11) → перезапустить `build-m-asan` и `build-m-su`
(§6.3, стадия 2) → после RD-2/RD-9 выполнить группу H (§4.5–§4.8, стадия 3) →
CT-кампания по §7.3, начиная с BearSSL AES/GCM. Ничего из этого не требует
повторного анализа дерева: все нужные факты уже здесь.

---

## 14. Errata и статус решений (дописано 2026-12-05, стадия 0 следующего сеанса)

**Статус §11.** Все RD-1…RD-14 утверждены владельцем 2026-12-05. Нормативная
формулировка — `audits/OWNER-DECISIONS-RD-2026-12-05.md`; там же новая редакция
D-8. Разделы §4 и §11 этого документа описывают состояние **до** этих решений и
оставлены без правок как историческая запись; при расхождении приоритет у
документа решений.

**Что уже закрыто.** Расхождения §6.3 закрыты перепроверкой: полные циклы
configure → build → ctest дали `build-m-ubsan` 23/23, `build-m-asan` 23/23
(провал `test_foundation_hacl_stream` не воспроизводится), `build-m-su` 24/24 с
поштучной записью `stack_analysis`. Протоколы: `.scratch/reverify-20261205.log`,
прежние логи — `.scratch/forensics-20261205/`.

**Фактические поправки к §4–§7 (проверено по файлам):**

1. §4.5 неверен в механизме: инклюды интринсиков в `xxhash.h` (строки
   3871-3898) защищены предопределёнными макро́сами компилятора
   (`__SSE2__`, `__AVX2__`, `_MSC_VER`, `__loongarch_asx`, `__riscv_vector`), а
   не `XXH_VECTOR`. `-DXXH_VECTOR=XXH_SCALAR` выбирает скалярную арифметику, но
   не убирает включение `<emmintrin.h>` на x86-64 (где `__SSE2__` определён по
   умолчанию). Кроме того, `XXH_COMPILER_GUARD` (`xxhash.h:2545`) — пустой
   asm-барьер, живой в скалярном пути на GCC/Clang: текстовый гейт «inline
   assembler» для неизменённого `xxhash.h` не проходит никогда.
2. §4.5 преуменьшает объём варианта B: по неизменённому `xxhash.h` (7 528
   строк) текущие регулярки гейта дают 6 попаданий inline-asm, 6
   intrinsic-header и 39 hardware-macro, а не «три `#if`-блока». `xxh3.h` в
   v0.8.4 — совместимостная заглушка с `XXH_INLINE_ALL`, а не источник XXH3;
   XXH3 живёт в `xxhash.h`.
3. §4.6 верен: в rapidhash все 6 попаданий (`rapidhash.h:35-38` и др.) зависят
   от `_MSC_VER` и при MinGW-цели недостижимы.
4. §7.4 занижает покрытие oracle: Monocypher 4.0.3 даёт также `crypto_sha512`,
   `crypto_sha512_hmac`, `crypto_sha512_hkdf_expand`
   (`src/optional/monocypher-ed25519.h:86-106`), стриминг chacha20/poly1305/
   blake2b и `crypto_verify16/32/64`; в `monocypher.c` нет аллокаций и нет
   intrinsics/asm/`_MSC_VER`, а `crypto_argon2` принимает рабочую область от
   вызывающего (`src/monocypher.h:181`). Утверждение «SHA-2 и HKDF не покрыты»
   справедливо только для базового файла без optional-модуля.
5. §4.8: `crc32` из libcrc требует решения о происхождении таблицы:
   `src/crc32.c:41` подключает `../tab/gentab32.inc`, которого в staging нет
   (в `tab/` только README), а генератор `precalc/precalc.c:110-111` умеет только
   `--crc32` и `--crc64`. Утверждено RD-7: таблица генерируется штатным
   upstream-генератором и пиннуется по SHA-256.
6. §4.8 преуменьшает цену варианта A для `crc64-xz`: `crc64_small.c` втягивает
   `check.h` → `common.h` (живой `__asm__(".symver")` на строке 95) →
   `sysdefs.h`, `mythread.h`, `tuklib_integer.h`, `api/lzma.h`, а в ветке без
   `HAVE_FUNC_ATTRIBUTE_CONSTRUCTOR` зовёт `mythread_once` — примитив
   синхронизации. Утверждено RD-8: собственный модуль C17 с оригинальной
   таблицей XZ.
7. §4.2: в принятом импорте BearSSL есть `ghash_ctmul.c`, но Polyval нет,
   поэтому «SIV-слой над AES и GHASH» означал бы новый собственный
   криптопримитив. Утверждено RD-4: только upstream, собственная реализация
   запрещена.
8. §11 RD-12: обоснование «риск потери при любой сборке с `rm -rf`» неверно —
   `.scratch/matrix.sh:16` удаляет только каталог сборки. Реальный риск —
   untracked-слой (`src/foundation/`, 175 файлов; `tests/foundation/`, 35
   файла) под `git clean -fdx`.
9. §6.1: для `build-m-asan` в `matrix.sh:50` выполняется полный цикл
   configure+build+ctest, а не отдельный `ctest`, как в цитате §6.1. Пустой
   `build-m-su/Testing/Temporary/LastTest.log` (142 байта, mtime позже строки
   матрицы) совместим с более поздним перезаписывающим запуском ctest, а не с
   отсутствием прогона.
10. `F:\proj\pq\SLH_CT_DEEP_AUDIT_FINAL_2026-12-05.md`, блокер B-9: живой
    `CT_AUDIT_REWORKED/security.py:14` задаёт порядок
    `ACCEPTABLE, CONDITIONAL, NEEDS_INVESTIGATION, UNSAFE`, то есть CONDITIONAL
    легче NEEDS_INVESTIGATION, вопреки формулировке отчёта; в `security.py`
    (строки 167-212, незакоммиченные правки) уже есть SLH-правила атрибуции.
    Относится к PQ-репозиторию: по RD-10 и RD-11 в план CryptoLab не входит.

Подтвердилось без поправок: 50 строк реестра (47 Foundation + 3 PQ), 0 строк
`CRYPTO_ALG_FAST_HASH`/`CRYPTO_ALG_CHECKSUM` при описанном API в
`include/crypto.h:457-513`, 8 компонентов / 132 файла / 14 патчей, отсутствие
`Sha512_224|256`, `aegis`, `siv`, `castagnoli`, `xchacha` в импорте, отсутствие
`tests/oracle/` при опции `CMakeLists.txt:21` и guard'е 197-205, отсутствие
`.github/`, расхождение схемы манифестов (4 компонента с URL в `upstream`, 4 с
`url`).


