# Стадия 5 / RD-13: воспроизводимая Debian-инфраструктура — план прогона

Дата: **2026-12-06**, переработан в тот же день под HEAD `14ade57` (включает
SLH-DSA-SHA2-256f из RD-10). Три последующих коммита (`356e5fb`, `6b7b933`,
`a36854e`) меняют только Markdown — ни `src/`, ни `tests/`, ни `CMakeLists.txt`,
ни этот скрипт, — поэтому все матричные числа ниже относятся и к ним; `toolchain.txt`
в прогоне зафиксирует именно тот HEAD, на котором он запущен. Нормативная база: `AGENTS.md`,
`audits/OWNER-DECISIONS-RD-2026-12-05.md` (включая пополнение 2026-12-06 по
D-5/D-8), `scripts/verify_matrix.sh`,
`audits/SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md`.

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
- `cmake` ≥ 3.24 (`CMakeLists.txt:1`) и `ninja-build` — генератор в скрипте жёстко `-G Ninja`;
- `python3` — все гейты (`tests/*.py`) написаны на чистом stdlib, зависимостей
  из pip нет;
- `git` — **обязательно**: `tests/check_kernel_integrity.py` сверяет
  `src/kernels/` с **двумя** baseline-коммитами через `git ls-tree`/
  `git cat-file` — `1efa11b8312e60f02375396acf7016cabd7659e7`
  (ядро `p1-kernel-import-2026-11-26`: mlkem1024, mldsa87, sntrup1277) и
  `0a7fabeab64cbc64f2a648da6781e04f8f27d818`
  (`slh-dsa-sha2-256f-2026-12-06`); оба записаны в самом файле, `:55` и `:68`.
  Клон должен содержать историю; экспорт исходников (tarball, `git archive` без
  `.git`, копирование дерева) даёт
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
git clone <url-of-CryptoLab> ~/cryptolab && cd ~/cryptolab && git log --oneline -1 1efa11b8312e60f02375396acf7016cabd7659e7 && git log --oneline -1 0a7fabeab64cbc64f2a648da6781e04f8f27d818
```

Обе команды должны напечатать по коммиту; если `fatal: bad object` — история
обрезана и `check_kernel_integrity` пройдёт не может. Второй якорь (`0a7fabe…`)
появился вместе с SLH-импортом: клон, сделанный до него, формально содержит
историю, но не содержит свидетеля для нового ядра, и гейта на нём падает.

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

Потребитель печатает строку вида `consumer: registry 62 entries, fingerprint
7457081b… (sha256 of the sha256 of each name, in registry order), sha256("abcd")
api self-test 88d4266f…`. На Debian ожидаются те же 62 записи и тот же
`7457081b…`: fingerprint зависит только от имён и их порядка, а не от компилятора,
формата объекта или способа линковки. Значение `88d4266f…` — digest константного
входа `sha256("abcd")`, то есть самотест API-вызова; реестра оно не касается (см.
`SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md` §7.4). Расхождение fingerprint между
gcc- и clang-деревом или между статикой и динамкой означает, что реестр собран
по-разному, и это FAIL независимо от числа записей.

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
cd ~/cryptolab && CRYPTOLAB_REPO=~/cryptolab JOBS="$(nproc)" CTEST_TIMEOUT=900 sh scripts/verify_matrix.sh >matrix-full.log 2>&1; echo "MATRIX_RC=$?"
```

Ожидаемый финал: строка `MATRIX_OK` и таблица, где все 8 `ctest rc=0` и две
`abi-*  PASS`. На текущем HEAD это 42 теста в семи конфигурациях и 43 в
`gcc-stack`; `gcc-testrng` даёт 42 (правка счётчика RNG в `2512036`). Полная
таблица с замерами — §5 и §8.

### 3.2 Быстрый срез (первая проверка окружения, ~2–3 мин)

```sh
cd ~/cryptolab && CONFIGS="gcc-release clang-release gcc-debug clang-debug" JOBS="$(nproc)" sh scripts/verify_matrix.sh >matrix-quick.log 2>&1; echo "MATRIX_RC=$?"
```

### 3.3 Только санитайзеры (там, где реально работает LSan)

```sh
cd ~/cryptolab && CONFIGS="clang-ubsan clang-asan" JOBS="$(nproc)" sh scripts/verify_matrix.sh >matrix-san.log 2>&1; echo "MATRIX_RC=$?"
```

На Linux `ASAN_OPTIONS` по умолчанию включает `detect_leaks=1`; на хостах без
LSan-бэкенда скрипт убирает это значение сам, потому что там запрос на проверку
утечек фатален для каждого теста (см. §6.4). Если утечка найдётся — это находка
сюиты, а не настройка: менять `ASAN_OPTIONS` можно только по решению владельца и
с записью в отчёт.

### 3.0 Как запускать, чтобы код завершения не потерялся

Формат выше — `>log 2>&1; echo "MATRIX_RC=$?"`, а не `... | tee log`: в пайпе POSIX-шелл
(и в dash на Debian) возвращает статус последней команды, то есть статус `tee`,
который почти всегда 0. Матрица могла напечатать `MATRIX_FAIL`, а автоматика —
увидеть успех. Просмотр лога отделён от процесса запуска: `less matrix-full.log`
или `tail -40 matrix-full.log` отдельной командой. Если нужен и поток на
терминале, и гарантированный rc — `sh scripts/verify_matrix.sh 2>&1 | tee log;
echo "${PIPESTATUS[0]}"` работает только в bash и только с `set -o pipefail`;
в этом плане такой вариант не используется.

### 3.0.1 Отделённый запуск по SSH

Прогон живёт дольше соединения, поэтому ему нужны свои каталоги и файл итога:

```sh
cd ~/cryptolab && RUN=matrix-$(date -u +%Y%m%dT%H%M%SZ) && D=$HOME/cryptolab-run-$RUN && mkdir -p "$D" && nohup sh -c "cd $HOME/cryptolab && CRYPTOLAB_REPO=$HOME/cryptolab JOBS=$(nproc) CTEST_TIMEOUT=900 BUILD_ROOT=$D/build RESULTS_DIR=$D/results sh scripts/verify_matrix.sh >$D/matrix.log 2>&1; echo \$? >$D/matrix.rc" >/dev/null 2>&1 & echo "RUN=$RUN"
```

По итогам: `tail -40 ~/cryptolab-run-$RUN/matrix.log` и
`cat ~/cryptolab-run-$RUN/matrix.rc` — ноль в `.rc` означает зелёную матрицу;
файла `.rc` нет — прогон ещё идёт или был убит. Механизм проверен на заглушке,
которая печатает в оба потока и выходит с 1: обе строки оказываются в
`matrix.log`, `matrix.rc` = 1 (управление — `controls/ia011/`, прогон stub в
`/tmp`, в дерево ничего не пишет). Один прогон на один build tree;
`BUILD_ROOT`/`RESULTS_DIR` в скрипте переопределяемы (`scripts/verify_matrix.sh:63,66`),
так что параллельные прогоны не перетирают друг друга.

### 3.4 Отдельные гейты на уже собранном дереве

```sh
cd ~/cryptolab && python3 tests/check_kernel_integrity.py . && python3 tests/check_kernel_integrity.py --selftest .
cd ~/cryptolab && python3 tests/check_portability.py build-debian/gcc-release
cd ~/cryptolab && python3 tests/check_portability.py --selftest build-debian/gcc-release
cd ~/cryptolab && python3 tests/verify_sha256.py .
cd ~/cryptolab && python3 tests/check_noalloc.py build-debian/gcc-release/CMakeFiles
cd ~/cryptolab && python3 tests/check_globals.py build-debian/gcc-release/CMakeFiles
cd ~/cryptolab && python3 tests/check_exports.py build-debian/gcc-release/shared/libcryptolab.so.1.0.0
cd ~/cryptolab && python3 tests/check_static_link.py build-debian/gcc-release
cd ~/cryptolab && python3 tests/gen_kernel_allowance.py build-debian/gcc-release
cd ~/cryptolab && ctest --test-dir build-debian/gcc-release -R "test_kat_slhdsa|test_crypto" --output-on-failure
cd ~/cryptolab && python3 tests/stack_analysis.py build-debian/gcc-stack
cd ~/cryptolab && grep -ho "fingerprint [0-9a-f]*" results/*/gcc-release/consumer_*.txt results/*/clang-release/consumer_*.txt | sort -u
cd ~/cryptolab && python3 tests/test_infra_negative.py
```

Последняя grep-строка — проверка §7, пункт 7 одним движением: на одном хосте она обязана
напечатать ровно один distinct fingerprint для четырёх комбинаций (gcc/clang ×
static/shared). Две строки означают, что реестр собран по-разному; команда
проверена на этом хосте и печатает `fingerprint 7457081b…` одной строкой.
`gen_kernel_allowance.py` без `--write` ничего не меняет в дереве — это dry run,
он печатает `DERIVED_MATCHES_PIN` или расхождение.

(Перед §3.4 дерево должно быть собрано; самый дешёвый способ — `CONFIGS="gcc-release"`
из §3.2.)

### 3.5 Один гейт через CTest (без ручного вызова скрипта)

```sh
cd ~/cryptolab && ctest --test-dir build-debian/gcc-release -R "check_kernel_integrity|check_portability" --output-on-failure
```

`BUILD_ROOT` по умолчанию — `$REPO/build-debian`; id конфигурации — подкаталоги.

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

Замерено на этом Windows-хосте 2026-12-06 на полном прогоне
`results/mingw64_nt-10.0-26300-x86_64-20261206T120442Z/` (12 потоков, `JOBS=12`,
`ctest` без `-j`, то есть серии идут последовательно). Пересчёт на Debian —
грубый, поэтому дан с запасом.

| конфигурация | ctest (Total Test time) | тесты |
|---|---|---|
| gcc-debug | 46.48 с | 42/42 |
| clang-debug | 35.27 с | 42/42 |
| gcc-release | 41.46 с | 42/42 |
| clang-release | 33.59 с | 42/42 |
| clang-ubsan | 36.43 с | 42/42 |
| clang-asan | 39.55 с | 42/42 |
| gcc-stack | 45.63 с | 43/43 |
| gcc-testrng | 40.91 с | 42/42 |

Самые дорогие тесты в `gcc-release` (по `ctest.log`): `check_portability_selftest`
14.25 с, `check_portability` 12.19 с, `check_infra_negative` 2.93 с,
`test_foundation_argon2` 2.52 с, `check_kernel_integrity_selftest` 2.37 с,
`test_foundation_xkcp` 1.68 с, `test_crypto` 0.93 с, `test_kat_slhdsa` 0.34 с. На
`check_portability` + его контроль приходится ~65 % времени серии, и именно они
растут вместе с числом единиц трансляции.

Полный прогон восьми конфигураций плюс две ABI-проверки вместе с configure, build,
install и CTest: **7 мин 36 с** wall-clock на 12 потоках (старт дерева `12:04:42Z`,
последняя запись в `run.log` — `12:12:18Z`). Отсюда для Debian: на 4–8 ядрах
ориентир **8–20 минут**, на 2 ядрах с `JOBS=2` — **до 40–60 минут**.
`CTEST_TIMEOUT=900` на тест оставлен с запасом против худшего замеренного (14.25 с).

Диск: от 17 МБ (`clang-release`, `gcc-release`) до 82–88 МБ на отладочных и
sanitizer-деревьях; восемь деревьев вместе с install-префиксами — **357 МБ**
(замер на этом хосте, `build-matrix-win/`; на Debian порядок величины тот же).
Дерево результатов полного прогона (все логи, 12 файлов на конфигурацию) —
**4,7 МБ** (в `$REPO/results/<host>-<utc>/`, §4). Память:
сборка одним TU ≤ ~300 МБ; на 2 ГБ RAM ставьте `JOBS=2`.

Если нужно уложиться в несколько минут, срез §3.2 покрывает GCC/Clang Debug+
Release и все гейты, но не санитайзеры и не `stack_analysis`; RD-13 в полном
виде требует все восемь.

Число единиц трансляции, которые видят гейты, тоже изменилось с приходом SLH:
`check_portability` препроцессит все единицы трансляции, которые реально вошли в
цель (замер — §6.1), и `check_kernel_integrity` работает по 188 файлам вместо 176.
Совпадение числа 176 с «176 различных текстов ASM-участков» (§8) случайно: это
разные величины, файлы ядра и тексты разрешённых регионов.

## 6. Что именно должен решить Debian-прогон

### 6.1 ELF-ветки property-гейтов

`check_exports.py`, `check_static_link.py`, `check_noalloc.py`, `check_globals.py`
содержат разбор ELF наряду с COFF. На этом хосте они прошли только по COFF. Замер
на текущем HEAD (`build-matrix-win/gcc-release`):

```
checked 114 objects (coff 114, elf 0, unknown 0), 918 defined globals, …   # check_static_link
checked 114 objects (coff 114, elf 0)                                      # check_globals
checked 145 objects (coff 145, elf 0): harness 31, kernel 86, own 28       # check_noalloc
checked 145 translation unit(s) in the active configuration (448 project source file(s) reached),
32 permitted assembler barrier(s), 200 permitted kernel assembler region(s) across 8 kernel file(s),
114 library object(s), problems: 0                                         # check_portability
```

То есть **ELF-парсер ни разу не выполнялся**: `elf 0` во всех четырёх. Разница 114
против 145 — область: `check_noalloc` считает и объекты харнесса (тесты тоже обязаны
быть без аллокаций), property-гейты работают по объектам библиотеки. Проверка на
Debian: те же строки должны показать `elf N` с N > 0 и при нуле `unknown`. Если
появится `unknown N` — это дефект гейта, а не поставки, и он не «проглатывается»
(`truncated`/пустое множество объектов тоже жёсткий FAIL).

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
проверена.

Два факта об этом пине после SLH-интеграции (оба замерены; ни один не ослабляет
гейту — это описания, а не исключения):

- Разрешённые участки живут **только** в `src/kernels/sntrup1277/**` — восемь
  заголовков `cryptoint`. В `src/kernels/slh-dsa-sha2-256f/**` их ноль (замер:
  подстрока `slh` в JSON отсутствует), так что приход SLH не расширил разрешение
  ни на один регион и не изменил `totals: {files: 8, regions: 200}`.
- Поле `units_replayed` в пине осталось `139`: оно записано генератором в момент
  создания пина (до SLH), живой прогон даёт 145 единиц. Значение описательное —
  `check_portability.py` его не читает и не сверяет, поэтому оно не может ни
  «просрочить» вердикт, ни смягчить его. Перегенерация пина — решение владельца
  (см. `AGENTS.md`), а не способ снять красный вывод.

Диагноз при расхождении:

```sh
cd ~/cryptolab && python3 tests/check_portability.py build-debian/gcc-release 2>&1 | grep -E "KERNEL ASM" | head -20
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
  против `libcryptolab.so.1.0.0` — число в имени выводится из `VERSION`/`SOVERSION`
  целей, с rc.1 это 1.0.0/1), и `abi_check` выбирает их по платформе;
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

### 6.9 Что именно меняет SLH-ядро в Debian-прогоне

- **Новых вопросов к LSan SLH не приносит** — и это замер, а не предположение: в
  `src/kernels/slh-dsa-sha2-256f/` и в `src/adapters/` ноль вхождений
  `malloc`/`calloc`/`realloc`, а тестовые буферы объявления подписи лежат в
  файловом `static` (`tests/test_kat_slhdsa.c:26-28`), не на стеке и не в куче.
  Значит 49 856-байтная подпись не создаёт ни нового выделения, ни нового кадра, и
  искать под LSan на SLH-пути нечего. Ценность LSan на Debian — Foundation-компоненты,
  где аллокации разрешены контрактом (D-0) и живут в upstream-ветках.
- **`test_kat_slhdsa` входит в сюиту** (42 теста в обычных конфигурациях, 43 в
  `gcc-stack`) и стоит дёшево: 0.34 с на этом хосте. Он должен пройти в каждой
  конфигурации; его отсутствие в `ctest.log` означает, что дерево собрано не от
  этого HEAD.
- **`check_kernel_integrity` требует два якоря** — `1efa11b8312e…` и
  `0a7fabeab64c…` (§1). Ожидаемая строка: `KERNEL_INTEGRITY_OK 188 file(s)
  byte-identical across 2 baseline(s)`.
- **`check_portability` видит больше единиц трансляции** (замер на текущем HEAD:
  145 вместо 139) и обязан дать те же `200 permitted kernel assembler region(s)
  across 8 kernel file(s)`: SLH-ядро не содержит ассемблерных вставок, поэтому
  увеличение числа TU не должно двигать ни разрешений, ни `problems`.
- **`abi-*`-строка обязана совпасть по fingerprint** (`7457081b…`, §2). Это первая
  строка ABI-доказательства, которая реально привязана к содержимому реестра.

## 7. Критерий приёмки стадии 5

Прогон считается завершённым и пригодным для отчёта, если выполнены все пункты:

1. `summary.tsv` содержит 8 строк конфигураций без `NOT RUN` и без `FAIL`, плюс
   `abi-gcc-release`/`abi-clang-release` со списком из ровно двух символов;
2. в `toolchain.txt` записаны версии и HEAD, и `repo dirty` соответствует
   состоянию на момент коммита;
3. `check_kernel_integrity` даёт
   `KERNEL_INTEGRITY_OK 188 file(s) byte-identical across 2 baseline(s): p1-kernel-import-2026-11-26@1efa11b8312e, slh-dsa-sha2-256f-2026-12-06@0a7fabeab64c`,
   а его selftest — `KERNEL_INTEGRITY_SELFTEST OK`. Число 176 в этом пункте было
   актуально до RD-10; теперь это 175 наблюдаемых файлов прежних трёх ядер плюс 13
   файлов SLH (расхождение объяснено в `SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md`
   §6.1.1). Оба baseline-коммита должны быть достижимы в клоне (§1);
4. `check_portability` даёт `problems: 0` и строку
   `200 permitted kernel assembler region(s) across 8 kernel file(s)` — SLH не
   добавляет ни региона, ни файла (§6.3);
5. `check_portability_selftest` даёт `PORTABILITY_SELFTEST_OK`;
6. `test_kat_slhdsa` проходит в каждой конфигурации (входит в 42/43 теста сюиты) и
   `test_crypto` подтверждает 62 записи реестра;
7. строка `abi-*` потребительского вывода содержит `registry 62 entries,
   fingerprint 7457081b5fc84bc5fed6e0620c6bd4074b97b77f417f13a162b066de8a12010a`,
   одинаково на статике и динамике и на обоих компиляторах (§2);
8. ни один тест не переведён в «прошёл» изменением гейта, флага или опции:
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
через `CRYPTO_MATRIX_C_FLAGS_CLANG`, `PYTHON=F:/System/Python/python.exe`) закрыта
полным одиночным прогоном на текущем HEAD
`results/mingw64_nt-10.0-26300-x86_64-20261206T120442Z/summary.tsv` (содержимое
`scripts/verify_matrix.sh` в этом прогоне побайтово равно коммиту `14ade57`):

| строка | результат |
|---|---|
| `gcc-debug` | PASS, 42/42 |
| `clang-debug` | PASS, 42/42 |
| `gcc-release` | PASS, 42/42 |
| `clang-release` | PASS, 42/42 |
| `clang-ubsan` | PASS, 42/42 |
| `clang-asan` | PASS, 42/42, утечки не проверялись (§6.4) |
| `gcc-stack` | PASS, 43/43 |
| `gcc-testrng` | PASS, 42/42 |
| `abi-gcc-release` | PASS, `crypto_get_alg crypto_get_algorithms` |
| `abi-clang-release` | PASS, `crypto_get_alg crypto_get_algorithms` |

Прежний прогон `…T091029Z` (HEAD до RD-10) дал ту же картину на 41/41 (в
`gcc-stack` — 42/42): разница в один тест — это `test_kat_slhdsa`, а в `gcc-stack`
— он же плюс своя гейта. Он остаётся свидетельством закрытия D-5/D-8 и не
перечёркнут, но числа реестра и сюиты в нём прежние.

Потребитель даёт на статике и на динамике, на GCC и на clang один и тот же вывод:
`registry 62 entries, fingerprint
7457081b5fc84bc5fed6e0620c6bd4074b97b77f417f13a162b066de8a12010a (sha256 of the
sha256 of each name, in registry order), sha256("abcd") api self-test
88d4266fd4e6338d13b845fcf289579d209c897823b9217da3e161936f031589`, а общий артефакт
публикует ровно два символа.

В первом варианте этого абзаца (коммит `2c911de`) число `88d4266f…` называлось
«digest реестра» и использовалось как доказательство неизменности реестра между 61
и 62 записями. Это неверно: значение — digest константного входа `sha256("abcd")`,
проверяется одной командой (`printf "abcd" | sha256sum`), и от содержимого реестра
не зависит. Исправлено в `14ade57`: потребитель считает настоящий fingerprint
имён, а константный самотест подписан своим именем. Подробные следствия и контроли
— `SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md` §7.4. Это репетиция формы проверки,
а не замена §7: на Debian к этим строкам добавятся ELF-ветки гейтов, LSan и
`getrandom()`.

Пиновка разрешённых участков ядра стала воспроизводимым артефактом: генератор
переехал из игнорируемого `.scratch/` в `tests/gen_kernel_allowance.py`, и
`python tests/gen_kernel_allowance.py build-found` (без `--write`) печатает
`DERIVED_MATCHES_PIN` — 8 файлов ядра, 200 сайтов в 176 различных текстов участков,
после чего `tests/PQ_KERNEL_ASM_ALLOWANCE.json` пересобран тем же отслеживаемым
скриптом и гейты на нём зелёные:
`check_portability` → `problems: 0` и
`200 permitted kernel assembler region(s) across 8 kernel file(s)` (одинаково на
GCC- и clang-дереве), `PORTABILITY_SELFTEST_OK`.
Регенерация пиновки с изменением набора участков — решение владельца, а не
средство починки падающего гейта (§7, пункт 8).

Замер того же генератора на текущем HEAD после SLH-интеграции
(`python tests/gen_kernel_allowance.py build-matrix-win/gcc-release`, без
`--write`): `units replayed 145, kernel files with active assembler 8, region sites
200 in 176 distinct region text(s)` и `DERIVED_MATCHES_PIN … reproduces
tests/PQ_KERNEL_ASM_ALLOWANCE.json exactly`, файл не тронут. То есть пин,
построенный на 139 единицах, воспроизводится и на 145: SLH-ядро не добавило ни
одного разрешённого участка, и расширение набора единиц трансляции само по себе не
ослабило контроль.


## 9. Дополнение этапа 2 remediation (2026-12-07)

Дополнение к плану выше, не замена: команды §3.1–§3.5 остаются основными.
Что изменилось в этапе 2 и что Debian-прогон обязан теперь показывать.

### 9.1 Ожидаемый состав реестра тестов

Базовые конфигурации: **47** тестов (этап 1 был 43–44). К этапу 1 добавлены
`test_slh_pure` (IA-014), `check_install_sdk` (OQ-6), `check_test_rng_isolation`
(OQ-7). `gcc-testrng`: **49** (плюс `test_rng_fail`, `test_differential`), при
этом — отличие от этапа 1 — `check_globals` и `check_exports` **присутствуют**
в testrng-конфигурации (OQ-7 убрал unregister). Foundation OFF: **20**.

Внимание к единственному задокументированному FAIL: `gcc-stack`
`stack_analysis` падает на шести HKDF-корнях (`cf_hacl_hkdf_*_{derive,expand}`
через `cf_Hacl_HKDF_expand_sha2_*`, кадры `dynamic`) — честный FAIL
ужесточённого гейта, границы доказаны аналитически
(`audits/remediation-2026-12-06/HKDF-STACK-INVESTIGATION.md`), решение
владельца ожидается (OQ-8). Любой другой FAIL — не ожидаемое поведение.

### 9.2 Новые проверки этапа 2 в Debian-прогоне

- install SDK: `check_install_sdk` входит в полную матрицу; отдельный прогон
  (после §3.1, дерево gcc-release): `ctest --test-dir build-gcc-release -R check_install_sdk --output-on-failure`
- test RNG isolation (каждая конфигурация): `ctest --test-dir build-gcc-testrng -R "check_test_rng_isolation|check_globals|check_exports" --output-on-failure`
- SLH pure KAT и interoperability: `ctest --test-dir build-gcc-release -R "test_slh_pure|test_kat_slhdsa" --output-on-failure` —
  `test_slh_pure` сверяет KAT-векторы NIST provenance
  (`tests/data/slh-dsa-sha2-256f/pure_test_vectors.h`), негативную
  кросс-верификацию Pure↔Internal и отказ префиксного контекста.
- ASan (если в матрице): окружение как в `scripts/verify_matrix.sh:295-308`
  (`allocator_may_return_null=1`, каталог рантайма на PATH); LSan-ветки — только
  Debian.

### 9.3 Фиксация окружения и разделение доказательств

Каждый запуск обязан записывать: `cc --version` обеих цепочек, `cmake --version`,
`uname -a`, список тестов реестра (`ctest -N`), и имя каталога результатов.
Каталоги уникальны per-run (шаблон §3.1 сохраняется); Windows-доказательства
остаются в `audits/remediation-2026-12-06/controls/stage2-battery/`
(снято 2026-12-07: 8 матричных конфигураций + Foundation OFF + install SDK +
экспорт-листы + реплеи), Linux-доказательства — в новом каталоге Debian-прогона;
не смешивать.

### 9.4 CT: актуальные точки входа и инвентарь доказательств

Точки входа не изменились (P2.1): `run_ct_audit.sh` против деревьев ядер
(`FINAL_REWORKED`/эквивалент), dudect-кампании keypair/enc/dec, taint- и
санитайзерные ветки Debian. Ядра байт-в-байт неизменны
(`check_kernel_integrity`, 188 файлов / 2 baseline — зелёный во всех
конфигурациях этапа 2), поэтому вердикты уровня ядра не устарели.

Инвентарь (§16 постановки):

- **Остаются применимыми** без повторов: все вердикты уровня ядер
  (байт-в-байт идентичны); методология, threat models, кампанийные гейты
  (0/1/2/3/4/5/6/130) из P2.1; CT-свойства обёрток, код которых не менялся.
- **Требуют повторной проверки** на Debian после этапа 1–2: SLH sign/verify —
  путь обёртки сменился на pure (`slh_sign`/`slh_verify`, IA-014); обёртки с
  правками refusal/alias/scrub (IA-001/003/004, OQ-2/OQ-3, NF-02) —
  новые ветвления guard'ов и изменённые пути зачистки; argon2-комбинированные
  пути (NF-01-слой).
- **Стало недостаточным**: вердикты, привязанные к old internal-подписи SLH
  (фиксация pre-IA-014); замеры, снятые до ужесточения refusal-семантики
  (OQ-2/OQ-3 меняют пути записи в отказах).
- **Отсутствуют**: CT-вердикты для компонентов, интегрированных после P2.1
  (aegis-256, xchacha20/xchacha20-poly1305, Foundation-хэши/KMAC/AEAD wave 1) —
  они не проходили dudect/кампании никогда; это не регресс, а незакрытая
  область, для неё нужна точка входа против Foundation-слоя.

Никакая CT-кампания не запускалась на Windows и не запускается этим планом;
закрытие CT-кампаний и SLH-approvals — вне компетенции этого этапа.

## 10. Дополнение OQ-8 / вариант C+ (2026-12-08)

Реализация условно доказанных границ стека (`STACK-BOUND-PROOF-MODEL.md`)
вносит в Debian-прогон одну ожидаемую красную строку и один новый тест:

1. `stack_bound_controls` — чистый python + компилируемые фикстуры, обязан
   проходить (PASS) на Debian при наличии GCC на PATH (38 проверок, 0 отказов).
2. `stack_analysis` (в конфигурации с `CRYPTO_STACK_USAGE=ON`): proofs-файл
   содержит единственный профиль `win-x64-gcc-release-su`. На linux/x86_64
   посылка профиля не выполняется, доказательства трёх expand-кадров
   остаются неактивными, и ожидаемый честный вердикт —
   `STACK_ANALYSIS_FAIL … (INCOMPLETE=6)` с rc 1. Это НЕ регрессия и не
   повод ослаблять гейт: границы 4144/4160/4176 измерены для windows-сборки
   и не переносятся.
3. Закрытие на Debian — по §13 модели: собрать дерево с `-fstack-usage`,
   снять вид `.su` трёх ядер (перепроверить, не переносить), дизассемблировать
   VLA-путь в SysV ABI (стек-щупы без `___chkstk_ms`), вывести
   константы формулы заново, завести профиль `linux-x64-gcc-*` и пересчитать
   пины источников скриптом; затем полный `stack_analysis` + контрольные
   прогоны из `controls/oq8/`.

До выполнения п. 3 HKDF-строки в debian-отчёте помечаются со ссылкой на
этот раздел — profile-mismatch/dormant-proof, ожидаемый по построению.

