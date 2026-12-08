# OQ-2 — унификация контракта `written`

РЕШЕНИЕ ВЛАДЕЛЬЦА: УТВЕРЖДЕНО (этап 2, приложение §5). Реализовано 2026-12-06.

## 1. Единый контракт

Для каждой операции, имеющей выходной параметр `size_t *written`:

| случай | поведение |
|---|---|
| успех | `*written` = фактическое количество записанных байтов полезной нагрузки в основной выходной буфер |
| любой отказ | `*written = 0` |
| `written == NULL` | допустимо; операция ведёт себя идентично, длина не сообщается |

Документированное исключение (требование приложения §5 «Aliasing»): если
`written` пересекается с любым другим буфером того же вызова, вызов возвращает
`CRYPTO_ERR_INVALID_ARG`, а указатель **остаётся нетронутым**. Запись нуля через
такой указатель повредила бы данные вызывающего (ключ, nonce, AD, вход или
выход) и на путях предварительного отказа нарушила бы IA-003 («предварительный
отказ не изменяет выходной буфер»). Поэтому порядок проверок фиксирован:
**проверка пересечений `written` выполняется до любой записи через него** —
нельзя сначала записать ноль, а потом обнаружить пересечение с ключом.

Контракт зафиксирован в `include/crypto.h` (раздел кодов состояния Foundation,
абзац «Value-result length counters») и продублирован в заголовках обёрток
(`cf_argon2.h`, `cf_aegis.h`, `cf_ascon.h`, `cf_bearssl.h`, `cf_hacl.h`,
`cf_libsodium.h`).

Соглашение о значении при успехе (ранее утверждённые контракты сохранены):

- AEAD `encrypt_combined` — `pt_len + tag_size` (всё содержимое `out`);
- AEAD `decrypt_combined` — длина открытого текста (`ct_len - tag_size`);
  полученный тег полезной нагрузкой не считается;
- PBKDF `encode` — длина PHC-строки **без** завершающего NUL
  (`strlen(out)`); NUL в `out` всегда присутствует, но в счётчик не входит —
  это ранее утверждённый контракт (`cf_argon2.h`, «*written receives the
  string length excluding the NUL»), закреплённый тестом
  `test_argon2.c:602`. Конфликта с решением нет: счётчик сообщает длину
  полезной нагрузки, как и в AEAD-случаях.

## 2. Инвентарь

Публичные операции с `written` — ровно три записи в таблицах дескрипторов
`include/crypto.h`: `crypto_pbkdf_ops.encode` (:397), `crypto_aead_ops.
encrypt_combined` (:472), `crypto_aead_ops.decrypt_combined` (:477).
Реализаций — 15 (одна PBKDF + семь AEAD-алгоритмов × enc/dec):

| реализация | файл | `written == NULL` до | ноль при отказе до | порядок проверки алиасов до |
|---|---|---|---|---|
| `cf_argon2id_encode` | `wrappers/argon2/cf_argon2.c` | отказ INVALID_ARG | да, но до всех проверок | не проверялся |
| `cf_aegis256_encrypt_combined` | `wrappers/aegis/cf_aegis.c` | допустим | да, но до всех проверок | не проверялся |
| `cf_aegis256_decrypt_combined` | `wrappers/aegis/cf_aegis.c` | допустим | да, но до всех проверок | не проверялся |
| `cf_ascon_aead128_encrypt_combined` | `wrappers/ascon/cf_ascon.c` | допустим | да, но до всех проверок | не проверялся |
| `cf_ascon_aead128_decrypt_combined` | `wrappers/ascon/cf_ascon.c` | допустим | да, но до всех проверок | не проверялся |
| `cf_bearssl_aes{128,192,256}_gcm_encrypt_combined` ×3 | `wrappers/bearssl/cf_bearssl.c` | отказ INVALID_ARG | да, но до всех проверок | не проверялся |
| `cf_bearssl_aes{128,192,256}_gcm_decrypt_combined` ×3 | `wrappers/bearssl/cf_bearssl.c` | отказ INVALID_ARG | да, но до всех проверок | не проверялся |
| `cf_hacl_chacha20poly1305_encrypt_combined` | `wrappers/hacl/cf_hacl_aead.c` | допустим | **не записывался вовсе** | не проверялся |
| `cf_hacl_chacha20poly1305_decrypt_combined` | `wrappers/hacl/cf_hacl_aead.c` | допустим | **не записывался вовсе** | не проверялся |
| `cf_libsodium_xchachapoly_encrypt_combined` | `wrappers/libsodium/cf_libsodium.c` | допустим | да, но до всех проверок | не проверялся |
| `cf_libsodium_xchachapoly_decrypt_combined` | `wrappers/libsodium/cf_libsodium.c` | допустим | да, но до всех проверок | не проверялся |

Отклонения от единого контракта до правки — три вида:

1. **NULL отвергался** в argon2 и во всех шести bearssl-функциях
   (`CRYPTO_ERR_INVALID_ARG` при `written == NULL`);
2. **ноль при отказе не записывался** в обеих hacl-функциях (указатель
   оставался со значением вызывающего);
3. **запись нуля предшествовала проверкам** во всех 15 реализациях: ноль
   попадал в память до того, как проверялись указатели, длины и пересечения —
   при пересечении `written` с ключом/nonce/AD/входом операция вычисляла
   результат поверх испорченного входа (дефект порядка, требование §5
   «Нельзя сначала записать ноль, а затем обнаружить, что указатель
   пересекается с ключом»).

Прочие операции семейств (detached-формы AEAD, streaming-контексты, xof,
kdf.encode у HKDF) параметра `written` не имеют — новый параметр никому не
добавлялся (требование §5).

## 3. Реализация

Во всех 15 функциях единый входной блок (стиль сравнений повторяет локальный
стиль файла; в bearssl — внутри существующих макросов `CF_AES_GCM_COMBINED_
ENC/_DEC`):

```c
if (written != NULL) {
    if (cf_spans_overlap(written, sizeof *written, out, out_len) != 0 ||
        cf_spans_overlap(written, sizeof *written, pt, pt_len) != 0 ||   /* ct у decrypt */
        cf_spans_overlap(written, sizeof *written, nonce, nonce_len) != 0 ||
        cf_spans_overlap(written, sizeof *written, ad, ad_len) != 0 ||
        cf_spans_overlap(written, sizeof *written, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    *written = 0;
}
```

В argon2id_encode множество запрешённых пересечений — `out`, `password`,
`salt`; последующий успешный store стал условным
(`if (written != NULL) *written = strlen(out);`), как и оба успешных store в
bearssl-макросах (`*written = need` / `*written = pt_len`). Успешные store
aegis/ascon/libsodium/hacl уже были условными.

Проверка пересечений стоит **первым оператором** функции, до проверки
указателей и длин. Это безопасно, потому что `cf_spans_overlap`
(`src/foundation/common/cf_util.c:119`) не разыменовывает указатели (NULL и
нулевая длина дают «нет пересечения») и вычисляется на вычитании адресов без
переполнения. Точка: запрет пересечения `written` с `out` используется
целиком по объявленной ёмкости `out_len`, а не по фактической длине записи —
иначе ноль при предварительном отказе попал бы в «хвост» выходного буфера и
нарушил IA-003.

Изменённые файлы: `cf_argon2.c/.h`, `cf_aegis.c/.h`, `cf_ascon.c/.h`,
`cf_bearssl.c/.h`, `cf_hacl_aead.c` + `cf_hacl.h`, `cf_libsodium.c/.h`,
`include/crypto.h`, `tests/foundation/test_refusal_semantics.c`.
`src/kernels/**` и `src/foundation/upstream/**` не тронуты.

## 4. Исследование «выходной параметр как сообщение необходимого размера»

Требование §5: отдельно исследовать операции, которые могут использовать
`written` для сообщения требуемого размера. Результат:

- Единственный кандидат был задокументирован: комментарий
  `cf_argon2.h` («encode() reports the exact length through *written …
  when out_len is smaller») утверждал, что при
  `CRYPTO_ERR_OUTPUT_TOO_SMALL` `written` получает требуемый размер.
  **Код этого никогда не делал**: путь `need > out_len` возвращает
  `CRYPTO_ERR_OUTPUT_TOO_SMALL` с `*written = 0` и в текущем рабочем
  дереве, и в `HEAD` (проверено `git show HEAD:…/cf_argon2.c`). Это
  устаревший текст документации, а не живой контракт; комментарий исправлен
  на фактическое поведение («`*written` is 0 on that path, never the
  required size»).
- Ни одна реализация не пишет в `*written` требуемый размер ни на одном
  пути отказа: все записи — `0` (отказ) или фактическая длина (успех)
  (проверено сплошным просмотром всех 20 точек записи `*written` в
  `src/foundation/wrappers/**`).

Несовместимого ранее утверждённого контракта не обнаружено — конфликт
владельцу не требуется; единственная коллизия «документ против кода»
устранена правкой документа в пользу кода.

## 5. Взаимодействие с capacity и остальными правилами

- `CRYPTO_ERR_OUTPUT_TOO_SMALL` (вместе с любым другим отказом) даёт
  `*written = 0`; предсказание «требуемого размера» через `written` не
  вводится (§4).
- IA-003 не нарушена: на предварительных отказах через `written` не пишет
  ни одна реализация (алиас-проверка до записи), а пересечение `written` с
  `out` запрещено, поэтому «ноль» не может попасть в выходной буфер.
- Необходимая zeroization сохранена: post-kernel скрабы (VERIFY/INTERNAL
  пути aegis/ascon/libsodium/hacl/bearssl, `encode_string`-отказ argon2)
  не тронуты; pre-kernel отказы по-прежнему ничего не пишут в `out`.
- RNG: ни одна из 15 операций не потребляет `crypto_randombytes` — путь
  «RNG failure» для `written` недостижим (см. §6).
- Повторный вызов после отказа: операции без состояния, контракт
  подтверждён тестом.

## 6. Матрица проверок (приложение §5 «Проверки»)

Проб реестровый (`tests/foundation/test_refusal_semantics.c`, функции
`probe_written_aead` / `probe_written_pbkdf`, вызываются для каждого ID
соответствующего типа — покрытие всех 15 реализаций без их именования):

| пункт спецификации | покрытие |
|---|---|
| success | `written` = payload-длина (enc: `pt_len+tsz`; dec: `pt_len`; encode: `strlen` без NUL, `out[wr]==0`) |
| NULL | успешный вызов с `NULL`, результат байт-в-байт совпадает с эталоном |
| ненулевое исходное значение | `0xDEADBEEF` перед каждым вызовом; после отказа — 0, после успеха — перезаписан |
| invalid argument | неверная длина ключа (AEAD), `max_iterations+1` (encode) → отказ + 0 |
| insufficient capacity | `out_len` на 1 меньше → `OUTPUT_TOO_SMALL` + 0 |
| memory failure | детерминированного триггера нет: 14 из 15 операций не аллоцируют вовсе; у argon2 OOM-путь (`cf_argon2_map`) — та же форма, что и post-kernel отказ (счётчик уже 0, store условный). Записано как N/A, не «проверено» |
| authentication failure | tamper ct → `CRYPTO_ERR_VERIFY` + 0 |
| RNG failure | недостижимо для всех 15 операций (нет потребления RNG) — N/A |
| повторный вызов после отказа | decrypt после VERIFY — успех, `written` = `pt_len` |
| exact/partial alias | матрица: enc — `out/pt/nonce/ad/key` × {+0, +2}; dec — `out/ct/nonce/ad/key` × {+0, +2}; encode — `out/password/salt` × {+0, +2}; каждый случай: `INVALID_ARG`, цель байт-в-байт сохранна |
| canaries | watch-механизм набора (`watch_arm`/`refused`) на каждом отказе: «ноль» не попадает ни в один наблюдаемый буфер |
| сохранность контекста | операции безконтекстные (N/A); streaming-операции параметра `written` не имеют |

Дополнительно ужесточено в том же наборе: прежние два NOTE («обёртки
расходятся по `written`» / «контракт не записан») заменены жёсткими
проверками; XOF-пробник `refused_or_noop` заменён на `zero_len_ok`
(контракт OQ-3 закрыт — нулевая длина везде `CRYPTO_OK`).

## 7. Верификация

- `build-matrix-win/gcc-release`: сборка без предупреждений;
  `test_foundation_refusal` — `checks=897 fails=0`;
  все 20 `test_foundation_*`/`test_oracle_*` наборов — 100% passed;
  все 16 tier0-гейтов (`check_noalloc`, `check_globals`, `check_exports`,
  `check_portability`, `check_kernel_integrity`, …) — 100% passed.
- Промежуточный дефект, найденный и исправленный в ходе работы: первый
  вариант делал успешный store argon2/bearssl безусловным, и
  NULL-вызов падал сегфолтом на `*written = strlen(out)` (обнаружено
  прогоном, исправлено условным store; обе правки входят в этот этап).
- Полная батарея из 8 конфигураций — в §15 этапа 2, после всех OQ.

## 8. Остаточные ограничения

- «memory failure» и «RNG failure» не покрыты исполняемыми проверками
  (недетерминированно/недостижимо) — обоснование в §6.
- Соглашение argon2 «без NUL» сохранено по ранее утверждённому контракту;
  если владелец захочет «все записанные байты включая терминатор», это
  правка одной строки и одного теста (`test_argon2.c:602`).

