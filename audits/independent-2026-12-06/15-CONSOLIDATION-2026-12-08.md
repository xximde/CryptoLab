# Консолидация аудиторского пакета — CryptoLab v1.0.0 (2026-12-08)

Дата записи: 2026-12-08. Этот файл — сводка поверх `audits/independent-2026-12-06/`
(00–14) и `audits/remediation-2026-12-06/`, а не новый аудит и не аттестация.
Он отвечает на один вопрос: в каком состоянии находится пакет материалов для
независимой проверки на момент финализации API и документации, какие числа из
декабрьского пакета устарели и что по-прежнему не проверено.

Статусов `VERIFIED` ни одна позиция не имеет: `SECURITY.md` §1–4 сохраняет
`INTEGRATED` как автоматически доказуемый уровень, а `VERIFIED` остаётся за
владельцем. `FIX_IMPLEMENTED` означает «исправление внесено и подтверждено
репродукцией на этом хосте», а не «подтверждено независимым проверщиком».

## 1. Что изменилось с даты пакета 2026-12-06

| Параметр | В пакете 00–14 | Фактически сейчас | Откуда видно |
|---|---|---|---|
| `sizeof(crypto_algorithm)` (LLP64 x64) | 184 | **208** | `tests/test_abi.c:60` (`_Static_assert`), `registry-snapshot.json → live.abi.algorithm` |
| `param_desc` / `param_value` | не было таблиц параметров | 56 / 16 | `test_abi.c`, `live.abi` |
| `hash_ops` / `mac_ops` | в пакете не измерялись | 112 / 160, `ctx_init_ex` в hash_ops @104 (последний слот) и mac_ops @152 | `test_abi.c`, таблица размеров в `API-ABI-FINAL-2026-12-08.md` |
| `ctx_init` | единственный инициализатор | `ctx_init(ctx) ≡ ctx_init_ex(ctx, NULL, 0)`, закреплено тестом | `test_abi.c` |
| Записей в реестре | 62 | 62 — без изменений | `live.count`, `families` (AEAD 7, CHECKSUM 3, CIPHER 5, FAST_HASH 5, HASH 10, KDF 4, KEM 2, MAC 13, PBKDF 1, RNG 1, SIGN 2, XOF 9) |
| Строки параметров | не измерялись | 118 строк в 62 записях; shapes FIXED 55 / RANGE 61 / SET 1 / DEPENDS 1; stages AT_OPERATION 116 / AT_INIT 2 | `live.entries[*].params` в `registry-snapshot.json` |
| Тестов CTest в Release | 41–44 (зависело от этапа) | 53 (`gcc-stack` 54, `gcc-testrng` 55) | `results/mingw64_nt-10.0-26300-x86_64-20261208T004425Z/*/ctest.log` |

Числа в таблицах пересчитаны по живым файлам на дату записи, а не перенесены из
предыдущих отчётов. Строки 00-EXECUTIVE-SUMMARY.md:17 и
02-API-ABI-AUDIT.md:9 про `size184` остаются как протокол измерения, сделанного
2026-12-06; актуальное значение — 208.

## 2. Финальный API и ABI: что зафиксировано

Решение владельца: ABI 208 байт с таблицами параметров и `ctx_init_ex`; вариант
200 байт отклонён. Проект модели — `remediation-2026-12-06/FINAL-PUBLIC-API-DESIGN.md`,
запись состояния после реализации — `remediation-2026-12-06/API-ABI-FINAL-2026-12-08.md`.

Доказательная база на хосте:

- layout и размеры — компилируемыми `_Static_assert` в `tests/test_abi.c`,
  отдельно на GCC 16.2.0 и Clang 23.1.5; расхождений нет;
- эквивалентность `ctx_init` / `ctx_init_ex(ctx, NULL, 0)` и негативные сценарии
  расширенной инициализации — CTest `test_crypto` (62 строки «parameter tables
  coherent», 655 PASS / 0 FAIL) и `test_foundation_blake` (`ctx_init_ex` по всем
  длинам 1..64 / 1..32 против KAT, эквивалентность `ctx_init_len` и one-shot);
- экспорт — ровно `crypto_get_alg` и `crypto_get_algorithms`, строки
  `abi-gcc-release` / `abi-clang-release` в `summary.tsv` сегодняшней батареи;
- таблицы параметров сверены с фактическими контрактами всех 62 записей: формы,
  стадии, правила и режимы — `test_crypto`, матрица capabilities —
  `test_foundation_capabilities` (377 проверок, 0 FAIL), живой дамп реестра —
  `tests/foundation/test_capabilities.c --dump-json`, лёгший в основу
  `registry-snapshot.json`, и `audits/doc-completion-2026-12-08/REGISTRY-PROBE.c`.

## 3. Реестр находок: состояние на дату консолидации

18 дедуплицированных находок (0 P0, 4 P1, 13 P2, 1 P3; 16 REPRODUCED,
2 PROVEN — IA-011 и IA-018). Все закрыты статусом `FIX_IMPLEMENTED`;
ни одна — не `VERIFIED`.

| ID | Приоритет | Статус | Primary evidence |
|---|---|---|---|
| IA-001 | P2 | FIX_IMPLEMENTED | `remediation-2026-12-06/ALIAS-MATRIX.md` §2, `controls/alias-inventory.txt`, `tests/foundation/test_aegis.c` |
| IA-002 | P2 | FIX_IMPLEMENTED | `IA-002-CAPABILITY-MATRIX.md`, `controls/ia002/` (до 9 FAIL, после 377 проверок / 0 FAIL) |
| IA-003 | P2 | FIX_IMPLEMENTED | `IA-003-FAILURE-SEMANTICS.md`, `controls/refusal-probe-final.txt` (506 проверок, 0 падений) |
| IA-004 | P2 | FIX_IMPLEMENTED | `ALIAS-MATRIX.md` §3, `controls/ia004_alias_control.py` |
| IA-005 | P1 | FIX_IMPLEMENTED | `tests/check_kernel_integrity.py` (`config_problems`), 16 контролей selftest |
| IA-006 | P2 | FIX_IMPLEMENTED | `tests/check_kernel_integrity.py` (`baseline_view`, `working_files`) |
| IA-007 | P1 | FIX_IMPLEMENTED | `tests/check_globals.py` (COFF-читалка), `check_globals` + `check_infra_negative` |
| IA-008 | P2 | FIX_IMPLEMENTED | `tests/check_exports.py`, `check_globals.py:246,269,274`, `check_noalloc.py:203,224,229`, контроли LE/BE × ELF64/ELF32 |
| IA-009 | P1 | FIX_IMPLEMENTED | `scripts/verify_matrix.sh`, `tests/check_exports.py --list`, 14 контролей selftest |
| IA-010 | P2 | FIX_IMPLEMENTED | `IA-010-FRESHNESS.md`, `controls/ia010/ia010-verdict-comparison.txt` |
| IA-011 | P2 | FIX_IMPLEMENTED | `IA-011-DEBIAN-COMMANDS.md`, `controls/ia011/rc_control.out` |
| IA-012 | P2 | FIX_IMPLEMENTED | `IA-012-PORTABILITY-VACUUM.md`, `controls/ia012*` |
| IA-013 | P2 | FIX_IMPLEMENTED | `IA-013-STACK-ANALYSIS.md`, `controls/ia013/` (HEAD rc=0 / FIXED rc=1) |
| IA-014 | P1 | FIX_IMPLEMENTED | `SLH-PURE-FIPS205-VALIDATION.md` (OQ-1 APPROVED), `controls/ia014/` |
| IA-015 | P2 | FIX_IMPLEMENTED | `CMakeLists.txt` install, `tests/check_install_sdk.py`, `controls/ia015/` (4 → 27 файлов) |
| IA-016 | P2 | FIX_IMPLEMENTED | `cf_xkcp.c`/`cf_xkcp.h`, `test_xkcp.c` (1178 проверок), `controls/ia016/` (OQ-5 APPROVED) |
| IA-017 | P3 | FIX_IMPLEMENTED | `IA-017-RNG-SHIPPING.md`, `TEST-RNG-ISOLATION.md` (OQ-7 APPROVED), `controls/ia017/stage2/` |
| IA-018 | P2 | FIX_IMPLEMENTED | `IA-018-LICENSE-ATTRIBUTION.md`, `controls/ia018/` (до rc=1, после problems 0) |

## 4. Открытые вопросы владельца и их состояние

| OQ | Предмет | Состояние |
|---|---|---|
| OQ-1 | SLH-DSA pure vs internal (IA-014) | APPROVED и реализовано: pure FIPS 205 через штатные `slh_sign`/`slh_verify`, fallback исключён |
| OQ-2 | `*written` при отказе и допустимость `NULL` | реализовано: 15 функций в 6 обёртках, `WRITTEN-CONTRACT-MATRIX.md`, CTest `test_foundation_refusal` — 897 проверок OK |
| OQ-3 | XOF с нулевой длиной | реализовано, `XOF-ZERO-LENGTH-VALIDATION.md` |
| OQ-4 | Capability «дискретные размеры тега» | направление утверждено владельцем, проект подготовки — в `remediation-2026-12-06` |
| OQ-5 | TurboSHAKE, диапазон `D` | APPROVED и реализовано (IA-016) |
| OQ-6 | Лицензии и notices в install tree | APPROVED и реализовано (IA-015) |
| OQ-7 | Изоляция test RNG | APPROVED и реализовано (этап 2, twin-библиотека) |
| OQ-8 | Численная граница стека на операцию | реализовано (механизм условных доказательств), ждёт независимой проверки |
| OQ-9 | Grant для мультилицензионных компонентов | выполнено, консервативная политика D4 |
| OQ-10 | BLAKE2 streaming: аргумент длины выхода | проект подготовлен, решение ожидается |
| OQ-11 | Область применимости `CRYPTO_CAP_VARIABLE` | проект подготовлен, решение ожидается |

Решения финализации D1–D13 зафиксированы в `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`
(единственный источник истины по ним). Контрактные D-0…D-13 и RD-1…RD-14 —
отдельный набор в `audits/OWNER-DECISIONS-RD-2026-12-05.md`; mixing между
наборами в этом документе нет.

## 5. Прогоны, которые образуют доказательную базу

Свежая полная батарея на финальном API:
`results/mingw64_nt-10.0-26300-x86_64-20261208T004425Z/`

- 8 конфигураций (`gcc-debug`, `clang-debug`, `gcc-release`, `clang-release`,
  `clang-ubsan`, `clang-asan`, `gcc-stack`, `gcc-testrng`) — все PASS, `ctest`
  53/53 в шести из них, 54/54 в `gcc-stack`, 55/55 в `gcc-testrng`; суммарное
  время GCC Release — 54.5 с;
- 15 негативных конфигурационных проверок — каждая отвергнута на этапе
  конфигурации (`negatives/`);
- 2 ABI-строки — экспорт ровно двух символов, оба компилятора;
- 2 install-дерева (`prefix-gcc-release`, `prefix-clang-release`) с сверкой
  точного состава файлов и рабочим потребителем через `find_package`;
- `toolchain.txt`: CMake 4.4.2, Ninja 1.13.2, GCC 16.2.0, Clang 23.1.5,
  Python 3.14.4, binutils 2.47; `repo commit 070b30766f8e…`, `repo dirty yes`.

Предыдущие батареи (`results/…-20261206T091029Z`, `…20261207T185239Z`,
`…20261207T190243Z`, `…20261207T192014Z`, `…20261207T192101Z`) относятся к
состояниям до финального API и сохранены как история. Сопоставлять их с
сегодняшним прогоном нужно осторожно: `…20261206T091029Z` записан при HEAD
`70f612b`, остальные — при `070b3076`, и все с `repo dirty yes`, то есть
различаются ещё и незакоммиченным состоянием дерева, которое git не закрепляет
(см. §9, пункт 1).

Границы стека: `stack_bound.py` + `STACK_BOUND_PROOFS.json` — 456 кадров со
статической границей, 6 записей с границей из контракта на параметры
(`dynamic, bounded`), 38 контроли, профиль — `win-x64-gcc`. Linux-профиля нет,
поэтому на Debian те 6 записей ожидаемо дают `INCOMPLETE`.

## 6. Документация v1.0.0 и её гейты

Портал: DOCS-Web, раздел CryptoLab (dev), 98 страниц — 75 генерируются из
реестра (`tools/build_cryptolab_pages.py`), остальные поддерживаются вручную.
Гейты, каждый из которых падает, а не предупреждает:

- `tools/check_cryptolab_registry.py` — каталог, указатель алгоритмов,
  62 карточки и семейства сверяются с реальным реестром (решение D11);
- `tools/check_cryptolab_examples.py` — 21 пример собираются GCC и Clang на C17
  с `-pedantic-errors`, запускаются, дают побайтово одинаковый вывод и
  совпадают со страницами; динамический пример обязан импортировать
  `cryptolab.dll` (проверка таблицы импорта, а не предположение);
- `tools/check_cryptolab_docs.py` — структура и числа страниц, покрытие имён
  заголовка, навигация ↔ страницы, цитаты примеров, рендер `CHANGELOG.md`,
  согласованность версии и текстовая гигиена; 9 негативных контроли
  (`--selftest`);
- `tools/validate_docs.py` — общий конвейер портала, вызывает предыдущие.

## 7. Что в этом состоянии остаётся непроверенным

1. **Debian/Linux.** Ни одна ELF-ветка гейтов, `getrandom()`, LSan и сама
   сборка на Linux здесь не запускались: Linux-среды на хосте нет (ни WSL, ни
   контейнера). План и команда — §8.
2. **Constant-time.** CT-заключения по семействам остались локальными; 41
   позиция SLH-DSA ждёт отдельного пакета approvals (решение D5), кампании
   dudect/taint на сервере владельца не прогнаны.
3. **Независимая проверка исправлений.** Все 18 находок — `FIX_IMPLEMENTED`;
   `LOCAL_VERIFIED` требует прогона репродукций сторонним проверщиком, а
   воспроизведения с чистого клона (см. §9, пункт 1) пока нет.
4. **Профиль границ стека для Linux** — отсутствует, см. §5.

## 8. Как воспроизвести на сервере владельца

```sh
git -C CryptoLab fetch            # после того, как работа закоммичена
cd CryptoLab
sh scripts/verify_matrix.sh
```

Скрипт — POSIX `sh`, конфигурации: `gcc-debug clang-debug gcc-release
clang-release clang-ubsan clang-asan gcc-stack gcc-testrng`
(`CONFIGS_ALL`, строка 97). Переопределяемое окружение: `CRYPTOLAB_REPO`,
`BUILD_ROOT` (по умолчанию `$REPO/build-debian`), `RESULTS_DIR`
(по умолчанию `$REPO/results/<host>-<utc>`), `JOBS`, `CTEST_TIMEOUT` (900),
`CONFIGS`, `COMPOSITION_FLAGS`, `COMPOSITION_NEGATIVES`, `CC_GCC`, `CC_CLANG`,
`CRYPTO_MATRIX_C_FLAGS*`, `PYTHON`. Каждый прогон создаёт свежие build-деревья,
экспортирует compile database для всех конфигураций и пишет `summary.tsv`,
`toolchain.txt`, `run.log` и `negatives/`; ничего не помечается как PASS, если
это не было запущено. Ожидаемое отличие от Windows-протокола: шесть записей
границ стека в статусе `INCOMPLETE` (нет Linux-профиля) — это не дефект сборки.

## 9. Позиции, которые закрыты быть не могут (нужно действие владельца)

1. **Состояние не зафиксировано в git.** HEAD репозитория — `070b307`
   (2026-12-06), в рабочем дереве 63 изменённых и 27 новых путей; `src/kernels/**`
   и `src/foundation/upstream/**` не тронуты, кроме
   `EXTRACTION_MANIFEST.json` и `hacl/FOUNDATION_MANIFEST.json` (метаданные).
   До коммита доказательство воспроизводится только с этого рабочего дерева,
   а не с клона по хешу. Коммит и push не выполнялись — по запрету.
2. **Версия проекта.** `CMakeLists.txt:3-4` — `project(cryptolab VERSION 0.1.0)`
   при зафиксированном контракте «ABI v1.0.0»: `find_package(CryptoLab 1.0 …)`
   сработает отказом. Требует релизного решения (D7 — целевая версия 1.0.0).
3. **ALIAS-цели.** В build-дереве целей `CryptoLab::crypto` /
   `CryptoLab::crypto_shared` нет; имена появляются только через
   `find_package` (`NAMESPACE CryptoLab::`). Потребителю из `add_subdirectory`
   нужно другое написание — зафиксировано в `limitations.html`.
4. **Ссылка Forma-документации на подмодуль.** `forma/dev/changelog.html:144` и
   `forma/2.0.0/changelog.html:139` цитируют `vendor/SDL/src/video/SDL_video.c:2261`,
   а `vendor/SDL` в FormaGUI — gitlink (режим 160000, SDL commit `f00dc919`),
   то есть содержимого в дереве версии нет и `git archive` его не выносит.
   Гейт прав: проверка не может пройти. Варианты — переформулировать цитату в
   `FormaGUI/CHANGELOG.md` (ссылка на коммит SDL), завести в пайплайне
   подмодульную ветку цитирования с проверкой по рабочему checkout, или
   исключить цитирование вида путь:строка внутри submodule-путей с явной пометкой. Это чужой
   репозиторий и чужое содержимое — решение за владельцем.

## 10. Указатель материалов

- Независимый аудит: `audits/independent-2026-12-06/00…14` и `reproductions/`.
- Remediation и финализация API: `audits/remediation-2026-12-06/`
  (`REGISTER.md`, `FINAL-PUBLIC-API-DESIGN.md`, `API-ABI-FINAL-2026-12-08.md`,
  `ALIAS-MATRIX.md`, `IA-0xx-*.md`, `SLH-APPROVALS-PACKAGE.md`,
  `SLH-PURE-FIPS205-VALIDATION.md`, `REMEDIATION-STAGE2-VERIFICATION.md`).
- Решения: `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`,
  `audits/OWNER-DECISIONS-RD-2026-12-05.md`.
- Provenance ядер: `audits/KERNEL-PROVENANCE-CLOSURE-2026-12-08.md`,
  `audits/kernel-provenance-2026-12-08/verify_provenance.py`,
  `src/kernels/EXTRACTION_MANIFEST.json`.
- Портативность гейтов: `audits/D8-PORTABILITY-GATE-2026-12-05.md`,
  `audits/SNTRUP1277-PORTABILITY-FINDINGS-2026-12-06.md`.
- SLH-DSA: `audits/SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md`.
- Debian: `audits/DEBIAN-VALIDATION-PLAN-2026-12-06.md`, `scripts/verify_matrix.sh`.
- Протоколы батарей: `results/mingw64_nt-10.0-26300-x86_64-<utc>/`.
- Документация: `H:\code\Projects\DOCS-Web\content-src\cryptolab\` и её гейты
  в `H:\code\Projects\DOCS-Web\tools\`.

