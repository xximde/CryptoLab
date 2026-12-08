# Кандидаты §9: закрытие, квалификация и новые находки

Дата: 2026-12-06. Относится к §9 задания («Дополнительное исследование») для
HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Каждая строка — либо закрытый
кандидат, либо квалифицированный observation, либо новая находка со своим
доказательством. Статусы — по §12: `FIXED+VERIFIED`, `QUALIFIED`,
`NOT_A_DEFECT`, `INVESTIGATING`, `OWNER_DECISION`.

## 1. Сводка десяти зарегистрированных кандидатов

| # | Кандидат | Вердикт | Где доказано |
|---|---|---|---|
| 1 | AES out/key alias | `NOT_A_DEFECT` — уже закрыт IA-004 | `ALIAS-MATRIX.md`, `controls/ia004-alias-control-results.json` |
| 2 | combined size arithmetic на 32-bit | `FIXED+VERIFIED` (механизм), подтверждён как NF-01 | `controls/cand/combined-arith-probe.{c,txt}`, `test_refusal_semantics.c:583` |
| 3 | BLAKE3 XOF length contract | `FIXED+VERIFIED` для текста контракта + `OWNER_DECISION` для обнаруживаемости (NF-03, OQ-12) | `include/crypto.h:239-252`, `cf_blake3.h:16-22`, манифест `resource_limits` |
| 4 | TurboSHAKE cleanup | `FIXED+VERIFIED` (путь), подтверждён как NF-02 | `controls/cand/ts-dump-{head,fixed}.txt` (568 строк, идентичны) |
| 5 | Неполные assertions (тавтология, stale sentinel) | `FIXED+VERIFIED` — все перечисленные файлы разобраны, см. §6 и §10 | `controls/cand/hacl-overlap-negctl.txt`, `controls/cand/aes-registry-negctl.txt` |
| 6 | Проверки сохранности output | `FIXED+VERIFIED` (`test_hacl_hash.c`, `test_aes.c`, `test_oracle_monocypher.c`) | `controls/cand/hacl-overlap-negctl.txt`, `controls/cand/oracle-scrub-negctl.txt` |
| 7 | Неполный CRC bit coverage | `FIXED+VERIFIED`, подтверждён как NF-06 | §11, `test_crc.c:343-363` |
| 8 | Недостаточные AEAD tamper/zeroization checks | `FIXED+VERIFIED`, подтверждён как NF-07 | §12, `test_aes.c:test_gcm_tamper_matrix`, контрольный прогон 3×2 |
| 9 | Повторное вычисление выражений в test-макросах | `FIXED+VERIFIED`, подтверждён как NF-09 | §13 |
| 10 | Недостаточное покрытие negative controls | `FIXED+VERIFIED`, подтверждён как NF-08 (гейты) + закрыты две дыры покрытия | §14, `controls/cand/be-elf-gate-blindness.txt` |

## 2. Кандидат 1 — AES out/key alias

Закрыт ранее, в рамках IA-004: матрица алиасинга покрывает `encrypt`/`decrypt`
`aead`-поверхности, включая совпадение output и key. Отдельного дефекта нет,
повторной регистрации не требуется. Единственная оговорка: запись матрицы
проверялась на `-O0` и `-O2` сборках, вектор с `out == key` не добавлялся,
потому что guard `cf_spans_overlap` срабатывает на любом пересечении и покрыт
соседними строками матрицы.

## 3. Кандидат 2 — арифметика combined-длины на 32 битах

Подтверждён как реальный дефект (NF-01). Форма до правки:

```c
need = pt_len + CF_*_TAG_SIZE;          /* всё в size_t */
if (pt_len > CF_BEARSSL_AES_GCM_MAX_PT) return CRYPTO_ERR_INVALID_ARG;
if (out_len < need) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
```

Проверка `MAX_PT` (`(2^36-32)`) инертна на 32-битном `size_t`: константа не
помещается в `size_t`, сравнение сводится к ложному, а `pt_len + 16`
переносится. При `pt_len = SIZE_MAX-8` «общая длина» становится 7, проходит
`out_len < need` и ядро пишет за буфер. Исправлено во всех четырёх combined-
путях собственным арифметическим слоем:

| файл | строка |
|---|---|
| `src/foundation/wrappers/aegis/cf_aegis.c` | 170 |
| `src/foundation/wrappers/ascon/cf_ascon.c` | 98 |
| `src/foundation/wrappers/libsodium/cf_libsodium.c` | 250 |
| `src/foundation/wrappers/bearssl/cf_bearssl.c` (макрос `CF_AES_GCM_COMBINED_ENC`) | 347-362 |

Итоговая форма: `uint64_t`-сумма через `cf_add_overflow_u64`, затем
`> (uint64_t)SIZE_MAX → CRYPTO_ERR_INVALID_ARG`, и только потом сужение.
Проверка механизма: `controls/cand/combined-arith-probe.c` собирается и на
x86-64, и на i386; в i386-сборке оба `_Static_assert` (перенос суммы в 7 байт и
инертность guard'а) выполняются, то есть модель подтверждена компилятором, а не
рассуждением. Хостовый прогон (`combined-arith-probe.txt`) показывает разницу
форм до/после на реальном `SIZE_MAX`.

Ограничение: 32-битный запуск на этой машине невозможен
(`gcc -print-multi-lib` → `.;`, 32-битного рантайма нет), поэтому поведение
доказано на уровне механизма и compile-time-ассертов, а не фактическим
обращением памяти. Добавлен поведенческий кейс
`tests/foundation/test_refusal_semantics.c:583` («aead combined absurd
length»), который на 64-битном `-O2` обязан быть отвергнут именно арифметикой:
`refusal-semantics: checks=513 fails=0` (было 506).

## 4. Кандидат 3 — контракт длины BLAKE3 XOF

Дефект не в ограничении, а в тексте контракта. `CF_BLAKE3_XOF_MAX_OUTPUT =
0xFFFFFFFF` действует на кумулятивный поток (проверка `seek + out_len`,
`cf_blake3_squeeze`), KDF-выход ограничен 1 MiB, контекст derive — 1 KiB; всё
это записано в `cf_blake3.h:44-46` и в
`src/foundation/upstream/blake3/FOUNDATION_MANIFEST.json` (`resource_limits`).
Публичный заголовок при этом обещал `squeeze may then run arbitrarily long`
(`include/crypto.h:243`) — то есть контракт API противоречил поведению
компонента. Исправлено комментарием без изменения ABI: формулировка «любая
длина в пределах лимита компонента, лимит в дескрипторе не публикуется».
Аналогичная правка в `cf_blake3.h:19-21`.

Проверка соседних компонентов: `cf_xkcp_*` ограничены
`CF_XKCP_MAX_BYTES = SIZE_MAX/8` (защита от переноса битовой длины), HACL
`cf_shake_ctx_squeeze` ограничения длины не имеет. То есть расхождение
реальное, но не «BLAKE3 сломан», а «разная обнаруживаемость лимитов».
Сделать лимит видимым вызывающему можно только новым полем дескриптора
(`crypto_xof_ops` поля `max_output_size` не имеет) — это изменение ABI,
уходит владельцу как OQ-12.

## 5. Кандидат 4 — уборка состояния в TurboSHAKE (и KangarooTwelve)

Подтверждён как NF-02. `src/foundation/upstream/xkcp/TurboSHAKE.c:43-52` и
`KangarooTwelve.c:347-358` вызывают четыре upstream-примитивы над **локальным**
экземпляром спонжа и не обнуляют его ни на одном выходе. One-shot-обёртки
дили в эти функции, поэтому фрейм ядра с ключевым/производным материалом
оставался в стеке вызывающей цепочки и не подпадал под `cf_scrub`-политику
обёртки. Правка — не патч апстрима (запрещено), а перевод обёрток на
прямые вызовы `Initialize/Absorb/DomainSeparationByte/Squeeze` с состоянием в
кадре обёртки: `cf_xkcp.c:527` (`cf_xkcp_ts_oneshot`, структура
`struct cf_xkcp_ts_ctx c` на 529-й строке) и `cf_xkcp.c:743`
(`cf_xkcp_kt_oneshot`, `KangarooTwelve_Instance inst` на 746-й), с `cf_scrub`
до и после. Первая итерация правки звала `cf_xkcp_ts_init(&c, ...)`, что
обнуляло `CF_XKCP_TURBOSHAKE_CTX_SIZE = 256` байт поверх меньшего стекового
объекта, — сегфолт в `test_foundation_xkcp`; исправлено на прямые вызовы.

Семантика не изменилась: `controls/cand/ts-dump-head.txt` и
`ts-dump-fixed.txt` (568 строк дайджестов/аттестатов, получены подменой одного
объекта в копии архива — `controls/cand/scripts/ts_head_swap.py`) побайтово идентичны;
`test_foundation_xkcp` и rest матрицы зелёные. Ограничение: сам факт
оставшегося мусора в стеке измерить на этом хосте нельзя (наивный пробор
читал бы неинициализированную память и был бы UB), поэтому находка
квалифицируется по коду и по разнице стековых следов, а не по дампу памяти.

Стек-данные подтверждают направление: `controls/cand/stack-after-cand.txt`
против записи IA-013 — 462 корня вместо 459, новые три корня
`cf_xkcp_TurboSHAKE/KT128/KT256` (теперь не вызываются из обёртки),
уменьшение one-shot-корней (`cf_xkcp_turboshake128` 1352→1056,
`cf_xkcp_kt128` 1776→1712) и рост bearssl combined на 32 байта из-за
`uint64_t`-промежутка (NF-01). Ни один корень не пересёк порог: 456 OK +
6 INCOMPLETE (те же шесть HKDF-корней с dynamic-фреймом, список не изменился),
общий статус гейта — прежний `STACK_ANALYSIS_FAIL`.

## 6. Кандидат 5/6 — неполные assertions и сохранность output

Подтверждено и исправлено в `tests/foundation/test_hacl_hash.c`:

| место (до правки) | что было | что стало |
|---|---|---|
| `:655-656` | `msg[8] == msg[8]` — тавтология, всегда истинна | снимок `keep` + `memcmp(keep, msg, 200u) == 0`, и для `fn2`, и для `fn3` (сейчас `:655-665`) |
| `:1052-1056` («HMAC long key») | `out[0] != 0xa5u` без взведения sentinel — сравнивалось с мусором предыдущей итерации | тег сверяется с независимо вычисленным HMAC от `H(K)` (сведение RFC 2104), sentinel взводится перед вызовом |

Контроль, что проверка не декоративная, — мутация в изолированной копии
обёртки (production-код не тронут): guard пересечения сохраняет
`CRYPTO_ERR_INVALID_ARG`, но пишет `out[0]` до отказа. Прогон 2×2 в
`controls/cand/hacl-overlap-negctl.txt` (скрипт
`controls/cand/scripts/negctl_hacl_alias.py`):

| версия теста | библиотека | результат |
|---|---|---|
| HEAD (тавтология) | чистая | 12 FAIL, ни одного на overlap |
| HEAD (тавтология) | мутант | те же 12 FAIL, дельты нет — дефект невидим |
| текущая | чистая | `TEST_HACL_HASH_OK`, `checks=1339 fails=0` |
| текущая | мутант | ровно 2 FAIL: `overlap out/in sha224`, `overlap out/in sha3_224` |

12 посторонних FAIL в HEAD-строках — ожидаемое следствие того, что HEAD
предшествует незакоммиченным правкам finalize-семантики (IA-003); они одинаковы
в обеих HEAD-строках и на вывод про контроль не влияют. Дельта «0 против 2» по
кейсам overlap — и есть доказательство зубцов.

Оставшиеся файлы из списка (§5/§6 кандидата) разобраны, каждый — с собственным
доказательством и (где это имело смысл) с мутационным контролем: `test_aes.c`
(descriptor-assert'ы против локальной копии, а не против реестра — NF-05, §10),
`test_hacl_keccak.c` (комментарий противоречил assert'у; правка только
комментарная, §10), `test_argon2.c` и `test_hacl_stream.c` (двойное вычисление
условия в макросе — NF-09, §13), CRC bit coverage (NF-06, §11), scrub-проверки
по веткам в `test_oracle_monocypher.c` (NF-07, §12). Ни один assert не удалён и
не ослаблен; правки только добавляли проверка.

## 7. Новые подтверждённые находки

| ID | Находка | Серьёзность | Статус | Условия воспроизведения |
|---|---|---|---|---|
| NF-01 | Combined-ширина: `pt_len + tag` считался в `size_t`, guard по `MAX_PT` инертен при 32-битном `size_t` → OOB-запись при `pt_len ≈ SIZE_MAX` | P2 (платформенно-обусловленная, в текущей матрице недостижимая) | `FIXED+VERIFIED` (механизм) | 32-битная сборка; на x86-64 видна только арифметика прогона `combined-arith-probe` |
| NF-02 | One-shot TurboSHAKE/KangarooTwelve оставляли неубранный фрейм спонжа upstream-функции в стеке вызывающей цепочки (ключевой/производный материал) | P2 (утечки не показано; нарушение scrub-политики обёртки) | `FIXED+VERIFIED` (путь) | аудит стека/дамп памяти после `*_oneshot`; локально неизмеримо (UB-проба) |
| NF-03 | Публичный контракт XOF обещал «arbitrarily long», BLAKE3 ограничен 4 GiB кумулятивно, лимит нигде не публикуется программно | P3 | `FIXED+VERIFIED` (текст) + `OWNER_DECISION` (обнаруживаемость) | `blake3_xof(ctx, out, >4GiB-план)` → `INVALID_ARG` при пустом лимите в описании |
| NF-04 | Разная семантика `squeeze(ctx, buf, 0)` у компонентов одного API: HACL streaming → `CRYPTO_OK` и «поток не сдвигается», XKCP/BLAKE3 → `CRYPTO_ERR_OUTPUT_TOO_SMALL` | P2 (расхождение контракта, без влияния на память) | `INVESTIGATING` → `OWNER_DECISION` | `cf_shake128_squeeze(&c,o,0)` vs `cf_xkcp_cshake128_squeeze(c,o,0)`; закреплено тестами `test_hacl_keccak.c:447` и `test_xkcp.c:926` |
| NF-05 | `test_aes.c` сверял поля дескриптора с локальным зеркалом, а не с реестром: проверка была пуста, любое расхождение реестра с контрактом проходило | P3 (дефект проверки, product-код корректен) | `FIXED+VERIFIED` | мутант `max_tag_size + 1` в копии `src/crypto.c`: HEAD-тест rc=0, текущий rc=1 (`controls/cand/aes-registry-negctl.txt`) |
| NF-06 | 64-битные CRC сравнивались с побитовой моделью только по первому байту входа, три из четырёх подтаблиц не проверялись | P3 (дефект проверки; расхождений в реализации не найдено) | `FIXED+VERIFIED` | `test_crc.c:343-363`, свип 4 lanes × 256; `CRC_ALL_PASS checks=5323` |
| NF-07 | Zeroization при отказе AEAD проверялась один раз на всю цепочку подмен, а не по веткам; при HACL «сначала аутентификация» нулевой буфер не отличался от убранного. Там же — отсутствие tamper-матрицы для aes-192/256-gcm | P3 (дефект проверки; контракт выполняется) | `FIXED+VERIFIED` | мутанты M1/M2 в копии `cf_hacl_aead.c`: HEAD-тест rc=0, текущий rc=1, FAIL 192/144 (`controls/cand/oracle-scrub-negctl.txt`) |
| NF-08 | Незакрытая часть IA-008: `check_globals.py` и `check_noalloc.py` распаковывали ELF-символы как little-endian, заявляя поддержку любого порядка байт; big-endian объект с запрещённой глобальной переменной и со ссылкой на `malloc` получал `*_OK` при коде выхода 0. Основной проход закрыл IA-008 в `check_exports.py`, которого аудит не называл, поэтому строка статуса была преждевременной | P2 по природе (пустой PASS в самом механизме проверки), latent по достижимости: матрица RD-13 — x86-64/MinGW (COFF) и x86-64 Linux (ELF LE), ни один целевой конфиг не даёт ни BE, ни class-1 объекта | `FIXED+VERIFIED`; IA-008 в `REGISTER.md` переоткрыт и закрыт заново | синтетический BE ELF64/ELF32 (`build_elf64`/`build_elf32`, `endian="big"`): до правки exit 0 без причины, после — exit 1 с `leaky_data` / `malloc` (`controls/cand/be-elf-gate-blindness.txt`) |
| NF-09 | Тестовые макросы `CHECK`/`CHECKRC` раскрывали условие дважды; для условий с побочным эффектом печатный результат относился не к тому вызову, который проверялся | P3 (дефект проверки) | `FIXED+VERIFIED` | `test_argon2.c:47-52`, `test_hacl_stream.c` (`int rc_ = (got);`); обход остальных `tests/foundation/*.c` чист |

NF-02 включает KangarooTwelve как аналогичный компонент (тот же паттерн
upstream one-shot), отдельной находкой не регистрируется.

## 8. Что не повышено до статуса дефекта

- «BLAKE3 XOF обрезает вывод» — ограничение документировано в манифесте и в
  заголовке, enforcement корректный; дефект был только в тексте публичного
  контракта (NF-03).
- «Обёртки аллоцируют внутри combined-путей» — перенос суммы не является
  аллокацией; `check_noalloc` зелёный, аллокаций в own-слое нет.
- «`cf_shake_ctx_squeeze` принимает нулевую длину» — это NF-04 только как
  расхождение между компонентами; само по себе поведение безопасно и
  задокументировано в тесте, поэтому без решения владельца не меняется.
- «Стек-гейт FAIL» — 6 INCOMPLETE корней HKDF с dynamic-фреймом существовали
  до правок, список идентичен записи IA-013; новых пересечений порога нет.
- «32-битная сборка входит в матрицу» — нет: матрица x86-64 (RD-13), поэтому
  NF-01 остаётся latent, и это честно отражено в серьёзности.

## 9. Вопросы владельцу, добавленные этим исследованием

- OQ-12: публиковать ли лимит XOF в дескрипторе (`max_output_size`) — поле
  изменит ABI и размер `crypto_alg`, без него лимит остаётся текстовым.
  — Закрыт 2026-12-08 в составе модели D1 (`OWNER-DECISIONS-FINAL-2026-12-08.md`):
  лимит входит в параметрическую модель как окно параметра OUTPUT_SIZE, без
  отдельного поля вне ABI-решения.
- OQ-13: единая семантика нулевой длины у `squeeze()` (OK-and-no-advance
  против `OUTPUT_TOO_SMALL`) — смена любой из сторон правит закрепённый тест.
  — CLOSED 2026-12-08 как дубль реализованного OQ-3 (решение D2): все 9
  XOF-записей уже дают OK/без записи/без сдвига стрима
  (`XOF-ZERO-LENGTH-VALIDATION.md` §1–2); семантика зафиксирована и в коде
  (ранний `CRYPTO_OK` после проверок ctx/magic/NULL указателя вывода, до
  bounds/overlap-проверок, без фиксации фазы absorb→squeeze).
- OQ-14: нужен ли 32-битный целевой конфиг в матрице (тогда NF-01 становится
  проверяемой рантайм-проверкой, а не механизмом).
  — Закрыт 2026-12-08 отказом по D3: официальные платформы v1.0 — только
  Windows/Linux x86-64; NF-01 остаётся механизмом.
## 10. Кандидат 5/6, продолжение: реестр против локальной копии

`tests/foundation/test_aes.c:77-181` сверял поля `desc_mirror[]` сам с собой:
условия вида `desc_mirror[i].cipher.block_encrypt == NULL` истинны независимо от
того, что вернул `crypto_get_alg()`, поэтому дескриптор реестра в этом тесте не
участвовал ни в одной проверке. Правка: для каждого из шести id выбирается
живой дескриптор, все скалярные и pointer-поля сравниваются зеркало-против-
реестра одним `CHECK(gold, "registry descriptors match the aes mirror field by
field")`, и только затем исходные shape-правила применяются к живому
дескриптору.

Контроль зубцов (`controls/cand/scripts/negctl_registry.py`,
`controls/cand/aes-registry-negctl.txt`): мутант в изолированной копии
`src/crypto.c` поднимает `max_tag_size` aes-256-gcm на единицу. Четыре строки
прогона — HEAD-тест/текущий тест × чистая/мутантная библиотека:

| версия теста | библиотека | результат |
|---|---|---|
| HEAD | чистая | rc=0 |
| HEAD | мутант | rc=0 — мутация невидима |
| текущая | чистая | rc=0, `total failures: 0` |
| текущая | мутант | rc=1, `FAIL registry descriptors match the aes mirror field by field` и `FAIL aead descriptors: 96-bit nonce, 128-bit tag only` |

В `test_hacl_keccak.c:305-315` комментарий обещал разрешение in-place, тогда
как assert требовал отказа. Эти id не объявляют `CRYPTO_CAP_INPLACE`, поэтому
правильным оказался комментарий, а не assert: текст приведён в соответствие
(`may not overlap at all - including the identical span`), поведение и проверка
не менялись.

## 11. Кандидат 7 — CRC bit coverage

`test_crc.c:test_against_bitwise` сравнивал табличную реализацию с побитовой на
строках, где менялся только первый байт, а для 8-байтных CRC — только первая
подтаблица. Итог: 3 из 4 (и более) подтаблиц 64-битных CRC не проверялись
вообще, и `crc_bitwise()` моделировала только reflected-вариант, тогда как
параметры `refin/refout` были просто метаданными записей реестра.

Правки: (а) комментарий о модели приведён к фактическому поведению —
собственных пользовательских параметров нет, отражение фиксировано записью;
(б) для записей с `out == 8` добавлен проход по всем четырём lanes и всем 256
значениям байта (`test_crc.c:343-363`), то есть каждая позиция каждого
подтабличного байта сравнивается с побитовой моделью. Сейчас
`CRC_ALL_PASS checks=5323`. Дефект самой реализации не подтверждён: расхождений
на новом прогоне нет.

## 12. Кандидат 8 — AEAD tamper и zeroization

Две разные дыры, обе в тестах.

`test_aes.c` покрывал tamper-матрицей только aes-128-gcm. Добавлена
`test_gcm_tamper_matrix()`: для aes-192-gcm и aes-256-gcm через ops реестра —
базовый encrypt, подмена tag, подмена ct, combined round trip и combined flip с
проверкой `written == 0 && весь output нулевой`. В `test_aes.c` сейчас 51 PASS
строка, `total failures: 0`.

`test_oracle_monocypher.c` проверял zeroization одного буфера один раз после
всей цепочки подмен, хотя `include/crypto.h:429-442` обязывает обнулять вывод
при отказе «whether or not the upstream wrote to it». HACL* аутентифицирует до
дешифрования, поэтому на отказе ядро не пишет ничего, и буфер оставался нулевым
сам по себе — проверка не отличала «убрано» от «не тронуто». Теперь перед каждым
из пяти отказных вызовов (`ct`, `tag`, `aad`, `nonce`, `key`) вывод отравляется
`0xA5`, а после — свипается (`all_zero()`), то есть каждая ветка проверяется
отдельно.

Контроль (`controls/cand/scripts/negctl_oracle_scrub.py`,
`controls/cand/oracle-scrub-negctl.txt`), мутации только в изолированных копиях
`cf_hacl_aead.c`:

| версия теста | библиотека | результат |
|---|---|---|
| HEAD | чистая / M1 / M2 | rc=0 во всех трёх (3644 checks) — мутации невидимы |
| текущая | чистая | rc=0, `checks=3810` |
| текущая | M1 (`cf_scrub` убран) | rc=1, `FAIL=192 of 3810`, свип-строки 554/562/570/578/585 |
| текущая | M2 (`scrub` только при `ct_len > 64`) | rc=1, `FAIL=144`, пары только `pt<=64` |

M1 нарушает контракт на всех путях, M2 — только на коротких сообщениях; вторая
строка доказывает, что свип привязан к паре `(pt_len, ad_len)`, а не к цепочке.
Production-архив не изменялся: библиотека патчится в копиях, байт-сверка
копии с `static/libcryptolab.a` вшита в скрипт как assert.

## 13. Кандидат 9 — двойное вычисление выражений в test-макросах

`CHECK(cond, tag)` в `test_argon2.c` раскрывал `cond` дважды (`if (!(cond))` и
печать результата), а `CHECKRC` в `test_hacl_stream.c` — дважды вызывал
функцию. Это не только удваивало работу: для условий с побочным эффектом
(отравленный RNG, счётчик вызовов, сдвиг спонжа) второй вычисленный экземпляр
относится уже к другому состоянию, поэтому PASS/FAIL мог описывать не тот вызов,
который напечатаан. Исправлено по образцу `test_foundation_rng.c:28-33`:
условие вычисляется один раз в локальную переменную, печать и ветвление
используют её. `test_hacl_stream` — 1068 checks, fails=0; `test_argon2` —
`ARGON2_ALL_PASS`. Обход остальных `tests/foundation/*.c` на эту же форму не
нашёл ни одного macro-раскрытия с повторным вызовом.

## 14. Кандидат 10 — покрытие negative controls

Подтверждён как незакрытая часть IA-008 (перезарегистрирована как NF-08), плюс
закрыты две дыры покрытия контролей.

`tests/check_globals.py` и `tests/check_noalloc.py` объявляют поддержку
«ELF 32/64, either endianness», но их обход таблиц символов отбрасывал
endianness, возвращённый `elf_sections()`, и распаковывал записи как
little-endian (24-байтные `IBBHQQ` и 16-байтные `IIIBBH`). В объекте с
обратным порядком байт `st_name`/`st_info`/`st_shndx` перевёрнуты, поэтому
запрещённая глобальная переменная и ссылка на `malloc` переставали существовать:
гейт печатал `CHECK_GLOBALS_OK` / `CHECK_NOALLOC_OK` с кодом выхода 0. Ветка
`ei_class == 1` (ELF32) имела тот же hardcoded формат, и в контрольном наборе
не было ни одного 32-битного ELF-объекта — то есть обе оси (класс и порядок
байт) были слепы.

Исправлено минимально: endianness из `elf_sections()` прокинут в распаковку
записей в обоих гейтах. Контроль —
`controls/cand/be-elf-gate-blindness.txt` (скрипт
`controls/cand/scripts/be_elf_evidence.py`): шесть синтетических ELF-объекта (ELF64/ELF32
× LE/BE × dirty/clean), прогон production-гейтами и прогон копий, где формат строк
записей символьной таблицы возвращён к `<` (ровное воспроизведение до-правки, с
проверкой компилируемости мутированной копии, чтобы SyntaxError не выглядел как
детект). До правки: LE dirty — FAIL, BE dirty — PASS. После: все dirty — FAIL
с названием причины (`leaky_data`, `malloc`), все clean — PASS. На реальных
деревьях правка ничего не меняет: `build-matrix-win/gcc-release` по-прежнему
`checked 114 objects (coff 114, elf 0)` / `CHECK_GLOBALS_OK` и
`CHECK_NOALLOC_OK`. Достижимость находки ограничена теми же оговорками, что и
NF-01: матрица (RD-13) не содержит ни big-endian, ни 32-битной сборки, поэтому
это latent-дефект гейта, а не пропущенный реальный объект.

Второе покрытие: preflight `gate_artifacts.py` имеет три вердикта build-плана
(`clean`, `pending`, `unknown`), а контролировали только два. Все staged-деревья
указывали на недоступный инструмент, поэтому ветка «dry run реально выполнен и
сообщил, что делать нечего» не исполнялась ни разу; отличие «чисто» от
«не смогли спросить» сводилось к одной строке note. Добавлен контроль с
доступным always-zero инструментом (`shutil.which("true")`, с явным NOTE при
его отсутствии на хосте): дерево обязано пройти, и в выводе не должно быть
`build-plan check not run`; встречный контроль уточняет note по конкретному
тексту, а не по факту наличия `PREFLIGHT NOTE` (эта строка печатается всегда,
по прежняя проверка не отличала `unknown` от `clean`).

## 15. Что изменено в этом разделе (перечень для §13 задания — финального разбора всего диффа)

| файл | характер правки |
|---|---|
| `tests/check_globals.py` | баг гейта: endianness в распаковке ELF-символов |
| `tests/check_noalloc.py` | тот же баг, та же правка |
| `tests/test_infra_negative.py` | `build_elf64(endian=)`, новый `build_elf32`, 12 ELF-контролей, контроль `clean` build-плана, усиление проверки note |
| `tests/foundation/test_aes.c` | descriptor против живого реестра; tamper-матрица 192/256 |
| `tests/foundation/test_crc.c` | свип 4 lanes × 256 для 8-байтных CRC; правка комментария |
| `tests/foundation/test_oracle_monocypher.c` | `all_zero()` + poison/sweep по каждой отказной ветке |
| `tests/foundation/test_argon2.c`, `test_hacl_stream.c` | макросы вычисляют условие один раз |
| `tests/foundation/test_foundation_rng.c` | `int i` → `size_t i` (две `-Wsign-compare`) |
| `include/crypto.h`, `cf_blake3.h`, `test_hacl_keccak.c` | только текст комментариев/контракта, без ABI |

## 16. Категоризация наблюдений (§14 постановки)

Полный пересмотр: все наблюдения REGISTER §5 (10 позиций), все 10 кандидатов
этого документа и все NF-находки. Категории — по §14: `CONFIRMED_DEFECT`,
`CONTRACT_AMBIGUITY`, `TEST_HARNESS_DEFECT`, `DOCUMENTATION_DEFECT`,
`TOOL_LIMITATION`, `EXPECTED_BEHAVIOR`, `NOT_REPRODUCED`,
`NEEDS_FURTHER_EVIDENCE`. Новые находки сохраняют префикс NF- и не
смешиваются с исходными IA-001…IA-018.

### §16.1 Наблюдения REGISTER §5

| № | Наблюдение | Категория | Статус/куда ушло |
|---|---|---|---|
| 1 | `*written` при отказе: BearSSL требовал ненулевой, HACL допускал NULL; обнуление не описано | CONTRACT_AMBIGUITY | разрешено владельцем (OQ-2 APPROVED): «отказ ⇒ 0, NULL разрешён», 15 функций/6 обёрток, `WRITTEN-CONTRACT-MATRIX.md`, проб 897 checks OK |
| 2 | XOF нулевая длина: OK у части, OUTPUT_TOO_SMALL у части | CONTRACT_AMBIGUITY | разрешено владельцем (OQ-3 APPROVED): OK с `written=0`, `XOF-ZERO-LENGTH-VALIDATION.md`; межкомпонентная часть (NF-04) — отдельно, вопрос OQ-13 ожидается |
| 3 | Sentinel-максимумы `SIZE_MAX/8`, `SIZE_MAX` неотличимы от реальных лимитов | CONTRACT_AMBIGUITY | ожидает решения: `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.2/§9.3-9.4 (политика max=impl-предел + флаг «неограничено»); ABI не менялся |
| 4 | AEGIS {16,32} без capability дискретности | CONTRACT_AMBIGUITY | ожидает решения (OQ-4/OQ-11): proposal §1.1/§4.1 — форма SET; ABI не менялся |
| 5 | `crypto_test_rng_count()` накопительный — ложно-зелёные счётчики без сброса | EXPECTED_BEHAVIOR | семантика задокументирована (`src/random.h:23-26`: счёт с последнего `set_seed`/`set_pattern`/`system`-переключения); дисциплина харнесса — переключать режим перед каждой сосчитанной операцией — записана в SLH-отчёте RD-10; изменения API/кода не требуются |
| 6 | `check_globals`/`check_exports` unregister в `CRYPTO_TEST_RNG`-конфигурации | TEST_HARNESS_DEFECT | устранено владельцем (OQ-7 APPROVED): гейты более не вычёркиваются, точечный allowlist symbol+target с пин-дисциплиной, `check_test_rng_isolation` добавлен; `TEST-RNG-ISOLATION.md` |
| 7 | Шесть HKDF-корней с `dynamic`-кадром: честный FAIL ужесточённого гейта | TOOL_LIMITATION | вердикт подтверждён (OQ-8): анализатор корректен, `.su` не несёт числового предела для dynamic-кадров; граница доказана аналитически (`HKDF-STACK-INVESTIGATION.md` §3-§4); вариант решения — владельцу |
| 8 | `stack_analysis` регистрируется только при `CRYPTO_STACK_USAGE=ON` | EXPECTED_BEHAVIOR | осознанная конфигурация: отдельное дерево `gcc-stack`, прогон задокументирован в матрице; не дефект |
| 9 | Харнесс: `long double`-union давал 16-байтное выравнивание на GCC и 8-байтное на clang при требуемых 64 | TEST_HARNESS_DEFECT | исправлено (этап 1): `_Alignas(64)` в `test_refusal_semantics.c` и `test_capabilities.c`; библиотека была права, до правки 10 FAIL, после 506 checks OK |
| 10 | NF-HKDF-01: kernel-side VLA без верхней границы; ограниченность держится на одной проверке, невидимой гейту | TOOL_LIMITATION | архитектурное свойство, не дефект анализатора: гейт не может вывести границу, зависящую от контракта валидационного слоя; закрытие — вариант C §5 `HKDF-STACK-INVESTIGATION.md`, решение владельца (OQ-8) |

### §16.2 Кандидаты

| # | Кандидат | Категория | Статус |
|---|---|---|---|
| 1 | AES out/key alias | NOT_REPRODUCED | уже закрыт IA-004 (`ALIAS-MATRIX.md`), дефекта не воспроизведено |
| 2 | combined-арифметика на 32-битах | CONFIRMED_DEFECT | NF-01, `FIXED+VERIFIED` (механизм), latent в x86-64 матрице |
| 3 | контракт длины BLAKE3 XOF | DOCUMENTATION_DEFECT | NF-03, текст исправлен `FIXED+VERIFIED`; обнаруживаемость лимита — CONTRACT_AMBIGUITY (OQ-12, ожидается) |
| 4 | TurboSHAKE/KT cleanup | CONFIRMED_DEFECT | NF-02, `FIXED+VERIFIED` (путь), дампы идентичны |
| 5 | неполные assertions | TEST_HARNESS_DEFECT | NF-05 + тавтология/stale sentinel, `FIXED+VERIFIED` с мутационными контролями |
| 6 | проверки сохранности output | TEST_HARNESS_DEFECT | NF-07 (часть), `FIXED+VERIFIED` |
| 7 | неполный CRC bit coverage | TEST_HARNESS_DEFECT | NF-06, `FIXED+VERIFIED`; расхождений реализации не найдено |
| 8 | AEAD tamper/zeroization checks | TEST_HARNESS_DEFECT | NF-07, `FIXED+VERIFIED` (мутанты M1/M2 ловятся) |
| 9 | двойное вычисление в test-макросах | TEST_HARNESS_DEFECT | NF-09, `FIXED+VERIFIED` |
| 10 | покрытие negative controls | TEST_HARNESS_DEFECT | NF-08 (закрытая часть IA-008), `FIXED+VERIFIED`; две дыры покрытия закрыты |

### §16.3 NF-находки: обязательные поля §14 для подтверждённых дефектов

| ID | Категория | Приоритет | Первопричина | Affected paths | Последствия | Reproduction | Доказательства | Направление исправления |
|---|---|---|---|---|---|---|---|---|
| NF-01 | CONFIRMED_DEFECT | P2 (latent в матрице x86-64) | `pt_len + tag` в `size_t`, guard `MAX_PT` инертен при 32-битном `size_t` | 4 combined-пути: `cf_aegis.c:170`, `cf_ascon.c:98`, `cf_libsodium.c:250`, `cf_bearssl.c:347-362` | OOB-запись при `pt_len ≈ SIZE_MAX` на 32-битной сборке | `combined-arith-probe.c` (i386 static asserts) + `test_refusal_semantics.c:583` | `controls/cand/combined-arith-probe.{c,txt}` | исправлено: `uint64_t`-сумма + overflow-детект; 32-битный рантайм-конфиг — вопрос OQ-14 |
| NF-02 | CONFIRMED_DEFECT | P2 | upstream one-shot оставлял неубранный фрейм спонжа в стеке цепочки | `cf_xkcp.c:527/743` (`ts_oneshot`, `kt_oneshot`) | нарушение scrub-политики обёртки (материал в стеке после выхода) | стек-диф `controls/cand/stack-after-cand.txt` против IA-013 | 568-строчные дампы до/после идентичны | исправлено: прямые примитивы в кадре обёртки + `cf_scrub` до/после |
| NF-03 | DOCUMENTATION_DEFECT | P3 | публичный контракт обещал «arbitrarily long», компонент ограничен 4 GiB | `include/crypto.h:243` (текст), `cf_blake3.h:19-21` | потребитель не знает лимит программно | сравнение текста контракта с манифестом `resource_limits` | `include/crypto.h` diff, манифест blake3 | текст исправлен без ABI; обнаруживаемость — OQ-12 (proposal §3.5), решение владельца |
| NF-04 | CONTRACT_AMBIGUITY | P2 | нулевая длина squeeze не различена контрактом от «нет места»; компоненты разошлись | `cf_shake*_squeeze` vs `cf_xkcp_*_squeeze`/blake3 | закреплённые тесты фиксируют разные семантики одного API | `cf_shake128_squeeze(&c,o,0)` vs `cf_xkcp_cshake128_squeeze(c,o,0)` | `test_hacl_keccak.c:447`, `test_xkcp.c:926` | смена любой стороны правит закреплённый тест — вопрос OQ-13, решение владельца; код не менялся |
| NF-05 | TEST_HARNESS_DEFECT | P3 | дескриптор сверялся с локальным зеркалом сам с собой; тавтология; stale sentinel | `test_aes.c:77-181`, `test_hacl_hash.c:655-656/1052-1056`, `test_hacl_keccak.c:305-315` | пустая проверка реестра; мутация дескриптора невидима | мутант `max_tag_size+1` в копии `src/crypto.c` | `controls/cand/aes-registry-negctl.txt` (HEAD rc=0 на мутанте, текущий rc=1) | исправлено: сверка против живого реестра; snapshot+memcmp; независимый HMAC-эталон |
| NF-06 | TEST_HARNESS_DEFECT | P3 | побитовая модель сравнивалась только по первому байту/первой подтаблице | `test_crc.c:343-363` | 3 из 4 подтаблиц 64-битных CRC не проверялись | свип 4 lanes × 256 байт | `CRC_ALL_PASS checks=5323` | исправлено: полный свип; расхождений реализации не найдено |
| NF-07 | TEST_HARNESS_DEFECT | P3 | zeroization проверялась раз на цепочку, не по веткам; tamper-матрица только 128 | `test_oracle_monocypher.c`, `test_aes.c` | «убрано» неотличимо от «не тронуто»; aes-192/256-gcm без tamper-покрытия | мутанты M1/M2 в копии `cf_hacl_aead.c` | `controls/cand/oracle-scrub-negctl.txt` (HEAD rc=0 на мутантах, текущий rc=1 FAIL 192/144) | исправлено: poison+swipe по каждой ветке; tamper-матрица 192/256 |
| NF-08 | TEST_HARNESS_DEFECT | P2 (latent: матрица без BE/ELF32) | endianness из `elf_sections()` отбрасывался, записи распаковывались как LE | `tests/check_globals.py`, `tests/check_noalloc.py` | BE-объект с запрещённым глобалом/`malloc` получал `*_OK` exit 0 | синтетический BE ELF64/ELF32 dirty/clean | `controls/cand/be-elf-gate-blindness.txt` (до: BE dirty PASS; после: FAIL с причиной) | исправлено: endian-aware распаковка; 12 контролей в `test_infra_negative.py`; IA-008 переоткрыт и закрыт заново |
| NF-09 | TEST_HARNESS_DEFECT | P3 | `CHECK`/`CHECKRC` раскрывали условие дважды | `test_argon2.c:47-52`, `test_hacl_stream.c` | для побочно-эффектных условий PASS/FAIL относился к другому вызову | код-ревизия раскрытия макросов + обход `tests/foundation/*.c` | `test_hacl_stream` 1068 checks, `ARGON2_ALL_PASS` | исправлено: однократное вычисление в локальную (по образцу `test_foundation_rng.c:28-33`) |
| NF-HKDF-01 | TOOL_LIMITATION | P3 (архитектурное свойство) | kernel-side VLA `text[tlen+infolen+1]` без верхней границы на уровне ядра; ограниченность держится на `cf_hacl_kdf.c:157` | 3× `Hacl_HKDF_expand_sha2_*`; вызовы только `cf_hacl_kdf.c:86-108` | удаление/обход единственной проверки не меняет `.su` — гейт не заметит | мыс: снимок `.su` до/после мысленного удаления проверки — идентичен | `HKDF-STACK-INVESTIGATION.md` §1.4 | закрытие — вариант C §5 того же документа (pin-границы с дайджестами), решение владельца; сегодня контракт выполняется |

### §16.4 Итог §14

- Подтверждённых дефектов с исправлением: NF-01, NF-02 (product), NF-05, NF-06,
  NF-07, NF-08, NF-09 (test/gate infrastructure); NF-03 — дефект документации,
  текст исправлен.
- Контрактных двусмысленностей, разрешённых владельцем: наблюдения 1-2 (OQ-2,
  OQ-3); ожидает решения: наблюдения 3-4 (OQ-4/OQ-11/proposal), NF-04 (OQ-13),
  обнаруживаемость XOF (OQ-12), 32-битный конфиг (OQ-14), HKDF-стек (OQ-8).
- TOOL_LIMITATION: наблюдения 7, 10 (анализатор стека — корректен, ограничение
  метода честно отражено статусом).
- EXPECTED_BEHAVIOR: наблюдения 5, 8.
- NOT_REPRODUCED: кандидат 1.
- NEEDS_FURTHER_EVIDENCE: ни одной позиции — все наблюдения доведены либо до
  категории, либо до записанного вопроса владельцу.
- Исправление однозначных дефектов в пределах утверждённых контрактов
  выполнено в рамках §9 (все перечисленные FIXED имеют мутационные или
  дифференциальные контроли); архитектурных изменений без решения владельца
  не вносилось.



