# REMEDIATION-STAGE2-VERIFICATION — свежая батарея и целостность (2026-12-07)

Финальная доступная локальная батарея этапа 2 (§15 постановки) и проверка
целостности (§17). Все конфигурации пересобраны и перепрогнаны с нуля в
день записи; логи — `controls/stage2-battery/`. VERIFIED не присваивается:
Debian-прогон (ELF-ветки гейтов, LSan, `getrandom()`, CT-кампании) не
выполнялся — нет Linux-хоста (§16-дополнение Debian-плана).

## §1. Конфигурации

Окружение: Windows 10.0.26300 x64, MinGW GCC 16.2 (`F:/System/mingw64`),
LLVM clang 23.1.5 (`F:/System/LLVM`), CMake+Ninja, HEAD `070b3076`,
изменения этапа 1–2 в рабочем дереве (без коммитов). Пересборка каждого
дерева: `cmake .` → `cmake --build .` → полный `ctest --output-on-failure`.

| Конфигурация | Дерево | Результат | Лог |
|---|---|---|---|
| GCC Release | `build-matrix-win/gcc-release` | **47/47 PASS** (rc=0) | `gcc-release-ctest.log` |
| GCC Debug | `build-matrix-win/gcc-debug` | **47/47 PASS** | `gcc-debug-ctest.log` |
| Clang Debug | `build-matrix-win/clang-debug` | **47/47 PASS** | `clang-debug-ctest.log` |
| Clang Release | `build-matrix-win/clang-release` | **47/47 PASS** | `clang-release-ctest.log` |
| GCC test RNG | `build-matrix-win/gcc-testrng` | **49/49 PASS**; twin-артефакты `static/libcryptolab.a` + `static/libcryptolab_testrng.a`; `check_globals`/`check_exports`/`check_test_rng_isolation` присутствуют и зелёные (unregister устранён OQ-7) | `gcc-testrng-ctest.log` |
| Clang ASan | `build-matrix-win/clang-asan` | **47/47 PASS** при санкционированном окружении | `clang-asan-ctest.log` |
| Clang UBSan | `build-matrix-win/clang-ubsan` | **47/47 PASS** | `clang-ubsan-ctest.log` |
| GCC stack usage | `build-matrix-win/gcc-stack` | **47/48**: единственный FAIL — `stack_analysis` на шести HKDF-корнях (`cf_hacl_hkdf_*_{derive,expand}` через `cf_Hacl_HKDF_expand_sha2_*`, кадры `dynamic`); задокументированный честный FAIL (OQ-8), граница доказана аналитически | `gcc-stack-ctest.log` |
| Foundation OFF | `build-matrix-win/foundation-off` (новое дерево, Release/GCC, `CRYPTO_FOUNDATION=OFF`) | **20/20 PASS** | `foundation-off-ctest.log` |
| production static/shared | каждый из 8 конфигов собирает оба артефакта; `check_static_link`(+selftest) и `check_exports` зелёные в каждом | см. §3 п.9 | — |
| test-only артефакты | gcc-testrng: `libcryptolab_testrng.a` без install/export | см. §1 строка testrng | — |
| install SDK | `check_install_sdk` в каждом конфиге | зелёный во всех 9 | внутри ctest-логов |

### 1.1. Окружение ASan

Первый прогон `clang-asan` без рантайма на PATH дал 27 отказов с
`Exit code 0xc0000135` (STATUS_DLL_NOT_FOUND) — отказ окружения, не кода;
после санкционированного окружения (`ASAN_OPTIONS=allocator_may_return_null=1`,
`PATH += /f/System/LLVM/lib/clang/23/lib/windows` — каталог
`clang_rt.asan_dynamic-x86_64.dll`, как в `scripts/verify_matrix.sh:295-308`)
— 47/47 PASS. Оба лога сохранены (`clang-asan-ctest.log` — финальный зелёный).
Классификация «отказ окружения» подтверждена кодом исключения загрузчика;
ни один sanitizer-отчёт не появлялся.

### 1.2. Состав реестра 47 тестов (полный)

`test_crypto` (KAT/differential/registry consistency), `test_threads`
(concurrency), `test_kat_mlkem`, `test_kat_mldsa`, `test_kat_slhdsa`,
`test_slh_pure` (IA-014), `test_cf_util`, 13 `test_foundation_*`
(refusal semantics 897 checks, capabilities 377 checks, aliasing, scrub),
4 `test_oracle_*` (interop с libsodium/monocypher/xz, zeroization),
`check_exports` (exact exports + ABI shared), `check_globals`, `check_noalloc`,
`check_portability`(+selftest), `check_kernel_integrity`(+selftest),
`check_static_link`(+selftest), `check_test_rng_isolation`, `check_install_sdk`
(install contents + license completeness), `check_infra_negative`
(negative controls + freshness), `check_foundation_selftest`,
`verify_foundation` (Foundation integrity/provenance), `verify_sha256`,
`check_aegis_vectors`(+selftest), `check_libsodium_vectors`(+selftest),
`check_crc_tables`.

## §2. Оригинальные репродукции аудитора (свежий прогон)

Стадированные копии (`.scratch/stage2-battery-repro`, `.scratch/c12/repro-s2`,
`.scratch/battery/c12/ia013r`); каталог аудита не тронут. Логи —
`controls/stage2-battery/replay2/`.

| Проба | Исход | Сверка с этапом 1 |
|---|---|---|
| `main_contract_cases` | exit=0 | идентично (фиксированное поведение стабильно) |
| `main_failure_alias` | exit=0 | 1 дельта: `small chacha20-poly1305 … written=777→0` — ровно OQ-2 (отказ обнуляет `*written`) |
| `main_oom_probe` (`--wrap=malloc`) | exit=0, `changed=0 zero=0` | идентично |
| `main_slh_mode_probe` | exit=1, 8 значений сместились | ровно IA-014: `public_equals_internal=1→0`, `public_equals_pure_empty_context=0→1`, `pure_verify_public_signature=0→1`, `public_verify_pure_signature=-3→0`, `prefixed=0→-3`; exit=1 — assert фиксации аудита на old-поведении (fixture не переписывается) |
| `main_turbo_domain_probe` | exit=0 | ровно IA-016/OQ-5: `D=80/ff init=0→-1`; D=01..7F без изменений |
| `main_registry_probe` | exit=0 | байт-в-байт идентичен `controls/ia002/main_registry_probe-fixed.txt` |
| `main_object_controls.py` | exit=0 | post-fix ловли на месте: `coff_long_section` rc=1, BE-ELF rc=1, `preflight_empty_database_missing_tool` = PREFLIGHT_FAIL (2 причины), exports rc=0 |
| `main_current_gates.py` | exit=0 | гейты зелёные на живом дереве |
| `main_rng_shipping.py` | exit=1 | ожидаемое: configure отказывает запрещённой комбинации |
| `main_gate_controls.py` | exit=1 | ожидаемое: assert на bypass-счётчике — исключение родительского каталога больше не проходит молча |
| `ia013-replay-adapted.py` | exit=0, все PASS | `dynamic,bounded` разбирается, не-статические кадры помечаются uncertain, рекурсия помечается; rc=1 ожидаем |

Каждая дельта — реализованное решение владельца; ни одна дельта не является
нежелательной регрессией. Clang-покрытие тех же поведений — в полных ctest
прогонах clang-конфигураций (47/47 ×2).

## §3. Целостность (§17, все 17 пунктов)

| № | Пункт | Результат | Доказательство |
|---|---|---|---|
| 1 | Полный Git diff просмотрен | 57 отслеживаемых файлов `+3416/−590` (этап 1+2 суммарно); состав — обёртки (IA-001/003/004, OQ-2/3/5, NF-02), тесты/гейты, `CMakeLists.txt`, документы remediation, `include/crypto.h` (только комментарии) | `git diff --stat`; REGISTER §2 (поэтапный разбор) |
| 2 | Diff относительно аудиторского HEAD | HEAD и есть аудиторский `070b3076`; всё изменение — незакоммиченное рабочее дерево поверх него; поэтапная атрибуция: этап 1 — REGISTER §2 (46 файлов, `+2151/−454`), этап 2 — OWNER-DECISIONS-IMPLEMENTATION + CANDIDATES §15 | `git status`, snapshots/stage1-checkpoint |
| 3 | Diff относительно начала этапа 2 | суммарные цифры выше минус этап 1; пофайловая атрибуция в REGISTER §2 (колонка «Находки») и CANDIDATES §15; отдельного снапшота начала этапа 2 не снималось — заявка честно фиксирует это ограничение | REGISTER §2, CANDIDATES §15 |
| 4 | Неизменность PQ-ядер | **188 файлов байт-в-байт по 2 baseline** во всех 9 конфигурациях; `git status` по `src/kernels/**` пуст | `check_kernel_integrity` в каждом ctest-логе |
| 5 | Неизменность upstream-байтов | `verify_foundation` зелёный (13 компонентов / 170 закреплённых файлов); единственное изменение под `src/foundation/upstream/` — `hacl/FOUNDATION_MANIFEST.json` (собственная metadata, поле `license`, IA-018/OQ-9) — не исходник | ctest-логи, `git status` |
| 6 | Допустимые изменения собственных manifests | ровно один: `src/foundation/upstream/hacl/FOUNDATION_MANIFEST.json` (license-атрибуция по фактическим текстам, OQ-9); `EXTRACTION_MANIFEST.json`, PATCH_MANIFEST-цепочка, `PQ_KERNEL_ASM_ALLOWANCE.json` — не менялись | `git status` |
| 7 | Сохранность независимого аудита | `audits/independent-2026-12-06/` не модифицировался (untracked, содержимое не тронуто; реплеи — только через стадированные копии) | `git status`; REPLAY-RESULTS.md |
| 8 | Отсутствие несанкционированных ABI-изменений | `git diff include/crypto.h`: 42 строки, **0 не-комментарийных**; проба против свежего архива: `sizeof=184 align=8 count=62` — прежние значения | `.scratch/oq10-probe/abi_probe.txt` |
| 9 | Ровно два production-экспорта | `check_exports` rc=0 во всех конфигурациях; списки экспортов shared-DLL GCC и clang идентичны | `controls/stage2-battery/exports-{gcc,clang}-shared.txt` |
| 10 | Отсутствие новых production-зависимостей | diff `CMakeLists.txt`: 0 новых `find_package`/`FetchContent`/`pkg_check`; новые `target_link_libraries` — только внутренние цели и санкционированный `-lbcrypt` | `git diff CMakeLists.txt` |
| 11 | Отсутствие запрещённых собственных аллокаций | `check_noalloc` зелёный во всех конфигурациях | ctest-логи |
| 12 | Отсутствие production test RNG | `check_test_rng_isolation` зелёный во всех конфигурациях; production-архив без RNG-хуков/состояния | ctest-логи; TEST-RNG-ISOLATION.md |
| 13 | Отсутствие ослабленных assertions | удалено 27 строк с CHECK/ASSERT, добавлено 164; удалённые — переписывания (инверсия «отказ обнуляет» по IA-003, переписанный макрос `CHECK` NF-09), не удаления | `git diff tests/` |
| 14 | Отсутствие ослабленных гейтов | гейты стали безусловнее: unregister `check_globals`/`check_exports` в testrng устранён (OQ-7), оба гейта + `check_test_rng_isolation` зелёные в testrng (49/49); пороги вакуума/свежести сохранены | ctest-логи; REGISTER §5.6 |
| 15 | Отсутствие новых необоснованных allowlists | ровно один новый: точечный allowlist «symbol+target» в `check_globals` для test RNG — решение владельца OQ-7 с пин-дисциплиной | TEST-RNG-ISOLATION.md |
| 16 | Сохранность evidence | каталоги этапа 1 (`controls/`, `controls/replay/`, `controls/ia013/`) не изменялись; новые доказательства — в новых каталогах (`controls/stage2-battery/`, `controls/ia014/`, `controls/ia017/stage2/`, `controls/ia015/`, `controls/ia016/`); артефакты этапа 1, на которые ссылаются отчёты, на месте | `git status`; наличие файлов |
| 17 | Новые тесты/документы не потеряны | untracked: 9 позиций, все — продукты этапа (2 новых гейта, 2 новых теста C + 1 pure-KAT header + allowlist JSON, каталог remediation, каталог аудита) — полный список в REGISTER §2 и здесь §1 | `git status --porcelain` |

## §4. Ограничения

- Debian/Linux: ELF-ветки property-гейтов, LSan, `getrandom()`, dlopen/shared
  ELF-поверхность, CT-кампании — не выполнены (нет Linux-хоста); план —
  Debian-план §9.
- Длинные CT-кампании не запускались (запрещено без отдельного разрешения).
- OOM-поведение ASan: `allocator_may_return_null=1` — санкционировано;
  LSan на Windows отсутствует (платформенное ограничение, записано в
  verify_matrix.sh и в плане).
- Снапшот начала этапа 2 не снимался; поэтапная атрибуция опирается на
  зафиксированные цифры этапа 1 (REGISTER §2) и текущий суммарный diff.

## §5. Файлы доказательств

- Логи батареи: `audits/remediation-2026-12-06/controls/stage2-battery/`
  (configure/build/ctest × 9 конфигураций, export-листы × 2).
- Реплеи: `controls/stage2-battery/replay2/` (пробы × 6, python-контроли × 4,
  ia013-адаптированный реплей).
- ABI-проба: `.scratch/oq10-probe/abi_probe.{c,txt}` (проба в scratch,
  не в evidence-каталоге, ссылка зафиксирована здесь).
- Реестровый дамп 62 ID: `.scratch/oq10-probe/registry_dump.{c,txt}`
  (основа `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §3).

