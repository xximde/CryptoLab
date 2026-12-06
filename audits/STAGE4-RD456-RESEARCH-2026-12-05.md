# CryptoLab — стадия 4: исследование RD-4, RD-5, RD-6

Дата: 2026-12-05. Порядок работ — утверждённое бриф-сообщение владельца
(стадия 4: «провести исследование RD-4, RD-5 и RD-6; интегрировать подходящие
upstream; документировать исключения и оставшиеся блокеры»).

## 0. Рамка и метод

Ничего в репозиторий на этой стадии не импортировано: `src/foundation/upstream/`,
`src/foundation/wrappers/`, `src/crypto.c`, реестр и тестовая обвязка не
изменены, сборки и CTest CryptoLab не запускались, Git-операций не выполнялось.
Загрузка upstream, пробные компиляции и KAT-проверки выполнены в
`H:\code\Projects\CryptoLab\.scratch\g4\research\`; этот каталог не входит ни в
одну цель сборки.

Компилятор пробы: `F:\System\mingw64\bin\gcc.exe` (GCC 16.2), флаги
`-std=c17 -pedantic-errors -Wall -Wextra -O1`; символы разбирались
`F:\System\mingw64\bin\nm.exe`.

Зафиксированные артефакты (SHA-256 архива, ревизия):

| дерево | ревизия | SHA-256 архива |
|---|---|---|
| `line/aes-gcm-siv` | `62eea479dc2c` (1.6.0) | `b0d730025121cb2599a1efd8422936d391ec9d701a13e8e5d5d9d5555e12adc1` |
| `aegis-aead/libaegis` | `f26dfc4abaf3` | `21457ad49cacf6648c8dec1e18e4f1d0fd12fa2daeb4ec7cbf0ec46e02b5b44f` |
| `aegis-aead/aegis-bitsliced` | `master`, HEAD на момент загрузки | `3bde017032f78b2e6df33e9d3e2f6425bc9a02ece17c4a35de4b33cf364bab67` |
| `jedisct1/libsodium` | `77e1ce5d6dee` | `035b97fbbe06cc477a5c192f16f056f4a06bb1d17ba0f150cf7ba8eefbffae87` |
| `google/boringssl` | `main` | `179a7e6d739473a155d0af83f732afd959ad511f59c8736b132ee5fa43b29837` |
| `awslabs/aws-lc` | `5f092fe7125a8ed86468ea3e2c4d36178bd03395` (2026-12-04) | `4e92e352c357523aea682e857e67f074bdbf88ba7b6ced8ff57b5715d6f80375` |
| `polfosol/micro-AES` | `master` | `27380344f78a15f948620b6b244e1c73c084341679391d4580c37217fc0b0a3f` |
| `Project-Opensource/AES-GCM-SIV` | `master` | `0cbb45ca8b69c148294d7311d04a16ebe06701cc463f6db7fe44056242760a62` |
| NIST/ISEF: RFC 10032 | текст `<https://www.rfc-editor.org/rfc/rfc10032.txt>` | — |

## 1. RD-4: `aes-128-gcm-siv` и `aes-256-gcm-siv`

### 1.1 Критерии решения

Шесть требований RD-4: портативный скалярный путь; отсутствие обращений к
таблицам по секретным данным (и в AES, и в POLYVAL); соответствие RFC 8452;
совместимость с архитектурой (сборка x86-64 без нативных расширений, отсутствие
живого runtime-dispatch); приемлемая лицензия; проверяемое происхождение.
Собственная реализация AEAD решением не разрешена.

### 1.2 Отвергнутые кандидаты

| кандидат | лицензия | вердикт | доказательство |
|---|---|---|---|
| `line/aes-gcm-siv` @ `62eea479dc2c` | Apache-2.0 | **REJECTED** | четыре независимых нарушения: (1) изменяемые статические таблицы и ленивая генерация — `lib/src/generic/aes_generic.c:48-62` (`FSb`, `FT0..FT3`, `RCON`, `aes_generic_gen_tables_is_init`), `:147-152`; (2) AES по T-таблицам с индексом от секрета — макро `AES_FROUND`, `:90-103` (`AES_FT0..FT3`); (3) POLYVAL читает 16-элементные таблицы по полубайтам секретного аккумулятора — `lib/src/generic/polyval_generic.c:191-200`; (4) runtime-dispatch с кешированием в function-local `static` — `lib/src/utils.c:45-47`, `cpuid` в inline asm `:135`, `getauxval` `:121`, `sysctlbyname` `:96`. Вариант `-DUSE_ROM_TABLES` (`lib/include/common.h:55-58` → `AES_GENERIC_ROM_TABLES`) убирает только пункт 1: таблицы становятся `const` (`lib/src/generic/aes_generic_tables.h:21-185`), но обращения по секретному индексу остаются. |
| `contract-form/aes-gcm-siv` | Apache-2.0 | **REJECTED** | тот же код, что и выше: идентичный набор `lib/src/generic/{aes_generic.c,aes_generic_tables.h,polyval_generic.c}` и `lib/src/utils.c` в листинге дерева. |
| `Shay-Gueron/AES-GCM-SIV` (референс авторов шифра) | **нет файла лицензии** | **REJECTED** | в дереве только `README.md` и подкаталоги трёх реализаций; лицензии нет ни в корне, ни в `*/README.txt`. Содержимое: ассемблер `.s` (`AES_GCM_SIV_128_Performance_Code/{enc_msg_x4.s,dec_msg_htable_x6.s,polyval_htble.s}`), intrinsics-код AES-NI (`.../C_Intrinsics_Code/key_expands_and_enc.c`) и «эмуляция» AES через таблицы (`.../Reference_Code/aes_emulation_tables.c`, 31 435 Б). В репозитории лежат бинарные исполняемые файлы. Активность остановлена 2019-07-01. |
| `polfosol/micro-AES` | Apache-2.0 | **REJECTED** | AES читает S-box по секретным байтам: `micro_aes.c:41 static const char sbox[256]`, `:83 #define SBoxValue(x) *(sbox + x)`; POLYVAL тоже табличный (`:1421-1431` `polyval()` поверх `xMac`). Плюс один TU 93 КБ со всеми режимами — выбор только AEGIS/GCM-SIV означал бы расчленение файла. |
| `Project-Opensource/AES-GCM-SIV` | Apache-2.0 | **REJECTED** | `utils/aes.c:79-143` (`sbox[256]`, `getSBoxValue`), `utils/polyval.c:80,109,197` (`INIT_Htable`, `Polyval_Htable` — 16 степеней H, индекс по данным). Тестов только `test.c`, происхождение кода не документировано. |
| HACL* / EverCrypt | Apache-2.0 WITH LLVM-exception | **REJECTED** | в таблице поддерживаемых алгоритмов AES-GCM есть только как Intel ASM (Vale), колонка «Portable C (HACL*)» для AES-GCM и для `AES-128,256` пуста; AES-GCM-SIV и POLYVAL в списке отсутствуют целиком — <https://hacl-star.github.io/Supported.html>. Тот же вывод, что и в §8.3 для усечённых SHA-512: источника нет. |
| wolfSSL / wolfCrypt | GPL-2.0-or-later / коммерческая (двойная) | **REJECTED** | AES-GCM-SIV существует (`wolfcrypt/src/aes.c` описывает fallback «AES-GCM (and AES-GCM-SIV) fall back to the base (software) path`), но `COPYING` в `master` — текст GPL; GPL несовместим с распространением библиотеки CryptoLab под текущими требованиями к лицензиям. |
| OpenSSL `master` | Apache-2.0 | **REJECTED** | AES-GCM-SIV есть (`providers/implementations/ciphers/cipher_aes_gcm_siv.c`, `cipher_aes_gcm_siv_polyval.c`, векторы `test/recipes/30-test_evp_data/evpciph_aes_gcm_siv.txt`), но portable-путь табличный: `ossl_polyval_ghash_init()` вызывает `ossl_gcm_init_4bit(Htable, ...)`, а `ossl_polyval_ghash_hash()` — `ossl_gcm_ghash_4bit()` (4-битные таблицы, индекс по аккумулятору); базовый AES — T-таблицы `crypto/aes/aes_core.c`. Плюс код живёт в provider-каркасе (`PROV_AES_GCM_SIV_CTX`, генерируемый `cipher_aes_gcm_siv.inc.in`), который не изолируется byte-identical. |
| BoringSSL `main` | Apache-2.0 (в `crypto/`) + ISC | **REJECTED** | реализация есть (`crypto/cipher/e_aesgcmsiv.cc`, `EVP_aead_aes_128_gcm_siv` в `include/openssl/aead.h`) и её portable-ветка опирается на битслизовый constant-time AES (`crypto/fipsmodule/aes/aes_nohw.cc.inc:28-36` — «constant-time implementation of AES, bitsliced…»), но эти файлы теперь C++: `using namespace bssl;` (`aes_nohw.cc.inc:28`), `bssl::Span<const CRYPTO_IOVEC>` (`e_aesgcmsiv.cc:96,571,686`), `alignas`-члены. byte-identical импорт в библиотеку, собираемую как C17, невозможен; переписывание на C — это собственная реализация. |
| Rust-крейт `aes-gcm-siv`, Go `crypto/internal/fips140/aes/gcm` | MIT/Apache-2.0 | **не применимо** | не C; критерий 1 (портативный C-путь) невыполним по определению. |

Единственный кандидат, закрывающий критерии 1-3 и 5 по коду, — **AWS-LC**
(`crypto/cipher_extra/e_aesgcmsiv.c`, `crypto/fipsmodule/aes/aes_nohw.c`,
`crypto/fipsmodule/modes/{gcm.c,gcm_nohw.c,polyval.c}`). Лицензии — ISC в шапках
(`// SPDX-License-Identifier: ISC` в `e_aesgcmsiv.c:2` и `polyval.c:2`) и
Apache-2.0 в корне. Критерий 4 (совместимость и отсутствие диспетчеризации в
собираемой конфигурации) разбирается в §1.3 и решающим не оказался: периметр
замыкания отвергает вариант раньше (§1.4).

### 1.3 AWS-LC: кандидат, прошедший по постоянству времени, и цена его изоляции

Факты, полученные чтением дерева `awslc` (ревизия `5f092fe7125a`,
архив `4e92e352c357…`):

- `crypto/cipher_extra/e_aesgcmsiv.c` — 885 строк, C. Portable-контекст
  `struct aead_aes_gcm_siv_ctx {union {double align; AES_KEY ks;} ks;
  block128_f kgk_block; unsigned is_256 : 1;}`; инициализация
  `aead_aes_gcm_siv_init()` идёт через `aes_ctr_set_key()`, шифрование —
  `gcm_siv_crypt()` → `gcm_siv_polyval()` → `CRYPTO_POLYVAL_*`.
  Нативная ветка скрыта условием `e_aesgcmsiv.c:22-24`:
  `OPENSSL_X86_64 && !OPENSSL_NO_ASM && !OPENSSL_WINDOWS &&
  !MY_ASSEMBLER_IS_TOO_OLD_FOR_AVX` (комментарий `:20-21`: сборка для Windows
  не сохраняет xmm6-xmm15). Без `AES_GCM_SIV_ASM` файл компилирует статический
  выбор без единого запроса CPU: `EVP_aead_aes_128_gcm_siv()` возвращает
  `&aead_aes_128_gcm_siv` напрямую (`:876-878`).
- `crypto/fipsmodule/modes/polyval.c` — 79 строк. POLYVAL построен поверх GHASH
  тождеством RFC 8452 Appendix A, записанным в комментарии `:36-40`;
  `CRYPTO_POLYVAL_init()` (`:43-50`) вызывает `CRYPTO_ghash_init()`;
  умножение на `x` выполнено константным временем
  (`constant_time_eq_w`/`constant_time_select_w`, `:27-31`). Таблиц с
  секретным индексом нет.
- `crypto/fipsmodule/modes/gcm.c` — 856 строк. `CRYPTO_ghash_init()` (`:205-287`)
  содержит цепочку `avx512 → clmul(+avx) → ssse3 → nohw`, а без asm-бэкендов
  заканчивается `gcm_init_nohw(); *out_mult = gcm_gmult_nohw;
  *out_hash = gcm_ghash_nohw;` (`:279-282`). Вся цепочка живёт под
  `#if defined(GHASH_ASM_X86_64)`, который определяется в
  `modes/internal.h:253-254` как `OPENSSL_X86_64 &&
  !MY_ASSEMBLER_IS_TOO_OLD_FOR_AVX`. Значит для отсечения dispatch нужен именно
  `-DMY_ASSEMBLER_IS_TOO_OLD_FOR_AVX`: `-DOPENSSL_NO_ASM` само по себе ветки
  `GHASH_ASM_X86_64` не снимает. Тот же флаг обнуляет
  `crypto_gcm_clmul_enabled()` (`gcm.c:834-841` → `return 0`).
- `crypto/fipsmodule/aes/aes_nohw.c` — 1 282 строки, битслизовый
  constant-time AES (наследование BearSSL / eprint 2009/129). Единственная
  таблица — `aes_nohw_rcon[10]` (`:916`), читается по счётчику раунда
  (`:950 aes_nohw_rcon[i - 1]`), то есть по открытому индексу, не по секрету.
  При `OPENSSL_SSE2` (`crypto/internal.h:101-104`) включается 128-битный
  битслисовый вариант; SSE2 входит в базовую архитектуру x86-64, поэтому
  гейт `check_portability.py` его не считает выходом за базовую
  инструкцию.

Итого рецепт активной конфигурации (та же механика, что уже применена к xxHash в
`CMakeLists.txt:454` с `XXH_VECTOR=XXH_SCALAR`):
`-DOPENSSL_NO_ASM -DMY_ASSEMBLER_IS_TOO_OLD_FOR_AVX`. Оба флага убирают из
препроцессированного вида и нативные вычисления, и запросы CPU — то есть
требование D-8 «аппаратные бэкенды и диспетчеризация выключены в собираемой
конфигурации» выполняется конфигом, а не патчем.

Измерение пробы (мое, `.scratch/g4/research/probe-rd4-awslc/objs2/`,
флаги `-std=c11 -O1 -Wall -Wextra -DOPENSSL_NO_ASM
-DMY_ASSEMBLER_IS_TOO_OLD_FOR_AVX`, GCC 16.2):

- 19 из 20 файлов замыкания компилируются, но с **363 предупреждениями**
  (`-Wunused-parameter` в основном в `internal.h`).
- `crypto/fipsmodule/cipher/e_aes.c` в этой конфигурации **не компилируется**:
  6 ошибок вида `'aes_hw_encrypt_wrapper' undeclared`,
  `'vpaes_encrypt_wrapper' undeclared`,
  `'aes_nohw_encrypt_wrapper' undeclared` (`e_aes.c:250,255,261,278,283`).
  То есть двух флагов недостаточно: `e_aes.c` требует либо включённой asm-ветки,
  либо ручной замены диспетчера `aes_ctr_set_key()`. В ранее собранной пробе
  (`.scratch/g4/research/probe-rd4-awslc/shim.c`) это и сделано рукописным
  шимом CryptoLab, который одновременно подменяет `ERR_put_error()`.
- Линковка «очевидного» замыкания не проходит, и открытые зависимости
  пересекают контракт (`.scratch/g4/research/probe-rd4-awslc/mini.exe`,
  `nm`-сообщения линкера):
  `err.o` требует `CRYPTO_get_thread_local` и `CRYPTO_set_thread_local`
  (**TLS запрещён контрактом**), `CRYPTO_STATIC_MUTEX_lock_write`
  (**мьютексы запрещены**) и генерируемую таблицу `kOpenSSLReasonValues*`;
  `crypto.o` требует `CRYPTO_once` (**once-control**) и `RAND_bytes`
  (машинерия энтропии).
- Положительное: в `aws-lc/crypto` нет `__attribute__((constructor))`
  (проверено grep по `.c`/`.h`), а уже собранные объекты дают корректный
  скалярный путь — `probe.exe` (seal→open round-trip, 32 Б PT, 8 Б AD) печатает
  `ok 48`, `dbg.exe` воспроизводит тег RFC 8452 для
  key `0100…`, nonce `0300…`, пустых PT/AD: `dc20e2d83f25705bb49e439eca56de25`.
- Отрицательное для учёта: 90-векторный прогон из
  `crypto/cipher_extra/test/aes_{128,256}_gcm_siv_tests.txt` в артефактах прогона
  не воспроизводится. Файл `objs/tout.txt` (90 × PASS, создан в 22:22)
  противоречит текущему запуску того же `runvectors.py`
  («passed=3 failed=86», «passed=7 failed=83», «RFC8452_RESULT: FAIL
  failures=169», признак `truncated output`) — бинарь `sealer2.exe` расходится с
  форматом записей своего же харнесса. Полный KAT-вердикт по AWS-LC поэтому
  **не подтверждён**, и полагаться на него нельзя.

### 1.4 Вердикт по RD-4

Альтернатива, не требующая AWS-LC, выросла из проверки того, что уже
интегрировано: BearSSL в `src/foundation/upstream/bearssl/` покрывает и
битслизовый constant-time AES (`src/symcipher/aes_ct64.c` и пять
`aes_ct64_*.c` в манифесте — «bitsliced constant-time AES… no S-box or T-table
lookups»), и constant-time GHASH (`src/hash/ghash_ctmul.c`), и GCM-каркас
(`src/aead/gcm.c`). Тождеством RFC 8452 Appendix A — тем же, которым пользуется
`polyval.c:36-40` в AWS-LC — из них собирается POLYVAL без таблиц, и этот путь не
добавляет ни одного upstream-файла. Но это написание режима AEAD поверх чужих
примитивов, то есть собственная криптографическая обвязка, а её разрешение RD-4
не даёт.

AWS-LC **отвергнут** — не из-за постоянства времени (там оно сильнее всех
прочих кандидатов), а из-за периметра: минимально линкуемое замыкание
`aes-gcm-siv` тянет TLS, статические мьютексы, once-control, генерируемые
таблицы ошибок и `RAND_bytes`, а скалярная конфигурация требует рукописной
замены `aes_ctr_set_key()` и подавления `ERR_put_error()` в upstream-файлах.
Это ровно те категории, которые контракт запрещает и которые нельзя выключить
флагами сборки (в отличие от xxHash и `MY_ASSEMBLER_IS_TOO_OLD_FOR_AVX`-веток).
Собственная композиция GCM-SIV поверх уже импортированного BearSSL осталась
единственной альтернативой исключению, а разрешение на написание AEAD-режима
RD-4 не выдавалось.

**Рекомендация: исключить `aes-128-gcm-siv` и `aes-256-gcm-siv`** (статус
`EXCLUDED` с причиной «no upstream satisfies RD-4 criteria; see this section»),
как сделано с `sha512-224`/`sha512-256` по RD-3. Ни один из ID в реестре на
момент написания этого отчёта не изменён: `src/crypto.c` содержит 58 записей,
совпадений `gcm-siv` в нём нет.

Пути, которые остаются у владельца, если исключение не принимается: композиция
GCM-SIV поверх уже импортированного BearSSL (см. §1.3) или импорт AWS-LC с
рукописной заменой error/state-машинерии upstream. Первый требует явного
разрешения писать AEAD-режим, второй — снятия запрета на TLS/мьютексы, то есть
пересмотра контракта; ни один из них я без решения владельца выполнять не буду.

## 2. RD-5: `aegis256`

### 2.1 Исправление к FOUNDATION-BLOCKERS §8.2

Прежний текст §8.2 утверждал, что libaegis блокируется тем же конфликтом D-4, что
и AES-GCM-SIV, ссылаясь на `_aes_lut[1024]` в `src/common/softaes.c:51`. Это
неверно. Таблица и её чтения (`:51`, `LUT0..LUT3` `:182-185`, обращения
`:217-235`, а также `softaes_round_mem` `:841-849`) находятся внутри
`#ifdef FAVOR_PERFORMANCE` (`:50`), а по умолчанию компилируется ветка
`:264 #else` — битслизовый AES с комментарием `:268-273` («… rounds are
constant-time on every platform»). Проверка `nm` по объекту `softaes.o`: символа
таблицы в нём нет.

Настоящий блокёр libaegis — другой, и в §8.2 он не был зафиксирован:
`src/common/common.c:97-107` регистрирует `_do_aegis_init` через
`__declspec(allocate(".CRT$XCU"))` (Windows) и
`__attribute__((constructor))` (ELSE), а сама `aegis_init()` (`:75-91`) вызывает
`aegis_runtime_get_cpu_features()` и переставляет указатели реализаций. Это
обязательная инициализация во время загрузки плюс runtime-dispatch — оба запрещены
контрактом. Дополнительно `src/aegis256/aegis256_soft.c` заканчивается
не-`const` определением `struct aegis256_implementation aegis256_soft_implementation`,
то есть глобальный записываемый объект. Замыкание AEGIS-256 в libaegis —
17 файлов / 5 332 строки.

### 2.2 Кандидат: `aegis-aead/aegis-bitsliced` @ `master`

> **Поправка 2026-12-06 (после импорта, RD-5).** Пин — не ветка: импорт сделан
> на полном коммите `1ac46c4868b749d67221ef8bc76977705a333389` (в репозитории
> релизных тегов нет), коммит-архив `aegis.tar.gz` (28 206 байт, SHA-256
> `465ba480e2dc224443ec5f1277e1021abbd2d432c5ec62beaf742615e825858c`).
> Таблица ниже недооценивает замыкание: `src/aegis256.c` включает
> `include/aegis.h`, а тот включает три заголовка вариантов, поэтому
> импортировано **9 исходников (2 `.c` + 7 заголовков) / 2 052 строки**, а не
> «6 файлов / 1 679 строк» (в самой таблице пять строк, что уже было внутренним
> несоответствием). `src/include/aegis.h` и три варианта остались в дереве по
> D-8 («keep the original upstream sources»); зарегистрирован только `aegis-256`.
> Фактическое состояние позиции — `INTEGRATED (2026-12-06)`, раздел 35.5 отчёта
> `audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md`.

Лицензия — MIT (`LICENSE`, 23 строки, «Copyright (c) 2024-2026 Frank Denis»,
производное от работы Alexandre Adomnicai под той же лицензией). Рабочее замыкание
для одного AEGIS-256:

| файл | строк | примечание |
|---|---|---|
| `src/aegis256.c` | 570 | ядро |
| `src/aes-bs8.h` | 822 | битслизовый AES, включается из `aegis256.c:10` |
| `src/common.c` | 38 | `aegis_verify_16` / `aegis_verify_32` |
| `src/common.h` | 141 | `CRYPTO_ALIGN`, `NATIVE_LITTLE_ENDIAN` (`:24`) |
| `src/include/aegis256.h` | 108 | публичный API, независимый (`:4-5` — только `stddef.h`, `stdint.h`) |
| **итого** | **1 679** | в 6 файлах |

`src/include/aegis.h` импортировать не нужно: `:21-24` он подключает
`aegis128l.h`, `aegis128x2.h`, `aegis256x2.h` — 50 + 324 строки деклараций для
вариантов, которых в наборе нет; `aegis256.h` самодостаточен, обвязка может
включать его напрямую.

Форма API совпадает с контрактом: `include/crypto.h:434-449` определяет AEAD как
четыре one-shot операции (`encrypt_detached`, `decrypt_detached`,
`encrypt_combined`, `decrypt_combined`), инкрементального состояния в публичном
интерфейсе нет. `aegis256.h:48-101` даёт ровно эти четыре функции плюс
`aegis256_keybytes/npubbytes/abytes_min/abytes_max`.

Постоянство времени: AES реализован битслизингом над `uint32_t`-векторами; S-box
векторизуется при `SBOX_VECTORIZED` (`aes-bs8.h:25-31`: GCC ≥ 12 или clang +
`NATIVE_LITTLE_ENDIAN` + `__SSE2__`/NEON/AltiVec/wasm SIMD + без
`AEGIS_NO_VECTOR_SBOX`), `typedef uint32_t Vec
__attribute__((vector_size(16)))` (`:35-36`). Обращений к таблицам по секретному
индексу ни в векторной, ни в скалярной ветке (`:491 #else`) нет; `_mm_*`
интринсики не используются; `malloc`/`alloca` в `src/` отсутствуют; запросов CPU и
диспетчеризации нет. `src/common.c` использует пустой барьер
`__asm__("" : "+r"(d) :)` (`:19`) — разрешён D-8 в любой орфографии.

### 2.3 Проба (`.scratch/g4/research/probe-rd5-bs/`)

Компиляция без какого-либо изменения исходников:
`gcc -std=c17 -pedantic-errors -Wall -Wextra -O1 -Isrc/include -Isrc
src/aegis256.c src/common.c` — код 0, диагностик pedantic нет, 6 предупреждений
upstream: неиспользуемая `i` в `aegis256.c:255`, `:286`, `:314` и неиспользуемые
`aegis256_absorb` (`:241`), `pack04` (`aes-bs8.h:579`), `unpack04` (`:608`).

`nm` по объектам: `aegis256.o` — ни одного определённого символа данных
(неопределённые: `aegis_verify_16`, `aegis_verify_32`, `memcpy`, `memset`);
`common.o` — один записываемый объект `b optblocker_u16` и две функции.

KAT-проба по RFC 10032 приложения A.3.2-A.3.5 (четыре вектора AEGIS-256) —
14 проверок: сравнение шифротекста, сравнение 128-битного тега, обратное
преобразование и отказ на подделанном теге. Вывод — 14 × PASS,
`total failures: 0`, код 0.

### 2.4 Что мешает импорту «как есть»

`tests/check_globals.py` (строки 1-15 docstring) считает нарушением любой
определённый символ — внешний **или static** — в записываемой секции
(`.data`/`.bss`/`.tls`), и по классификации AGENTS.md правило «no mutable global
state» применяется и к imported upstream (ослаблены только правила аллокации).
Единственный такой объект кандидата — `static volatile uint16_t optblocker_u16`
(`src/common.c:6`), всегда нулевой барьер оптимизации, используемый в
`:22 d = ((d >> 13) ^ optblocker_u16) >> 2;`. То есть проба даёт **не нулевой, а
одиночный** блокер: гейт падает на одном symbol.

Варианты:

- **A (рекомендую).** Один патч в одну строку: объявить барьер локальным
  `const volatile uint16_t optblocker_u16 = 0;` внутри `aegis_verify_n`.
  Значение и семантика (запрет свёртки) сохраняются, глобальное состояние
  исчезает, запись в `PATCH_MANIFEST` + негативный контроль в
  `test_infra_negative.py`. GATE-требоания не ослабляются.
- **B.** Исключить `aegis256` согласно fallback RD-5.

Плюс обязательное для любого upstream без собственного механизма имён: D-7 шаг b —
`-include src/foundation/wrappers/aegis/cf_aegis_namespace.h` (тот же механизм,
что в `FOUNDATION_MANIFEST.json` у ascon, blake2, blake3, hacl, siphash, xkcp;
прецедент переименования через `-D` — `CMakeLists.txt:184` и `:454`), так как
публичные имена `aegis256_*` и `aegis_verify_*` не имеют префикса.

Риски, которые надо закрыть при интеграции: 6 предупреждений upstream останутся в
логе сборки (флаги репозитория не содержат `-Werror`); векторная S-box требует
GCC ≥ 12 (используемый GCC 16.2 подходит, на Debian нужно зафиксировать версию в
отчёте ОС); отдельного дифференциального оракула, кроме RFC-векторов, в наборе нет
— при желании его можно собрать как test-only из libsodium
`crypto_aead_aegis256` (D-3 разрешает оракулы только в тестах).

Резервный вариант — libaegis с вырезанным конструктором (`common/common.c`
обрезан на 1 297 байте из 2 485; три TU компилируются `-std=c17
-pedantic-errors` без предупреждений; определённые символы: `libaegis_`-префиксы
через `src/include/implementations.h:11-14`, `D libaegis_aegis256_soft_implementation`).
Он дороже: 17 файлов / 5 332 строки вместо 6 / 1 679, патч удаляет код upstream
(против D-8 «keep the original upstream sources»), и глобальный записываемый
объект реализационной структуры остаётся.

## 3. RD-6: `xchacha20` и `xchacha20-poly1305` (libsodium)

### 3.1 Замыкание, которое можно изолировать

Проба собирала 11 TU (`-DCONFIGURED=1 -DSODIUM_STATIC`, GCC 16.2,
`-std=c17 -Wall -Wextra -O1`), 2 480 строк C. Из них **три TU нельзя брать в
библиотеку ни при каких флагах**:

| файл | строк | причина отказа |
|---|---|---|
| `src/libsodium/sodium/core.c` | 216 | примитивы синхронизации: `CRITICAL_SECTION _sodium_lock` (`:59`), `InterlockedCompareExchange` (`:67`), `InitializeCriticalSection` (`:74`), `pthread_mutex_t _sodium_lock = PTHREAD_MUTEX_INITIALIZER` (`:113`), `pthread_mutex_lock` (`:120`). Контракт запрещает потоковые примитивы и для imported upstream. |
| `src/libsodium/sodium/utils.c` | 810 | неопределённый символ `abort` в объекте (`nm probe-rd6/utils.o`) плюс машинерия `VirtualLock`/`VirtualProtect`/`GetSystemInfo`. `abort()` запрещён контрактом. |
| `src/libsodium/randombytes/randombytes.c` | 216 | не нужен: ключ даёт вызывающий (D-13), источник случайности — наш `src/random.c`. |

Рабочее замыкание обоих ID — 8 TU / **1 238 строк** C (числа в таблице —
нетронутый upstream; в привозном виде, после `CL-SODIUM-01…08`, те же восемь
TU дают 1 216 строк, −22):

| файл | строк |
|---|---|
| `crypto_aead/xchacha20poly1305/aead_xchacha20poly1305.c` | 263 |
| `crypto_stream/chacha20/ref/chacha20_ref.c` | 312 |
| `crypto_core/hchacha20/core_hchacha20.c` | 93 |
| `crypto_onetimeauth/poly1305/onetimeauth_poly1305.c` | 90 |
| `crypto_onetimeauth/poly1305/donna/poly1305_donna.c` | 124 |
| `crypto_stream/chacha20/stream_chacha20.c` | 184 |
| `crypto_stream/xchacha20/stream_xchacha20.c` | 69 |
| `crypto_verify/verify.c` | 103 |
| **итого** | **1 238** |

Транзитивное замыкание включений (посчитано скриптом по дереву) — 34 заголовка,
2 042 строки, всего 42 файла / 3 280 строк. Это не все 75 заголовков
`src/libsodium/include/sodium/`: `sodium.h`-агрегатор и ветки чужих примитивов в
замыкание не входят. `private/common.h` — 296 строк, входит.

Компиляция 8 TU чистая: 0 предупреждений (единственные два в пробе были в
отклонённом `utils.c`), `error` нет, pedantic-диагностики нет.

### 3.2 Почему изоляция работает

- `crypto_stream/xchacha20/stream_xchacha20.c:28-42` — XChaCha20 =
  `crypto_core_hchacha20()` + `crypto_stream_chacha20()` со смещённым nonce, без
  какого-либо состояния инициализации. Строки относятся к нетронутому upstream;
  в привозном виде та же функция занимает `:29-47`, потому что `CL-SODIUM-08`
  добавила `sodium_memzero()` для подключу: в upstream поток его не стирал, а
  AEAD-ветка — стирала.
- Диспетчеризация библиотечного уровня вызывается **только** из
  `sodium_init()`: `_crypto_stream_chacha20_pick_best_implementation()` и
  `_crypto_onetimeauth_poly1305_pick_best_implementation()` упоминаются в
  `sodium/core.c:44` и `:46` и больше нигде. `core.c` не импортируется → ни
  запросов CPU, ни переключения реализаций. Указатели остаются на значениях по
  умолчанию (`stream_chacha20.c:19-20` → `crypto_stream_chacha20_ref_implementation`,
  `onetimeauth_poly1305.c` → donna), что и есть портативный скалярный путь.
- `__attribute__((constructor))` в `src/libsodium` нет; единственное совпадение по
  шаблону CRT — `sodium/utils.c:125` про `__CRT_INLINE`, который не импортируется.
- Обязательной инициализации у выбранных функций нет: `randombytes_buf` и
  `sodium_memzero`/`sodium_misuse` — внешние ссылки, которые даёт обвязка.

### 3.3 Цена: пять записываемых глобалов и три подставки

`nm` по объектам пробы (исключая сами секционные символы `.bss`/`.data`) даёт
ровно пять записываемых объектов в пяти TU:

| объект | секция | файл |
|---|---|---|
| `crypto_stream_chacha20_ref_implementation` | `D` (внешняя связь) | `crypto_stream/chacha20/ref/chacha20_ref.c` |
| `crypto_onetimeauth_poly1305_donna_implementation` | `D` (внешняя связь) | `crypto_onetimeauth/poly1305/donna/poly1305_donna.c` |
| `implementation` | `d` | `crypto_stream/chacha20/stream_chacha20.c:19-20` |
| `implementation` | `d` | `crypto_onetimeauth/poly1305/onetimeauth_poly1305.c` |
| `optblocker_u16` | `b` | `crypto_verify/verify.c` |

`tests/check_globals.py` их отвергнет (правило распространяется и на imported
upstream), значит импорт требует патч-набора: `const` к двум структурам
реализаций, прямые вызовы вместо двух указателей диспетчера, локализация барьера
`optblocker_u16` (та же однострочная правка, что в §2.4) — четыре точки в четырёх
файлах, каждая с записью в `PATCH_MANIFEST`. Это уже не «ноль патчей», и это
расходование запаса, который D-8 даёт на сохранение исходников без изменений.

По факту импорт закрыт не четырьмя точками, а восемью патчами: `CL-SODIUM-01…08`,
28 хунов в 9 файлах. Четыре предсказанных — это `01` (барьер), `02`/`03`
(`const` для двух дескрипторов) и `04`/`05` (stateless-диспетчеры, по одному
патчу на TU). Три добавились при лендинге: `06` — `sodium_misuse()` не заменён
заглушкой, а каждую проверку заменили возвратом кода ошибки (10 хунов, иначе
noreturn-вызов ломал контракт «нет abort»); `07` — удалены пять `*_keygen`
точек входа, потому что они тянут `randombytes` (D-13); `08` — стирание
подключа в потоке, которого нет в upstream, но который upstream стирал в AEAD.

Три подставки даёт CryptoLab: `sodium_memzero` (наш secure zeroize),
`sodium_misuse` (наш возврат ошибки вместо `abort`), `randombytes_buf` (наш
`src/random.c`). Механизм подстановки уже используется:
`CMakeLists.txt:187` объявляет `randombytes=crypto_sntrup_randombytes` для
sntrup1277, и `:184` — `-DCRYPTO_NAMESPACE(name)=${ns}` для PQ-ядер.

### 3.4 Варианты решения

- **A.** Исключить оба ID (`xchacha20`, `xchacha20-poly1305` → `EXCLUDED`) —
  резерв, прямо разрешённый RD-6. Цена: 0 файлов, 0 патчей; в реестре остаётся
  `chacha20` и `chacha20-poly1305` (HACL*).
- **B.** Импортировать 8 TU / 1 238 строк с четырьмя патчами и тремя подставками,
  плюс D-7 шаг b (-namespacing header), плюс 34 заголовка.
- **C.** Ослабить `check_globals.py` под libsodium — против §4
  («не ослаблять требования безопасности ради прохождения тестов»), не предлагаю.

Рекомендация: **B, но только если владелец принимает четырёхточечный патч-набор**;
иначе A. Решение владельца от 2026-12-06 — **B**, исполнено в тот же день
(замеры, патчи и проверки: `audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md`
§35.6); фактически принят набор из восьми патчей, а не четырёх (см. §3.3). Разница между ними — не техническая (оба варианта безопасны), а про
допустимый объём отступлений от upstream-источника, и её решает владелец. Отмечу
для полноты: в libsodium есть `crypto_aead/aegis256/` (упомянут в
`sodium/core.c:49`), который мог бы служить test-only оракулом для RD-5 (D-3), но
сам как источник AEGIS-256 не рассматривался, потому что та же ветка требует
изолированной инициализации.

## 4. Влияние на реестр и на уже написанные документы

Состояние, проверенное по живым файлам на момент отчёта:

- `src/crypto.c` — 58 записей реестра (`grep -c '.name = '`), 3 PQ + 55
  Foundation. Из шести ID стадии 4 в реестре нет ни одного: совпадений по
  `gcm-siv`, `aegis256`, `xchacha20` в `src/crypto.c` и
  `tests/foundation/` нет.
- `tests/test_crypto.c:33-43` — `CRYPTO_FOUNDATION_ALGS 55u`,
  `EXPECTED_REGISTRY_COUNT = 3 + 55`. bump этого числа — часть лендинга группы,
  он не выполнен.
- Исключение RD-3 (`sha512-224`, `sha512-256`) зафиксировано только
  документально: коммит `35619a4` тронул `README.md` и пять файлов `audits/`, ни
  один тестовый скрипт не изменился (эти ID никогда не были в реестре, так что
  гейтам проверять нечего — но и машинно перечисляемого списка исключений в
  репозитории нет, `tests/check_exclusions.py` отсутствует).
- На момент лендинга (2026-12-06) те же файлы выглядят иначе: `src/crypto.c` —
  61 запись (3 PQ + 58 Foundation), `tests/test_crypto.c:35` —
  `CRYPTO_FOUNDATION_ALGS 58u`. Числа абзаца выше остаются снимком стадии 4 и не
  переведены, потому что относятся к состоянию «до импорта».
- После решения владельца по RD-4/RD-5/RD-6 потребуется правка:
  `audits/FOUNDATION-BLOCKERS-2026-12-05.md` §8.1 (RD-4 — список кандидатов и
  рецепт конфигурации AWS-LC) и §8.2 (тезис о T-table в libaegis опровергнут,
  блокёр — конструктор; добавлен кандидат aegis-bitsliced),
  `audits/FOUNDATION-GROUPS-2026-12-05.md:227` («Owner fork on AES-GCM-SIV is
  also still open») и `:234-235` («libsodium patch volume unresolved», «AEGIS-256
  blocked by D-4 table-AES conflict» — обе формулировки устарели).

## 5. Что запрашивается у владельца

1. RD-4: подтверждение исключения `aes-128-gcm-siv` и `aes-256-gcm-siv` (§1.4).
   Если исключение не принимается, нужны два отдельных решения: разрешить ли
   писать AEAD-режим поверх уже импортированного BearSSL и снимать ли запрет на
   TLS/мьютексы ради AWS-LC.
2. RD-5: подтверждение импорта `aegis-aead/aegis-bitsliced` @ `master` (MIT,
   6 файлов / 1 679 строк) с однострочным патчем `optblocker_u16` или исключение.
3. RD-6: вариант A или B из §3.4.

Ни один upstream на этой стадии не импортирован; правки в `src/`, `tests/`,
`CMakeLists.txt`, `README.md` не вносились.

Итог по трём пунктам — обновление 2026-12-06, вне рамок этой стадии: пункт 1
(RD-4) закрыт исключением обеих позиций, пункт 2 (RD-5) закрыт импортом
`aegis-bitsliced` с одним патчем, пункт 3 (RD-6) закрыт вариантом B с восемью
патчами. Импорты и правки `src/`, `tests/`, `CMakeLists.txt`, `README.md`
выполнены на стадии интеграции; их замеры — не здесь, а в
`audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` §35.5 и §35.6.

