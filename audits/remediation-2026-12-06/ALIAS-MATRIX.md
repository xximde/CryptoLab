# Матрица alias-пересечений буферов (IA-001 / IA-004)

Этап remediation 2026-12-06. Основание: находки IA-001 (AEGIS detached `tag`/`ct`) и
IA-004 (неполная валидация пересечений в streaming-обёртках) из
`audits/independent-2026-12-06/12-FINDINGS-REGISTER.md`, HEAD аудита
`070b30766f8ec1bc3ef6009be04313beda21425e`.

Документ описывает **фактическое** поведение обёрток после исправлений. Матрица
построена по исходнику, а не по описаниям: `controls/alias_inventory.py` разбирает
`src/foundation/wrappers/**/*.c` и `src/adapters/*.c` и приписывает каждый вызов
`cf_spans_overlap()` конкретной функции. Итог прогона:

```
files with pointers/checks: 24  overlap sites: 168  attributed to a function: 168  other: 0
```

Полный разбор — `controls/alias-inventory.txt` и `controls/alias-inventory.json`.
Ни одна предикатная точка не осталась неатрибутированной, поэтому отсутствие пары в
таблице означает «проверки нет в коде», а не «скрипт её не нашёл».

## 1. Правило, которое реализовано

Формулировка контракта (публичный заголовок):

- `include/crypto.h:185` — `CRYPTO_CAP_INPLACE`: «out == in is a defined operation»;
- `include/crypto.h:421` — для AEAD: `out == in` разрешён только при выставленном
  `CRYPTO_CAP_INPLACE`;
- `include/crypto.h:103`/`:105` — KEM: `ct` и `ss` не должны пересекаться друг с другом
  и с `pk`; `ss` не должен пересекаться с `ct` или `sk`;
- `include/crypto.h:140` — подпись: `sig` не должен пересекаться с `msg` или `sk`;
- `include/crypto.h:239` — XOF: `squeeze` допустим **in-place поверх ранее выданных
  байт**;
- `include/crypto.h:202` — секция hash: in-place не обещан ни одним ID.

Из этого выведено и реализовано единое правило обёрток:

1. Каждый span, который вызов **пишет**, обязан не пересекаться ни с одним span,
   который тот же вызов **читает**, кроме ровно того in-place-алиаса, который
   разрешён контрактом (`out == in`, `squeeze` поверх собственного предыдущего
   вывода).
2. Пересечение двух **только читаемых** span (например `msg` и `key` у `verify`,
   `pk` и `msg` у `verify`) не запрещено: вызов в них не пишет.
3. Отказ из-за пересечения **не записывает ни байта**. Буфер, с которым произошло
   столкновение, — это вход вызывающего; обнуление «выхода» при отказе уничтожило бы
   ровно те байты, ради которых проверка и сделана. Поэтому на путях alias-отказа
   `cf_fail()`/`cf_scrub()` не вызываются (в отличие от путажищей с размером и
   внутренними ошибками ядра, где zeroization обязана IA-003).
4. Точное совпадение указателей (`out == in`) при отсутствии `CRYPTO_CAP_INPLACE`
   тоже отвергается: контракт не обещает предсказуемого результата, а «иногда
   работает» — не интерфейс.

Флаги в таблице: **R** — отказ требуется по порядку доступа ядра (без него результат
неверен); **C** — отказ консервативный (по доступу безвреден, введён ради
единообразия и ради гарантии «ничего не записано»); **=** — разрешено контрактом;
**·** — не проверяется и не должно проверяться (оба span только читаются либо
параметр обязан быть NULL/0).

## 2. AEAD

Охваченные реализации: `aegis-256`, `ascon-aead128`, `chacha20-poly1305` (HACL*),
`xchacha20-poly1305` (libsodium), `aes-128/192/256-gcm` (BearSSL).

### 2.1 Detached, шифрование (`ct`, `tag` против `pt`, `ad`, `key`, `nonce`)

| пара | вердикт | флаг | где |
|---|---|---|---|
| ct ↔ pt | `ct == pt` — да; частичное пересечение — нет | = / R | `cf_aegis.c:81`, `cf_hacl_aead.c:246`, `cf_libsodium.c:130` |
| ct ↔ key | нет | R | `cf_aegis.c:87`, `cf_hacl_aead.c:224` (через helper) |
| ct ↔ nonce | нет | R | `cf_aegis.c:85`, `cf_hacl_aead.c:226` |
| ct ↔ ad | нет | R | `cf_aegis.c:83`, `cf_hacl_aead.c:222` |
| ct ↔ tag | нет | C | `cf_aegis.c:100`, `cf_hacl_aead.c:248`, `cf_bearssl.c:241` |
| tag ↔ pt | нет | C | `cf_aegis.c:89`, `cf_hacl_aead.c:250` |
| tag ↔ ad | нет | C | `cf_aegis.c:91` |
| tag ↔ key | нет | C | `cf_aegis.c:95` |
| tag ↔ nonce | нет | C | `cf_aegis.c:93` |

Для BearSSL AES-GCM (`cf_bearssl.c:224–242`) отвергаются все пары «пишущий span
против читаемого», включая точное `out == in`: `aes-*‑gcm` не объявляют
`CRYPTO_CAP_INPLACE` (`src/crypto.c:396`), поэтому in-place и не должен быть
определён. Разделение R/C внутри этого пути по исходнику BearSSL на этапе не
квалифицировалось — см. §10.

### 2.2 Detached, расшифрование (`pt`, читаемые `ct`, `tag`, `ad`, `key`, `nonce`)

| пара | вердикт | флаг |
|---|---|---|
| pt ↔ ct | `pt == ct` — да; частичное — нет | = / R |
| pt ↔ key, pt ↔ nonce, pt ↔ ad | нет | R |
| pt ↔ tag | нет | R |
| ct ↔ tag, ct ↔ ad, ct ↔ key, ct ↔ nonce | не проверяется | · (все только читаемые) |

`pt ↔ tag` обязателен: HACL* в decrypt пишет plaintext **после** сравнения
(`Hacl_AEAD_Chacha20Poly1305.c:627`), и при совпадении span аутентифицированный
тег был бы перезаписан открытым текстом до того, как проверка имела смысл. Точное
`pt == ct` разрешено во всех четырёх AEAD (`cf_libsodium.c:212`, `cf_aegis.c:132`,
`cf_hacl_aead.c:246`, `cf_ascon.c`), потому что ядро сначала сверяет тег по
собственному буферу, а потом пишет выход; в HACL* это прямо написано в комментарии
самого файла (`:584`).

### 2.3 Combined

Широкий выходной span (`out` длиной `pt_len + tag_len`, либо `pt_len`) должен быть
непересекающимся с `ad`, `key`, `nonce`, с входным сообщением — кроме точного
in-place. Область тега в encrypt проверяется отдельно: `cf_hacl_aead.c:363`
сверяет `out + pt_len` с `pt`, потому что при `out != pt` это уже не covered тем же
правилом. Отказ combined-пути пишет ноль байт; `*written` обнуляется до выхода.

## 3. Блочные шифры (AES, BearSSL)

| пара | вердикт | флаг |
|---|---|---|
| out ↔ in | `out == in` — да (CAP_INPLACE у `aes-128/192/256`), частичное — нет | = / R |
| out ↔ key | **нет — добавлено этим этапом** | R |
| in ↔ key | не проверяется | · |

Обоснование: `aes_block()` в `cf_bearssl.c:45` сначала копирует `in` в `out`
(`memcpy` на :52), и только потом `br_aes_ct64_*_init()` читает `key`, чтобы
построить расписание раундов. Если выходной блок накрывает ключ, ключ шифрования
строится из байт, которые этот же вызов только что записал, и результат перестаёт
быть FIPS-197-шифрованием от переданного ключа. Это и есть квалифицированная
новая находка NF-01 (§7).

## 4. Поточные шифры

`chacha20` (HACL*), `xchacha20` (libsodium), `salsa20`/`chacha20` one-shot:

| пара | вердикт | флаг |
|---|---|---|
| out ↔ in | точное — да; частичное — нет | = / R |
| out ↔ key | нет | R |
| out ↔ nonce | нет | R |
| in ↔ key, in ↔ nonce | не проверяется | · |

Streaming-контекст (`ctx_init`, `ctx_xor`):

| пара | вердикт | флаг |
|---|---|---|
| ctx ↔ key, ctx ↔ nonce в `ctx_init` | нет | R |
| out ↔ ctx в `ctx_xor` | нет | R |
| in ↔ ctx в `ctx_xor` | нет | R |
| out ↔ in | точное — да; частичное — нет | = / R |

`cf_hacl_stream.c:263–264` закрывает весь размер контекста, а не только поля
`key`/`nonce`: `blocks` и `pad_` дописываются по мере движения потока и читаются
следующим вызовом, поэтому выход, лежащий в счётчике блоков, портит keystream
позже. Композиция проверок такова, что попадание `out` в поля `key`/`nonce`
ловится ещё в `cf_cc20_args()` (:158/:160), а попадание в `blocks`/`pad_` —
только правилом целого контекста.

## 5. Хэш, MAC, XOF, KDF

### 5.1 One-shot

| семейство | out ↔ in | tag ↔ key | tag ↔ msg | примечание |
|---|---|---|---|---|
| hash (SHA-2/SHA-3/BLAKE2/BLAKE3/SHAKE-one-shot/crc/xxhash/rapidhash) | нет (R) | — | — | `CRYPTO_CAP_INPLACE` не выставлен ни у одного hash-ID |
| MAC (HMAC, BLAKE2-keyed, BLAKE3-keyed, SipHash) | — | нет (C) | нет (C) | ядро пишет тег одним блоком в конце, §6.5 |
| MAC Poly1305 | — | · | · | единственное осознанное исключение, §6.2 |
| KDF (HKDF, Argon2id, BLAKE3-derive) | out ↔ secret/salt/info/password/prk — нет | — | — | R для HKDF-expand и Argon2-encode, C для остальных; `salt` у BLAKE3 derive обязан быть NULL/0, поэтому пары нет |

Для MAC пишущий span — это `tag`. HMAC (HACL*), keyed BLAKE2/BLAKE3 и SipHash
отвергают `tag ↔ key` и `tag ↔ msg` консервативно: во всех этих ядрах единственная
запись тега происходит после того, как выбраны последние байты входа (§6.5). У
Poly1305 та же пара не отвергается вовсе — только потому, что порядок доступа там
доказан, а не потому, что проверка потеряна (§6.2).

### 5.2 Streaming-контексты

Единое правило для всех: контекст — это пишущийся span вызова, значит

| пара | вердикт |
|---|---|
| ctx ↔ in (`update`, `absorb`) | нет |
| ctx ↔ out (`finalize`, `squeeze`) | нет |
| ctx ↔ key (`keyed_ctx_init`, `ctx_init` потока) | нет |
| ctx ↔ tag (`keyed_ctx_generate`) | нет |
| ctx ↔ N / S (`cshake_init`, `ts_init`, `cshake_oneshot`) | нет |
| ctx ↔ ctx (reset на чужом контексте) | не проверяется · (оба span один и тот же объект по контракту) |
| in ↔ out в `squeeze` поверх ранее выданных байт | да (=), контракт `include/crypto.h:239` |

Покрыто: `cf_blake2.c` (`cf_b2_core_ctx_update/_finalize/_keyed_*`),
`cf_blake3.c` (`absorb`/`squeeze`/`keyed_*`), `cf_hacl_hash.c` (SHA-2),
`cf_hacl_keccak.c` (SHA-3/SHAKE), `cf_xkcp.c` (cSHAKE/TurboSHAKE/Kangaroo),
`cf_crc.c`, `cf_xxhash.c`, `cf_hacl_stream.c`. До этапа проверки ctx↔in и ctx↔out
отсутствовали в crc, xxhash, blake2, blake3 и в потоке HACL*; сейчас присутствуют
во всех перечисленных.

### 5.3 KEM и подпись (PQ-адаптеры)

| операция | отвергаемые пары | статус |
|---|---|---|
| keygen | pk ↔ sk | есть во всех четырёх адаптерах |
| encaps | ct ↔ ss, ct ↔ pk, ss ↔ pk | есть |
| decaps | ss ↔ ct, ss ↔ sk | есть |
| sign | sig ↔ msg, sig ↔ sk | есть |
| verify | нет (все аргументы read-only) | по контракту `include/crypto.h` |

Это ровно те ограничения, которые записаны в контракте; ничего не добавлено и не
убрано. Отказ — до вызова ядра, до zeroization.

## 6. Порядок доступа в upstream: на чём основаны флаги

### 6.1 HACL* AEAD

`Hacl_AEAD_Chacha20Poly1305.c:573–577` (encrypt): сначала `chacha20_encrypt`
пишет `output`, читая `input`, `key`, `nonce`; затем **второй** вызов
`chacha20_encrypt(64, tmp, tmp, key, nonce, 0)` снова читает `key`/`nonce`, чтобы
получить одноразовый ключ Poly1305; затем `poly1305_do_32` читает `ad` и
`output` и в самом конце пишет `tag`. Отсюда: `out ↔ key|nonce|ad` — R;
`tag ↔ что угодно` — C (запись тега одна и в конце).

Decrypt (:600–632): `tmp` из `key`/`nonce`, Poly1305 по `ad`+`ct` в локальный
`computed_tag`, сравнение, и только при успехе — запись plaintext. Поэтому
`out ↔ key|nonce` — R, `out ↔ ad` — C, `out ↔ tag` — R.

### 6.2 HACL* Poly1305 (one-shot MAC)

`Hacl_MAC_Poly1305.c:426–436`: последние чтения входа — `load64_le(ks)` и
`load64_le(ks + 8)`, где `ks = key + 16`; единственные записи в `tag` —
`store64_le(tag, ...)` двумя строками ниже. Блоки сообщения выбраны в аккумулятор
раньше. Следовательно `tag ↔ key` и `tag ↔ msg` не могут испортить результат, и
проверка не добавлена. Это **не** дефект IA-004: правило этапа требует отвергать
пересечения, которые влияют на результат. Остаточный риск — только в том, что
вызывающий, передав `tag == msg`, потеряет сообщение после получения тега; это
повреждение данных вызывающего, а не ложный криптографический результат.

### 6.3 HACL* HMAC

`Hacl_HMAC.c:172–283` (sha2_256): `key` копируется в `key_block` и дальше
используются только `ipad`/`opad`; промежуточный результат пишется в `ipad`
(`dst1`), а в `dst` — единственный раз в конце. Значит отказ `tag ↔ key` и
`tag ↔ msg` в `cf_hacl_mac.c:173–175` — C, оставлен ради одинаковости с
остальными MAC.

### 6.4 BearSSL

`aes_block()` — см. §3. В AES-GCM (`cf_bearssl.c:105–174`) `br_gcm_*` держит
расписание раундов в стековом `br_gcm_context` и `br_aes_ct64_ctr_keys`, и CTR-
раннер пишет output до финального ghash, поэтому все пишущие span разведены со
всеми читаемыми.

### 6.5 MAC и KDF: где отказ консервативный

- HACL* HMAC (`Hacl_HMAC.c:172–283` для SHA-256): ключ сначала копируется в
  `key_block`, из него собираются `ipad`/`opad`; промежуточный результат пишется в
  `ipad` (локальный буфер), а в `dst` — ровно один раз в конце. Отказ
  `tag ↔ key`/`tag ↔ msg` в `cf_hacl_mac.c:173–174` поэтому C.
- SipHash (`src/foundation/upstream/siphash/siphash.c:170,182`): `U64TO8_LE(out, ...)`
  — единственные записи в выход, после сжатия всех блоков входа. C.
- BLAKE2-keyed / BLAKE3-keyed: `blake2*_init_key` читает ключ на инициализации,
  `blake2*_final` пишет тег на финале; между ними ключ не трогается. C.
- Argon2id. В `derive` (`cf_argon2.c:247–251`) память заполняется по
  password/salt/secret/ad, а в `out` ядро пишет только финальный `blake2b_long` —
  то есть все четыре отказа там C. В `encode` (`cf_argon2.c:300–301`) вывод
  формируется base64-кодом по ходу чтения соли, поэтому `out ↔ salt` — R;
  `out ↔ password` в encode остаётся C, потому что пароль в строку не попадает.

- HKDF (`cf_hacl_kdf.c:237–238`, `:203` для extract). expand итеративен:
  `T(i) = HMAC(prk, T(i-1) | info | i)`, поэтому `prk` и `info` читаются на каждом
  блоке, а `out` дописывается между блоками. Отказы `out ↔ prk` и `out ↔ info` — R.
  В extract единственный выход пишется HMAC-ом в конце, и `out ↔ salt`/`out ↔ secret`
  там C, но оставлены ради одной формулировки на всё семейство KDF.

Все флаги R в документе подтверждены чтением конкретного upstream-файла из дерева
(`src/foundation/upstream/**`, закрепление по `EXTRACTION_MANIFEST`/`PATCH_MANIFEST`);
флаги C — это решения обёртки, а не свойства ядра.

## 7. Изменения этапа

| файл | что добавлено |
|---|---|
| `src/foundation/wrappers/aegis/cf_aegis.c` | IA-001: `ct ↔ tag` в encrypt_detached + отказ без записи |
| `src/foundation/wrappers/hacl/cf_hacl_aead.c` | helper `cf_aead_disjoint_from_inputs`, пары tag↔in/out, выход combined против ad/key/nonce; alias-отказ больше ничего не пишет |
| `src/foundation/wrappers/hacl/cf_hacl_stream.c` | out↔key, out↔nonce в `cf_cc20_args`; ctx↔key/nonce в `ctx_init`; ctx↔in и ctx↔out в `ctx_xor` |
| `src/foundation/wrappers/bearssl/cf_bearssl.c` | NF-01: out↔key в блочном AES; убрана zeroization на alias-пути |
| `src/foundation/wrappers/crc/cf_crc.c` | ctx↔in в трёх `ctx_update` |
| `src/foundation/wrappers/xxhash/cf_xxhash.c` | ctx↔in в четырёх `ctx_update` |
| `src/foundation/wrappers/blake2/cf_blake2.c` | ctx↔in, ctx↔out, ctx↔key, ctx↔tag |
| `src/foundation/wrappers/blake3/cf_blake3.c` | ctx↔in, ctx↔out, ctx↔key, ctx↔tag |

Тесты: `test_aegis.c`, `test_aes.c`, `test_crc.c`, `test_xxhash.c`, `test_blake.c`,
`test_hacl_stream.c` — каждый отказ содержит и проверку кода ошибки, и проверку
«отказанная запись не изменила байты / контекст остался пригодным».

## 8. Негативные контроли

`controls/ia004_alias_control.py` по очереди выключает один предикат (`&& 0`),
пересобирает нужный suite и считает упавшие проверки; затем восстанавливает файл
по байтам и пересобирает обратно. Прогон 2026-12-06, `build-matrix-win/gcc-release`:

```
PASS bearssl-aes-out-key    predicates=1 clean_fails=0 disabled_fails=6 restored=True
PASS crc-ctx                predicates=6 clean_fails=0 disabled_fails=6 restored=True
PASS xxhash-ctx             predicates=8 clean_fails=0 disabled_fails=4 restored=True
PASS blake2-ctx             predicates=5 clean_fails=0 disabled_fails=9 restored=True
PASS blake3-ctx             predicates=5 clean_fails=0 disabled_fails=8 restored=True
PASS hacl-stream-out-key    predicates=1 clean_fails=0 disabled_fails=3 restored=True
PASS hacl-stream-out-nonce  predicates=1 clean_fails=0 disabled_fails=2 restored=True
PASS hacl-stream-init-key   predicates=1 clean_fails=0 disabled_fails=2 restored=True
PASS hacl-stream-xor-out-ctx predicates=1 clean_fails=0 disabled_fails=9 restored=True
PASS hacl-stream-xor-in-ctx predicates=1 clean_fails=0 disabled_fails=4 restored=True
IA004_ALIAS_CONTROL PASS
```

Машинная версия — `controls/ia004-alias-control-results.json`. Отдельно
контролировались HACL AEAD (37 падающих проверок при отключении новой дисъюнкции)
и AEGIS (4 падения при отключении `ct ↔ tag`).

Первый прогон контроля показал `hacl-stream-xor-out-ctx disabled_fails=0`: все
кейсы «выход внутри контекста» попадали в поле `key` и отсекались более ранней
проверкой. После добавления двух кейсов, попадающих точно в `blocks` и в `pad_`
(`test_hacl_stream.c`, блок `cc20 ctx output over the block counter`), предикат
стал обнаруживаемым; итоговое число проверок в suite — 1064 → 1068.

## 9. Новые находки и зарегистрированные кандидаты

- **NF-01 (FIX_IMPLEMENTED)** — BearSSL block AES: отсутствие проверки `out ↔ key`.
  Класс IA-001/IA-004 (неполная валидация пересечений), не описан в отчёте аудита:
  аудит перечислил эту пару как «открытый кандидат» в §9. Квалифицирован по коду
  `cf_bearssl.c:52` (memcpy до раскрытия ключа), исправлен, добавлен регресс
  `test_aes.c`, контроль — 6 падений.
- **KD-07 (не дефект, закрыто документально)** — Poly1305 one-shot без alias-проверок:
  безопасен по порядку доступа, §6.2.
- **KD-08 (кандидат, не подтверждён)** — неравнообразие «требуемых» и
  «консервативных» отказов внутри одного класса (HMAC против Poly1305, tag↔ct в
  AEAD). Предложение: оставить как есть; единообразие «всё отвергается» дороже
  ложного ощущения, что проверка обязательна.

## 10. Ограничения доказательств

- Матрица выведена из исходников, собранных на **одной** конфигурации хоста
  (Windows x86-64, GCC release). Порядок доступа upstream-ядер читался по
  закреплённым в дереве файлам, а не по документации вендора.
- Тесты проверяют код ошибки и неизменность байтов, но не полноту множества пар:
  полноту обеспечивает инвентарь (168/168 атрибутировано), а не assert-ы.
- Сценарии, где вызывающий намеренно делает `out == in` у алгоритма без
  `CRYPTO_CAP_INPLACE`, сейчас отвергаются; если такие вызовы есть в существующем
  коде, они проявят себя как `CRYPTO_ERR_INVALID_ARG`, а не как тихое изменение
  результата. Проверка публичных примеров и тестов на такую зависимость выполнена
  полным прогоном ctest (42/42).
- Не проверялись alias-пары внутри самих upstream-ядер (это вне контракта вызывающего).
- Флаги R/C в столбце AEAD выведены из HACL*, AEGIS, ASCON и libsodium; для пути
  BearSSL AES-GCM квалификация по порядку доступа не выполнялась, там подтверждено
  только то, что все «write ↔ read» пары отвергаются. Это не влияет на корректность
  (отказ всегда безопасен), но означает, что таблица §2.1 для AES-GCM намеренно
  строже, чем это необходимо ядру.
- В §2.3 и §5 проверка «tag-область combined-выхода» сделана только для HACL*
  (`cf_hacl_aead.c:363`); в остальных combined-путях тег входит в общий выходной
  span и покрывается проверкой всего span целиком.
