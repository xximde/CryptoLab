# OQ-7 — механическая изоляция test-RNG (IA-017, этап 2)

РЕШЕНИЕ ВЛАДЕЛЬЦА: УТВЕРЖДЕНО (этап 2, приложение §9). Реализовано 2026-12-07.
Статус IA-017: причина устранена механически, прогнаны регрессии и негативные
контроли в обе стороны; исходная репродукция аудитора воспроизведена до правки
и закрыта после (см. §7). Статус `VERIFIED` по правилам §12 не присваивается до
Debian-прогона (§16), поэтому в реестре остаётся `FIX_IMPLEMENTED` с
этап-2-доказательствами.

## 1. Постановка и исходное состояние

Этап 1 закрыл IA-017 только configure-защитой: комбинация
`CRYPTO_TEST_RNG=ON` + `CRYPTO_BUILD_TESTS=OFF` отвергается на configure
(`controls/ia017/negative-configure.log`). Но в санкционированной сборке с
test-RNG (`CRYPTO_BUILD_TESTS=ON`, `CRYPTO_TEST_RNG=ON`) до этапа 2
состояние оставалось неприемлемым: production-именованный архив
`static/libcryptolab.a` содержал объект `random.c.obj`, скомпилированный с
`CRYPTO_TEST_RNG`, и потому нес в себе все семь hook-функций
`crypto_test_rng_*` и все семь санкционированных глобальных символов
состояния `crypto_rng_*`:

```
controls/ia017/stage2/before-archive-probe.txt
 member random.c.obj/ hooks: ['crypto_test_rng_fail_next',
   'crypto_test_rng_fail_after', 'crypto_test_rng_clear_faults',
   'crypto_test_rng_count', 'crypto_test_rng_set_seed',
   'crypto_test_rng_set_pattern', 'crypto_test_rng_system']
 state: ['crypto_rng_fail_pending', 'crypto_rng_fail_after',
   'crypto_rng_calls', 'crypto_rng_test_mode', 'crypto_rng_pattern_mode',
   'crypto_rng_test_state', 'crypto_rng_pattern_byte']
 members total: 97
```

Постановка OQ-7 (приложение §9, дословные требования, на которых построено
решение): продакшн-артефакты всегда используют системный RNG и не содержат
ни детерминированного test-RNG, ни seed-хуков, ни тестового изменяемого
состояния; тестовые артефакты однозначно идентифицируются, никогда не
подменяют production-цели, никогда не устанавливаются как production SDK,
не входят в production export-наборы; при различающихся compile definitions
используются отдельные CMake-цели и отдельные объектные наборы; гейты
`check_globals`/`check_exports` не отключаются из-за test-RNG — production
цели всегда проверяются; точечные allowlist-исключения только «конкретный
символ + конкретная тестовая цель», никаких префиксных и whole-TU
исключений; механическая проверка: наличие/отсутствие символов test-RNG,
изменяемое тестовое состояние, compile definitions, члены архивов,
принадлежность объектов, содержимое установленного SDK, невозможность
установить тестовую библиотеку production-путями установки.

## 2. Дизайн: разделение объектных наборов

Ключевое правило, зафиксированное в `CMakeLists.txt:663-666`:
**`crypto_core` компилируется без `CRYPTO_TEST_RNG` в любой конфигурации** —
в том числе в санкционированной test-RNG сборке.

| цель | что это | когда существует | несёт `CRYPTO_TEST_RNG`? |
|---|---|---|---|
| `crypto_core` | production OBJECT-библиотека | всегда | **никогда** |
| `crypto_core_testrng` | двойник `crypto_core`: те же `CRYPTO_CORE_SOURCES` + определение | только `CRYPTO_BUILD_TESTS AND CRYPTO_TEST_RNG` | да |
| `crypto` / `crypto_shared` | production static/shared | всегда | нет (объекты только из `crypto_core`) |
| `crypto_testrng` | STATIC-архив: `crypto_core_testrng` + те же `CRYPTO_ALL_OBJECTS` (ядра, Foundation, sntrup-общие объекты) | только test-RNG конфигурация | да (только в `crypto_core_testrng` объектах) |

Свойства `crypto_testrng` (`CMakeLists.txt:731-780`):

- `OUTPUT_NAME cryptolab_testrng`, `ARCHIVE_OUTPUT_DIRECTORY static/` —
  архив называется `libcryptolab_testrng.a`, ни одного production-имени;
- **никаких `install()`-правил** для него нет вовсе — единственный путь
  попасть в установленный SDK отсутствует по построению;
- **никакого export-набора** (`EXPORT …`) у него нет — нельзя экспортировать
  и нельзя подлинковать через установленный CMake-пакет;
- `target_link_libraries(crypto_testrng PUBLIC bcrypt)` на Windows —
  перенос зависимостей, как у production `crypto`;
- общие объекты ядер/Foundation не пересобираются: `CRYPTO_TESTRNG_OBJECTS`
  получается из `CRYPTO_ALL_OBJECTS` заменой `$<TARGET_OBJECTS:crypto_core>`
  на `$<TARGET_OBJECTS:crypto_core_testrng>` — значит, байт-идентичность
  ядер не затронута, а Twin-архив отличается от production ровно одним
  объектным набором.

Потребители (`CMakeLists.txt:881-925`): ровно три тестовых набора, которым
хуки нужны по смыслу, линкуются с `crypto_testrng`:
`test_rng_fail`, `test_differential`, и `test_foundation_rng` (последний —
только при `CRYPTO_TEST_RNG`; при выключенном RNG линкуется production
`crypto`, что проверено матрицей §5). Все остальные тесты линкуются с
production `crypto` и не имеют доступа к хукам.

Заголовок `include/random.h` объявляет семь hook-функций только под
`#ifdef CRYPTO_TEST_RNG`. Тестовые TU сохраняют определение для получения
объявлений (они — harness, не поставляются; проверка аллокаций для них
остаётся строгой, runtime-правила неприменимы по таблице классификации
`check_noalloc`). Production-код видит заголовок без объявлений хуков —
случайный вызов хука из библиотечного кода стал бы ошибкой компиляции.

## 3. Гейты

### 3.1 `check_globals` с точечным allowlist

Гейт зарегистрирован **безусловно** (в любой конфигурации, включая RNG OFF
и Foundation OFF; `CMakeLists.txt:1349-1361`) — отключать его из-за test-RNG
запрещено постановкой. В test-RNG конфигурациях ему передаётся
`tests/test_rng_allowlist.json`:

- схема `test-rng-globals-allowlist@1`, единственное правило привязано к
  цели `crypto_core_testrng.dir` (raw-имя каталога объекта в дереве сборки)
  и перечисляет ровно семь санкционированных символов состояния;
- совпадение — **точное** по символу и по цели: глобал с тем же префиксом в
  другом каталоге не оправдывается; посторонний символ в
  `crypto_core_testrng.dir` не оправдывается;
- пины владельца: каждый пин для просканированной цели обязан совпасть хотя
  бы с одним фактическим попаданием — «устаревший» пин (символ исчез из
  кода) это FAIL, а не тихое уменьшение покрытия;
- цель отсутствует в дереве (например, RNG OFF — двойник не собирается) —
  пин помечается dormant-NOTE в выводе, FAIL это не снижение;
- файл allowlist отсутствует или не разбирается — жёсткий FAIL;
- без флага `--allowlist` гейт работает в строгом режиме без исключений
  (так его запускают все прочие сценарии).

Семь санкционированных символов — статические переменные `random.c` под
определением: `crypto_rng_fail_pending`, `crypto_rng_fail_after`,
`crypto_rng_calls`, `crypto_rng_test_mode`, `crypto_rng_test_state`,
`crypto_rng_pattern_mode`, `crypto_rng_pattern_byte`. Это и есть тот
«изменяемый глобал», который `check_globals` обязан был бы запретить в
production-объекте; теперь он легален только внутри объектов
`crypto_core_testrng.dir` и только поимённо.

### 3.2 `check_exports`

Без изменений и безусловно: ровно два экспорта (`crypto_get_alg`,
`crypto_get_algorithms`). Хуки не экспортируются ни production
статикой/динамикой, ни установкой.

### 3.3 `check_test_rng_isolation` (новый гейт, `infra;tier0`)

`tests/check_test_rng_isolation.py`. Перед любым анализом — preflight
свежести `gate_artifacts.fail_stale` (stale-дерево = FAIL, режима
«проанализировать всё равно» нет). Проверки:

1. **Compile definitions** (по `compile_commands.json`): определение
   `-DCRYPTO_TEST_RNG` обязано присутствовать в записях, чей выход лежит в
   `crypto_core_testrng.dir`, и обязано отсутствовать в записях
   `crypto_core.dir`. Это закрывает класс «определение улетело не в ту цель».
2. **Двойник**: каталог `crypto_core_testrng.dir` существует тогда и только
   тогда, когда конфигурация санкционирована (`CRYPTO_TEST_RNG` и
   `CRYPTO_BUILD_TESTS` из CMakeCache, с опцией перекрытия).
3. **Production-архив** (`static/libcryptolab.a` и соотв. `.lib`): парсинг
   GNU ar, у каждого члена собираются определённые символы (COFF, при
   неудаче ELF); ни один хук `crypto_test_rng_*` и ни один символ
   `crypto_rng_*` не определён.
4. **Динамические образы** (все найденные в дереве `MZ`/ELF-образы;
   import-библиотеки пропускаются с записью): экспортируется ровно два
   публичных символа (через `check_exports.parse_exports`), и таблица
   символов образа не содержит запрещённых имён хуков/состояния.
5. **Test-архив**: в санкционированной конфигурации
   `static/libcryptolab_testrng.a` обязан существовать и обязан определять
   **все** семь хуков и все семь символов состояния (полный набор — не
   подмножество); в несанкционированной обязан отсутствовать.
6. **Install-скрипты**: рекурсивный обход `cmake_install*.cmake` в дереве:
   ни одного имени testrng-артефакта (`libcryptolab_testrng`,
   `cryptolab_testrng`, `crypto_testrng`) и ни одного вызова `export()`.
   Регекс — по имени артефакта, не по подстроке «testrng» в путях
   (имя дерева сборки `build-m-testrng` само по себе не нарушение).

Маркер успеха `CHECK_TEST_RNG_ISOLATION_OK`, отказа `CHECK_TEST_RNG_ISOLATION_FAIL=n`,
stale-preflight `CHECK_TEST_RNG_ISOLATION_STALE=1`.

Ограничение, зафиксированное в docstring гейта: MinGW `ar` хранит имена
членов как голые базовые имена (`random.c.obj`, без пути), поэтому
принадлежность объекта доказывается **содержимым символов + записью
compile_commands.json**, а не путём члена архива.

### 3.4 `check_install_sdk` — сторона установки

Гейт дважды закрывает вопрос «может ли test-библиотека попасть в SDK»:
точная классификация допустимого набора файлов (библиотеки, заголовок,
лицензии — больше ничего) плюс явный запрет любого файла с `test` в имени
(`check_install_sdk.py:237-243`). Прогон на production-дереве
(TESTS=OFF): `checks=13 fails=0`.

### 3.5 Configure-защита (этап 1)

`CRYPTO_TEST_RNG=ON` + `CRYPTO_BUILD_TESTS=OFF` отвергается на configure:
санкционированное состояние не может существовать без тестовых целей, и не
может остаться в tree без них. Свидетельство:
`controls/ia017/stage2/negative-configure-rng-tests-off.log` (rc=1).

## 4. Расследование `crypto_test_rng_count()`

Постановка требовала выяснить, может ли накопительный счётчик вызовов RNG
дать ложный PASS от устаревшего значения. Устройство (контракт, а не
совпадение реализации): `crypto_test_rng_count()` считает вызовы **с
последнего переключения режима** (`crypto_test_rng_set_seed`,
`crypto_test_rng_set_pattern`, `crypto_test_rng_system`,
`crypto_test_rng_clear_faults` сбрасывают счётчик вместе с состоянием
fault-армирования).

Аудит всех assert-ов по счётчику в трёх hook-наборах:

- `tests/test_rng_fail.c`: каждое утверждение по `count()` вооружается
  собственным `set_seed`/`set_pattern` непосредственно перед операцией —
  строки 145-148 (keygen = 3), 151-154 (encaps = 1), 157-160 (decaps = 0),
  196-203 (retry-loop, счётчик = 2 на второй итерации), 218-221 (SLH
  keygen = 1), 239-242 (sign = 0), 248-251 (verify = 0); договорённость
  документирована комментарием в самом тесте (строки 234-237) после того,
  как первый прогон поймал накопление счётчика между блоками;
- `tests/test_differential.c` и `tests/foundation/test_foundation_rng.c`:
  аналогично — каждое сравнение счётчика preceded сбросом.

Вывод: ни одно утверждение не опирается на счётчик, накопленный предыдущей
операцией; класс «stale counter ⇒ false PASS» исключён. Гейт
`check_test_rng_isolation` от счётчика вообще не зависит (он смотрит
символы и определения, а не поведение), т.е. даже гипотетическая ошибка в
счётчике не ослабляет изоляцию.

## 5. Матрица верификации

Прогон 2026-12-07, деревья этого чекаута. Все логи сохранены в
`controls/ia017/stage2/`.

| # | Foundation | CRYPTO_TEST_RNG | Дерево | Что прогнано | Результат | Свидетельство |
|---|---|---|---|---|---|---|
| 1 | ON | ON | `build-m-testrng` | полный ctest | **46/46** | `ctest-matrix-foundation-on-rng-on.log` |
| 2 | OFF | ON | `build-testrng` | полный ctest | **21/21** | `ctest-matrix-foundation-off-rng-on.log` |
| 3 | OFF | OFF | `build-off` | полный ctest | **19/19** (тесты + все гейты, включая `check_install_sdk` и `check_test_rng_isolation`) | `ctest-matrix-foundation-off-rng-off.log` |
| 4 | ON | OFF | `build-m-gcc-rel` | `check_globals`, `check_exports`, `check_test_rng_isolation`, `test_foundation_rng` | **4/4** (в полном прогоне конфигурации `test_foundation_rng` линкуется с production `crypto`) | `ctest-matrix-foundation-on-rng-off.log` |
| 5 | — | OFF | `build-prod-oq7` (TESTS=OFF) | `check_test_rng_isolation` standalone; `check_install_sdk` | `CHECK_TEST_RNG_ISOLATION_OK` (rc=0); `checks=12 fails=0`, Foundation OFF | `prod-tree-isolation.log`, `prod-tree-install-sdk.log` (дерево после прогонов убрано — scratch; (ранее в этой же главе был также отмечен прогон SDK на Foundation-ON дереве: `checks=13 fails=0`, лог не сохранялся, что не влияет на вывод — оба результата fails=0)) |
| 6 | — | ON+TESTS=OFF | `build-neg-oq7` | configure | **rc=1** — отвергнуто | `negative-configure-rng-tests-off.log` |

В конфигурации 1 три hook-набора подтверждены против twin-архива:
`test_rng_fail` (6-й в реестре), `test_differential` (7-й),
`test_foundation_rng` (9-й) — Passed. Все гейты изоляции зелёны во всех
четырёх конфигурациях ctest.

Примечание о регистрации: `check_test_rng_isolation` зарегистрирован внутри
блока `CRYPTO_BUILD_TESTS` (как и остальные ctest-записи); на дереве без
тестов он прогоняется standalone (строка 5) — configure-защита делает
комбинацию «без тестов, но с test-RNG» невозможной, так что на production
дереве гейту нечего проверять, кроме чистоты production-артефактов, что он
и делает.

## 6. Негативные контроли

### 6.1 Контроли `check_infra_negative` (регистрируются в ctest, блок OQ-7)

Allowlist `check_globals` (обе стороны):

| контроль | сценарий | ожидание |
|---|---|---|
| `tg_ok` | 7 санкционированных символов в `crypto_core_testrng.dir`, флаг передан | PASS, вывод «excused 7» |
| `tg_ok` (без флага) | то же дерево, allowlist не передан | FAIL по `crypto_rng_calls` — строгий режим не ослаблен |
| `tg_cross` | тот же символ в `crypto_core.dir` | FAIL — привязка к цели точная |
| `tg_extra` | `crypto_rng_evil` в `crypto_core_testrng.dir` | FAIL — посторонний символ не оправдан |
| stale pin | пин с исчезнувшим символом | FAIL «stale allowlist pin» |
| dormant | пин для цели, отсутствующей в дереве | PASS + NOTE |
| missing | файл allowlist отсутствует | FAIL «allowlist file not found» |

Изоляция (`stage_rng_tree` строит минимальное дерево с cache,
compile_commands.json, архивами, install-скриптом):

| контроль | сценарий | ожидание |
|---|---|---|
| `rng_good` | корректное санкционированное дерево | PASS (+ PREFLIGHT NOTE) |
| `rng_hooks` | хук определён в production-архиве | FAIL «defines forbidden symbol» |
| `rng_define` | `-DCRYPTO_TEST_RNG` на записи `crypto_core.dir` | FAIL «PRODUCTION DEFINITION» |
| `rng_missing` | санкционировано, twin-архива нет | FAIL «test archive is missing» |
| `rng_offwin` | несанкционировано, twin-архив существует | FAIL «outside a sanctioned» |
| `rng_leak` | install-скрипт упоминает testrng-артефакт | FAIL «name the test artifact» |
| `rng_off` | несанкционированное чистое дерево | PASS |

Оба блока выполняются в ctest (`check_infra_negative` зелёна во всех
конфигурациях матрицы) и standalone (`INFRA_NEGATIVE_OK`).

### 6.2 Реальный инцидент как позитивное доказательство

При прогоне матрицы гейт `check_test_rng_isolation` **FAIL-ил** на дереве
`build-testrng` (скретч от 2026-11-26): в нём остались устаревшие
артефакты до-переименования — `shared/libcrypto.dll` с хуками в таблице
символов и каталоги `CMakeFiles/crypto.dir`,
`CMakeFiles/crypto_foundation_common.dir`. Это ровно класс случайной
поставки, который гейт обязан ловить: production-именованный образ с
test-RNG-содержимым. Regenerable scratch-состояние удалено, дерево
пересобрано — 21/21. Инцидент задокументирован здесь как свидетельство
работоспособности проверки 3.3-4; в счёт результата он не входит (артефакт
устаревшего скретча, не текущего кода).

## 7. Свидетельства before/after

`controls/ia017/stage2/after-archive-probe.txt` — тот же inline-пробник, что
снял before-состояние (§1), на пересобранном `build-m-testrng`:

```
build-m-testrng/static/libcryptolab.a          (production, 114 членов)
  ни один член не определяет ни одного хука crypto_test_rng_*
  и ни одного символа crypto_rng_*
build-m-testrng/static/libcryptolab_testrng.a  (twin, 114 членов)
  member random.c.obj hooks: [все 7 хуков]
  state: [все 7 санкционированных символов]
```

Исходная репродукция аудитора (IA-017): зонд `main_rng_shipping_probe.c`
показывает, что production-именованная библиотека отвечает на
`crypto_test_rng_set_seed` детерминированным потоком — до правки PASS
(хук присутствовал), после правки линковка зонда против
production `static/libcryptolab.a` не может разрешить
`crypto_test_rng_set_seed` (символ отсутствует в архиве), что и есть
механическое доказательство закрытия: тестовый seed-хук недоступен из
production-артефакта на уровне линковки, а не только по обещанию.

## 8. Ограничения и дисклоужеры

1. **Имена членов архива.** MinGW `ar` хранит члены как голые базовые имена
   без пути, поэтому «член X принадлежит ядру/обёртке Y» доказывается
   содержимым символов + записью `compile_commands.json`, а не путём члена.
   Для ELF-деревьев (Debian) пути сохраняются, но гейт сознательно не
   опирается на них и на Windows.
2. **PE-ветка исполнена, ELF-ветка реализована, но не исполнена.** Все
   прогоны этой главы — Windows (PE/COFF). Парсер ELF-символов в гейте
   покрывает Linux-сценарии и покрыт негативными контролями, но живой
   Linux-прогон остаётся Debian-плану (§16).
3. **Регистрация гейта изоляции.** Гейт зарегистрирован в ctest внутри
   блока `CRYPTO_BUILD_TESTS`; на дереве без тестов он запускается
   standalone (лог в §5 строка 5). Комбинация «TESTS=OFF + RNG=ON»
   отвергается configure-защитой, поэтому дерево без тестов не может
   содержать санкционированное состояние в принципе.
4. **Динамическая библиотека.** `crypto_shared` собирается из тех же
   объектов `crypto_core` и никогда не несёт определения; гейт сканирует
   каждый динамический образ в дереве (экспортируется ровно два символа +
   запрет запрещённых имён в symtab), import-библиотеки пропускаются
   осознанно (это не образы). На этом хосте DLL-сценарий проверен живьём.
5. **Свежесть дерева.** Preflight `gate_artifacts` обязателен: stale-дерево
   — FAIL без режима «анализировать всё равно». Инцидент §6.2 показывает,
   зачем: устаревший скретч-артефакт был бы ложнозелёным носителем хуков.
6. **Отсутствие смягчений check_noalloc.** Harness-объекты (тесты) по-прежнему
   проверяются на аллокации; twin-объекты `crypto_core_testrng` — это
   библиотечные (own-класс) объекты, для них аллокации запрещены как и для
   `crypto_core`; смягчение таблицы классификации не потребовалось.
7. **Счётчик как контракт.** Поведение `crypto_test_rng_count()` —
   накопление с последнего переключения режима — зафиксировано
   комментариями в самих тестах; смена этого контракта потребует ревизии
   всех assert-ов по счётчику (перечислены в §4).

## 9. Изменённые файлы

| файл | изменение |
|---|---|
| `CMakeLists.txt` | определение `crypto_core` без `CRYPTO_TEST_RNG` (:663-666); блок twin+archive (:731-780); линковка трёх hook-наборов с `crypto_testrng` (:881-925); безусловная регистрация `check_globals`/`check_exports`/`check_test_rng_isolation` (:1349-1410) |
| `tests/check_globals.py` | `--allowlist`: строгая загрузка пина (target = raw `<имя>.dir`, символы точные), stale-пин = FAIL, dormant-цель = NOTE, отсутствие файла = FAIL |
| `tests/test_rng_allowlist.json` | **новый**: пин семи санкционированных символов к `crypto_core_testrng.dir` |
| `tests/check_test_rng_isolation.py` | **новый** гейт (`infra;tier0`): preflight свежести, compile definitions, twin-dir, архивы, динамические образы, install-скрипты |
| `tests/test_infra_negative.py` | блок OQ-7: 7 allowlist-контролей + 7 изоляционных (§6.1) |
| `audits/remediation-2026-12-06/controls/ia017/stage2/` | before/after-пробы архивов, логи матрицы, лог негативного configure, логи production-дерева |

Не изменялись: `src/kernels/**`, `src/foundation/upstream/**`,
`src/random.c`/`src/random.h` (сам код test-RNG не тронут — изменена только
схема сборки и гейты), исходные документы аудита.

## 10. Вердикт

- **IA-017**: причина закрыта механически — test-RNG состояние существует
  только в объектах `crypto_core_testrng`, которые попадают только в
  `libcryptolab_testrng.a`, у которой нет ни install-правил, ни export-набора,
  ни production-имени; пять независимых слоёв проверки (configure-защита,
  compile-db, архивы, динамические образы, установка) + негативные контроли
  в обе стороны + реальный пойманный инцидент. Репродукция аудитора после
  правки: линковка зонда с production-архивом не разрешает seed-хук.
  Статус в реестре: `FIX_IMPLEMENTED` с этап-2 доказательствами
  (`VERIFIED` — после Debian-прогона §16).
- **OQ-7**: РЕАЛИЗОВАНО. Каждый пункт постановки §9 приложения закрыт
  явно: отдельные цели/объектные наборы (§2), прод-артефакты всегда
  системный RNG (§7, after-проба), гейты не отключены и усилены (§3),
  точечный allowlist symbol+target с пин-дисциплиной (§3.1), механические
  проверки всех перечисленных в постановке поверхностей (§3.3, §3.4),
  расследование счётчика (§4), реплей IA-017 + негативные контроли новых
  вариантов случайной поставки (§6, §7).
