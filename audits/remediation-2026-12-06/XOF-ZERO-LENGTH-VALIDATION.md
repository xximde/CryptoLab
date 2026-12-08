# XOF-ZERO-LENGTH-VALIDATION.md

Этап 2, OQ-3 (РЕШЕНИЕ ВЛАДЕЛЬЦА: УТВЕРЖДЕНО). Дата: 2026-12-06.

Запрос нулевого количества выходных байтов у XOF — корректная операция:
`CRYPTO_OK`, ничего не записано, поток и криптографическое состояние не
изменяются. Нулевая запрошенная длина не эквивалентна недостаточной capacity
для ненулевого запроса и не отменяет проверку остальных параметров.

## 1. Инвентаризация XOF и XOF-подобных операций

Класс `CRYPTO_ALG_XOF` в реестре — 9 записей, три реализации. One-shot и
streaming пути перечислены полностью; других XOF в реестре нет.

| ID | Реализация | one-shot путь | streaming squeeze | Поведение до (out_len = 0) | Поведение после |
|---|---|---|---|---|---|
| shake128 | cf_hacl_keccak.c | `cf_shake_xof` → Hacl_Hash_SHA3_shake128 | `cf_shake_ctx_squeeze` | OK (ядро пишет 0 байт; squeeze(0) уже возвращал OK без продвижения) | без изменений |
| shake256 | cf_hacl_keccak.c | `cf_shake_xof` → Hacl_Hash_SHA3_shake256 | `cf_shake_ctx_squeeze` | OK (то же) | без изменений |
| cshake128 | cf_xkcp.c | `cf_xkcp_cshake_oneshot` | `cf_xkcp_cshake_ctx_squeeze` | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK`, фаза контекста не меняется |
| cshake256 | cf_xkcp.c | тот же | тот же | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK` |
| turboshake128 | cf_xkcp.c | `cf_xkcp_ts_oneshot` | `cf_xkcp_ts_squeeze` | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK` |
| turboshake256 | cf_xkcp.c | тот же | тот же | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK` |
| kt128 | cf_xkcp.c | `cf_xkcp_kt_oneshot` | `cf_xkcp_kt_ctx_squeeze` | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK` |
| kt256 | cf_xkcp.c | тот же | тот же | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK` |
| blake3 (XOF) | cf_blake3.c | `cf_blake3_xof` | `cf_blake3_squeeze` (seek-based) | `CRYPTO_ERR_OUTPUT_TOO_SMALL` | `CRYPTO_OK`, seek не сдвигается |

NF-04 (расхождение HACL OK против XKCP/BLAKE3 OUTPUT_TOO_SMALL, было
закреплено в `test_hacl_keccak.c` и `test_xkcp.c`) устранено унификацией к
OK; закреплённые ожидания обновлены.

## 2. Различение категорий (по постановке)

- **Запрошенная длина** — аргумент `out_len`; нулевая допустима.
- **Capacity буфера** — для ненулевого запроса проверки не изменились
  (`CF_XKCP_MAX_BYTES`, `CF_BLAKE3_XOF_MAX_OUTPUT`, u32-границы HACL).
- **Фиксированный размер digest** — к XOF не применяется; фиксированные
  хэши (sha3-224/256/384/512, blake2, blake3 keyed, kmac) не затронуты.
- **Переход finalize** — семантика finalize не менялась: squeeze(0) не
  выполняет переход абсорбирования в выдачу (возврат до
  `finalize`/фазового коммита), повторный absorb после squeeze(0)
  продолжает работать.
- **Streaming squeeze** — squeeze(0): не пишет, не двигает позицию потока
  (у HACL — `sqoff`, у blake3 — `seek`, у XKCP — внутренний счётчик), не
  меняет состояние.

## 3. Изменённые файлы

- `src/foundation/wrappers/xkcp/cf_xkcp.c` — 6 мест: три streaming squeeze
  (возврат OK после проверок NULL/magic, до фазового перехода) и три
  one-shot (возврат OK перенесён В КОНЕЦ валидации — после проверок входов,
  границ, битовых преобразований и перекрытий, до вызова ядра).
- `src/foundation/wrappers/blake3/cf_blake3.c` — 2 места: `cf_blake3_xof`
  (OK после проверки входов, до bounds/overlap — для out_len = 0 они
  неприменимы) и `cf_blake3_squeeze` (OK после NULL/magic, до bounds и
  сдвига seek).
- `include/crypto.h` — документировано в блоке `crypto_xof_ops`: нулевой
  запрос валиден, `CRYPTO_OK`, ничего не пишет, состояние не меняется,
  остальные проверки не пропускаются.
- `src/foundation/wrappers/hacl/cf_hacl_keccak.c` — без изменений
  (соответствовал решению).
- Upstream (XKCP, HACL, BLAKE3) не изменялся.

## 4. output == NULL при нулевой длине

Действующий контракт не допускал NULL выходного буфера (все реализации
отклоняли NULL до какой-либо проверки длины). Решение: поведение
сохраняется — `CRYPTO_ERR_INVALID_ARG` даже при out_len = 0. Расширения
контракта не требуется; правило зафиксировано в `include/crypto.h`.
Отклонение NULL происходит до любых других проверок — «нулевой запрос не
отменяет проверку остальных параметров» включает и этот случай (см. тесты
`zc c128 NULL out 0`, `b3 squeeze NULL out stays invalid at zero length`,
`kt128 out NULL`).

## 5. Не распространяется на

- KDF: `cf_blake3_derive_key` (out_len 0 → OUTPUT_TOO_SMALL, без изменений),
  argon2, hkdf, pbkdf2;
- MAC: KMAC (tag_len 0 → OUTPUT_TOO_SMALL), blake2 keyed, poly1305,
  siphash, blake3 keyed;
- фиксированные hash: sha3-*, blake2, blake3 32-байтный режим, xxhash,
  crc, rapidhash.

## 6. Тесты (обязательный список из постановки)

| Проверка | shake128/256 (test_hacl_keccak) | cshake/ts/kt (test_xkcp) | blake3 (test_blake) |
|---|---|---|---|
| zero-length one-shot | `zero out len` + canary | `zc cshake128/256`, `zc ts128/256`, `zc kt128/256`, `zc cshake128 params`, `zc kt128 params`, `zc ts128 d` + canary | `xof out_len 0`, `xof out_len 0 with NULL in` |
| zero-length streaming | `zero sq` | `zc c256 sq 0`, `zc c128 sq0/sq0b`, fam-цикл sq(0) | `b3 squeeze zero...` цепочки |
| squeeze(0) → squeeze(N) == прямое squeeze(N) | `zero squeeze no advance` (CHECKMEM против эталона) | fam-цикл: две свежие конф. с одинаковой интерливингом, memcmp 40 байт | две свежие конф., memcmp 32 байта |
| многократные нулевые запросы | `zero sq again`, `zero sq late` | `zc c256 sq 0 again`, fam-цикл (по нулю на каждой стороне) | два sq(0) подряд в обеих цепочках |
| состояние после finalize | существующие фазовые правила | `zc c128 fin`, sq(0) после finalize, eq против свежей конф. | существующие `absorb after finalize -> CONTEXT` |
| reset | существующие reset-тесты | `zc c128 reset`, `zc c128 r sq0/r absorb` | существующие reset-тесты |
| invalid context | `garbage sq zero` (новый) | `zc c128/ts256/kt128 garbage ctx` | `squeeze zero on raw garbage ctx -> CONTEXT` |
| output canaries | `zero out len untouched` | `zc cshake128 untouched` | существующие guard-проверки |
| нулевая длина не отменяет остальные проверки | (NULL/контекст выше) | `zc ts128 d=0x80 still rejected`, `zc kt128 NULL in len 5 still rejected`, `zc c128 NULL one-shot` | `b3 squeeze NULL out stays invalid at zero length` |

## 7. Результаты прогонов (gcc-release, 2026-12-06)

- `test_foundation_xkcp`: checks=1242 fails=0, `TEST_XKCP_OK`
- `test_foundation_hacl_keccak`: checks=7860 fails=0, `TEST_HACL_KECCAK_OK`
- `test_foundation_blake`: checks=135 fails=0, `TEST_BLAKE_OK`

Предупреждение `cf_blake2.c:354 'expect' may be used uninitialized` —
существовало до этапа 2 (зафиксировано в
`controls/replay/stage-build-build.log`), к OQ-3 не относится.

## 8. Остаточные ограничения

- Дайджесты принятых (ненулевых) запросов не изменились — правки касаются
  только статусов при нулевой длине; KAT-векторы всех трёх реализаций
  остались зелёными в тех же прогонах.
- OQ-12 (вынесение XOF-лимитов в дескриптор) владельцем не утверждалось и
  остаётся зарегистрированным вопросом; нулевая семантика от него не
  зависит.
