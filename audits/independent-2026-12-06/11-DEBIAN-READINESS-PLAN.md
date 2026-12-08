# Debian readiness и план последующей валидации

2026-12-06. **ПЛАН, НЕ ИСПОЛНЕН.** Сервер не использовался; Linux runtime не проверен. Команды ниже предназначены владельцу после отдельного разрешения. Они не означают одобрения текущего релиза.

## 1. Предварительный вердикт и блокирующие условия

Аудированный CryptoLab HEAD: `070b30766f8ec1bc3ef6009be04313beda21425e`. PQ HEAD: `b872204020dc080cb355bc5acfea95397d5dfad3`. Текущая Debian matrix **BLOCKED как аттестационный процесс**: IA-009 readelf predicate смешивает imports с exports. Исправление оболочки запуска не исправляет этот parser. IA-011 устраняется в предложенном способе запуска без pipe/tee, но исходный проектный план здесь не редактируется.

До приёмочного прогона необходимы owner-approved исправления IA-009 и его regression controls, квалификация остальных слабых gates IA-005–013 и решение по IA-014. Диагностический запуск неисправленного HEAD возможен только с явно диагностической целью: ожидаемый matrix FAIL нельзя менять на PASS путём игнорирования ABI row. Исправленный HEAD записывать новым полным hash; не продолжать ссылаться на старое evidence как на аттестацию нового кода.

Отдельные блокеры production: IA-001–004/014/016, packaging IA-015/018; отсутствие Foundation CT evidence и неутверждённые SLH решения. Успешный Debian CTest сам по себе их не закрывает.

## 2. Хост и ресурсный бюджет

Цель: Debian x86-64, 28 CPU / 32 GiB. Требуются уже установленные Git, Python3, CMake **>=3.24**, Ninja, GCC, Clang, binutils (nm/readelf/objdump), нужные sanitizer runtimes. Не устанавливать автоматически; недоступный tool/runtime = BLOCKED/NOT RUN. Проверить свободную RAM и диск до старта, отсутствие конкурирующих кампаний. BUILD_ROOT не помещать в .scratch: gate исключает такие paths.

Консервативный исходный бюджет: **одна конфигурация одновременно, JOBS=8 для компиляции, CTEST_PARALLEL_LEVEL=1**, timeout=900 s на тест. 28 CPU не означает 28 одновременных Argon2/ASan процессов; 32 GiB не является автоматически проверенным upper bound. CTest timeout — watchdog отдельного теста, не основание автоматически увеличивать его или перезапускать failed job. При OOM/timeout остановить приёмку, сохранить логи, установить причину; снизить compile parallelism по решению владельца. Timing jobs в этой процедуре отсутствуют.

На Linux ASan использовать detect_leaks=1:allocator_may_return_null=1:halt_on_error=1. Нельзя переносить Windows detect_leaks=0 и затем заявлять Linux leak check. Не переопределять sanitizer flags так, чтобы инструментированный target исчез. Существующее BearSSL function-sanitizer исключение остаётся видимым ограничением.

## 3. Однострочные команды подготовки — только после разрешения

В примерах заменить `/absolute/path/to/CryptoLab` реальным существующим checkout на сервере. Работать с отдельным checkout, не с живым deployment. EXPECTED_HEAD ниже — текущий audited HEAD; после согласованных исправлений его вручную заменить утверждённым новым commit. BASE — существующий writable каталог, не .scratch; пример использует HOME. Команды выполнять в одной shell-сессии.

```sh
REPO=/absolute/path/to/CryptoLab; EXPECTED_HEAD=070b30766f8ec1bc3ef6009be04313beda21425e; BASE="$HOME"; export REPO EXPECTED_HEAD BASE
```

```sh
test -d "$REPO/.git" && test -d "$BASE" && test "$(git -C "$REPO" rev-parse HEAD)" = "$EXPECTED_HEAD" && test -z "$(git -C "$REPO" status --porcelain)" && command -v python3 && command -v cmake && command -v ninja && command -v gcc && command -v clang && command -v nm && command -v readelf && command -v objdump && python3 -c 'import re,subprocess; v=subprocess.check_output(["cmake","--version"],text=True); m=re.search(r"cmake version (\d+)\.(\d+)",v); raise SystemExit(0 if m and tuple(map(int,m.groups())) >= (3,24) else 1)'
```

При ненулевом status не выполнять следующие команды. Если checkout — Git worktree с `.git`-файлом, заменить только проверку каталога на `test -e "$REPO/.git"`; это не смена security policy.

```sh
uname -a; ldd --version; cmake --version; ninja --version; gcc --version; clang --version; python3 --version; free -h; df -h "$BASE"; getconf _NPROCESSORS_ONLN
```

Последняя строка информационная, её итоговый exit не агрегирует все инструменты: availability проверена предыдущей строкой. До запуска сохранить также CPU/microcode, kernel, libc и фактические effective flags в evidence. Не очищать и не пересоздавать прежний build tree: matrix prepare_tree умеет rm -rf, поэтому уникальность родителя обязательна.

## 4. Уникальное дерево, SSH detach и достоверный status

Начать с `gcc-release clang-release`: обе ABI строки и функциональные suites. После анализа, при разрешении, расширить CONFIGS до полного набора восьми конфигураций: `gcc-debug clang-debug gcc-release clang-release clang-ubsan clang-asan gcc-stack gcc-testrng`. Второй запуск обязан создать новый RUN; повторный запуск в том же RUN запрещён. Test RNG только в предназначенной конфигурации; результат gcc-testrng не production library.

```sh
CONFIGS='gcc-release clang-release'; RUN=$(mktemp -d "$BASE/cryptolab-validation-$(date -u +%Y%m%dT%H%M%SZ)-XXXXXX") && printf '%s\n' "$RUN" && export RUN CONFIGS
```

Если mktemp неуспешен, остановиться. Затем одна строка запуска; нет pipeline, stdout/stderr пишутся в общий log, matrix возвращает собственный rc. Аргументы передаются позиционно, а не вставляются в shell code.

```sh
nohup sh -c 'repo=$1; run=$2; configs=$3; expected=$4; if test "$(git -C "$repo" rev-parse HEAD)" != "$expected" || test -n "$(git -C "$repo" status --porcelain)"; then rc=125; else git -C "$repo" rev-parse HEAD >"$run/head.txt"; env PYTHONDONTWRITEBYTECODE=1 CRYPTOLAB_REPO="$repo" BUILD_ROOT="$run/builds" RESULTS_DIR="$run/results" CONFIGS="$configs" JOBS=8 CTEST_PARALLEL_LEVEL=1 CTEST_TIMEOUT=900 PYTHON=python3 CC_GCC=gcc CC_CLANG=clang CRYPTO_MATRIX_C_FLAGS="" CRYPTO_MATRIX_C_FLAGS_GCC="" CRYPTO_MATRIX_C_FLAGS_CLANG="" ASAN_OPTIONS=detect_leaks=1:allocator_may_return_null=1:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 sh "$repo/scripts/verify_matrix.sh"; rc=$?; fi; printf "%s\n" "$rc" >"$run/exit-code.tmp" && mv "$run/exit-code.tmp" "$run/exit-code.txt"; exit "$rc"' sh "$REPO" "$RUN" "$CONFIGS" "$EXPECTED_HEAD" >"$RUN/console.log" 2>&1 </dev/null & pid=$!; printf '%s\n' "$pid" >"$RUN/launcher.pid"; printf 'RUN=%s PID=%s\n' "$RUN" "$pid"
```

Успех launcher **не** успех matrix. nohup защищает от обычного SSH SIGHUP, но не от reboot, SIGKILL или административной политики уничтожения всех session processes. Если хост имеет такую политику, согласовать поддерживаемый persistent session mechanism; не создавать автоматически cron/watchdog/restart. Отсутствующий exit-code.txt означает RUNNING либо INCOMPLETE, никогда PASS. После повторного SSH задать RUN точным ранее напечатанным абсолютным путём.

```sh
if test -f "$RUN/exit-code.txt"; then printf 'matrix exit='; cat "$RUN/exit-code.txt"; else printf 'NO FINAL STATUS: running or incomplete\n'; fi
```

Просмотр логов — отдельная операция, не wrapper запуска:

```sh
tail -n 80 "$RUN/console.log"
```

Этот процесс здесь не запускался. Shell formatting изучено статически; detach поведение реального серверного session manager не проверено.

## 5. Приёмка результатов и правильный direct exports check

Условие приёмки включает **всё**: exit-code=0; все выбранные config rows и две release ABI rows присутствуют; нет SKIP/NOT RUN вместо обязательного этапа; actual test count сверено с `ctest -N`; compiler/flags и непустая compile database сохранены; все outputs/logs/CTest XML и .su/objects доступны. MATRIX_OK без этих свидетельств недостаточен (IA-006/010/012/013). Stack TOTAL не принимать как верхнюю границу до исправления IA-013.

Для стандартного Linux layout текущего проекта shared artifact находится в `builds/gcc-release/shared/libcryptolab.so`. Передавать **файл**, не каталог:

```sh
python3 -B "$REPO/tests/check_exports.py" "$RUN/builds/gcc-release/shared/libcryptolab.so" >"$RUN/exports-gcc-direct.log" 2>&1; rc=$?; printf '%s\n' "$rc" >"$RUN/exports-gcc-direct.exit"
```

```sh
python3 -B "$REPO/tests/check_exports.py" "$RUN/builds/clang-release/shared/libcryptolab.so" >"$RUN/exports-clang-direct.log" 2>&1; rc=$?; printf '%s\n' "$rc" >"$RUN/exports-clang-direct.exit"
```

Direct gate дополняет, но **не отменяет** matrix FAIL. Ожидается ровно два defined public exports, с корректным исключением undefined imports и metadata. Нельзя скрывать неисправность readelf путём удаления readelf из PATH. ABI consumer должен исполняться из installed prefix против static/shared и давать идентичный registry; установить notices недостаточно только в source checkout.

Сохранить full HEAD/status до и после, toolchain, compile_commands, effective defines, hashes библиотек/objects, stdout/stderr и exit files. Не менять manifests/allowance pins, чтобы получить зелёный вывод. Для provenance явно задать полный approved bundle set и проверить expected/checked counts независимо от rc.

## 6. Отдельные этапы после технического прогона

- Повторить только affected defect regressions после исправлений; новый полный run — по отдельному решению, не автоматический retry.
- Linux-specific RNG partial/EINTR/failure, LSan, thread-stack и Foundation concurrency остаются отдельными задачами; общий CTest не превращать в доказательство всех этих свойств.
- Foundation CT/taint/timing — отдельный план в 05, не часть команд выше. Предварительно утвердить threat model, budget, sample rules, controls и одну timing job одновременно.
- SLH: 41 pending owner approvals и M2 остаются открыты; Debian functional success их не утверждает. SHAKE отсутствует в production registry и не добавляется этим планом.

**Итог: план подготовлен; Debian execution UNEXAMINED, приёмочная готовность BLOCKED до перечисленных условий.**
