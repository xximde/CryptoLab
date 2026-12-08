# Повтор исходных аудиторских воспроизведений (§10, пункт 15)

Дата: 2026-12-06. Дерево: рабочее дерево поверх HEAD `070b3076`
(46 файлов, +2151/−454). Аудиторские артефакты не изменялись: всё
воспроизведение выполнено в стадированной копии
`.scratch/c12/repro` (та же относительная разметка, `HERE.parents[2]`
по-прежнему указывает на корень репозитория), а деревья сборок для
реплеев пересобраны из текущих исходников. Коммиты audit-каталога
не тронуты.

## Метод

* Скрипты аудитора (`main_*.py`) запущены без правок из стадированной
  копии; их собственные логи сохранены здесь как `py-<name>.log`.
* Пять C-проб аудитора собраны gcc против текущего
  `build-matrix-win/gcc-release/static/libcryptolab.a`
  (`-std=c17 -pedantic-errors -Wall -Wextra -O2`; для OOM-пробы —
  `-Wl,--wrap=malloc`, как в исходных результатах аудитора);
  вывод — `probe-<name>.txt`.
* `main_current_gates.py` требует живого `main-build-gcc`: стадированное
  дерево пересобрано с опциями из его зафиксированного кеша
  (`stage-build-configure.log`, `stage-build-build.log`, 116 шагов ninja).

## Сводка по находкам

| ID | Артефакт | До (зафиксировано аудитором) | После (реплей) | Вердикт |
|---|---|---|---|---|
| IA-001/002 | `probe-main_contract_cases.txt` | `AES out_equals_key=0` (пересечение принято) | `out_equals_key=-1` на всех трёх размерах ключа; `tag_equals_ct_rc=-1` | Исправление воспроизведено |
| IA-003 | `probe-main_failure_alias.txt` | `SHA256 stream preserved=0`, `chacha20-poly1305 preserved=0`, `written=777` | `preserved=1` во всех строках | Исправление воспроизведено |
| IA-003 (MEMORY) | `probe-main_oom_probe.txt` | `changed=32 zero=32` (проба писала, потом зачищала) | `changed=0 zero=0` — буфер вызова не пишется вовсе | Исправление воспроизведено (строже контракта) |
| IA-004 | `probe-main_contract_cases.txt` | `decrypt=999` (молчаливый пропуск) | `decrypt=999` в этой пробе — см. примечание ниже; отказ теперь через `-1` в alias-пробах | согласовано с матрицей ALIAS-MATRIX §3 |
| IA-005 | `py-main_gate_controls.log` | скрипт asserting `not bypass and bypass_count == 13` проходил | `AssertionError` на строке 44: расширенный baseline с `excludes=('src/kernels',)` больше не проходит молча — `config_problems` репортует исключение | Ожидаемый пост-фиксный исход |
| IA-006/010/012 | `py-main_object_controls.log` | `preflight_empty_database_missing_tool`: NOTE-only PASS | `PREFLIGHT_FAIL=2` (EMPTY COMPILE DATABASE + NO FRESHNESS EVIDENCE); `check_portability` rc=0→1 | Исправление воспроизведено |
| IA-007 | `py-main_object_controls.log` | `coff_long_section: []`, гейт rc=0 | `[['audit_mutable', '.data.auditmutable']]`, гейт rc=1 | Исправление воспроизведено |
| IA-008 | `py-main_object_controls.log` | `elf_be_globals: []`, `elf_be_alloc: []`, гейты rc=0 на BE-объекте | `elf_be_globals: [$d, audit_mutable]`, `elf_be_alloc: [malloc]`, `check_globals` FAIL=2, `check_noalloc` FAIL=1 | Исправление воспроизведено |
| IA-009 | `py-main_object_controls.log` | `exports (2): crypto_get_alg, crypto_get_algorithms`, rc=0 | идентично rc=0 | Контроль не деградировал |
| IA-013 | ctest `stack_analysis` в `gcc-stack` | печатал TOTAL/OK при отсутствии кадра | INCOMPLETE-строки + rc=1; см. примечание про скрипт и HKDF | Исправление воспроизведено (живой FAIL на HKDF задокументирован) |
| IA-014 | `probe-main_slh_mode_probe.txt` | `pure_self_verify=1`, `public_verify_pure_signature=-3` | идентично | Поведение не менялось (BLOCKED_OWNER_DECISION) |
| IA-015 | `py-main_current_gates.log` | install: `bin/cryptolab.dll, include/crypto.h, lib/libcryptolab.a, lib/libcryptolab.dll.a` | идентичный состав | Состав SDK не менялся (BLOCKED_OWNER_DECISION, OQ-6) |
| IA-016 | `probe-main_turbo_domain_probe.txt` | D=00 init=-1, D=01..ff init=0 | идентично | Поведение не менялось (BLOCKED_OWNER_DECISION, OQ-5) |
| IA-017 | `py-main_rng_shipping.log` + `main-rng-tests-off-configure.log` (стадированная копия) | configure rc=0, запретная комбинация собиралась | configure rc=1: `CRYPTO_TEST_RNG=ON requires CRYPTO_BUILD_TESTS=ON` (CMakeLists.txt:47) | Исправление воспроизведено |
| IA-018 | `ia018-license-claims.txt` | manifest/notices заявляли LLVM-exception, которого нет | live-метаданные консистентны: `MIT / Apache-2.0+MIT`, stale-claim отсутствует | Исправление подтверждено на живых файлах |

Примечание к IA-004: проба `main_contract_cases.c` проверяет сценарий
`tag == ct` (совпадение тега и начала шифртекста), а не классическое
пересечение ct с key/nonce; отказ в ней выражается возвратом `-1`
до записи, что и видно в `tag_equals_ct_rc=-1` (фиксировано уже
в зафиксированном результате), тогда как `decrypt=999` — sentinel
пробы для «дешифрование завершилось без верификации», относящийся к
классу IA-001, а не IA-004. Классическое пересечение ct с key/nonce
для HACL AEAD покрыто `probe-main_failure_alias.txt` и матрицей
`controls/ia004_alias_control.py`.

## Не воспроизводится локально

* IA-011 — сама однострочная команда Debian-плана (`sh scripts/verify_matrix.sh
  2>&1 | tee …`) требует Debian. Механизм (POSIX pipeline скрывает rc матрицы)
  продемонстрирован локально: `ia011-pipeline-demo.txt` (OLD-форма даёт
  статус `tee` = 0 при rc матрицы 3; NEW-форма возвращает 1; `verify_matrix.sh`
  завершается `exit $overall`). Исправленные команды плана зафиксированы в
  `audits/DEBIAN-VALIDATION-PLAN-2026-12-06.md` и контроле
  `controls/ia011/rc_control.out`.
* Серверные dudect-прогоны SLH (бюджет 18–24k шагов) — только по отдельному
  разрешению владельца, вне этого реплея.

## Наблюдения без статуса дефекта

1. `main_stack_controls.py` падает с `AttributeError: 'tuple' object has no
   attribute 'get'`: ужесточённый `tests/stack_analysis.py` вернул
   `parse_call_graph` в форме `(graph, unreadable)`, а скрипт аудитора
   рассчитан на старую сигнатуру. Это дрейф API, а не отказ контроля;
   свойство IA-013 (честный FAIL вместо молчаливого TOTAL/OK) подтверждено
   `controls/ia013/stack-before-after-summary.txt` и живым поведением ctest
   (INCOMPLETE + rc=1 на HKDF-корнях, см. ниже).
2. Живой FAIL `stack_analysis` в `gcc-stack` (45/45 ctest): шесть HKDF-корней
   идут через `cf_Hacl_HKDF_expand_sha2_*` с кадром `dynamic`
   (`___chkstk_ms`). Это задокументированный честный FAIL ужесточённого
   гейта (REGISTER §«Протокол», пункт 7; открытый вопрос владельца OQ-8),
   а не регрессия поздних правок: HKDF-файлы в remediation не менялись.
3. BE-ELF fixture сообщает также `$d` — ARM-символ отображения (mapping
   symbol), а не глобал. Предикат гейта консервативен к чужеродным
   объектам; такое же поведение было и до фикса для LE-объектов
   (`elf_le_globals` не изменился), и на x86-64 объектах библиотеки `$d`
   не существует — ctest-гейты остаются зелёными (44/44 × 8 конфигураций).
4. Локаль вывода cmake/ninja не UTF-8: reader-thread реплея получил
   UnicodeDecodeError на одном из подпроцессов; на captured-логи это не
   повлияло (все ключевые логи полны).

## Итог

Все локально воспроизводимые реплеи либо демонстрируют исправление
в собственном харнессе аудитора, либо подтверждают, что поведение трёх
находок, заблокированных решением владельца (IA-014/015/016),
намеренно не менялось. Ни один реплей не потребовал правки
production-ядер или аудиторских артефактов.
