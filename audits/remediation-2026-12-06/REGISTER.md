# Реестр устранения находок независимого аудита

Дата работы: 2026-12-06.
HEAD, на котором начата работа и на котором сняты все измерения ниже:
`070b30766f8ec1bc3ef6009be04313beda21425e` (изменения в индексе/рабочем дереве,
коммитов нет — push и commit отдельно не разрешались).
Исходные материалы аудита: `audits/independent-2026-12-06/` (15 документов,
включая `12-FINDINGS-REGISTER.md` и `13-REMEDIATION-ROADMAP.md`) и
`audits/independent-2026-12-06/reproductions/`.

Найдено: 18 (IA-001…IA-018), из них 4 P1, 13 P2, 1 P3, 0 P0.

## 1. Статусы

Статус назначается по правилам §12 постановки и только по доказанному:
`FIX_IMPLEMENTED` означает «причина устранена в коде, регрессия прогнана», но
**не** означает, что исходная репродукция аудитора проиграна заново на всех
конфигурациях; `VERIFIED` требует и того и другого.

| ID | Название находки | Приоритет | Статус | Где доказательство |
|---|---|---|---|---|
| IA-001 | AEGIS detached допускает пересечение двух выходов | P2 | FIX_IMPLEMENTED | `ALIAS-MATRIX.md` §2, `controls/alias-inventory.txt`, `tests/foundation/test_aegis.c` |
| IA-002 | Capability/параметры BLAKE расходятся с API | P2 | FIX_IMPLEMENTED | `IA-002-CAPABILITY-MATRIX.md`, `controls/ia002/` (репродукция зондами аудитора: до 9 FAIL / после 377 проверок, 0 FAIL; матрица 62 записей) |
| IA-003 | OUTPUT_TOO_SMALL / MEMORY пишут в буфер вопреки контракту | P2 | FIX_IMPLEMENTED | `IA-003-FAILURE-SEMANTICS.md`, `controls/refusal-probe-final.txt` (506 проверок, 0 падений) |
| IA-004 | HACL AEAD не проверяет alias ciphertext с AD/key/nonce | P2 | FIX_IMPLEMENTED | `ALIAS-MATRIX.md` §3, `controls/ia004_alias_control.py` |
| IA-005 | Исключение родительского каталога снимает контроль PQ-ядер | P1 | FIX_IMPLEMENTED | `tests/check_kernel_integrity.py` (`config_problems`), 16 контролей selftest |
| IA-006 | Запрошенная сверка provenance может пройти без свидетелей | P2 | FIX_IMPLEMENTED | `tests/check_kernel_integrity.py` (`baseline_view`, `working_files`), selftest |
| IA-007 | COFF-парсер пропускает mutable global в секции с длинным именем | P1 | FIX_IMPLEMENTED | `tests/check_globals.py` (COFF-читалка), ctest `check_globals` + `check_infra_negative` |
| IA-008 | Big-endian ELF читает symbol table как little-endian | P2 | FIX_IMPLEMENTED (названные аудитом места закрыты только при §9-дополнении, см. примечание ниже) | `tests/check_exports.py` (закрыто в основном волновом проходе); `tests/check_globals.py:246,269,274` и `tests/check_noalloc.py:203,224,229` — ровно те строки, что называет аудит, — исправлены при §9; контроли LE/BE × ELF64/ELF32 в `tests/test_infra_negative.py`, доказательство `controls/cand/be-elf-gate-blindness.txt` |
| IA-009 | Debian ABI-матрица считает импорты экспортами | P1 | FIX_IMPLEMENTED | `scripts/verify_matrix.sh` + `tests/check_exports.py --list`, 14 контролей selftest |
| IA-010 | Freshness preflight допускает пустую compile database | P2 | FIX_IMPLEMENTED | `IA-010-FRESHNESS.md`, `controls/ia010/ia010-verdict-comparison.txt`, четыре новых негативных контроля свежести в `tests/test_infra_negative.py` |
| IA-011 | Однострочные команды Debian-плана скрывают код выхода матрицы | P2 | FIX_IMPLEMENTED | `IA-011-DEBIAN-COMMANDS.md`, `controls/ia011/rc_control.out` |
| IA-012 | Standalone portability gate принимает нулевую выборку | P2 | FIX_IMPLEMENTED | `IA-012-PORTABILITY-VACUUM.md`, `controls/ia012-before-after.txt`, `controls/ia012/ia012-allowance-incomplete.txt`, контроли вакуума в `tests/test_infra_negative.py` |
| IA-013 | Stack analysis печатает TOTAL/OK при отсутствующем внутреннем кадре | P2 | FIX_IMPLEMENTED | `IA-013-STACK-ANALYSIS.md`, `controls/ia013/stack-before-after-summary.txt` (HEAD rc=0 на 12 корнях, FIXED rc=1 на 459), адаптированный реплей пробы аудитора `controls/ia013/ia013-replay-adapted.py` + `ia013-adapted-replay.txt|.json` (10/10 PASS, свойство сохранено) |
| IA-014 | Публичный SLH-DSA подписывает internal, а не pure FIPS 205 | P1 | FIX_IMPLEMENTED | OQ-1 APPROVED (2026-12-07): `SLH-PURE-FIPS205-VALIDATION.md`, `controls/ia014/` — адаптер на `slh_sign`/`slh_verify` (pure, пустой контекст, без fallback), KAT pure-векторы NIST (signatures NIST-produced, sign совпадает байт-в-байт), негативная кросс-верификация Pure↔Internal на API и уровне ядра, ядра байт-в-байт, матрица 5/5+9/9+UBSan+ASan; 41 pending approval не подтверждены, список повторных CT-проверок в §6.4 |
| IA-015 | `install` не комплектуется лицензиями и уведомлениями | P2 | FIX_IMPLEMENTED | OQ-6 APPROVED: `CMakeLists.txt` ставит LICENSE + THIRD_PARTY_NOTICES.md + 21 оригинальный текст лицензий (kernels — всегда, upstream — при `CRYPTO_FOUNDATION`); гейт `tests/check_install_sdk.py` (CTest `check_install_sdk`, `infra;tier0`) — точный состав + SHA-256; реплей до/после в `controls/ia015/` (4 → 27 файлов; Foundation OFF — 10, без upstream-текстов) |
| IA-016 | TurboSHAKE принимает домен вне RFC 9861 | P2 | FIX_IMPLEMENTED | диапазон D 0x01..0x7F применён (OQ-5 APPROVED): `cf_xkcp.c` (init+oneshot), `cf_xkcp.h`; тесты `test_xkcp.c` — 5 граничных значений + свип всех 256 на обоих путях (1178 checks OK); реплей `controls/ia016/` (HEAD принял 0x80..0xFF — дефект как записан, FIX принял ровно 0x01..0x7F, дайджесты всех принятых D не изменились) |
| IA-017 | Test RNG можно включить в собираемую библиотеку | P3 | FIX_IMPLEMENTED | этап 1: `IA-017-RNG-SHIPPING.md`, `controls/ia017/` (configure rc=1 на запрещённой комбинации). Этап 2 (OQ-7 APPROVED, 2026-12-07): `TEST-RNG-ISOLATION.md`, `controls/ia017/stage2/` — механическая изоляция: `crypto_core` без `CRYPTO_TEST_RNG` всегда, twin `crypto_core_testrng` → только `libcryptolab_testrng.a` (без install/export); гейты `check_globals` (точный allowlist symbol+target, пин-дисциплина) и `check_test_rng_isolation` (compile-db/архивы/образы/install-скрипты, `infra;tier0`) в каждой конфигурации; after-проба: production-архив 114 членов без хуков/состояния; матрица 46/46 + 21/21 + 19/19 + 4/4, негативные контроли в обе стороны |
| IA-018 | Лицензионная атрибуция HACL не соответствует файлам | P2 | FIX_IMPLEMENTED | `IA-018-LICENSE-ATTRIBUTION.md`, `controls/ia018/` (до: rc=1 `LICENSE CLAIM UNSUPPORTED`, после: problems 0; два двусторонних контроля selftest) |

Итог на текущий момент: 18 находок с реализованным исправлением (в этапе 2
закрыты IA-014 по OQ-1 APPROVED, IA-015 по OQ-6 APPROVED, IA-016 по OQ-5
APPROVED и IA-017 по OQ-7 APPROVED).
Ни одна не закрыта как `VERIFIED`: §10 требует
прогона оригинальных репродукций на четырёх конфигурациях, а пока полностью
прогнана только `gcc-release` (плюс `gcc-debug`, `clang-release`, `clang-debug`
для матрицы capability-изменений).

### 1.1. Восстановление приоритетов аудитора (этап 2, §3.1 постановки)

Колонка «Приоритет» выше восстановлена в исходной классификации аудитора
(`12-FINDINGS-REGISTER.md`): P1 — IA-005, IA-007, IA-009, IA-014; P3 — IA-017;
остальные 13 — P2. На этапе 1 шесть строк были переклассифицированы без
решения владельца (IA-001/003/004 подняты до P1; IA-007/009/014 опущены до P2),
и заголовок «4 P1» при этом читался по изменённому набору. Отдельная таблица
переклассификации со статусом `OWNER_DECISION_PENDING` не приводится: новых
доказательств, overturn-ящих серьёзности аудитора, этап 1 не произвёл, а
изменение приоритета не влияет на уже выполненные исправления.

Примечание к IA-008 (снимается при §9-дополнении, регистрируется как NF-08).
Основной проход закрыл IA-008 в `tests/check_exports.py` — файле, который аудит
не называл, — и оставил нетронутыми оба места из формулировки находки
(`check_globals.py`, `check_noalloc.py`). Статус `FIX_IMPLEMENTED` был
преждевременным: находка была воспроизведена на синтетическом big-endian
ELF64/ELF32-объекте ровно в тех двух гейтах — exit 0, `*_OK`, пустой набор
нарушений. Сейчас исправлены именно названные строки, а контрольный набор
покрывает обе оси (класс ELF32/ELF64 и порядок байт), которых раньше не было
вовсе. Противоречие не разрешено «молча»: первоначальная строка статуса была
ошибочной, и это отражено в таблице выше.

## 2. Что изменено

Сводно: 46 изменённых отслеживаемых файла, `+2151 / -454`, плюс два новых
тестовых файла (`tests/foundation/test_refusal_semantics.c` →
`test_foundation_refusal`, `tests/foundation/test_capabilities.c` →
`test_foundation_capabilities`; оба зарегистрированы в `CMakeLists.txt` с метками
`foundation;semantics;tier1`) и этот каталог доказательств. Ядро
`src/kernels/**`, `src/foundation/upstream/**` и все документы аудита не тронуты:
`git status` по этим путям пуст, `check_kernel_integrity` даёт
`188 file(s) byte-identical across 2 baseline(s)`. `include/crypto.h` тронут
только в тексте комментариев (IA-002: описание one-shot/streaming асимметрии
длин); `git diff -U0 include/crypto.h` не содержит ни одной строки кода, а
ABI-проба даёт прежние `sizeof=184 align=8 union_offset=32 count=62`.

Собственный код (обёртки). Колонки механически сняты с diff: «alias» —
добавленные проверки перекрытия областей, «scrub» — изменённые места зачистки,
«cf_fail» — удалённые вызовы хелпера, который зачищал вывод до трансформации.

| Файл | alias | scrub удалено | scrub добавлено | cf_fail | Находки |
|---|---|---|---|---|---|
| `wrappers/aegis/cf_aegis.c` | +1 | 0 | 0 | 0 | IA-001 |
| `wrappers/argon2/cf_argon2.c` | +1 | 6 | 1 | 0 | IA-003, IA-004 |
| `wrappers/bearssl/cf_bearssl.c` | +1 | 1 | 0 | 0 | IA-003, IA-004 |
| `wrappers/blake2/cf_blake2.c` | +5 | 2 | 0 | 0 | IA-001, IA-003, IA-004 |
| `wrappers/blake3/cf_blake3.c` | +5 | 0 | 0 | 0 | IA-004 |
| `wrappers/crc/cf_crc.c` | +3 | 0 | 0 | 0 | IA-004 |
| `wrappers/hacl/cf_hacl_aead.c` | +3 | 1 | 0 | 17 | IA-003, IA-004 |
| `wrappers/hacl/cf_hacl_hash.c` | +1 | 4 | 0 | 0 | IA-003, IA-004 |
| `wrappers/hacl/cf_hacl_keccak.c` | +3 | 9 | 0 | 0 | IA-003, IA-004 |
| `wrappers/hacl/cf_hacl_stream.c` | +6 | 0 | 0 | 4 | IA-003, IA-004 |
| `wrappers/siphash/cf_siphash.c` | 0 | 0 | 0 | 0 | IA-003 (только статус tag_len) |
| `wrappers/xxhash/cf_xxhash.c` | +4 | 0 | 0 | 0 | IA-004 |

Тесты и гейты:

| Файл | Что даёт | Находки |
|---|---|---|
| `tests/check_kernel_integrity.py` | запрет исключения, снимающего надзор (dead exclusion, «исключаю всё», взаимное исключение, сиротский путь), и различие «пусто» / «нет свидетеля» | IA-005, IA-006 |
| `tests/check_globals.py` | COFF-читалка с длинными именами секций (`/4` string table), признак записи `IMAGE_SCN_MEM_WRITE` | IA-007 |
| `tests/check_exports.py` | endian-aware разбор ELF, разделение defined/imported/local/hidden/weak, версия-метаданные, `--list`, контроль обрезанного файла | IA-008, IA-009 |
| `audits/DEBIAN-VALIDATION-PLAN-2026-12-06.md` | команды §3 сохраняют rc матрицы; добавлен отделённый запуск; 3.24; путь shared-артефакта | IA-011 |
| `scripts/verify_matrix.sh` | ABI-строка матрицы спрашивает единственный предикат экспорта, а не пересобирает его `awk`-фильтром; отсутствие разделяемого артефакта и пустое чтение теперь FAIL | IA-009 |
| `CMakeLists.txt` | регистрация `test_foundation_refusal` и `test_foundation_capabilities`; configure-guard для `CRYPTO_TEST_RNG`/`CRYPTO_BUILD_TESTS` | IA-002, IA-003, IA-017 |
| `src/crypto.c` | capability-слова семи записей: `VARIABLE` там, где длина выбирается вызовом, и снятый `RESET` у keyed-BLAKE MAC | IA-002 |
| `include/crypto.h` | только комментарии контракта: где длина фиксируется на `ctx_init`, где окно дискретно | IA-002 |
| `tests/test_crypto.c` | три статических правила в `capability_consistency()` (окно hash ⇔ бит, запрет RESET у MAC, окно MAC ⇔ бит) | IA-002 |
| `tests/foundation/test_capabilities.c` | новый зонд: 377 проверок по 62 записям — бит против указателя, порядок размеров и вопрос библиотеке на обоих концах окна | IA-002 |
| `tests/foundation/test_refusal_semantics.c` | новый зонд: 506 проверок «отказ = ничего не записано» по всему реестру | IA-003 |
| `test_aegis.c`, `test_aes.c`, `test_blake.c`, `test_crc.c`, `test_xxhash.c`, `test_hacl_stream.c` | тесты перекрытий (в т.ч. контекста), снятые до репродукции | IA-001, IA-004 |
| `test_argon2.c`, `test_hacl_hash.c`, `test_hacl_keccak.c` | инвертированные ожидания «отказ должен был обнулить» - «отказ не трогает» | IA-003 |
| `tests/gate_artifacts.py` | пустая или непригодная compile database и нулевой счётчик проверенных пар больше не дают `PREFLIGHT_OK` | IA-010 |
| `tests/check_portability.py` | валидация записей базы и `EMPTY COVERAGE` по трём измерениям покрытия; фильтр объектов по относительному пути | IA-012 |
| `tests/gen_kernel_allowance.py` | `ALLOWANCE_INCOMPLETE` и rc 2 при нуле воспроизведённых единиц, при сбое препроцессинга и при непригодных записях; `--write` в этом случае не выполняется | IA-012 |
| `tests/stack_analysis.py` | статус на корень, вид кадра, производные корни, библиотечный граф без тестовых целей, единая нормализация клон-имён | IA-013 |
| `tests/test_infra_negative.py` | шесть негативных контролей вакуума (свежесть и портативность) | IA-010, IA-012 |
| `tests/verify_foundation.py` | `WITH <exception>` в поле `license` проверяется по тексту импорта; двусторонний selftest | IA-018 |
| `src/foundation/upstream/hacl/FOUNDATION_MANIFEST.json` | поле `license`: MIT / Apache-2.0+MIT вместо несуществующего LLVM-exception (schema RD-14 не тронут) | IA-018 |
| `THIRD_PARTY_NOTICES.md:119` | строка HACL* той же атрибуции | IA-018 |
| `audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` | датированная заметка об исправлении под неверной строкой (сам текст отчёта не переписан) | IA-018 |

## 3. Первопричины (кратко, без пересказа аудитов)

* IA-001/IA-004 — не «забыли одну проверку», а отсутствие единого правила:
  каждый файл решал на месте, что такое допустимый alias. Исправление формулирует
  правило (пишемый span не должен пересекать читаемый; точное совпадение
  `out == in` — единственный разрешённый in-place; контекст вызывающего — такой
  же читаемый span) и применяет его во всех обёртках сразу, иначе через месяц
  появится та же дыра в следующем семействе.
* IA-003 — хелпер `cf_fail()` зачищал вывод на всех путях отказа, включая те,
  где трансформация не запускалась. Первопричина: контракт «nothing is written»
  был понят как «подотчётные байты секрета», а не как «отказ не трогает буфер
  вызывающего». Теперь есть три раздельных правила R-A / R-B / R-C
  (`IA-003-FAILURE-SEMANTICS.md` §1).
* IA-005/IA-006 — один и тот же корень: гейт доверял конфигурации больше, чем
  дереву. Пустое множество файлов трактовалось как «нечего проверять → OK»,
  хотя корректный ответ — «нет свидетеля → FAIL».
* IA-007/IA-008/IA-009 — семейство «разбор формата вместо вопроса форматному
  инструменту»: COFF без длинных имён, ELF с предположением о little-endian,
  и третий предикат экспорта внутри `verify_matrix.sh`, расходившийся с гейтом.
  Во всех трёх случаях исправление не добавляет проверку, а убирает
  самостоятельную интерпретацию бинарного файла.
* IA-002 — метаданные описывали не то, что делает API, а то, с какой записи их
  скопировали: строка capability у keyed-BLAKE MAC перешла из hash-блока вместе
  с `RESET`, которого у MAC быть не может, а `VARIABLE` не появился ни в BLAKE2,
  ни в KMAC, хотя длина тега — параметр вызова. Корень не в пяти записях, а в
  том, что единственный реестровый сверитель сравнивал бит с указателем и никогда
  — бит с окном размеров; поэтому исправление меняет и записи, и правило, и
  добавляет поведенческий зонд, который спрашивает библиотеку, а не реестр.
* IA-018 — описание лицензии описывало другую лицензию: формулировка переехала из
  upstream-репозитория целиком (у HACL* в README стоит Apache-2.0 WITH
  LLVM-exception), а импортированные байты несут MIT и Apache-2.0/MIT. Корень —
  отсутствие связи между полем `license` и содержимым импорта: ни один гейт его
  не читал. Исправление наводит связь и добавляет проверку только той формы,
  которая реально обещает дополнительное разрешение (`WITH <exception>`).
* IA-010/IA-012/IA-013 — одно семейство «вердикт без покрытия»: решение
  выводилось из списка найденных проблем, поэтому ноль проверенных единиц,
  ноль разобранных объектов или ноль воспроизведённых препроцессов читались как
  «чисто». Исправление в каждом случае добавляет нижний порог того, без чего
  вердикт не выносится, и не меняет ни одного правила поиска.

## 4. Прогнанные регрессии

| Что | Результат |
|---|---|
| `ctest` в `build-matrix-win/gcc-release` | 43/43 PASS (счёт до регистрации `test_foundation_capabilities` по IA-002; после — 44/44, см. последнюю строку) |
| `test_foundation_refusal` | `checks=506 fails=0`, 19 NOTE |
| `check_kernel_integrity.py` (гейт) | OK, 188 файлов, 2 baseline |
| `check_kernel_integrity.py --selftest` | OK, 16 контролей |
| `check_exports.py --selftest` | OK, 14 контролей |
| `check_infra_negative`, `check_globals`, `check_exports` (ctest) | PASS |
| Репродукция аудитора `main_failure_alias.c` | проиграна: см. `controls/replay/ia003-failure-alias.txt` |
| Репродукция аудитора `main_oom_probe.c` | проиграна: см. `controls/replay/ia003-oom-probe.txt` |
| Репродукция аудитора `main_rng_shipping.py` | проиграна: configure rc=1, `controls/ia017/repro/` |
| Инвентарь зачисток | PRE 14 / POST 30 / NEVER 110, всего 154 (`controls/scrub-inventory.txt`) |
| IA-010: HEAD против FIXED на четырёх стаджированных деревьях | HEAD `PREFLIGHT_OK` везде; FIXED FAIL на вакууме и непригодных записях, PASS на корректном дереве |
| IA-012: HEAD против FIXED на трёх деревьях | вакуум: PASS - FAIL `EMPTY COVERAGE`; запись без исходника: `KeyError` - FAIL; allowance: rc 0 - rc 2 |
| IA-013: `stack_analysis.py` на `build-matrix-win/gcc-stack` | HEAD rc 0 (`STACK_ANALYSIS_OK`, 12 корней); FIXED rc 1 (`STACK_ANALYSIS_FAIL`, 459 корней: 453 OK, 6 INCOMPLETE) |
| `test_infra_negative.py` | `INFRA_NEGATIVE_OK`, включая шесть новых контролей вакуума |
| IA-018: `verify_foundation.py` до правки метаданных | rc=1, `FOUNDATION_PROBLEM hacl: LICENSE CLAIM UNSUPPORTED` |
| IA-018: `verify_foundation.py` после правки | rc=0, 13 компонентов / 170 закреплённых файлов, problems 0 |
| IA-018: `verify_foundation.py --selftest` | PASS, включая два новых контроля исключения-без-текста |
| IA-017: запрещённая комбинация опций | configure rc=1 (`controls/ia017/negative-configure.log`) |
| IA-017: sanctioned (RNG ON, tests ON) | configure rc=0, `ctest -N` = 41 в `build-m-testrng` на момент этапа 1 (реестр тогда ещё не содержал трёх поздних регистраций; живой счёт today — 44, сверка `controls/ia017/ctest-registries-2026-12-06.txt`), `test_rng_fail`/`test_differential` на месте |
| IA-017: production (RNG OFF) | configure rc=0 |
| IA-002: репродукция аудитора `main_contract_cases.c` на HEAD-архиве | 7 расхождений, `controls/ia002/main_contract_cases-head.txt` |
| IA-002: тот же зонд на исправленном дереве | `ALL_CONTRACT_CASES_PASS`, `controls/ia002/main_contract_cases-fixed.txt` |
| IA-002: реестровый зонд аудитора на HEAD | `controls/ia002/main_registry_probe-head.txt` |
| IA-002: реестровый зонд аудитора после правки | `controls/ia002/main_registry_probe-fixed.txt` |
| IA-002: матрица из 62 записей (`test_foundation_capabilities`) | `checks=377 fails=0 notes=9`, `controls/ia002/capability-matrix.txt` |
| IA-002: матрица на HEAD-описателях | 9 FAIL, `controls/ia002/capability-matrix-head.txt` |
| IA-002: negative control (`test_crypto` с новыми правилами против реестра HEAD) | `TEST_CRYPTO_FAIL=7`, `controls/ia002/test_crypto-negative-control.txt`; там же прогон HEAD-чекера на HEAD-реестре (`ALL_PASS`) — слепота гейта до правки |
| IA-002: сводка изменённых capability-слов | 7 записей, `controls/ia002/ia002-registry-caps-diff.txt` |
| IA-002 смежное: `test_foundation_refusal` на clang до `_Alignas(64)` | 10 FAIL (§5.9), `controls/ia002/harness-ctx-align-before-clang.txt` |
| IA-002 смежное: тот же тест после правки харнесса | `checks=506 fails=0`, `controls/ia002/harness-ctx-align-after-clang.txt` |
| `ctest` в четырёх конфигурациях матрицы после правки capability | 44/44 PASS в каждой (`gcc-release`, `gcc-debug`, `clang-release`, `clang-debug`) |
| `ctest` в `gcc-testrng` и `clang-ubsan` | 44/44 PASS в каждой. Внимание: состав четвёрок различается — в `gcc-testrng` 44 = 44 релизных − `check_globals` − `check_exports` + `test_rng_fail` + `test_differential` (`CMakeLists.txt:1249,1276` вычёркивают оба инфра-гейта при `CRYPTO_TEST_RNG`); сверки живых реестров от 2026-12-06, эталон — `controls/ia017/ctest-registries-2026-12-06.txt` (этап 2) |
| `ctest` в `clang-asan` | 44/44 PASS при санкционированном окружении (`ASAN_OPTIONS=allocator_may_return_null=1` + каталог `clang_rt.asan_dynamic-x86_64.dll` на PATH, как в `scripts/verify_matrix.sh:308,301`); без них — 26 ложных отказов окружения, не кода |
| `ctest` в `gcc-stack` | 44/45: `stack_analysis` FAIL на шести HKDF-корнях (`cf_Hacl_HKDF_expand_sha2_*`, кадр `dynamic`) — задокументированный честный FAIL ужесточённого гейта (пункт 7 §5, OQ-8); HKDF в remediation не менялись |
| ABI: список экспортов shared-DLL gcc против clang | идентичен: ровно `crypto_get_alg`, `crypto_get_algorithms` |
| ABI: `check_exports` на `gcc-release/shared/cryptolab.dll` | rc=0 |
| Foundation OFF (`CRYPTO_FOUNDATION=OFF`, gcc-release-shape) | configure+build OK, `ctest` 17/17 PASS (реестр из 4 PQ-записей без Foundation; «62-ID» в предыдущей редакции строки было ошибкой — 62 возможны только при Foundation ON) |
| Повтор всех локально воспроизводимых репродукций аудитора (§10.15) | `controls/replay/REPLAY-RESULTS.md`: 5 python-скриптов + 5 C-проб + демо IA-011 + сверка метаданных IA-018; производство и аудиторские артефакты не изменялись |

## 4.1. Повтор репродукций аудитора (§10.15)

Все реплеи выполнены в стадированной копии `audits/independent-2026-12-06/reproductions`
(`.scratch/c12/repro`), аудит-каталог не изменён; сводка с интерпретацией —
`controls/replay/REPLAY-RESULTS.md`, сырые логи — там же (`py-*.log`,
`probe-*.txt`, `ia011-pipeline-demo.txt`, `ia018-license-claims.txt`).

Ключевые исходы:

* IA-007/008/010/012 — в собственном харнессе аудитора
  (`main_object_controls.py`) гейты после правки ловят то, что пропускали:
  mutable global в секции с длинным именем, BE-ELF глобалы и `malloc`,
  пустую compile database (`PREFLIGHT_FAIL=2` вместо NOTE-only PASS).
* IA-005 — `main_gate_controls.py` падает на прежнем assert
  `not bypass and bypass_count == 13`: расширенный baseline с
  `excludes=('src/kernels',)` больше не проходит молча. Ожидаемый
  пост-фиксный исход.
* IA-017 — `main_rng_shipping.py` останавливается на configure rc=1
  (`CRYPTO_TEST_RNG=ON requires CRYPTO_BUILD_TESTS=ON`).
* IA-003/001/002 — C-пробы: `preserved=0 → 1`, OOM `changed=32 → 0`,
  `AES out_equals_key=0 → -1`.
* IA-014/015/016 — выводы проб идентичны зафиксированным: поведение трёх
  находок, заблокированных решением владельца, не менялось.
* IA-011 — однострочник Debian-плана локально не воспроизводится;
  механизм (pipeline скрывает rc) продемонстрирован `ia011-pipeline-demo.txt`.
* IA-013 — скрипт `main_stack_controls.py` упирается в дрейф API
  ужесточённого гейта (`parse_call_graph` теперь возвращает пару); свойство
  IA-013 подтверждено живым FAIL на HKDF-корнях и
  `controls/ia013/stack-before-after-summary.txt`. Адаптированная копия
  проба-скрипта аудитора — `controls/ia013/ia013-replay-adapted.py`
  (оригинал в аудите не тронут): та же конструкция (кадр 8208 байт с
  `.su`-записью вне дерева, `dynamic,bounded`-запись, саморекурсия),
  прогнана на копии HEAD-анализатора
  (`stack_analysis_HEAD.py` = `git show HEAD:tests/stack_analysis.py`,
  SHA-256 в JSON) и на текущей; 10/10 проверок PASS
  (`ia013-adapted-replay.txt|.json`): HEAD — TOTAL 48/OK rc=0, запись
  `dynamic,bounded` не разбирается, рекурсия без маркера; FIXED — кадр
  назван, `INCOMPLETE`/`STACK_ANALYSIS_FAIL` rc=1, запись разбирается и
  помечается `uncertain`, рекурсия помечается. Минимальные адаптации
  (распаковка пар/4-кортежа, раскладка `<target>.dir/`, пути вывода)
  задокументированы в докстринге и JSON.

Прогнаны все 8 конфигураций матрицы, Foundation OFF, install-состав SDK,
список экспортов shared-DLL, реплеи §10.15; оставшееся — Debian-специфичное
(полный `verify_matrix.sh`, dudect-добор SLH) и решения владельца (§8).

## 5. Наблюдения, которых нет в реестре аудитора

Сняты во время работы; категоризация всех десяти позиций по §14 постановки —
`CANDIDATES.md` §16.1 (контрактные двусмысленности, дефекты харнесса,
TOOL_LIMITATION, EXPECTED_BEHAVIOR).

1. `*written` при отказе: BearSSL-обёртки требуют ненулевой указатель, HACL
   допускают NULL; обнуление `*written` до трансформации нигде не описано.
2. XOF с нулевой длиной: часть implementations возвращает OK, часть
   OUTPUT_TOO_SMALL — контракт не различает «нулевой запрос» и «нет места».
3. `max_tag_size = SIZE_MAX / 8` и `max_data_size = SIZE_MAX` в описателях —
   sentinel-значения, которые нельзя отличить от реального лимита (§ IA-002).
4. AEGIS принимает только замкнутое множество тегов {16, 32}, capability при
   этом не объявляет дискретность.
5. `crypto_test_rng_count()` накопительный: без сброса между операциями даёт
   ложно-зелёные счётчики (поймано на IA-017-подобном сценарии).
6. В `CRYPTO_TEST_RNG`-сборке из ctest unregister-ятся `check_globals` и
   `check_exports` (`CMakeLists.txt:1249`, `:1276`), хотя соседний комментарий
   (`:1270–1271`) обещает infra-проверки в любой конфигурации. Проверено дважды
   и на живом дереве 2026-12-06 (`controls/ia017/ctest-registries-2026-12-06.txt`):
   в текущем `gcc-testrng` 44 теста и ноль упоминаний этих двух; цифра «41» из
   этапа 1 — снимок промежуточного реестра `build-m-testrng`, у которого
   отсутствовали ещё три поздние регистрации; расхождение «41 против 44» —
   артефакт поколений реестра, а не изменение поведения unregister. Причина не
   в обёртках, а в том, что test RNG легально вносит mutable global state;
   закрытие требует либо точечного исключения (расширение allowlist - вопрос
   владельца), либо записанного статуса «гейт неприменим». Решение получено
   (OQ-7 APPROVED): точечные allowlist-исключения, привязанные к символам и
   test-целям; реализация — этап 2. До неё код не менялся.
7. Шесть HKDF-корней (`cf_hacl_hkdf_sha256/384/512_derive` и `..._expand`) идут
   через `cf_Hacl_HKDF_expand_sha2_*` с кадром вида `dynamic`; статической меры
   для них у метода нет. После ужесточения гейта это честный FAIL, а не
   замалчивание (см. IA-013 §5). Этап 2 (OQ-8): исследование
   `HKDF-STACK-INVESTIGATION.md` — граница 5264-5936 байта доказана аналитически
   при `info_len ≤ 4096`; INCOMPLETE анализатора корректен.
   Состояние на 2026-12-08: OQ-8 реализован утверждённым вариантом C+
   (`STACK-BOUND-PROOF-MODEL.md`); шесть корней классифицируются как
   `CONTRACT_BOUNDED` при действующих посылках — FAIL заменён не молчанием,
   а проверяемым условием.
8. `stack_analysis` регистрируется в ctest только при `CRYPTO_STACK_USAGE=ON`
   (`CMakeLists.txt:1244`), поэтому в четырёх конфигурациях матрицы он не
   запускается; отдельное дерево `build-matrix-win/gcc-stack` проигнано вручную.
9. Смежная находка (не из аудита, а из прогона на clang): `test_foundation_refusal`
   на `clang-release` падал на `xxh3-64`/`xxh3-128` с `rc = -1` в `ctx_init`.
   Причина — в харнессе, а не в библиотеке: буфер контекста был объявлен как
   `union { long double align; unsigned char raw[…]; }`, что даёт 16-байтное
   выравнивание на MinGW GCC и только 8-байтное на clang для Windows, тогда как
   `CF_XXH3_CTX_ALIGN = 64` (`src/foundation/wrappers/xxhash/cf_xxhash.h:59`), а
   обёртка правомерно отказывает на невыровненной памяти
   (`cf_xxhash.c:280` → `CRYPTO_ERR_INVALID_ARG`). То есть гейт ловил своё
   собственное допущение. Исправлено заменой типа-ключа на явное
   `_Alignas(64)` в `tests/foundation/test_refusal_semantics.c` и в новом
   `tests/foundation/test_capabilities.c`; поведение библиотеки не менялось, она
   права. Проверка: до правки 10 FAIL, после — `checks=506 fails=0`. До этого
   момента контракт «регистр объявляет `context_alignment`, харнесс его
   соблюдает» нигде не проверялся — проверка появилась только как следствие
   этого падения.
10. **NF-HKDF-01** (этап 2, OQ-8 §1.4/§4.4): kernel-side VLA
    `text[tlen + infolen + 1]` в трёх `Hacl_HKDF_expand_sha2_*` не имеет
    верхней границы на уровне ядра (`infolen` — `uint32_t`); вся ограниченность
    кадра держится на единственной проверке `cf_hacl_kdf.c:157`
    (`CF_HACL_KDF_INFO_LIMIT`) валидационного слоя. Единственные вызовы ядер —
    `cf_hacl_kdf.c:86-108`. При удалении/обходе этой проверки или добавлении
    вызова ядер мимо валидации `.su`-записи ядер не меняются — гейт этого не
    заметит. Это архитектурное свойство, а не дефект анализатора; закрытие
    возможно механической проверкой границы только вариантом C §5
    (`HKDF-STACK-INVESTIGATION.md`) и требует решения владельца.
    2026-12-08: владелец утвердил C+, реализация — `STACK-BOUND-PROOF-MODEL.md`.
    Находка закрыта механически: посылки доказательства (хэши ядра/обёртки/
    заголовка, значение и guard макро-лимита, точное равенство множества
    вызывающих, запрет непрямого вызова/взятия адреса) при любом нарушении
    дают INCOMPLETE, а не PASS (контроли `c02`–`c08b`). Остаток, зафиксированный
    честно: ядро по-прежнему принимает `uint32_t infolen` без собственной
    проверки — это свойство upstream, не правится; и статус не `VERIFIED`
    до независимой проверки.

## 6. Регистр решений владельца (§11)

| # | Вопрос | Что блокирует | Рекомендация |
|---|---|---|---|

Этап 2: владелец утвердил все одиннадцать вопросов (постановка этапа 2,
2026-12-06). Статус реализации каждого отслеживается в
`OWNER-DECISIONS-IMPLEMENTATION.md`; по мере выполнения строки ниже
дополняются отметкой.

| OQ-1 | SLH-DSA: pure vs internal (IA-014) | публичное поведение и реестровый контракт | нужно решение; менять единолично нельзя — **РЕАЛИЗОВАНО** (APPROVED; см. `SLH-PURE-FIPS205-VALIDATION.md`: pure FIPS 205 с пустым контекстом через штатный `slh_sign`/`slh_verify` ядра, registry ID и ABI сохранены, fallback и автопереключение исключены, KAT regen с NIST provenance, 41 pending approval не подтверждены) |
| OQ-2 | Семантика `*written` при отказе и допустимость NULL | IA-002/IA-003, ABI-безопасность | унифицировать как «отказ ⇒ 0, NULL разрешён» — **РЕАЛИЗОВАНО** (см. `WRITTEN-CONTRACT-MATRIX.md`: 15 функций в 6 обёртках, алиас-проверка `written` до записи нуля, NULL разрешён; реестровый проб в `test_refusal_semantics` — 897 checks OK) |
| OQ-3 | Статус XOF с нулевой длиной | IA-002/IA-003 | OK с `written = 0` — **РЕАЛИЗОВАНО** (см. `XOF-ZERO-LENGTH-VALIDATION.md`; `written` в xof_ops отсутствует, нулевая длина = OK без записи) |
| OQ-4 | Открывать ли capability «дискретные размеры тега» | IA-002 | только вместе с правкой записей реестра — **ПРОЕКТ ПОДГОТОВЛЕН, РЕШЕНИЕ ОЖИДАЕТСЯ** (см. `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.1/§3.10/§4.1: множество {16,32} AEGIS невыразимо диапазоном [16..32]; в модели-предложении выражается формой SET; ABI не менялся) — **НАПРАВЛЕНИЕ УТВЕРЖДЕНО ВЛАДЕЛЬЦЕМ 2026-12-08 (D1, `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`); конкретный ABI — на отдельное утверждение, см. `FINAL-PUBLIC-API-DESIGN.md`** |
| OQ-5 | TurboSHAKE: запрещать ли D вне 01..7F (IA-016) | ранее принятые нестандартные входы станут отклоняться; обратная совместимость | запрещать в общей валидации обёртки, upstream не трогать — **РЕАЛИЗОВАНО** (cf_xkcp.c init+oneshot, свип 256 значений, реплей IA-016 в `controls/ia016/`) |
| OQ-6 | Устанавливать ли лицензии и notices в install tree (IA-015) | состав поставляемого SDK, атрибуция dual-license | устанавливать LICENSE + THIRD_PARTY_NOTICES + тексты upstream-лицензий — **РЕАЛИЗОВАНО** (`CMakeLists.txt` install rules с условием `CRYPTO_FOUNDATION`, гейт `check_install_sdk`, матрица ON/OFF × static/shared зелёная, реплей IA-015 в `controls/ia015/`; Linux runtime не проверялся — нет Linux-хоста, записано в REPLAY.md) |
| OQ-7 | Точечное исключение RNG-глобалов в check_globals или запись «гейт неприменим» (§5.6) | расширение allowlist гейта | записанный статус, а не молчаливый unregister — **РЕАЛИЗОВАНО** (см. `TEST-RNG-ISOLATION.md`: точный allowlist «символ+цель» с пин-дисциплиной в `check_globals` + механическая изоляция объектных наборов и гейт `check_test_rng_isolation`; гейты не отключаются ни в одной конфигурации) |
| OQ-8 | Объявлять ли числовой лимит стека на операцию и что делать с HKDF (IA-013) | в контракте нет ни бюджета, ни статуса для `dynamic`-кадров | лимит в контракт не объявлялся (запрет OQ-8) и не объявлен; исследование выполнено, затем реализован утверждённый вариант C+ — **РЕАЛИЗОВАНО, ЖДЁТ НЕЗАВИСИМОЙ ПРОВЕРКИ** (см. `HKDF-STACK-INVESTIGATION.md`: граница 5264-5936 байта на шести корнях при `info_len ≤ 4096`; и `STACK-BOUND-PROOF-MODEL.md`: механизм условно доказанных границ — три доказательства `cf_Hacl_HKDF_expand_sha2_*`, десять проверяемых посылок (вид `.su`, профиль машины, хэши источников, значение макро, guards, замыкание вызывающих, запрет непрямого вызова), статусы `STATIC/COMPILER/CONTRACT_BOUNDED` и области `internal-chain`/`full-examined-path`; контроли `stack_bound_controls` 38/38 во всех конфигурациях; ядра/upstream/ABI не изменялись; NF-HKDF-01 закрыта механически с записанным остатком) |
| OQ-9 | Какой grant предлагается downstream для мультилицензионных компонентов (IA-018; HACL, argon2, blake3, siphash) | юридическая квалификация поставки, объём notices | матрица составлена по фактическим текстам — **ВЫПОЛНЕНО** (см. `COMPONENT-LICENSE-MATRIX.md`: все 4 ядра + 13 Foundation + 3 test-only + IETF-данные; per-file SPDX-перепись; 4 однозначно неверных элемента NOTICES исправлены — sntrup «Public domain/CC0»→public domain, mldsa grant сужен был до Apache-2.0, blake3 dual→tri с LLVM-exception, blake2 tri-option; неоднозначность фразы krml «Apache 2.0 and MIT» и slhdsa-c «ISC-only текст при tri-SPDX» — вопросы владельцу, не интерпретированы молча; гейт check_install_sdk зелёный после правок) |
| OQ-10 | BLAKE2 streaming: добавлять ли в публичный `hash.ctx_init`/`mac.ctx_init` аргумент длины выхода (IA-002) | переменный выход в streaming-пути недоступен из публичного API: `ctx_init` фиксирует `digest_size`/`tag_size`, и более короткий `ctx_finalize` даёт `INVALID_ARG` там, где one-shot проходит; обёртки и ядра менять нельзя без этого решения | без изменения ABI не решается; зафиксировано как NOTE в `test_foundation_capabilities` и как текст в `include/crypto.h` — **ПРОЕКТ ПОДГОТОВЛЕН, РЕШЕНИЕ ОЖИДАЕТСЯ** (см. `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.5/§3.4/§4.1: универсальный `ctx_init_ex(ctx, vals, count)` вместо BLAKE2-специфичного аргумента; 2 стадии AT_OPERATION/AT_INIT в одной модели; ABI не менялся) — **НАПРАВЛЕНИЕ УТВЕРЖДЕНО ВЛАДЕЛЬЦЕМ 2026-12-08 (D1); конкретный ABI — на отдельное утверждение** |
| OQ-11 | Область применимости `CRYPTO_CAP_VARIABLE`: распространять ли правило «окно ⇒ VARIABLE» на AEAD/KDF/PBKDF и вводить ли бит дискретного множества (IA-002, связан с OQ-4) | семантика реестра: сейчас правило проверяется только для hash и MAC; у AEAD замкнутое множество тегов {16, 32} при отсутствии окна, у KDF/PBKДF sentinel-максимумы | применить правило ко всем семействам и описать дискретность отдельным битом — иначе оставить как есть и записать в документации — **ПРОЕКТ ПОДГОТОВЛЕН, РЕШЕНИЕ ОЖИДАЕТСЯ** (см. `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.6-1.8/§3.13/§4: полный инвентарь 62 ID живым дампом, форма+стадия+режим вместо одного перегруженного бита, sentinel-политика как отдельный вопрос владельцу §9; ABI не менялся) — **НАПРАВЛЕНИЕ УТВЕРЖДЕНО ВЛАДЕЛЬЦЕМ 2026-12-08 (D1); конкретный ABI — на отдельное утверждение** |

Ничего из перечисленного не реализовано молча: на этапе 1 в коде поведение
оставлено как было, различия видны как NOTE-строки зонда. На этапе 2
реализация идёт только по утверждённым владельцем вопросам; формально
меняющие принимаемые входы правки этапа 1 ограничиваются IA-017: там
заблокированная находкой комбинация опций README уже объявляла ошибочной, а
направление fixes в самом аудите не оговаривалось решением владельца.

Также отдельно: 41 ожидающая approval позиция SLH (threat model) не
подтверждалась, M2 формально не закрывался.

### 6.1 Финализационные решения владельца (2026-12-08)

Постановка финализации утвердила D1–D9
(`audits/OWNER-DECISIONS-FINAL-2026-12-08.md`). Синхронизация строк выше:
OQ-4/OQ-10/OQ-11 — направление модели принято в объём v1.0 (D1), конкретный
ABI по-прежнему требует отдельного утверждения и не реализован; OQ-9 —
неоднозначности лицензий разрешены консервативной политикой D4; вопросы
CANDIDATES §9 закрыты так: OQ-12 входит в модель D1 (представление лимита —
параметрической таблицей, без отдельного поля вне ABI-решения), **OQ-13 —
CLOSED как дубль уже реализованного OQ-3 (D2)**, OQ-14 — закрыт отказом от
32-битных целей по D3. SLH-approval остаются pending до решения владельца по
пакету D5. Функциональный код этими решениями не менялся.

## 7. Ограничения доказательной базы

* Половина измерений сделана на одной конфигурации (`gcc-release`, Windows,
  MinGW-w64). Утверждения «тесты зелёные» относятся к ней.
  По IA-011 и IA-017 это компенсируется полнотой их репродукций: оба сценария —
  конфигурационный и оболочечный — прогнаны заново целиком (`controls/ia011/`,
  `controls/ia017/`), а не через юнит-тест одной конфигурации.
* Зонд отказов не покрывает KEM и SIGN: эти операции не принимают длину
  выхода, поэтому «capacity-отказ» для них неопределим. Это не дыра исправления,
  но и не покрытие.
* R-C (OOM ничего не пишет) доказан разбором `core.c` (аллокация до
  `initial_hash`) и теперь также пробой аудитора: реплей
  `main_oom_probe.c` (`--wrap=malloc`, gcc-release) даёт
  `changed=0 zero=0` (`controls/replay/probe-main_oom_probe.txt`).
* Sentinel-максимумы описателей (наблюдение 3) по-прежнему не проверяются как
  валидация: IA-002 фиксирует их как NOTE в `test_foundation_capabilities`, а
  не как разрешающее или запрещающее поведение.
* IA-002: «до» получено подменой объекта в архиве
  (`.scratch/ia002/libcryptolab_head.a`, состав members проверен `ar t`), а не
  отдельным деревом сборки. Это корректно для метаданных реестра, потому что
  изменены только литералы capability-слов, но это доказательство слабее полной
  HEAD-сборки: остальное содержимое архива во всех прогонах общее.
* Исходные репродукции гейтов проиграны после исправления
  (`controls/replay/`, §4.1) — это снимает прежнее ограничение
  «только собственные negative controls». Само ограничение остаётся
  для IA-011 (Debian-однострочник) и словесных репродукций IA-010/012/013,
  у которых нет скрипта аудитора: их свойство подтверждено HEAD-против-FIXED
  стаджированных деревьев и живым поведением гейтов в реплеях.
* `stack_analysis` в текущем виде завершается FAIL: это не регрессия сборки, а
  непокрытая оценка стека для шести HKDF-корней. В матрицу она не входит
  (нужен `CRYPTO_STACK_USAGE=ON`), поэтому 44/44 остаются корректными.

## 8. Что нужно для закрытия

1. Прогнать восемь конфигураций матрицы, Foundation OFF, install-состав,
   список экспортов shared-DLL. Сделано 2026-12-06: 44/44 × 6
   (gcc-release, gcc-debug, clang-release, clang-debug, gcc-testrng,
   clang-ubsan), clang-asan 44/44 при санкционированном окружении,
   gcc-stack 44/45 с задокументированным честным FAIL на HKDF (OQ-8);
   Foundation OFF 17/17; экспорты gcc/clang shared-DLL идентичны.
   Полный `scripts/verify_matrix.sh` целиком — Debian-специфичное.
2. Проиграть остальные 16 репродукций, каждую — до/после, в
   `controls/replay/`. Сделано 2026-12-06: все локально воспроизводимые
   реплеи выполнены в стадированных копиях, до/после сведены в
   `controls/replay/REPLAY-RESULTS.md`; IA-011 (Debian-однострочник) —
   механизм продемонстрирован локально, сама команда остаётся за Debian.
3. IA-002: сверить capability и лимиты всех 62 записей реестра с доступным API.
   Сделано: статическая часть — три новых правила в `capability_consistency()`
   (`tests/test_crypto.c`), поведенческая — `tests/foundation/test_capabilities.c`
   (377 проверок по 62 записям). Остаток вынесен в OQ-10 и OQ-11, не как дыра
   проверки, а как нерешённая семантика.
4. IA-006…IA-013, IA-015…IA-018: investigation → fix → regression по §4
   постановки. Сделано (волны R1–R4, §9; статусы — в §1, три находки
   заблокированы решением владельца).
5. Только после 1–4 переводить статусы в `VERIFIED`; сейчас для этого нет базы.

## 8. Финальная батарея этапа 2 (2026-12-07)

Свежая полная батарея §15: 9 конфигураций пересобраны и перепрогнаны —
GCC/Clang × Debug/Release 47/47, gcc-testrng 49/49 (гейты без unregister),
clang-asan 47/47 (санкционированное окружение; первый прогон без рантайма —
27 loader-отказов 0xc0000135, не код), clang-ubsan 47/47, gcc-stack 47/48
(единственный FAIL — задокументированный честный stack_analysis на 6 HKDF-корнях,
OQ-8), Foundation OFF 20/20, install SDK зелёный везде, экспорт-листы shared-DLL
GCC/clang идентичны. Репродукции аудитора свежим прогоном: все дельты —
реализованные решения (OQ-2 written=0, IA-014 pure-8 значений, IA-016 D≥0x80),
остальное байт-в-байт; гейт-контроли и IA-013-реплей PASS.
Полная запись: `REMEDIATION-STAGE2-VERIFICATION.md`; логи:
`controls/stage2-battery/`. ABI: `sizeof=184 align=8 count=62` (не менялся).

## 9. Батарея реализации варианта C+ (2026-12-08, OQ-8)

Механизм условно доказанных границ (`STACK-BOUND-PROOF-MODEL.md`) реализован
поверх этапа 2; единственная ранее остававшаяся красная строка матрицы
закрыта не ослаблением гейта, а проверяемым доказательством. Все деревья
матрицы переконфигурированы (правка `CMakeLists.txt` добавила тест
`stack_bound_controls`) и перепрогнаны целиком:

| конфигурация | результат |
|---|---|
| gcc-release / gcc-debug / clang-release / clang-debug / clang-ubsan | 48/48 PASS (было 47, +1 контроль) |
| clang-asan | 48/48 PASS при каталоге рантайма ASan на PATH; первый прогон без него — 27 loader-отказа `clang_rt.asan_dynamic-x86_64.dll`, окружение, не код |
| gcc-testrng | 50/50 PASS |
| foundation-off | 21/21 PASS |
| gcc-stack | 49/49 PASS; `stack_analysis` зелёный: `STACK_ANALYSIS_OK 462 root(s) bounded (CONTRACT_BOUNDED=6, STATIC_BOUNDED=456)` |

Суммы HKDF-корней 5344/5264/968/5920/5840/1528/5936/5856/1528 побайтово
совпали с §3 расследования; fail-closed демо с пустым набором доказательств
даёт `INCOMPLETE=6`, rc 1 (`controls/oq8/stack-analysis-no-proofs.txt`).
IA-013-реплей адаптированным скриптом — PASS (API-совместимость сохранена).
Контроли: 38 проверок, 0 отказов; полный набор сценариев §8 задания — в
таблице модели. Логи: `controls/oq8/`. Ядра (`src/kernels/**`), Foundation
upstream и публичный ABI в этом этапе не изменялись (`git status` чист по
этим путям; diff `include/crypto.h` относится к этапу 2 и в OQ-8 не трогался).
Независимой проверки не было — статус `FIX_IMPLEMENTED`, не `VERIFIED`.
