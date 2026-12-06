# CryptoLab Foundation — закрытие локальных upstream-блокеров (§8)

Дата: 2026-12-05. Источник фактов — прямая проверка локальных clone-ов
(`H:\code\Projects\_research\upstreams`, ревизии из
`THIRD_PARTY_NOTICES.md`) и гейтов CryptoLab. Формат: блокер → доказательство →
решение → статус.

Обновлено 2026-12-06: зафиксированы решения владельца RD-4 (исключение
AES-GCM-SIV), RD-5 (смена источника AEGIS-256) и RD-6 (изолированный импорт
libsodium); пункты 8.1, 8.2 и сводная таблица отражают эти решения.

## 8.1 AES-GCM-SIV (`line/aes-gcm-siv` @ `62eea479dc2c`, 1.6.0)

Файлы: `lib/src/aes_gcmsiv.c`, `lib/src/utils.c`,
`lib/src/generic/{aes_generic.c,aes_generic.h,aes_generic_tables.h,polyval_generic.c,polyval_generic.h}`,
`lib/include/{aes_gcmsiv.h,common.h,utils.h}`. Аппаратная ветка целиком за
`USE_INTRINSICS` (`include/common.h:25-48`); без него `aes_gcmsiv.c:28-35`
уходит в `generic/`, `immintrin.h` и `__attribute__((target("sse2,aes")))`
не компилируются. Already namespaced: `aes_gcmsiv_*`.

Два факта против правил:

1. **Mutable globals.** `aes_generic.c:49 static uint32_t FT0[256]` и
   `:62 aes_generic_gen_tables_is_init` — ленивая инициализация (`:148-150`).
   Закрывается штатной конфигурацией `-DUSE_ROM_TABLES`
   (`include/common.h:55-58` → `AES_GENERIC_ROM_TABLES`), таблицы становятся
   `const`. Гейт `check_globals` после импорта обязан это подтвердить.
2. **Табличный AES = не constant-time.** Точки `S-box`/T-таблиц читаются по
   секретным байтам. Это прямо противоречит D-4 («никогда не использовать
   AES с таблицами, зависящими от секрета»).

Закрыто решением владельца **RD-4 (2026-12-06): вариант C — оба ID исключены**.
`line/aes-gcm-siv` не импортируется; `aes-128-gcm-siv` и `aes-256-gcm-siv` не
регистрируются в реестре. Полное обоснование и перечень отвергнутых источников —
`audits/STAGE4-RD456-RESEARCH-2026-12-05.md` §1; здесь — суть.

Архитектурные причины (ни одна не устраняется конфигом или манифестом):

1. **D-4.** И AES, и POLYVAL во всех доступных portable-C реализациях читают
   таблицы по секретным данным: T-таблицы `lib/src/generic/aes_generic.c:90-103`
   и полунибловые таблицы `lib/src/generic/polyval_generic.c:191-200`; в
   OpenSSL — `ossl_gcm_init_4bit()`/`ossl_gcm_ghash_4bit()` поверх T-табличного
   `crypto/aes/aes_core.c`. Флаг `-DUSE_ROM_TABLES` убирает только изменяемость
   таблиц, обращения по секретному индексу остаются.
2. **Нет изолируемого constant-time источника.** Единственные битслизовые
   варианты лежат в C++ (BoringSSL `aes_nohw.cc.inc`, `e_aesgcmsiv.cc`) или в
   подложке AWS-LC/BoringSSL. Замер изоляции AWS-LC (`.scratch/g4/research/`
   `probe-rd4-awslc/objs2/`, `-DOPENSSL_NO_ASM -DMY_ASSEMBLER_IS_TOO_OLD_FOR_AVX`,
   GCC 16.2): замыкание — 20 файлов, **19 компилируются, `fipsmodule/cipher/`
   `e_aes.c` — нет** (6 ошибок: `aes_hw_encrypt_wrapper`, `vpaes_encrypt_wrapper`,
   `aes_nohw_encrypt_wrapper` не объявлены, `e_aes.c:250,255,261,278,283`);
   линковка даёт открытые зависимости `CRYPTO_get_thread_local` /
   `CRYPTO_set_thread_local` (TLS), `CRYPTO_STATIC_MUTEX_lock_write` (мьютексы),
   `CRYPTO_once` (once-control), генерируемую таблицу `kOpenSSLReasonValues*` и
   `RAND_bytes` — то есть требует собственноручной замены.err-машинерии
   шимом CryptoLab, что само по себе нарушает byte-identity импорта.
3. **HACL* и BearSSL POLYVAL не дают** — см. §3.2 отчёта; переписывание
   GCM-SIV поверх `br_aes_ct64` + `br_ghash_ctmul` было бы собственной
   реализацией криптопримитива, что прямо запрещено утверждёнными ограничениями.

**Невоспроизводимость полного KAT.** Векторы RFC 8452 A.1/A.2 и 90-векторные
наборы `crypto/cipher_extra/test/aes_{128,256}_gcm_siv_tests.txt` в изолированной
сборке **не подтверждены ни одним прогоном**: артефакт `probe-rd4-awslc/objs/`
`tout.txt` содержит `90 × PASS`, но он переиспользован от другой конфигурации, а
самостоятельный перепрогон дал `RFC8452_RESULT: FAIL failures=169` при обрезанном
выводе. Отдельно воспроизведён только один вектор RFC 8452 (§1.3 отчёта: тег
`dc05d0...` для ключа `0100…`, пустых PT/AD). Таким образом RD-4 фиксируется в том
числе как «полный KAT невоспроизведён», и это утверждение о статусе проверки, а не
о корректности реализации.

Требования CryptoLab не ослаблены: исключение оформлено как отсутствие алгоритма
(как RD-3 для усечённых SHA-512), без условных прохождений гейтов, без
`cache-timing: NOT CONSTANT TIME`-исключений и без заглушек в реестре.

Отдельно про `aes-192-gcm-siv`, который `README.md` раньше перечислял рядом с
128/256: RD-4 его не называет, и решение о его исключении не требуется — он не
реализуем выбранным источником в принципе. `line/aes-gcm-siv` отклоняет
24-байтный ключ на входе (`lib/src/aes_gcmsiv.c:163`: `if (16 != key_sz &&
32 != key_sz)`), тогда как внутренний `aes_generic_set_key()` ещё поддерживает
`case 24` (`lib/src/generic/aes_generic.c:137-138`); RFC 8452 определяет только
AES-GCM-SIV-128 и AES-GCM-SIV-256. Упоминание `aes-192-gcm-siv` из планового
списка удалено как ошибочное.

## 8.2 AEGIS-256 (`jedisct1/libaegis` @ `f26dfc4abaf3`)

Файлы: `src/aegis256/{aegis256.c,aegis256_soft.c,aegis256_soft.h,aegis256_common.h,implementations.h}`,
`src/common/{common.c,common.h,softaes.c,softaes.h}`, `src/include/{aegis.h,aegis256.h}`.
`HAS_HW_AES` определяется только из препроцессорных макросов компилятора
(`cpu.h:4-9`), без `-march` он не определён и `aegis256.c:12-13` статически
выбирает `aegis256_soft_implementation`; aesni/altivec/neon-заголовки не
упоминаются. Runtime-dispatch только в `aegis256_pick_best_implementation()`
(`aegis256.c:227`) — не вызывается, `common/cpu.c` не импортируется.
Внутренние символы уже префиксируются (`implementations.h:11-14`,
`softaes.h:9-16`), публичные `aegis256_*` — нет → минимальный `-D`-ренейминг.

Тот же конфликт с D-4, что и в 8.1: `softaes.c:51 static const uint32_t
_aes_lut[1024]` — T-таблицы, индекс по секрету.

**Статус: закрыто решением владельца RD-5 (2026-12-06) — блокёр снят сменой
источника, а не выбором вариантов A/B/C.** `jedisct1/libaegis` не импортируется:
табличный `softaes.c` остаётся единственной portable-веткой этой библиотеки,
поэтому D-4 для неё непреодолим. Утверждён импорт `aegis-aead/aegis-bitsliced`
@ `1ac46c4868b749d67221ef8bc76977705a333389` (MIT, 6 файлов / 1 679 строк), где
AES-ядро битслизовое и обращение к таблице S-box отсутствует: `aes-bs8.c`
строит подстановку через `aes_bs8_sub_bytes()` над векторами `uint32_t[4]`, а
`AEGIS_NO_VECTOR_SBOX` (`aes-bs8.h:25-31`) дополнительно убирает векторную
таблицу. Доказательства и условия импорта (полный SHA, локализация
`optblocker_u16`, гейт-проверки, oracle) — §2 и §3.4 отчёта
`audits/STAGE4-RD456-RESEARCH-2026-12-05.md`. Проверка D-4 для нового
источника обязательна и выполняется гейтами, а не по этому тексту.

## 8.3 SHA-512/224 и SHA-512/256 (отсутствуют в HACL*)

Доказательства отсутствия:
- HACL* `f557259007db`: в `dist/portable-gcc-compatible/Hacl_Hash_SHA2.h`
  объявлены только `_256` (:91-141), `_224` (:153-190), `_512` (:214-264),
  `_384` (:276-313); enum в `Hacl_Streaming_Types.h:40-53` — 14 тегов, усечённых
  нет; grep `512_224|512_256|SHA512_2(24|56)` по дереву — 0 совпадений.
- BearSSL 0.6: `src/hash/sha2big.c` даёт только `br_sha384_*` (:196-227) и
  `br_sha512_*` (:235-244); grep `sha512_224|sha512_256` — 0 совпадений.

Реализация «сверху» на HACL* SHA-512 (подмена IV) требует либо внутреннего API
HACL*, либо патча, и даёт непроверяемую конфигурацию; усечение выхода SHA-512
как «эквивалент» — это другой алгоритм с другими IV, поэтому «обрезать из
SHA-512» запрещено как некорректная реализация.

**Статус: закрыто RD-3 (2026-12-05) — алгоритмы исключены, а не заблокированы.**
Позиция была вынесена владельцу как открытая; решение — вывести SHA-512/224 и
SHA-512/256 из планируемого состава CryptoLab и не искать под них источник. ID в
реестр не добавлены ни на одном этапе, поэтому исключение не меняет ни ABI, ни
тексты проверок: в матрице статуса они переведены из BLOCKED в EXCLUDED.
Кандидат, который рассматривался до решения (portable-C `sha512.c` из
LibreSSL/OpenBSD — публичные IV для обоих усечений, без SIMD по умолчанию), не
проверялся, не загружался и не патчится: после RD-3 это лишняя работа. Остальные
SHA-2 и SHA-3 тем же решением не тронуты.

## 8.4 Argon2 (`P-H-C/phc-winner-argon2` @ `f57e61e19229`)

Подтверждено: это официальный P-H-C reference (remote/HEAD проверены, дерево
чистое). Портативный набор (12 файлов, closure посчитан `gcc -MM` по TU):
`include/argon2.h`,
`src/{argon2.c,core.c,core.h,encoding.c,encoding.h,ref.c,thread.h}`,
`src/blake2/{blake2b.c,blake2.h,blake2-impl.h,blamka-round-ref.h}`.
`thread.h` входит в набор обязательно: `core.c:36` включает его без
условий. `src/opt.c`, `src/thread.c` и
`src/blake2/blamka-round-opt.h` исключены (у `fill_segment` две
реализации, берётся ref). Ожидаемых имён `src/blake2blamka-round-ref.c`/`src/blake2.c`
в дереве нет.

Определения: **только `-DARGON2_NO_THREADS`** (доказательство: `core.c:277`
окружает всю `fill_memory_blocks_mt`, `core.c:380-385` делает
`fill_memory_blocks` = `fill_memory_blocks_st`; `thread.c:18` даёт пустой TU).
Макросов `ARGON2_REF`/`ARGON2_AVX2`/`ARGON2_THREADS` в дереве нет — ref/opt это
выбор файла, не define. `GENKAT`/`TEST_LARGE_RAM`/`A2_VISCTL` не определять.

Блокеры сборки закрыты проверкой кода: нет `malloc.h`, `_aligned_malloc`,
`posix_memalign`, `__forceinline`, `restrict`, VLA, `exit()`/`abort()` в
библиотечных TU (`exit`/`fprintf(stderr)` только в исключаемом `run.c:67-68`);
Makefile строит с `-std=c89 -Werror=declaration-after-statement` (`Makefile:40,48`),
значит код C17-чист; исключения — `#pragma pack` в `blake2.h:35/49` и
`<windows.h>`/`SecureZeroMemory` в `core.c:19-22,135` (обе ветки под `_WIN32`).
Ветка `memset_s` (`core.c:137`) доказуемо мертва: `__STDC_LIB_EXT1__`
проверяется в `core.c:23-25` до включения `<string.h>` (строка 33) и нигде не
определена — это не артефакт оптимизации.

OOM-канал (D-0): три аллокации — `core.c:105` (`malloc`, с guard переполнения
`core.c:97` и NULL-проверкой `108-110`), `argon2.c:127` и `argon2.c:279-284`;
все возвращают `ARGON2_MEMORY_ALLOCATION_ERROR` (−22), без abort и печати.
`calloc` (`core.c:299,305`) в этой сборке не линкуется. Два зафиксированных
зазора: при неудаче `fill_memory_blocks` после успешного `initialize`
`argon2.c:89-93` выходит без `finalize()` (в этом билде путь недосягаем —
`fill_memory_blocks_st` возвращает только `ARGON2_OK`, `core.c:274`), и
`desired_result` освобождается без wipe (`argon2.c:308-310`).

Обязанности wrapper'а (не патчи): (1) отвергать `$v=` вне {16, 19} —
`encoding.c:331` версию не валидирует, а `ref.c:181` трактует «любую ≠ 0x10»
как 0x13; (2) собственный потолок `m_cost`, потому что `ARGON2_MAX_MEMORY` =
2^32 блоков ⇒ легитимный `malloc(4.4 TB)` (`core.c:105`); (3) помнить, что
`argon2.c:57-63` округляет `m_cost` вверх и кратно `4*lanes`, поэтому `m=` в
строке не round-trippable; (4) `ARGON2_DEFAULT_FLAGS = 0` (`argon2.h:91`) —
пароль/секрет по умолчанию не затираются.

Verify: `argon2.c:239-247 argon2_compare()` — ветвление отсутствует, `memcmp`
в наборе не встречается ✓ (D-12 выполнен). Namespacing: ~30 непрефиксованных
внутренних символов (`core.h:57-226`, `encoding.h:34-55`, `blake2.h:70-82`) →
`-D`-ренейминг, байты не трогаем (D-7 приоритет 2).
Mutable global: `int FLAG_clear_internal_memory = 1;` (`core.c:148`) — нигде не
записывается (только чтение в `core.c:150`); если `check_globals` его
забракует, применяется однострочный патч P-A1 (`const` + `argon2.h:97`).

**Статус: READY-WITH-PATCH** (патч только вероятный P-A1; остальное — defines и
обязанности wrapper'а). KAT: 8 векторов argon2id в `src/test.c:232-264` и
полнотрассовые `kats/argon2id` (12 304 строки, shasum `ba05643e504fc5778dda99e2d9f42ebe…`).

### 8.4.1 Уточнения по замерам 2026-12-05 (после отчёта blocker-argon2)

* Единственный изменяемый глобал всего импорта — `FLAG_clear_internal_memory`
  (`argon2.h:97` extern, `core.c:148` определение, `core.c:150` чтение;
  не записывается нигде). Имени `argon2_clear_memory_flag` в этом дереве нет.
  Патч (2 ханка, +8/−6) заменяет переменную на compile-time константу `1`;
  после него в объектах нет ни одного `B`/`D`-символа, KAT не меняется.
  Файл патча: `_research/scratch/blocker-argon2/argon2-global.patch`.
* Диагностика: gcc 16.2 даёт ровно 4 предупреждения `-Wtype-limits` в `core.c`
  (мёртвые сравнения в `validate_inputs`, строки ~413/442/456/469); clang 23 —
  ноль. Требуемое исключение — per-target `-Wno-type-limits` на этот файл,
  если включён `-Werror`; глобально флаги не ослабляются (D-2).
* На MinGW выполняется ветка `SecureZeroMemory` (`core.c:135`, нескобкированный
  `||`), из-за чего в объектах остаются `<windows.h>` и импорт
  `RtlSecureZeroMemory`. Замеренный двухстрочный вариант правки убирает и то,
  и другое при всех `-O` без новых предупреждений — кандидат на патч P-A2.
* `ARGON2_MAX_MEMORY` на x86-64 равен `UINT32_MAX`, поэтому верхняя проверка
  `m_cost` в ядре недостижима: врагу достаточно PHC-строки, чтобы ядро
  попыталось выделить ~4.4 ТБ, а `t=4294967295` не вернул управление за 15 с.
  `version` в строке не проверяется вовсе, и два `strlen(encoded)`-выделения
  происходят до разбора. Всё это обязан закрыть wrapper (D-12), а не upstream.
* OOM: `argon2_hash` = 2 аллокации (`[32, 65536]`), `argon2_verify` = 4
  (`[strlen, strlen, 32, m*1024]`); течь утечек не обнаружена accounting-детектором
  в 30 сценариях, но LeakSanitizer на этом тулчейне не работает, поэтому
  утверждение опирается на учёт указателей, а не на ASan.
* KAT: 51 PASS / 0 FAIL, включая точные теги RFC 9106 §5.1–5.3 и 8 PHC-строк
  upstream (encode round-trip, verify OK, tampered → −35, wrong password → −35).

## 8.5 KMAC как KDF

В утверждённом списке §5.7 KDF-позиции — `hkdf-sha256/384/512`,
`blake3-derive-key`, `argon2id`; `kmac128/256` находятся в §5.3 как MAC.
Реестровый ID «kmac-kdf» не вводится, KMAC-как-KDF не реализуется.
**Статус: закрыто решением не вводить.**

## Дополнительные блокеры, найденные при проверке (вне §8)

1. **HACL* и `exit()`.** `krml/internal/target.h` определяет
   `KRML_HOST_EXIT` = `exit` (:9-10) и вызывает его из `KRML_CHECK_SIZE`
   (:53-61, код 253) и из `KRML_HOST_ERROR`-пути (:41). Прямое нарушение
   «no abort()/exit()». Решение: `-DKRML_HOST_EXIT=crypto_krml_exit_guard`, где
   `crypto_krml_exit_guard` — `_Noreturn` собственная функция в
   `src/foundation/wrappers/` (fail-stop без возврата в повреждённое состояние),
   плюс обязательная превалидация размеров в wrapper'ах, чтобы путь был
   недосягаем. Контроль: `check_noalloc.py` уже запрещает символ `exit`, то
   есть гейт сам подтверждает нейтрализацию.
2. **HACL*: выделение памяти в streaming-API.** `KRML_HOST_MALLOC` (:13-14)
   используется без проверки NULL (`Hacl_Hash_SHA2.c:476,482,1104,1109`,
   `Hacl_Hash_SHA3.h:91-108`), т. е. канал OOM = разыменование NULL.
   Решение: streaming-контексты Foundation строятся на XKCP (у.instance'ов нет
   указателей, размеры 212–456 B, см. ниже), а из HACL* берутся только one-shot
   точки входа. D-0 при этом не нарушается: аллокации разрешены, но канал OOM
   обязан быть документирован — здесь он документирован как «отсутствует,
   потому что аллокаций нет».
3. **XKCP `config.h`.** Четыре заголовка включают `"config.h"` безусловно
   (`SP800-185.h:20`, `KangarooTwelve.h:20`, `TurboSHAKE.h:22`,
   `KeccakP-1600-plain64.h:27`), а самого файла в дереве нет (генерируется
   `support/XKCBuild`). Решение: `config.h` пишется нами в
   `src/foundation/wrappers/xkcp/` и добавляется в include-path **до** дерева
   upstream. Он остаёт собственным кодом по пути, значит попадает в строгий
   класс гейтов (D-0), а upstream-байты не меняются. Содержимое —
   `#define XKCP_has_KeccakP1600` (все объявленные выше заголовки обёрнуты в
   `#ifdef XKCP_has_KeccakP1600`).
4. **BLAKE3 dispatch.** `blake3_dispatch.c:114-166` делает CPUID (`:52/62/78`)
   и держит мутабельный global `g_cpu_features` (`:108`); `-DBLAKE3_NO_SSE2/…`
   код CPUID не убирают. Решение: `blake3_dispatch.c` не импортируется;
   `blake3_compress_in_place`/`blake3_compress_xof` определяются нашим shim'ом в
   `src/foundation/wrappers/blake3/`, вызывающим `*_portable`
   (`c/blake3_portable.c`). Импортируются `c/{blake3.c,blake3.h,blake3_impl.h,blake3_portable.c}`.
   Учесть: `blake3.c:412` использует `strlen`, контекст ~1.9 KB
   (`BLAKE3_MAX_DEPTH 54`), `assert()` по всему файлу.
5. **BLAKE2.** Портативный набор — `ref/{blake2.h,blake2-impl.h,blake2b-ref.c,blake2s-ref.c}`;
   `grep -rn ARCH_X86_64` по всему дереву — 0, SIMD живут в отдельных
   каталогах (`sse/`, `neon/`, `power8/`) и не импортируются; `secure_zero_memory`
   уже через volatile-указатель (`blake2-impl.h:154-158`).
   **Статус: READY.**
6. **libsodium.** Портативные ядра есть (`crypto_stream/chacha20/ref/chacha20_ref.c`,
   `crypto_onetimeauth/poly1305/donna/poly1305_donna*.c/h`,
   `crypto_core/hchacha20/core_hchacha20.c`,
   `crypto_stream/xchacha20/stream_xchacha20.c`,
   `crypto_aead/{chacha20poly1305,xchacha20poly1305}/aead_*.c`,
   `crypto_shorthash/siphash24/ref/shorthash_siphash24_ref.c`), но: указатели
   реализации — мутабельные file-scope globals
   (`stream_chacha20.c:151-152`, `onetimeauth_poly1305.c:14-15`), их
   переназначает `_crypto_*_pick_best_implementation()`
   (`stream_chacha20.c:166-184`), а `sodium_misuse()` (`core.c:189`) вызывает
   abort из проверок длины (`stream_chacha20.c:57` и др.). Требуется патч
   (прямые вызовы portable-реализации + замена `sodium_misuse` на возврат
   ошибки) — это не «минимальный» патч, а серия правок. Ключевой вопрос: HACL* уже
   даёт ChaCha20/Poly1305/ChaCha20-Poly1305 (12-байтный нонс, `Hacl_Chacha20.c:159`),
   а XChaCha20 = HChaCha20 + 12-байтный нонс. Поэтому libsodium нужен только
   для `xchacha20`/`xchacha20-poly1305` и 8-байтного нонса.
   **Статус: отложен до решения по группе (патч-объём vs исключение ID).**
7. **crc32c (Castagnoli).** В libcrc `7719e2112a9a` отсутствует: grep
   `castagnoli|crc32c|0x82f63b78|1EDC6F41` по дереву — 0. crc32 (IEEE) есть
   (`src/crc32.c:49-66`, таблица `extern const` ⇒ mutable global нет), но таблица
   `tab/gentab32.inc` генерируется при сборке, а не лежит в дереве ⇒ импорт
   требует зафиксировать сгенерированный файл отдельно.
   **Статус crc32c: закрыт RD-7 (2026-12-05)** — собственная детерминированная
   таблица `src/foundation/wrappers/crc/cf_crc32c_table.h`; параметры
   (`0x1EDC6F41` / reflected `0x82F63B78`, init = xorout = all-ones,
   refin = refout = 1, check `0xE3069283`) зафиксированы в шапке и в
   `crypto_crc_params`, дайджест слов — `80e69247cbc7e738…ffb212f`. Реализация
   проверяется независимой bit-by-bit формой и опубликованными KAT'ами
   (`tests/foundation/test_crc.c`), воспроизводимость таблицы — гейтом
   `check_crc_tables`.
8. **crc64-xz.** **Закрыто RD-8 (2026-12-05), без единого патча к upstream.**
   Набросок этого раздела предполагал взять `crc64_small.c` и вычистить в нём
   `__attribute__((__constructor__))` (`:18-20`), `mythread_once()` (`:43-45`) и
   мутабельный `static uint64_t crc64_table[256]` (`:15`). Фактически так не
   сделано: библиотека не содержит кода XZ вообще, поэтому править upstream
   нечего. Реализация — собственный `src/foundation/wrappers/crc/cf_crc.c` со
   `static const uint64_t cf_crc64_xz_tab[4][256]`
   (`cf_crc64_xz_table.h`, дайджест слов
   `099e9f85a09f5a71641905e3214ac565b63647049baa2dc362102fb16fb0bf77`), а
   байт-идентичные `crc64_small.c` и `crc64_table_le.h` из
   xz@`4ff438ec456af147cd881dc2e168c7d555ef5b51` (это **5.8.2beta**, а не 5.8.5,
   как было написано ниже; `crc64_slow.c` в дереве нет и сейчас) служат только
   тестовым дифференциалом в `tests/oracle/xz-crc64/`. Конструктор и
   `mythread_once` в оракуле не трогались: shim-`check.h` оставляет
   `HAVE_FUNC_ATTRIBUTE_CONSTRUCTOR` неопределённым и заменяет
   `mythread_once(f)` на безусловный `(f())`, чего достаточно для однопоточного
   теста без изменения upstream-файла. Полином в дескрипторе —
   `0x42F0E1EBA9EA3693` (нормальная форма), отражённая форма
   `0xC96C5795D7870F42` (`crc64_small.c:24` шагает именно ею); значение
   `0x42F0B113DF78E16E`, которое встречалось в рабочих заметках как нормальная
   форма XZ, — ошибка транскрипции, `rev64` от неё не даёт константы XZ
   (раздел 35.4 отчёта). **Статус: INTEGRATED (2026-12-05).**
9. **xxHash / rapidhash.** xxHash: только `xxhash.{c,h}`, исключаем
   `xxh_x86dispatch.c`; SIMD выбирается препроцессором (`xxhash.h:2688-2725`),
   для `-pedantic` нужен `-DXXH_FORCE_MEMORY_ACCESS=0` (`:1563-1565`, memcpy-форма
   `:1744,:2217`), `XXH_X86DISPATCH` не определять никогда; namespacing штатный
   `XXH_NAMESPACE` (`xxhash.h:71`). rapidhash: один заголовок, intrinsics только
   под `_MSC_VER` (`:35-38`), 64×64→128 имеет чистый C-fallback (`:184-185`),
   непрефиксованные символы `rapidhash*` + file-static `rapid_secret[8]`
   (`:128`, const). **Статус: READY** (пиновать tag v0.8.4 `c87183a77d67`,
   локальный clone — dev-HEAD).
10. **Ascon.** `crypto_aead/asconaead128/ref/*` — portable, без intrinsics;
    версия подтверждена: `ref/api.h:1 #define CRYPTO_VERSION "1.3.0"`, то есть
    дерево Ascon v1.3 (NIST SP 800-232), а не v1.2; KAT —
    `crypto_aead/asconaead128/LWC_AEAD_KAT_128_128.txt` (7623 строки).
    Символы eBACS-generic ⇒ патч/`-D`-ренейминг. **Статус: READY-WITH-PATCH**,
    вопрос «v1.3 vs v1.2 в реестре» закрыт в пользу v1.3 (актуальный стандарт).
11. **HMAC-HACL*: зависимости.** `Hacl_HMAC.c` тянет Blake2
    (`:1256,1275` — вызовы `Hacl_Hash_Blake2{b,s}_*`), а Blake2 тянет
    `Lib_Memzero0.c`, который на Windows включает `<windows.h>` (:6-8).
    `Hacl_Streaming_HMAC.c` содержит `#include "libintvector-shim.h"` (:39) и
    SIMD-init (`:673,:690`) ⇒ не импортируется, HMAC = one-shot.
    Решение: `Lib_Memzero0.c` не импортируется; символ `Lib_Memzero0_memzero`
    предоставляется собственным файлом в `src/foundation/wrappers/hacl/`,
    вызывающим `cf_scrub`. Blake2-файлы HACL* импортируются (байт-в-байт), но
    reg-ID `blake2b`/`blake2s` остаются на upstream BLAKE2 (`ref/`), чтобы не
    плодить два источника одной примитивы в реестре.
12. **Sha3-family HKDF.** В HACL* HKDF покрыт только SHA-2
    (`Hacl_HKDF.h:51-166`); HKDF-over-SHA3 отсутствует. Утверждённый список
    §5.7 SHA3-HKDF не содержит ⇒ противоречия нет.

## Сводка статусов

| группа | блокеры | статус для импорта |
|---|---|---|
| HACL* (hash/XOF one-shot, HMAC, HKDF, ChaCha20/Poly1305/AEAD) | exit-нейтрализация, отказ от alloc-streaming, shim Memzero0 | READY (defines + own shim, без патчей) |
| XKCP (cSHAKE/KMAC/TurboSHAKE/KT128/KT256, streaming) | собственный `config.h` | READY (без патчей) |
| BLAKE2 | — | READY |
| rapidhash (RD-9: rapidhash) | — | **импортировано 2026-12-05**, см. заметку под таблицей |
| xxHash (RD-2: xxh32, xxh64, xxh3-64, xxh3-128) | — | **импортировано 2026-12-05**, см. заметку под таблицей |
| BLAKE3 | shim вместо `blake3_dispatch.c` | READY (own shim) |
| BearSSL (AES, AES-GCM, AES-CTR) | ECB только через внутренний API | READY |
| Argon2 | defines + обязанности wrapper'а, вероятный P-A1 | READY-WITH-PATCH |
| xz crc64 | const-таблица вместо constructor | **закрыто 2026-12-05 (RD-8)**: библиотека — собственный код, XZ оставлен байт-идентичным только как тестовый оракул; патчей нет |
| libcrc crc32 | фиксация сгенерированной таблицы | **импортировано 2026-12-05 (RD-7)**: только как Development-time генератор, объектов в библиотеке нет |
| Ascon | `-D`-ренейминг, v1.3 | READY-WITH-PATCH |
| SipHash | выбрать veorq vs libsodium | открыт (мелочь) |
| AES-GCM-SIV | табличный AES vs D-4 | **закрыто RD-4 (2026-12-06): `aes-128-gcm-siv` и `aes-256-gcm-siv` исключены**, источник не импортируется, полный KAT зафиксирован как невоспроизведённый |
| AEGIS-256 | табличный AES в `libaegis` vs D-4 | **закрыто RD-5 (2026-12-06): источник заменён на `aegis-aead/aegis-bitsliced`** (битслизовый AES), утверждён с патчем локализации `optblocker_u16` |
| libsodium | объём патча dispatch/misuse | **закрыто RD-6 (2026-12-06): утверждён вариант B — изолированный импорт** (8 TU) для `xchacha20`/`xchacha20-poly1305` |
| SHA-512/224, SHA-512/256 | источника нет | **закрыто RD-3 (2026-12-05): исключены из состава** |

## Заметка: rapidhash импортирован (2026-12-05, RD-9)

Импорт: `src/foundation/upstream/rapidhash/{rapidhash.h,LICENSE}` — байт-в-байт
из `rapidhash-v3.tar.gz` (bundle SHA-256
`b5cfa9d75466acae11704504852b752da2789732cdcfb0666999b2d1a53e97ff`, корень
архива `rapidhash-bc4b4baa48a15ff52ff4725e1ccdcda62815221c`, тег rapidhash_v3).
Пункт 9 выше предполагал непрефиксованные внешние символы `rapidhash*` —
замер этого коммита показывает обратное: `RAPIDHASH_INLINE` это
`static RAPIDHASH_ALWAYS_INLINE`, `RAPIDHASH_CONSTEXPR` это `static const`,
поэтому компонент не добавляет в архив ни одного глобала (nm по объекту
перечисляет только `cf_rapidhash_hash` и `cf_rapidhash_hash_seeded`). D-7
нейминг не требуется. Intrinsics отсутствуют целиком, а не только под
`_MSC_VER`: в файле нет ни одного `__asm`, `_mm*`, `__AVX*`, target-атрибута или
запроса CPU; под `_MSC_VER` лежит только `#include <intrin.h>` для `_umul128`.
Файл компилируется внутри wrapper-TU без единого предупреждения при
`-std=c17 -O2 -Wall -Wextra -pedantic-errors` на GCC 16.2 и clang 23.1.5,
поэтому компонент header-only и отдельного upstream-объекта нет.
`-DRAPIDHASH_FAST` / `-DRAPIDHASH_COMPACT` в сборке не передаются: заголовок сам
определяет их через `#ifndef` (`:82-97`), а явное определение на командной строке
даёт redefinition-диагностику. Быстродействие на больших входах отличается от
`RAPIDHASH_UNROLLED` только формой кода (замер: идентичные дайджесты), а
`RAPIDHASH_PROTECTED` меняет результат — векторы его ловят.

## Заметка: xxHash импортирован (2026-12-05, RD-2)

Импорт: `src/foundation/upstream/xxhash/{xxhash.h,xxhash.c,LICENSE}` — три файла
байт-в-байт из `xxhash.tar.gz` (bundle SHA-256
`ed9fa05b338a5b308eca0c25e93fe4ba8e3adfaa6f94bedf1f39b0a0d1010751`, корень
архива `xxHash-c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0`); `xxh3.h` в 0.8.4 —
заглушка («интегрирован в xxhash.h»), поэтому не импортирован. Манифест схемы
RD-14 содержит ссылки на строки, проверенные по факту этого коммита; строки 2688-2725 /
1563-1565 / 1744 / 2217 / :71 из пункта 9 выше этому коммиту не соответствуют
(верно: выбор вектора `xxhash.h:4004-4045`, форма доступа к памяти
`:2295-2300` и цепочка memcpy с `:2634`, барьер `XXH_COMPILER_GUARD` `:2545`,
`XXH_NAMESPACE` `:462-515`, версия `:549-551`).

Активная конфигурация сборки: `-DXXH_NAMESPACE=CFLAB_ -DXXH_VECTOR=XXH_SCALAR
-DXXH_FORCE_MEMORY_ACCESS=0 -DXXH_NO_STDLIB=1`. `XXH_NO_STDLIB` убирает из
объектов и саму ссылку на malloc/free, то есть гарантирует D-0 сильнее, чем
требуется.

Результаты гейтов (2026-12-05, локально):

| гейт | результат |
|---|---|
| `check_portability` | 0 активных находок в `xxhash.{c,h}`; в дереве 31 разрешённый барьер, 1140 находок — все в `src/kernels/sntrup1277/.../cryptoint/` (открытое решение владельца, xxHash их не меняет) |
| `check_static_link` | 49 глобалов `CFLAB_` записаны в baseline как D-7 механизм (a); 0 проблем, 95 объектов |
| `verify_foundation` | 0 проблем, 9 компонентов; `--provenance` — 3/3 файла совпадают с bundle |
| `test_foundation_xxhash` | 586 проверок, GCC + Clang Release + Clang UBSan + Clang ASan |
| реестр | +4 идентификатора fast-hash, всего 51 Foundation ID |

Изменение гейта, нужный сопутствующий шаг: `verify_foundation.py` больше не
считает текстовый скан вердиктом D-8 — попадания переведены в
`FOUNDATION_NOTE`, жёсткими остаются сборка файлов ассемблера и незаявленные
файлы; вердикт выносит `check_portability.py` на представлении активной
конфигурации (препроцессинг), как и требует исправленная D-8. Контроли в обе стороны добавлены в `--selftest`
(`intrinsic header noted, not fatal`, `hardware-feature macro noted, not
fatal`, `clean tree produces no d-8 notes`), а живые/мёртвые ветки по-прежнему
доказывает `check_portability.py --selftest`.

Дефект гейта, найденный при прогоне Clang-дерева: `${CMAKE_OBJDUMP}` в
clang-конфигурации — это `llvm-objdump`, который пишет мнемоники GPR-форм с
суффиксом размера (`crc32l`, не `crc32`), поэтому объектный слой молчал на
инструкциях вне базовой архитектуры. Исправлено в `check_portability.py`
(опциональный суффикс `[lwqbd]` + контроли на оба написания). На текущем наборе
объектов вердикт не изменился (1140 → 1140), слепое пятно закрыто на будущее.

Открытый вопрос владельцу (лицензия, не технический): KAT-числа взяты из
`tests/sanity_test_vectors.h` — файл без собственного лицензионного нотиса,
покрытый корневым `LICENSE` (BSD-2-Clause, SHA-256
`6ffedbc0f7878612d2b23589f1ff2ab15633e1df7963a5d9fc750ec5500c7e7a`). Тот же
набор строк существует в `cli/xsum_sanity_check.c`, который в этом коммите
GPLv2 (`cli/COPYING`), и именно оттуда взято *селекция* строк; сам GPLv2-файл не импортирован,
скопированы только числа. Требуется подтверждение владельца
(или переход на векторы, сгенерированные самой BSD-библиотекой, плюс независимый
якорь пустого сообщения).
