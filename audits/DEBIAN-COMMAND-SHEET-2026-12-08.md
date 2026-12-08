# Команды Debian-верификации и CT-аудита — закрытие этапа 2026-12-08

Пункт 5 директивы закрытия этапа: готовый набор команд, который владелец
выполняет на сервере. Обоснования, разбор отказов и критерии приёмки — в
`audits/DEBIAN-VALIDATION-PLAN-2026-12-06.md` (он остаётся основным документом,
этот лист только команды). Ничего из перечисленного ниже не запускалось на Linux:
на этом хосте нет WSL/Docker/Podman, так что все строки — непроверенные на
Debian-платформе и проверяются именно этим прогоном.

## 0. Что должно быть в дереве перед прогоном

Прогон делать на коммите после staging по
`audits/COMMIT-MANIFEST-2026-12-08.md`, а не на рабочем дереве: часть чисел
документации восходит к `cmake/CryptoComposition.cmake`, которого в истории пока
нет.

```sh
git clone https://git.xximde.tech/xximde/CryptoLab.git ~/cryptolab
cd ~/cryptolab && git rev-parse HEAD && git status --short   # чисто
test -f cmake/CryptoComposition.cmake && echo CMAKE_TABLE_OK || echo CMAKE_TABLE_MISSING
```

`CMAKE_TABLE_MISSING` означает, что коммит не включает §3.1 манифеста; продолжать
прогон бессмысленно — гейт реестра и Composition-тесты упадут.

Зависимости (полный список и версии — §1 плана):

```sh
sudo apt-get update && sudo apt-get install -y --no-install-recommends \
  build-essential clang cmake ninja-build python3 git file diffutils \
  valgrind ca-certificates curl
gcc --version; clang --version; cmake --version; ninja --version; python3 --version
```

## 1. Основная матрица (все 8 конфигураций)

```sh
cd ~/cryptolab && CRYPTOLAB_REPO=$HOME/cryptolab JOBS="$(nproc)" CTEST_TIMEOUT=900 \
  sh scripts/verify_matrix.sh >matrix-full.log 2>&1; echo "MATRIX_RC=$?"
```

Ожидаемый результат на конфигурацию: `100% tests passed out of 53` (54 в
`gcc-stack`, где добавляется `stack_analysis`; столько же даёт Windows-матрица
`results/mingw64_nt-10.0-26300-x86_64-20261208T004425Z`, все 8 конфигураций PASS).
Итог — `PASS/FAIL/NOT RUN` по каждой строке в `summary.tsv`; `NOT RUN` считается
провалом, молчаливого пропуска нет.

Конфигурации: `gcc-debug clang-debug gcc-release clang-release clang-ubsan
clang-asan gcc-stack gcc-testrng` (`scripts/verify_matrix.sh:97`).

Короткий вариант, если нужна только функциональная часть:

```sh
cd ~/cryptolab && CONFIGS="gcc-release clang-release gcc-debug clang-debug" JOBS="$(nproc)" \
  sh scripts/verify_matrix.sh >matrix-quick.log 2>&1; echo "MATRIX_RC=$?"
```

Только санитайзеры:

```sh
cd ~/cryptolab && CONFIGS="clang-ubsan clang-asan" JOBS="$(nproc)" \
  sh scripts/verify_matrix.sh >matrix-san.log 2>&1; echo "MATRIX_RC=$?"
```

Долгий прогон без привязки к терминалу (одна строка, даёт `RUN=` для поиска
каталога):

```sh
cd ~/cryptolab && RUN=matrix-$(date -u +%Y%m%dT%H%M%SZ) && D=$HOME/cryptolab-run-$RUN && mkdir -p "$D" && \
nohup sh -c "cd $HOME/cryptolab && CRYPTOLAB_REPO=$HOME/cryptolab JOBS=$(nproc) CTEST_TIMEOUT=900 \
BUILD_ROOT=$D/build RESULTS_DIR=$D/results sh scripts/verify_matrix.sh >$D/matrix.log 2>&1; echo \$? >$D/matrix.rc" \
>/dev/null 2>&1 & echo "RUN=$RUN"
```

Артефакты: `$RESULTS_DIR/{run.log,summary.tsv,toolchain.txt,<cfg>/configure.log,
build.log,ctest.log,install.log,exports.err}` и `negatives/`. Ориентир по времени
и памяти — §5 плана (8–20 минут на 4 ядрах, до 40–60 на 2 ядрах с `JOBS=2`).

## 2. Отдельные гейты, если матрица уже собрана

```sh
cd ~/cryptolab
python3 tests/check_portability.py --selftest        # контроли D-8, включая SBOX
python3 tests/check_portability.py                   # активная конфигурация по compile_commands.json
python3 tests/check_kernel_integrity.py              # ядра против baseline 1efa11b
python3 tests/check_noalloc.py                       # аллокации, классификация по пути исходника
python3 tests/check_globals.py                       # изменяемые глобалы
python3 tests/check_exports.py                       # ровно два экспорта
python3 tests/check_static_link.py                   # префиксация cf_*/Hacl_*
python3 tests/verify_foundation.py                   # манифесты Foundation
python3 tests/check_install_sdk.py                   # комплектация install-SDK
python3 tests/check_package_config.py                # find_package(CryptoLab)
```

Каждый из них уже вызывается из CTest; ручной прогон нужен только для разбора
конкретного отказа.

## 3. Границы стека (OQ-8, вариант C+)

Механизм живёт в конфигурации `gcc-stack` (в ней матрица даёт 54 теста вместо 53 —
добавляется `stack_analysis`):

```sh
cd ~/cryptolab && CONFIGS="gcc-stack" JOBS="$(nproc)" sh scripts/verify_matrix.sh >matrix-su.log 2>&1
# вручную на собранном дереве конфигурации gcc-stack:
python3 tests/stack_analysis.py build-debian/gcc-stack objdump
python3 tests/stack_bound.py tests/STACK_BOUND_PROOFS.json     # целостность файла доказательств
python3 tests/test_stack_bound_negative.py --compiler gcc      # контроли, CTest: stack_bound_controls
```

На Windows-профиле прогон даёт `STACK_ANALYSIS_OK 464 root(s) bounded
(CONTRACT_BOUNDED=6, STATIC_BOUNDED=458)`. Ранее в доказательствах было записано
462/456 (`audits/remediation-2026-12-06/controls/oq8/stack-analysis-live.txt`):
разница — ровно два корня, `cf_blake2b_ctx_init_ex` и `cf_blake2s_ctx_init_ex`,
они появились в обёртках Foundation позже съёма того артефакта; множества
остальных 462 корней совпадают побайтово. Переснять артефакт можно командой выше
на собранном дереве с `-fstack-usage`.

**На Debian ожидание другое: `STACK_ANALYSIS_FAIL ... INCOMPLETE=6,
STATIC_BOUNDED=458` (458 вместо 456 — те же два новых корня Blake2b/Blake2s).** В `tests/STACK_BOUND_PROOFS.json` ровно один профиль —
`win-x64-gcc-release-su` с `"os": "windows"`, `object_formats: pei-x86-64`,
`compiler_version_prefix: 16.2`. `match_profile`
(`tests/stack_bound.py:427-460`) сверяет os/arch/compiler_id/версию/format с
деривированной машиной, поэтому на Linux 6 корней с условной границей теряют
посылку и становятся `INCOMPLETE` — гейт не ослабевает и не молчит, он честно
FAIL-ит. Это известный платформенный пробел, а не регрессия этапа.

Варианты для владельца (решение не за мной): (1) принять FAIL как
документированный пробел и записать его в пакет аудитору; (2) добавить в
`STACK_BOUND_PROOFS.json` linux-профиль (`"os": "linux"`,
`object_formats: ["elf64-little"]`, `compiler_id: "GNU"`, `required_flags:
["-O2", "-fstack-usage"]`) и пересчитать 10 посылок на этом же хосте — генератора
профилей в репозитории нет, поссылки пишутся по выводу `-fstack-usage` и `objdump`;
(3) считать доказательство платформозависимым и зафиксировать это в статусе OQ-8.
Генерацию профиля в этом прогоне я не выполнял.


## 4. CT-аудит (дерево pq/CT_AUDIT_REWORKED, тот же Debian-хост)

Аудит работает поверх read-only дерева `FINAL` и не пишет внутри него
(`run_ct_audit.sh:362-364`, `:650`). Пути: `FINAL_DIR` по умолчанию
`../FINAL` относительно `CT_AUDIT_REWORKED`.

```sh
ssh xximde@192.168.0.232 -p 8292
cd /home/xximde/pq/CT_AUDIT_REWORKED
test -f ../FINAL/SHA256SUMS && echo FINAL_OK
bash run_ct_audit.sh --list                     # реализации, сценарии, инструменты
valgrind --version; gcc --version; clang --version
```

Реализации в рамках релиза (соответствуют реестру CryptoLab): `slhsha2256f`
(SLH-DSA-SHA2-256f, pure-интерфейс FIPS 205 из `FINAL/slh-dsa-sha2-256f`),
`mlkem1024`, `mldsa87`, `sntrup_nip`. `slhshake256f` в этом списке нет и в релиз
не входит: в `cmake/CryptoComposition.cmake` от SLH присутствует ровно одна
запись (`slh-dsa-sha2-256f`), то же в снапшоте реестра (62 записи, `slh-dsa-sha2-
256f`), и решение владельца это подтверждает — «В v1.0 не входят: …
SLH-DSA-SHAKE-256f» (`OWNER-DECISIONS-FINAL-2026-12-08.md:99`,
`SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md:460`). Ядро SHAKE-256f в CryptoLab
не переносилось, поэтому его CT-вердикт ничего не доказывает про собираемую
библиотеку.

### 4.1 Остаток в рамках релиза: один замер и одно решение владельца

По алгоритмам, реально входящим в CryptoLab, незакрыты ровно две позиции.

1. `ML-DSA` — `NEEDS_INVESTIGATION` по итогам E4, и experiment `E5` не выполнен
   (`audits/handover-2026-12-08/00-HANDOVER.md:182-183`). E5 — taint с
   увеличенной глубиной на ML-KEM (`decaps_mismatch`, 8 раундов вместо штатных):
   проверка, что чистота не зависит от числа раундов. Определение, ожидаемые
   артефакты и критерии —
   `pq/CT_AUDIT_REWORKED/review/mlkem1024/MLKEM_CT_ANALYSIS.md:482-490`.
   Приоритет E5 в разборе — последний (E1 → E3 → E4 → E2 → E5).

```sh
cd /home/xximde/pq/CT_AUDIT_REWORKED
timeout 10800 valgrind --tool=memcheck --error-exitcode=99 --track-origins=yes \
  --num-callers=40 --error-limit=no --vgdb=no \
  review/mlkem1024/run-20261118-212256/build/bin_gcc/mlkem1024_taint \
  --scenario decaps_mismatch --rounds 8 --seed 630408902
```

Критерий: `TAINT_RUN: completed`, `ERROR SUMMARY: 0 errors`, `CT_OP_ERRORS: 0`.
Запуск — за владельцем.

Две детали, которые нельзя вывести из текста разбора:

* путь harnessа в `MLKEM_CT_ANALYSIS.md` — `results/run-20261118-212256/…`, и в
  текущем дереве такого каталога нет (`ls results/` даёт `review-20261118`,
  `reattribute-*` и отдельные логи). Артефакты того прогона лежат в
  `review/mlkem1024/run-20261118-212256/build/bin_{gcc,clang}/` — там реальные
  ELF-бинарники (`mlkem1024_taint`, 317 696 Б, BuildID
  `27092ea8a258ef0b60d85c86db9244c9a71a0cef`), из которых и команда выше. Если на
  хосте дерево разложено иначе, путь надо взять оттуда, а не полагаться на номер
  прогона из документа;
* нумерация `E*` в этом репозитории неоднозначна: для ML-KEM это эксперименты
  разбора (E1…E5), а для ML-DSA — шаги аудиторской программы E4–E8
  (`review/ml-dsa87/APPROVAL.md:4,32`). Формулировка «E5 не выполнен» в §5.5
  пакета аудитору относится к ML-KEM; по ML-DSA незакрыт вердикт NEEDS_INVESTIGATION
  и программа E4–E8 целиком. Никакой из этих E* не про SHAKE.

2. Решение владельца по модели угрозы `slh-public-derivative@1`
   (`approval: "pending"`) — без него вердикт SLH-DSA-SHA2-256f остаётся `6
   PENDING_OWNER_ADJUDICATION`, см. §4.3 и п. 9 директивы приёмки.

Сама матрица deep-прогонов in-scope-реализаций не требует перезапуска: если
нужен свежий baseline — §4.2. Дерево-дубликат и SHAKE-шаги в приёмку не входят
(§4.1.1, §4 устаревших позиций).

Единственный незакрытый `INCONCLUSIVE` относился к `slhshake256f` (два deep-шага
dudect `sign_keyvar`), и по пункту 8 директивы релизной приёмки он вынесен за
рамки релиза в §4.1.1. Он не блокирует вердикт v1.0.

### 4.1.1 Вне рамок релиза: deep-шаги SLH-DSA-SHAKE-256f

Это отложенное исследование, не шаг приёмки. Причина остатка:
`TMO_DUDECT_DEEP_SLH=14400` (`run_ct_audit.sh:116-119`) выведен из bench-скорости
94.6 мс/оп, а in-harness стоимость ≈2× (180–240 мс/оп) — шаги были убиты по
таймауту и помечены `INCONCLUSIVE`. Реальный бюджет — 18 000–24 000 с, ниже
используется `--timeout 28800` с запасом. Команды сохранены, чтобы исследование
не пришлось восстанавливать по памяти, если владелец решит его возобновить.

```sh
# пред-проверка матрицы, ничего не пишет
bash run_ct_audit.sh deep --algorithm slhshake256f --compiler both --tool dudect \
     --scenario sign_keyvar --seed 770209441 --timeout 28800 --output /tmp/preflight --dry-run

NEW=results/rerun-20261208-deep-shake-signkeyvar
nohup bash run_ct_audit.sh deep \
  --algorithm slhshake256f --compiler both --tool dudect --scenario sign_keyvar \
  --seed 770209441 --timeout 28800 --output "$NEW" \
  > "$NEW.nohup.log" 2>&1 &
```

Ориентир: ~10–12 ч на оба шага последовательно, ≤13.5 ч по худшей оценке.
Прогресс: `tail -f "$NEW"/steps/*_sign_keyvar.stdout` (fflush на каждый батч).
Сверка полноты измерения: `DUDECT_MEAS: 79956` (deep = 20000×5) в шаге; значение
`meas=0` означает убитый шаг, а не «измерений не было».

### 4.2 Полный прогон остальных реализаций (если нужен свежий baseline)

```sh
cd /home/xximde/pq/CT_AUDIT_REWORKED
bash run_ct_audit.sh deep --compiler both --seed 770209441 \
     --output results/deep-$(date -u +%Y%m%dT%H%M%SZ)
```

`deep` = dudect 20000×5 + taint 3 раунда + perf + objdump-сканы; `full` = 500×45
(~21516 посчитанных входов, порог вердикта) + taint 1 раунд; `quick` — проверка
инфраструктуры и контролей. Только production-ядра без кооперативной
деклассификации: `--tool strict` (mlkem1024, mldsa87, slhsha2256f).

Вызов без `--algorithm` прогоняет все реализации дерева CT_AUDIT_REWORKED, а их
там больше, чем в реестре CryptoLab. Для релизной приёмки такой прогон надо
ограничивать in-scope-реализациями явно, через `--algorithm` по списку выше, и
сообщать аудитору вердикты только по ним; SHAKE-256f в релизном отчёте быть не
должно (п. 8 директивы).

### 4.3 Отчёт, campaign-гейт и вердикт

```sh
RUN=results/deep-<ts>              # in-scope-прогон из §4.2
python3 report.py "$RUN"           # CT_REPORT.md + campaign_gate.json/.rc
python3 security.py capture "$RUN" ../FINAL
python3 security.py seal    "$RUN" ../FINAL
```

Прежняя редакция этого раздела использовала переменную `$NEW` из deep-шагов
SHAKE-256f; сейчас эти шаги вынесены в §4.1.1 (вне рамок релиза), поэтому
отчёт/гейт/seal привязаны к in-scope-прогону. Две команды из разных разделов на
одну переменную — это ловушка: `report.py "$NEW"` после §4.1.1 описывал бы
исследовательский прогон так, будто это релизный вердикт.

Коды выхода гейта (`security.py:1002`, разбор в `run_ct_audit.sh:1646-1653`):
`0 CLEAN`, `1 INFRASTRUCTURE_FAILURE`, `2 USAGE_ERROR`,
`3 MANDATORY_CHECKS_INCOMPLETE`, `4 SECURITY_FINDINGS_BLOCKING`,
`5` — оба сразу, `6 PENDING_OWNER_ADJUDICATION`. Runner передаёт код гейта своим
кодом выхода (`exit "$GATE_RC"`), так что `rc=0` теперь действительно означает
совпадение технической полноты и security-вердикта.

`6` для SLH — ожидаемое состояние до решения владельца: модель
`slh-public-derivative@1` в `threat_models.json` имеет `"approval": "pending"`.
Про `security_reviews.json` надо различать два случая. В **новом** прогоне на
Debian файла в каталоге нет, и пока его нет, ни одна находка не может стать
`ACCEPTABLE`. В **закрытом локальном прогоне** (оба дерева ре-атрибуции
`results/reattribute-2026120{5,6}/run-20261204-194050/security_reviews.json`,
41 запись, SHA-256 `5fc48a171c041562da327fb925a531e363e092253d51a7b3d9506aff88d1bfe8`)
файл уже лежит, записи проходят схему, но помечены
`reviewer_status: "pending-owner-approval"`, а `reviewer` прямо говорит «not yet
approved». Это черновики, а не экспертные отзывы; гейт поле `reviewer_status` не
читает, поэтому перевели бы находки в `ACCEPTABLE / FINAL` по одному переключению
`approval` — см. §4 пакета адъюдикации
`audits/SLH-THREAT-MODEL-ADJUDICATION-2026-12-08.md`. Перевести находки в
`ACCEPTABLE` может только эксперт: файл `security_reviews.json` кладётся в
каталог прогона (не в репозиторий), поля и проверки — `security.py:735-829`
(`finding_id`, `observation_sha256`, `reviewer`, `dataflow`, `threat_analysis`,
`scope` с подстрокой `path:line` одного сайта, `dependency: "PUBLIC"`,
`complete_dataflow: true`, `source_witness{path,line,sha256_lf}`,
`implementation`/`compiler`/`scenario` как у шага, `artifacts` с хешами из
provenance включая `steps/<key>.cmd` и `.stderr`, `instruction.address`,
`binary{path,sha256}`, `taint_origin{function,creation:"client request"}`,
`admissibility{proof:"exclusive-public-dataflow",argument,verifier_recomputes:true}`).
Поле `approval` в `threat_models.json` меняет только владелец; ни один отчёт или
скрипт делать этого не должен.

### 4.4 Проверка самого инструментария

Контроли `test_native.py` запускают собранные под данный хост harness-бинари,
поэтому их нужно собрать до прогона:

```sh
cd /home/xximde/pq/CT_AUDIT_REWORKED
make >/dev/null 2>&1; echo "MAKE_RC=$?"          # all_gcc, бинари в build/bin_gcc
CT_TEST_BIN=build/bin_gcc python3 -m pytest controls/ -q
```

Что проверяется: `test_campaign_gate.py` (коды 0/1/2/3/4/5/6), `test_native.py`
контракты harness-а и taint-источники, `test_report.py`, `test_runner.py`,
`test_policy_binding.py` и `test_policy_digest.py` (вердикт привязан к политике и
её дайджесту), `test_slh_attribution.py`, `test_slh_orchestrator.py` — 126
идентифицируемых тестов.

На этом Windows-хосте прогон `python -m pytest controls/ -q` даёт
`39 failed, 119 passed, 2 skipped, 134 subtests passed (2:04)`: все 39 падений —
`FileNotFoundError` на `build/localgcc/bin_gcc/*_contract.exe`, каталога `build/`
здесь нет вообще. Это отсутствие хост-сборки, а не отказ проверки; на Debian после
`make` эти же тесты должны пройти. На этом хосте они никогда зелёными не
заявлялись.

## 5. Документационные гейты на том же хосте (опционально)

```sh
cd ~/DOCS-Web
python3 tools/source_lock.py resolve --project cryptolab --source dev --clone ~/cryptolab
python3 tools/check_cryptolab_registry.py --source ~/cryptolab
python3 tools/check_cryptolab_docs.py --selftest && python3 tools/check_cryptolab_docs.py
python3 tools/validate_docs.py
```

`--clone` обязателен: `tools/.source-local` указывает на FormaGUI, и без него
резолвер берёт чужое дерево. Разрешение подмодулей реализовано и закрыто на этом
хосте: `source_lock.py` вытаскивает gitlink-деревья из закреплённого коммита
(`extract_submodules()`), поэтому двух ошибок цитирования `vendor/SDL`, которые
были в этом списке раньше, больше нет — `validate_docs.py` зелёный целиком, кроме
единственного предупреждения (см. `00-HANDOVER.md`, §5.1).

`tools/check_cryptolab_examples.py` из linux-списка намеренно убран: гейт привязан
к Windows-хосту и на Debian не выполнится. Пути к компиляторам заданы буквально
(`tools/check_cryptolab_examples.py:40-44` — `F:/System/mingw64/bin/gcc.exe`,
`F:/System/LLVM/bin/clang.exe` с флагом `--target=x86_64-w64-mingw32`,
`F:/System/mingw64/bin/objdump.exe`), каталоги сборок — `build-m-gcc-rel` /
`build-m-clang-rel`, а проверка динамической линковки ищет в дампе строку
`DLL Name: cryptolab.dll`, то есть формат PE. Переопределения через `PATH` или
окружение у скрипта нет, только `--repo`. Сам прогон уже сделан на Windows и
зафиксирован в `content-src/cryptolab/examples/outputs.json`; `check_cryptolab_docs.py` читает этот
протокол и ничего не перекомпилирует (`check_cryptolab_docs.py:216-223` импортирует
из скрипта только проверку цитирования), поэтому на Debian отсутствие запуска
примеров ни на что не влияет. Если нужна независимая перезапись протокола — это
отдельный Windows-прогон, а не часть debian-чек-листа.
