# Changelog

Формат — [Keep a Changelog](https://keepachangelog.com/ru/1.1.0/),
версионирование — [SemVer](https://semver.org/lang/ru/).
Текущая собираемая версия: **1.0.0-rc.1** — релизный кандидат замороженного
контракта ABI v1.0.0 (`project(cryptolab VERSION 1.0.0)` и
`CRYPTOLAB_RELEASE_CANDIDATE` в `CMakeLists.txt`, решение владельца D7,
2026-12-08; директива релизной приёмки 2026-12-08, п. 5). Стабильный релиз
**1.0.0** не объявлен: тег, анонс и снятие суффикса `rc.1` — после независимой
верификации. Секция 1.0.0 ниже описывает состояние кандидата.

## [Unreleased]

## [1.0.0-rc.1] — релизный кандидат (стабильный 1.0.0 не объявлен)

### Added

- 2026-12-08: гейты финального API поверх параметрической модели.
  `test_abi` — фиксация layout (размеры/выравнивания 16 публичных типов,
  смещения полей дескриптора, слоты `ctx_init_ex`, значения всех закрытых
  словарей) плюс runtime-часть, читающая 62 дескриптора и 118 строк таблиц по
  литеральным байтовым смещениям; `test_crypto` — инварианты самих таблиц
  (форма/стадия/правило/режимы, окна против полей дескриптора, уникальность
  `(id, stage)`) и негативные сценарии `ctx_init_ex` (NULL с count, дубль,
  чужой id, 0, max+1, неизменность контекста после отказа, эквивалентность
  `ctx_init` и one-shot, воспроизведение длины после `ctx_reset`);
  `test_foundation_capabilities` — поведенческий sweep границ по каждой строке
  таблицы (645 проверок, 118 строк, 0 отказов) с `--selftest` из четырёх
  мутаций, доказывающим что sweep ловит врущую таблицу;
  `test_foundation_blake` — sweep `ctx_init_ex` по всем длинам BLAKE2b/2s
  против KAT. Полный набор: 53/53.

- 2026-12-06: Foundation-слой — 12 компонентов (HACL*, XKCP, BLAKE2, BLAKE3,
  SipHash, Aegis, Ascon, Argon2, BearSSL, libcrc, xxHash, rapidhash),
  121 файл / 47 697 строк; реестр 62 записи, две экспортируемые функции
  без изменений.
- 2026-12-06: SLH-DSA-SHA2-256f (pure FIPS 205 с 2026-12-07) — 13 файлов ядра
  slhdsa-c@dbfe42e, байт-в-байт.
- 2026-12-06: XChaCha20 и XChaCha20-Poly1305 (RD-6, изолированный импорт
  libsodium-кода).
- 2026-12-06: install-SDK с лицензиями и notices (`check_install_sdk`),
  точечный test-RNG-allowlist гейт (`check_test_rng_isolation`).
- 2026-12-06: гейты `check_portability` + per-region pin ассемблера PQ-ядер
  (`PQ_KERNEL_ASM_ALLOWANCE.json`, генератор `gen_kernel_allowance.py`),
  `check_kernel_integrity` против baseline-коммитов.
- 2026-12-08: механизм условно доказанных границ стека (OQ-8 вариант C+):
  `stack_analysis.py --proofs`, `STACK_BOUND_PROOFS.json`,
  `stack_bound_controls` (38 контролей) во всех конфигурациях.
- 2026-12-08: лицензионный addenda-каталог `licenses/` (консервативная
  политика D4): krml — оба текста; slhdsa-c — запись выбранного ISC-grant;
  install-правила и гейт расширены.
- 2026-12-08: проекты финализации: `FINAL-PUBLIC-API-DESIGN.md` (параметрическая
  модель; ABI утверждён владельцем в тот же день в варианте 208 байт, см.
  Changed), `PROVENANCE-GAP-INVENTORY.md`,
  `SLH-APPROVALS-PACKAGE.md`, `OWNER-DECISIONS-FINAL-2026-12-08.md` (D1–D9).
- 2026-12-08: `find_package(CryptoLab)` — настоящий пакет: `install(TARGETS …
  EXPORT CryptoLabTargets)` с `EXPORT_NAME`, `BUILD_INTERFACE`/`INSTALL_INTERFACE`
  и `Config`/`ConfigVersion`; гейты `check_package_config` (два одноразовых
  consumer-проекта, статика и динамика, сверка числа записей реестра с
  собственным `crypto_composition.json` дерева, проверка флейвора линковки
  через `objdump`)
  и `check_package_config_selftest` (fail-closed: без `CryptoLabConfig.cmake`
  consumer обязан провалиться). Evidence —
  `audits/API-SDK-FINALIZATION-2026-12-08.md`.
- 2026-12-08: каталог из 15 невозможных конфигураций проигрывается матрицей
  (`scripts/verify_matrix.sh`, `COMPOSITION_NEGATIVES=on` по умолчанию); кейс
  засчитывается только если ошибку поднял
  `cmake/CryptoComposition.cmake` — отсутствие компилятора даёт `NOT RUN`, а не
  зелёную строку.
- 2026-12-08: `licenses/upstream/sntrup1277/README.md` (D12) — лицензионный
  манифест CryptoLab против оригинального `src/kernels/sntrup1277/LICENSE`,
  который перечисляет поддерживающие файлы лаборатории, не поставляемые здесь:
  digest нетронутого оригинала `3108df64d204ba118f2d4e4e47891550428173df7db9d6b
  ff373510899c0e06b`, таблица «что в архиве / что в SDK» и позиция — файл не
  редактируется. Ядро остаётся байт-в-байт, `check_kernel_integrity` не задет.
- 2026-12-08: сверка каталога документации с составом реестра — обязательный
  шаг пайплайна DOCS-Web (D11): `tools/validate_docs.py` для cryptolab сравнивает
  `catalog.html` с генерируемым `content-src/cryptolab/registry-snapshot.json` и
  с каждым доступным живым источником (`cmake/CryptoComposition.cmake`,
  `crypto_composition.json` сборки), а `tools/test_registry_gate.py` — fail-closed
  контроли самого гейта.

### Changed

- 2026-12-08: версия проекта поднята с `0.1.0` до релизного кандидата
  `1.0.0-rc.1` (директива релизной приёмки, п. 5). `project(cryptolab
  VERSION 1.0.0)` — числовая часть соответствует замороженному контракту
  ABI v1.0.0 и скрипту символьных версий `CRYPTOLAB_1.0`, `SOVERSION` — 1
  (было 0); суффикс `rc.1` несёт `CRYPTOLAB_RELEASE_CANDIDATE` и печатается
  на configure как `CryptoLab 1.0.0-rc.1`. Стабильный 1.0.0, тег и анонс —
  после независимой верификации.
- 2026-12-08: реализована параметрическая модель API (утверждена владельцем в
  варианте ABI 208 байт; вариант 200 отклонён, перенос расширенной
  инициализации на следующий релиз не требуется). `crypto_algorithm` вырос
  184 → 208: в хвост дескриптора добавлены `param_table`/`param_count`, у
  `crypto_hash_ops` и `crypto_mac_ops` — последний слот `ctx_init_ex`. Это
  ломающее изменение для бинарной совместимости; исходный код вызывающей
  стороны не трогается, `ctx_init(ctx)` остаётся ровно
  `ctx_init_ex(ctx, NULL, 0)`. Два экспорта, неизменяемость реестра,
  статические таблицы, caller-owned контексты, отсутствие аллокаций в коде
  CryptoLab и независимость ABI от конфигурации — сохранены. Layout
  зафиксирован гейтом `test_abi` (`_Static_assert` по 16 типам, см.
  `audits/API-ABI-FINAL-2026-12-08.md`), GCC и Clang дают побайтово
  идентичный layout.
- 2026-12-08: лицензионные addenda выводятся из состава, а не перечисляются:
  `CMakeLists.txt` ставит запись только когда её kernel/component в сборке,
  `tests/check_install_sdk.py` выводит ожидаемый набор из `crypto_composition.json`
  (`kernels`, `components`). Замерено тремя деревьями: полный состав — 5 файлов,
  `CRYPTO_ENABLE_KEM=OFF` — 4 без `sntrup1277`, `CRYPTO_ENABLE_SIGN=OFF` — 4 без
  `slhdsa-c`; `fails=0` во всех трёх. Контроли в `tests/test_infra_negative.py`
  ломаются, если каталог `licenses/upstream/` разойдётся с таблицей.
- 2026-12-08: устаревшие build-деревья очищены от retired switch (D13) — см.
  секцию Removed.
- 2026-12-08: состав реестра конфигурируется, а не собирается целиком. Монолитный
  `CRYPTO_FOUNDATION` заменён тремя уровнями из одного источника —
  `CRYPTO_ENABLE_<FAMILY>` (12 семейств), `CRYPTO_ENABLE_<ALGORITHM>` (62
  registry ID) и `CRYPTO_MINIMAL_BUILD` (список ID): списки исходников,
  внутренние зависимости (включая мост энтропии при `CRYPTO_ENABLE_RNG=OFF`),
  generated `crypto_composition.h`/`.json`, регистрация факультативных тестовых
  suites и страницы документации выводятся из таблицы `CRYPTO_ALG_RECORDS`
  (`cmake/CryptoComposition.cmake`); 62 наборов условий вручную нигде не
  дублируются. Невозможные конфигурации — ошибка CMake, а не молчаливый
  fallback. Публичный API, заголовок, ABI и два экспорта от конфигурации не
  зависят. Проверено: 36 свежих деревьев (полный состав, каждое семейство
  отдельно, отключение каждого, только-family, минимальные, общие
  upstream-компоненты) — все зелёные, counts взяты из JSON самого дерева;
  полная матрица компиляторных конфигураций — `MATRIX_OK` (8 конфигураций,
  51/52/53 тестов, 15 отказов, 2 ABI-строки).
- 2026-12-07: контракт `*written` при отказе унифицирован (всегда 0, NULL
  разрешён) — 15 функций в 6 обёртках (OQ-2).
- 2026-12-07: `squeeze(ctx, buf, 0)` = `CRYPTO_OK` без сдвига стрима и без
  фиксации фазы во всех 9 XOF-путях (OQ-3; OQ-13 закрыт как дубль, D2).
- 2026-12-07: TurboSHAKE: домен-байт D вне `0x01..0x7F` отклоняется (OQ-5).
- 2026-12-07: SLH-DSA переведён с internal-входа на pure FIPS 205
  `slh_sign`/`slh_verify` (OQ-1); реестровый ID и ABI сохранены.
- 2026-12-08: политики: официальные платформы — Windows x86-64 и Linux
  x86-64 (D3); лицензионная квалификация — консервативная (D4); provenance
  через официальные архивы допустима при доказанной цепочке (D6).

### Fixed

- 2026-12-08: `CRYPTO_TEST_RNG=ON` не собирался: twin-цель `crypto_core_testrng`
  несла собственный список include-каталогов и не получала каталог с генерируемым
  `crypto_composition.h`, поэтому каждый adapter-TU умирал на `fatal error:
  crypto_composition.h: No such file or directory`. Причина — переход состава с
  compile definition на generated header; дефект был невидим, пока конфигурация
  `gcc-testrng` реально не запускалась. Дерево снова 53/53.
- 2026-12-08: `check_package_config` на clang-конфигурациях линковал consumer без
  флагов тестируемого дерева: consumer настраивался без `CMAKE_C_FLAGS` из его
  собственного `CMakeCache.txt` (на этом хосте clang требует
  `--target=x86_64-w64-mingw32`) и давал `undefined symbol: fprintf`, а в
  AddressSanitizer-дереве не получал `-fsanitize=address`. Теперь генератор,
  компилятор и C-флаги берутся из кэша дерева; UBSan намеренно не транслируется
  (его MinGW-runtime конфликтует с ucrt-шимом при линковке consumer).
- 2026-12-08: `check_install_sdk` отвергал легитимный артефакт — CMake-компаньон
  `CryptoLabTargets-release.cmake`, который грузит `CryptoLabTargets.cmake`.
  Исправлен точным набором файлов пакета (классификатор + негативные контроли в
  `tests/test_infra_negative.py`), а не расширением waiver-списка.
- Remediation-находки IA-001…IA-018: все FIX_IMPLEMENTED (детали и evidence —
  `audits/remediation-2026-12-06/REGISTER.md`); ни одна не помечена VERIFIED
  до независимой проверки и Debian-прогона.

### Removed

- 2026-12-08: `CRYPTO_FOUNDATION` (switch и compile definition) выведен из
  сборки: появление его на командной строке — ошибка конфигурации в обеих
  полярностях, а не игнорирование. Существующие build-деревья сохраняют
  устаревшую cache-запись и потому падают на `configure` по дизайну; лечится
  `cmake -U CRYPTO_FOUNDATION -B <dir>`.
- 2026-12-08: пересчёт по самим кэшам вместо прошлой оценки «20 из 42»: 42
  `CMakeCache.txt` содержат живую запись `CRYPTO_FOUNDATION`, и делятся на 29
  обычных конфигурационных деревьев, 7 replay-деревьев под `audits/**`
  (датированное evidence, не трогаем) и 6 `neg-*` деревьев, существующих именно
  чтобы зафиксировать отказ конфигурации (тоже не трогаем). 29 очищены штатной
  командой, ничего не удалено: 27 переконфигурировались зелёными (первым —
  контроль `build-off`, он же показывает сам отказ на строке 687
  `cmake/CryptoComposition.cmake`), 2 остались отклонены по причинам самого
  дерева — clang-дерево `.scratch/ubsan-diag` падает на тесте компилятора из-за
  известного дубля `__local_stdio_printf_options`, а
  `.scratch/stage2-battery-repro/main-build-rng-tests-off` попадает в guard
  IA-017 `CRYPTO_TEST_RNG=ON requires CRYPTO_BUILD_TESTS=ON`
  (`CMakeLists.txt:58`). Во всех очищенных деревьях regenerated
  `crypto_composition.json` даёт 62 — очистка возвращает дерево к текущему
  составу по умолчанию. `build-m-gcc-rel` после очистки пересобран (35 целей,
  rc=0) и прогнан: 51/51. Доказательная база при этом лежит только на диске:
  `results/` в `.gitignore`, большая часть `audits/**` git не отслеживает,
  коммиты не разрешены.
- 2026-12-08: `--expect-foundation` в `tests/check_install_sdk.py` убран —
  override придумывал свой список ядер, а единственный ответ даёт
  `crypto_composition.json`.
  Исторические replay-скрипты под `audits/**` называют retired switch как
  датированное evidence и не переписываются.

### Владельческие решения, зафиксированные в этом цикле

D1–D9 — `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`; RD-1…RD-14 и D-0…D-13 —
`audits/OWNER-DECISIONS-RD-2026-12-05.md`.

[Unreleased]: #unreleased
[1.0.0]: #100--не-выпущен-в-подготовке
