# Стадия 5 / RD-13: воспроизводимая Debian-инфраструктура — план прогона

Дата: **2026-12-06**. Нормативная база: `AGENTS.md`,
`audits/OWNER-DECISIONS-RD-2026-12-05.md` (включая пополнение 2026-12-06 по
D-5/D-8), `scripts/verify_matrix.sh`.

## 0. Честная рамка этого документа

**Ни один прогон на Linux на этой машине не выполнялся.** Хост — Windows
(MinGW GCC 16.2 + LLVM clang 23.1.5), WSL/Docker/Podman отсутствуют. Всё, что
ниже про Debian, — это (а) команды, которые там надо выполнить, (б) оценки,
пересчитанные из замеров на Windows, и (в) перечень вопросов, которые Debian-прогон
обязан решить, потому что на Windows они нерешаемы в принципе. Никакой строки
«на Debian тоже зелёный» здесь нет и быть не может до фактического прогона.

Единственный способ проверить утверждение этого плана — выполнить §3 и сравнить
вывод с §4.

## 1. Предварительные требования

`scripts/verify_matrix.sh` — POSIX `sh` (dash-совместим), не bash. Проверки
зависимостей внутри скрипта делают `FATAL: …not found` и код возврата 2, а не
тихое урезание сюиты.

```sh
sudo apt-get update && sudo apt-get install -y build-essential cmake ninja-build python3 git binutils
```

Что нужно для чего:

- `build-essential` — `gcc` (ветка `gcc-*`) и `binutils`-`objdump`/`nm`;
- `cmake` ≥ 3.20 и `ninja-build` — генератор в скрипте жёстко `-G Ninja`;
- `python3` — все гейты (`tests/*.py`) написаны на чистом stdlib, зависимостей
  из pip нет;
- `git` — **обязательно**: `tests/check_kernel_integrity.py` сверяет
  `src/kernels/` с baseline-коммитом `1efa11b8312e…` через `git ls-tree`/
  `git cat-file`. Клон должен содержать историю; экспорт исходников (tarball,
  `git archive` без `.git`, копирование дерева) даёт
  `KERNEL_INTEGRITY_FAIL … is not reachable in this checkout` и код 2. Это
  сознательный fail-closed: отсутствие свидетеля не засчитывается как совпадение;
- `binutils` (`objdump`, `nm`, `readelf`) — объектный слой
  `check_portability`, `check_exports`, `check_static_link`, `check_globals`,
  `stack_analysis`.

Опционально, для ветки clang: `sudo apt-get install -y clang`. Если clang нет,
`clang-*` конфигурации честно пишут `NOT RUN (compiler clang missing)` и сводка
даёт `MATRIX_FAIL` — не `PASS`.

Проверка окружения одной строкой:

```sh
sh -c 'for t in cmake ninja python3 git objdump nm readelf gcc clang; do printf "%-8s %s\n" "$t" "$(command -v $t || echo MISSING)"; done'
```

Клон (история обязательна):

```sh
git clone <url-of-CryptoLab> ~/cryptolab && cd ~/cryptolab && git log --oneline -1 1efa11b8312e60f02375396acf7016cabd7659e7
```

Вторая команда должна напечатать коммит; если `fatal: bad object` — история
обрезана и `check_kernel_integrity` пройдёт не может.

## 2. Что именно собирает матрица

Восемь конфигураций (`CONFIGS_ALL` в скрипте), все с `CRYPTO_FOUNDATION=ON` и
`CRYPTO_BUILD_TESTS=ON`, все с `CMAKE_EXPORT_COMPILE_COMMANDS=ON` — последнее
обязательно, потому что `tests/check_portability.py` судит по фактически
записанным флагам, а не по тексту файлов:

| id | компилятор | build type | дополнительный флаг CMake |
|---|---|---|---|
| `gcc-debug` | gcc | Debug | — |
| `clang-debug` | clang | Debug | — |
| `gcc-release` | gcc | Release | — |
| `clang-release` | clang | Release | — |
| `clang-ubsan` | clang | Debug | `-DCRYPTO_SANITIZE_UNDEFINED=ON` |
| `clang-asan` | clang | Debug | `-DCRYPTO_SANITIZE_ADDRESS=ON` |
| `gcc-stack` | gcc | Release | `-DCRYPTO_STACK_USAGE=ON` |
| `gcc-testrng` | gcc | Release | `-DCRYPTO_TEST_RNG=ON` |

Плюс две проверки API/ABI (`abi-gcc-release`, `abi-clang-release`): install в
префикс, линковка стороннего C17-потребителя статически и динамически,
совпадение вывода обоих бинарей, и перечисление экспортируемых символов
`nm -D`/`readelf` (контракт — ровно `crypto_get_alg`,
`crypto_get_algorithms`).

Гарантии, вокруг которых построен скрипт (это не комментарии, а поведение):

- каждое дерево создаётся заново; ошибка подготовки останавливает прогон
  (решение 6) — гейт не может прочитать объекты от старой сборки;
- перед любым вердиктом выполняется preflight `tests/gate_artifacts.py`, и его
  FAIL рвёт конфигурацию;
- ничего не считается прошедшим, если не выполнялось: `NOT RUN` — отдельный
  статус в `summary.tsv`;
- `BUILD_ROOT` под `.scratch/` запрещён жёстким `die`: гейт портативности
  исключает объекты с компонентом `.scratch` в пути, и его вердикт стал бы
  вакуумным.

## 3. Команды

Все — однострочные, готовым окружением переменных; каталоги создаёт скрипт.

### 3.1 Полный прогон (рекомендуемый основной результат)

```sh
cd ~/cryptolab && CRYPTOLAB_REPO=~/cryptolab JOBS="$(nproc)" CTEST_TIMEOUT=900 sh scripts/verify_matrix.sh 2>&1 | tee matrix-full.log
```

Ожидаемый финал: строка `MATRIX_OK` и таблица, где все 8 `ctest rc=0` и две
`abi-*  PASS`.

### 3.2 Быстрый срез (первая проверка окружения, ~2–3 мин)

```sh
cd ~/cryptolab && CONFIGS="gcc-release clang-release gcc-debug clang-debug" JOBS="$(nproc)" sh scripts/verify_matrix.sh 2>&1 | tee matrix-quick.log
```

### 3.3 Только санитайзеры (там, где реально работает LSan)

```sh
cd ~/cryptolab && CONFIGS="clang-ubsan clang-asan" JOBS="$(nproc)" sh scripts/verify_matrix.sh 2>&1 | tee matrix-san.log
```

На Linux `ASAN_OPTIONS` по умолчанию включает `detect_leaks=1`; на хостах без
LSan-бэкенда скрипт убирает это значение сам, потому что там запрос на проверку
утечек фатален для каждого теста (см. §6.4). Если утечка найдётся — это находка
сюиты, а не настройка: менять `ASAN_OPTIONS` можно только по решению владельца и
с записью в отчёт.

### 3.4 Отдельные гейты на уже собранном дереве

```sh
cd ~/cryptolab && python3 tests/check_kernel_integrity.py . && python3 tests/check_kernel_integrity.py --selftest .
cd ~/cryptolab && python3 tests/check_portability.py build/gcc-release
cd ~/cryptolab && python3 tests/check_portability.py --selftest build/gcc-release
cd ~/cryptolab && python3 tests/verify_sha256.py .
cd ~/cryptolab && python3 tests/check_noalloc.py build/gcc-release/CMakeFiles
cd ~/cryptolab && python3 tests/check_globals.py build/gcc-release/CMakeFiles
cd ~/cryptolab && python3 tests/check_exports.py build/gcc-release
cd ~/cryptolab && python3 tests/check_static_link.py build/gcc-release
cd ~/cryptolab && python3 tests/test_infra_negative.py
```

(Перед §3.4 дерево должно быть собрано; самый дешёвый способ — `CONFIGS="gcc-release"`
из §3.2.)

### 3.5 Один гейт через CTest (без ручного вызова скрипта)

```sh
cd ~/cryptolab && ctest --test-dir build-matrix/gcc-release -R "check_kernel_integrity|check_portability" --output-on-failure
```

`BUILD_ROOT` по умолчанию — `$REPO/build-matrix`; id конфигурации — подкаталоги.

## 4. Артефакты прогона

Всё пишется в `RESULTS_DIR` (по умолчанию `$REPO/results/<host>-<utc>/`, где
`host` — `uname -s`-`uname -m`, например
`linux-x86_64-20261207T101500Z`):

```
toolchain.txt        host, libc, cmake, ninja, python, objdump, nm, gcc, clang,
                     HEAD репозитория и флаг «dirty»
run.log              плоский журнал того, что печаталось на консоль
summary.tsv          строка на каждую конфигурацию и на каждую abi-проверку:
                     id | PASS|FAIL|NOT RUN | пояснение (имена упавших тестов)
<config>/configure.log
<config>/build.log
<config>/preflight.log   вывод gate_artifacts.py (свежесть артефактов)
<config>/ctest.log       полный вывод ctest, включая пофамильный список гейтов
prefix-<config>/     установочное дерево для abi-проверки
abi… / <config>/consumer.c, link_static.log, link_shared.log,
                     consumer_static.txt, consumer_shared.txt
```

`toolchain.txt` нужен потому, что вердикты гейтов воспроизводимы только вместе с
тем, чем их получили: в частности, `check_portability` закрепляет дайджесты
участков по препроцессированному виду, а его формирует конкретный
препроцессор (см. §6.3).

Что следует приложить к отчёту: `summary.tsv`, `toolchain.txt`, `ctest.log`
каждой упавшей конфигурации и целиком `abi-*`-файлы. Логи сборки
прикладывать не нужно, если конфигурация не падала на configure/build.

## 5. Оценки времени и ресурсов

Измерено на этом Windows-хосте (12 потоков, `JOBS=12`), пересчёт на Debian —
грубый, поэтому дан с запасом:

| конфигурация | configure+build | ctest |
|---|---|---|
| gcc-debug | 16 с | 39.69 с (41 тестов) |
| clang-debug | 5 с | 31.54 с |
| gcc-release | 8 с | 39.03 с |
| clang-release | 5 с | 34.05 с |

Отсюда: одна конфигурация ≈ 40–60 с, полный прогон из 8 конфигураций плюс две
ABI-проверки ≈ **6–10 минут** на 4–8-ядерной машине; на 2 ядрах — умножить на
число потоков `JOBS` грубо до **20–30 минут**. `ctest`-часть даёт 41 тест, из
которых самые дорогие — `test_crypto`, `check_portability` (полный препроцесс 139
единиц трансляции) и `stack_analysis`; `CTEST_TIMEOUT=900` на тест оставлен с
тройным запасом против худшего замеренного (~40 с).

Диск: ~16–17 МБ на дерево сборки, 8 деревьев + префиксы install ≈ **200 МБ**
на `build-matrix/` и **~0,5 МБ** на `results/` (замер: 237 КБ на 4 конфигурации).
Память: сборка одним TU ≤ ~300 МБ; на 2 ГБ RAM ставьте `JOBS=2`.

Если нужно уложиться в несколько минут, срез §3.2 покрывает GCC/Clang Debug+
Release и все гейты, но не санитайзеры и не `stack_analysis`; RD-13 в полном
виде требует все восемь.

## 6. Что именно должен решить Debian-прогон

### 6.1 ELF-ветки property-гейтов

`check_exports.py`, `check_static_link.py`, `check_noalloc.py`, `check_globals.py`
содержат разбор ELF наряду с COFF. На этом хосте они прошли только по COFF
(замер: `checked 139 objects (coff 139, elf 0, unknown 0)`), то есть **ELF-парсер
ни разу не выполнялся**. Проверка: в `ctest.log` строки `check_noalloc` и
`check_static_link` должны показать `elf N` с N > 0 при нуле `unknown`. Если
появится `unknown N` — это дефект гейта, а не поставки, и он не «проглатывается».

### 6.2 Путь `getrandom()` в `src/random.c`

`src/random.c:182-246` — Linux-ветка (`SYS_getrandom`, цикл по `EINTR`, скраб
всего буфера при отказе). На Windows она не компилируется (`#elif
defined(__linux__)`, иначе `#error "unsupported platform"`), значит ни один
замеренный здесь тест её не выполнял. Что смотреть:

- `test_rng` / `test_rng_fail` и `check_noalloc` в `gcc-*`/`clang-*` должны
  пройти;
- отдельная проверка отказа источника энтропии (подмена `SYS_getrandom`) на этом
  хосте невозможна; если владелец хочет именно её — это отдельная задача,
  а не часть RD-13.

### 6.3 Дайджесты участков ядра против другой версии препроцессора

Пин `tests/PQ_KERNEL_ASM_ALLOWANCE.json` (200 участков в 8 файлах) построен по
препроцессированному виду и потому теоретически зависит от того, как
препроцессор разворачивает заголовки `cryptoint`. Проверено здесь: GCC 16.2 и
clang 23.1.5 дают **одинаковый** набор (200/8, `problems: 0` в
`build-found` и в `build-m-clang-rel`). Версия GCC на Debian-машине не
проверена. Диагноз при расхождении:

```sh
cd ~/cryptolab && python3 tests/check_portability.py build-matrix/gcc-release 2>&1 | grep -E "KERNEL ASM" | head -20
```

Сообщение печатает путь, номер строки и нормализованный шаблон участка, поэтому
видимо, что именно разошлось. Правильное действие — доложить владельцу.
**Неправильное**: перегенерировать пин под Debian или снять контроль. Ни то, ни
другое не допускается без отдельного решения, иначе разрешение перестаёт быть
привязанным к зафиксированному состоянию ядер (правило 6 брифа).

### 6.4 Санитайзеры

На этом хосте LeakSanitizer отсутствует физически, и `detect_leaks=1` там — не
«просто не сработает», а фатально: ASan печатает `detect_leaks is not supported
on this platform` и выходит с ошибкой, из-за чего все 23 нативных теста
configuration `clang-asan` падали с rc 0xc0000135-подобным исходом, ничего не
говоря о библиотеке. Скрипт теперь строит `ASAN_OPTIONS` по платформе:
`allocator_may_return_null=1` везде, `detect_leaks=1` только там, где LSan есть,
и в Windows-прогоне пишет в лог явный NOTE о том, что утечки не проверялись.
Явное значение `ASAN_OPTIONS` из окружения по-прежнему имеет приоритет.

Вторая платформенная деталь того же ряда: динамическая ASan-библиотека clang на
Windows лежит в `-print-resource-dir`/lib/…/windows и не находится загрузчиком
сама по себе; `verify_matrix.sh` определяет её через `san_runtime_dir()` и
дописывает в `PATH` только на время `ctest`. На Debian этого не нужно (статический
`libclang_rt.asan` либо путь через `LD_LIBRARY_PATH`), но строка
`sanitizer runtime directory …` в логе — доказательство, что тесты действительно
выполнялись под ASan, а не «проскакивали» без него.

### 6.5 ABI-проверка: что требует Windows и что не потребует Debian

Репетиция вскрыла три вещи, которые касаются только hand-written потребителя на
MinGW (на Debian ни одна не проявляется):

- статический потребитель обязан явно линковать ОС-библиотеку генератора
  случайных чисел: `-lbcrypt`, иначе `undefined reference to BCryptGenRandom` из
  `src/random.c`. В CMake это делает `target_link_libraries(crypto PUBLIC bcrypt)`
  (CMakeLists.txt:666), то есть контракт корректен; не хватает его только в
  сырой командной строке. На Linux `getrandom()` живёт в libc, поэтому скрипт
  добавляет `-lbcrypt` исключительно по `uname`, и debian-строка матрицы остаётся
  честной сама по себе;
- lld-link не находит mingw-импортную библиотеку по `-lcryptolab` (ищет
  `cryptolab.lib`), поэтому потребитель линкуется по явному пути к артефакту;
  имена артефактов тоже расходятся (`cryptolab.dll` + `libcryptolab.dll.a`
  против `libcryptolab.so.0.1.0`), и `abi_check` выбирает их по платформе;
- набор экспортов читается из самого артефакта: `nm -D`/`readelf` для ELF и
  таблица `.edata` через `objdump -p` для PE (`shared_exports()`). Если ни один
  инструмент не дал символов, это пишется как NOTE, а не как пустой PASS.

Отдельно: потребитель собирается с теми же флагами драйвера, с какими
конфигурировалось дерево (`flags_of`). Без `--target=x86_64-w64-mingw32` clang на
этом хосте линкует потребитель под другой ABI, и `abi-clang-release` падает на
`___chkstk_ms` — не из-за библиотеки, а из-за того, что проверка сравнивает
несовместимые артефакты.

### 6.6 Прерванный фоновый прогон: как читать такие строки

Первая фоновая репетиция дала `clang-release FAIL` с 21 упавшим тестом, включая
гейты. Причина — не библиотека: в это же время в том же `BUILD_ROOT` был запущен
другой прогон, и его `prepare_tree` удалил дерево `clang-release` на середине
чужого `ctest`. Кроме того, в момент правок скрипт был прочитан «наживо» и умер на
фантомном синтаксическом ошибке в строке, которой в файле нет. Практический вывод
для Debian-прогона: один `BUILD_ROOT` — один прогон за раз; итоговая таблица этого
документа получена одиночным прогоном
`results/mingw64_nt-10.0-26300-x86_64-20261206T091029Z`. Для таких случаев
`verify_matrix.sh` теперь дописывает в `summary.tsv` строку `NOT RUN` на каждую
выбранную конфигурацию без результата, а `die()` пишет `FATAL:` и в `run.log`, и в
таблицу: оборванный прогон больше не может читаться как «короткий успешный».


### 6.7 Флаги драйвера

На Debian `CRYPTO_MATRIX_C_FLAGS*` пустые: `--target=x86_64-w64-mingw32` нужен
только этому Windows-хосту, и то лишь для clang. Проверено на ошибках:
`-DCMAKE_C_FLAGS` применялся ко всем конфигурациям сразу, и MinGW GCC падал на
`unrecognized command-line option '--target=…'`; в скрипте флаги разделены на
`CRYPTO_MATRIX_C_FLAGS` (общие), `_GCC` и `_CLANG` (по семейству). Ничего из
этого на Debian передавать не надо.

### 6.8 Платформенные константы стека

`stack_analysis` (`gcc-stack`) читает `-fstack-usage`; абсолютные размеры кадров
на Linux/GLIBC отличаются от MinGW, поэтому сравнение с Windows-числами
бессмысленно — важен вердикт гейта и отсутствие новых превышений лимита, а не
совпадение байт в байт.

## 7. Критерий приёмки стадии 5

Прогон считается завершённым и пригодным для отчёта, если выполнены все пункты:

1. `summary.tsv` содержит 8 строк конфигураций без `NOT RUN` и без `FAIL`, плюс
   `abi-gcc-release`/`abi-clang-release` со списком из ровно двух символов;
2. в `toolchain.txt` записаны версии и HEAD, и `repo dirty` соответствует
   состоянию на момент коммита;
3. `check_kernel_integrity` даёт `176 file(s) … byte-identical to
   1efa11b8312e`, а его selftest — `KERNEL_INTEGRITY_SELFTEST OK`;
4. `check_portability` даёт `problems: 0` и строку
   `200 permitted kernel assembler region(s) across 8 kernel file(s)`;
5. `check_portability_selftest` даёт `PORTABILITY_SELFTEST_OK`;
6. ни один тест не переведён в «прошёл» изменением гейта, флага или опции:
   любое такое изменение в ходе Debian-прогона оформляется отдельной записью и
   требует решения владельца.

Если хотя бы один пункт не выполнен, стадия 5 не считается закрытой; частичные
результаты (например, «все зелёное, кроме `clang-asan`») докладываются как есть,
со статусом FAIL/TIMEOUT/NOT RUN, без substitutions.

## 8. Что уже закрыто на этом хосте (для контекста, не как замена §7)

Замеры 2026-12-06 после уточнения D-5/D-8, все через `ctest -j 12`:
`build-found` 41/41, `build-m-clang-rel` 41/41, `build-m-ubsan` 41/41,
`build-m-asan` 41/41, `build-m-su2` 42/42, `build-off` 16/16.

Матрица `scripts/verify_matrix.sh` (`BUILD_ROOT=build-matrix-win`, clang-флаг
через `CRYPTO_MATRIX_C_FLAGS_CLANG`, `PYTHON=F:/System/Python/python.exe`)
закрыта полным одиночным прогоном
`results/mingw64_nt-10.0-26300-x86_64-20261206T091029Z/summary.tsv`:

| строка | результат |
|---|---|
| `gcc-debug` | PASS, 41/41 |
| `clang-debug` | PASS, 41/41 |
| `gcc-release` | PASS, 41/41 |
| `clang-release` | PASS, 41/41 |
| `clang-ubsan` | PASS, 41/41 |
| `clang-asan` | PASS, 41/41, утечки не проверялись (§6.4) |
| `gcc-stack` | PASS, 42/42 |
| `gcc-testrng` | PASS, 41/41 |
| `abi-gcc-release` | PASS, `crypto_get_alg crypto_get_algorithms` |
| `abi-clang-release` | PASS, `crypto_get_alg crypto_get_algorithms` |

Потребитель (хеш `sha256` + размер реестра) даёт на статике и на динамике, на GCC
и на clang один и тот же вывод: `registry 61 entries, sha256 digest
88d4266fd4e6338d13b845fcf289579d209c897823b9217da3e161936f031589`, а общий артефакт
публикует ровно два символа. Это репетиция формы проверки, а не замена §7: на
Debian к этим строкам добавятся ELF-ветки гейтов, LSan и `getrandom()`.

Пиновка разрешённых участков ядра стала воспроизводимым артефактом: генератор
переехал из игнорируемого `.scratch/` в `tests/gen_kernel_allowance.py`, и
`python tests/gen_kernel_allowance.py build-found` (без `--write`) печатает
`DERIVED_MATCHES_PIN` — 139 воспроизведённых TU, 8 файлов ядра, 200 сайтов в 176
различных текстов участков, после чего `tests/PQ_KERNEL_ASM_ALLOWANCE.json`
пересобран тем же отслеживаемым скриптом и гейты на нём зелёные:
`check_portability` → `problems: 0` и
`200 permitted kernel assembler region(s) across 8 kernel file(s)` (одинаково на
GCC- и clang-дереве), `PORTABILITY_SELFTEST_OK`,
`KERNEL_INTEGRITY_OK 176 file(s) … byte-identical to 1efa11b8312e`.
Регенерация пиновки с изменением набора участков — решение владельца, а не
средство починки падающего гейта (§7.6).

