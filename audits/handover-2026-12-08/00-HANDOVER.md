# Пакет передачи независимому аудитору — CryptoLab v1.0.0, 2026-12-08

Пункт 6 директивы закрытия этапа. Документ — входная точка для независимой
проверки. Он не утверждает, что библиотека верифицирована: все статусы ниже —
производные от артефактов, перечисленных в §3, и каждый должен быть воспроизведён
аудитором сам.

Предыдущий пакет (фазы 2026-12-06/07, 15 отчётов) —
`audits/independent-2026-12-06/`; этот документ его не заменяет, а добавляет
закрытие этапа 2026-12-08 и то, что с тех пор изменилось.

## 1. Что передаётся

| репозиторий | ветка | HEAD | состояние рабочего дерева |
|---|---|---|---|
| `H:\code\Projects\CryptoLab` | main | `18c4fde` | контрольный коммит сделан: 494 файла (63 изменено, 431 новый), +141 286/−859 |
| `H:\code\Projects\DOCS-Web` | main | `4ec6672` | контрольный коммит сделан: 543 файла (104 изменено, 439 новый), +95 350/−1 291 |

Контрольные коммиты этого состояния сделаны локально по пункту 6 директивы:
CryptoLab `18c4fdeeea47caec75a3d22b88e8155e17238afd`, DOCS-Web
`4ec66721bede7fb95d01bbc568ba583512116684`. Push и публикация релиза не
выполнялись — разрешение владельца не выдано. Точные списки
файлов и порядок коммитов: `audits/COMMIT-MANIFEST-2026-12-08.md` (CryptoLab) и
`docs/COMMIT-MANIFEST-2026-12-08.md` (DOCS-Web). Аудитору следует работать с
закоммиченным деревом; в `18c4fde` `cmake/` уже входит, поэтому проверка
реестра по `git archive` полна (см. §5.2).

Объект аудита: статическая и динамическая библиотека C17 с единым реестром из
62 записей в 12 семействах, два экспортируемых символа (`crypto_get_alg`,
`crypto_get_algorithms`), публичный ABI v1.0.0 (`crypto_alg` = 208 байт в LLP64
x64), без обязательных init/deinit, без аллокации видимых буферов, без потоков и
без изменяемой глобальной состояния в собственном коде.

## 2. Контракт и его границы

- **Аллокации.** Запрет связывает собственный код CryptoLab
  (`src/crypto.c`, `src/adapters/`, `src/random.c`, `src/foundation/{common,wrappers}/`,
  `tests/`). Импортированные ядра и upstream-код может allocate internally — это
  решение владельца D-0, закрытое 2026-12-05, и спорить с ним в рамках аудита не
  нужно. Клиент-facing гарантия: API никогда не аллоцирует буфер для вызывающего,
  не расширяет его и не требует `free`.
- **Портация (D-8 в редакции 2026-12-05).** Свой код — строгий C17 с
  `-pedantic-errors`. Upstream сохраняет нативные расширения компилятора и
  ассемблерные барьеры; аппаратно-зависимые бэкенды и runtime CPU dispatch
  выключены в активной конфигурации, и именно активную конфигурацию оценивает
  `tests/check_portability.py` по `compile_commands.json`. Авто-векторизация в
  пределах целевой архитектуры разрешена, поэтому «в объектах нет векторных
  инструкций» — некорректный критерий.
- **Ассемблер в PQ-ядрах.** Скалярный x86-64 asm sntrup1277 разрешён
  per-region-пином `tests/PQ_KERNEL_ASM_ALLOWANCE.json` (200 сайтов, 176
  дайджестов, 8 файлов), который `tests/gen_kernel_allowance.py` выводит из
  реального дерева сборки. Пин — не directory exemption: изменение байта ядра,
  непомянутый регион или SIMD-форма региона роняют гейт.
- **Ядра не изменялись на этом этапе.** `src/kernels/**` отличается от baseline
  `1efa11b` только манифестом provenance; `tests/check_kernel_integrity.py` зелёный.

## 3. Индекс доказательств

### 3.1 Криптографическая корректность

| доказательство | где | как воспроизвести |
|---|---|---|
| KAT по всем 62 записям (векторы NIST/ACVP, встроенные в репозиторий) | CTest `test_kat_*`, `tests/data/**` | `ctest -L kat` в собранном дереве |
| дифференциал против Foundation-оракула (libsodium/HACL*/KaraMeL) | `tests/foundation/test_refusal_semantics.c`, 340 пар/896 подделок (этап RD-10) | CTest `test_foundation_refusal` |
| SLH-DSA-SHA2-256f Pure (FIPS 205, pure-интерфейс) | `tests/test_slh_pure.c`, `tests/data/slh-dsa-sha2-256f/pure_test_vectors.h` | CTest `test_slh_pure` |
| соответствия параметров таблиц Composition | `cmake/CryptoComposition.cmake`, `tests/test_composition.c` | CTest `test_composition` |
| живой дамп реестра, из которого взяты числа документации | `DOCS-Web/content-src/cryptolab/registry-live-dump.json` | `python3 tests/foundation/test_capabilities.exe --dump-json` (см. §4) |

### 3.2 ABI, сборка, комплектация

| доказательство | где |
|---|---|
| layout 208/112/160/56/16, `_Static_assert` | `tests/test_abi.c` |
| проверка сборки двух вариантов линковки | `tests/check_static_link.py`, `install.log`, `consumer_static.*`/`consumer_shared.*` в логах матрицы |
| ровно два экспорта | `tests/check_exports.py`, `exports.err` прогона |
| find_package / Config-пакет | `tests/check_package_config.py`, `cmake/CryptoLabConfig.cmake.in` |
| SDK-комплектация install | `tests/check_install_sdk.py` |
| Windows-батарея: 8 конфигураций ctest + 2 ABI + 15 негативных Composition-случаев, 25 записей, все `PASS` | `results/mingw64_nt-10.0-26300-x86_64-20261208T004425Z/summary.tsv` (по конфигурации `100% tests passed out of 53`, в `gcc-stack` — 54; каталог содержит 11 поддиректорий, лишние — `gcc-debug` и `negatives`) |

### 3.3 Память, стек, детерминизм

| доказательство | где | статус |
|---|---|---|
| отсутствие аллокаций в клиентских буферах, zeroize, refuse-семантика | `tests/check_noalloc.py`, `tests/check_globals.py` | PASS на Windows-матрице |
| границы стека, условно доказанные | `tests/stack_analysis.py`, `tests/stack_bound.py`, `tests/STACK_BOUND_PROOFS.json` (3 доказательства, 1 профиль `win-x64-gcc-release-su`, 14 внешних кадров) | `STACK_ANALYSIS_OK 464 root(s) bounded (CONTRACT_BOUNDED=6, STATIC_BOUNDED=458)`; контроли `STACK_BOUND_CONTROLS: 38 check(s), 0 failure(s)`; на Linux — `INCOMPLETE=6`, см. §5.4 |
| ASan/UBSan | конфигурации `clang-asan`, `clang-ubsan` | PASS на Windows; Debian — не запускалось |
| изоляция RNG в тестах | `tests/check_test_rng_isolation.py`, `tests/test_rng_allowlist.json` | PASS (после сброса счётчика перед каждой операцией) |

### 3.4 Документация

| доказательство | где |
|---|---|
| 98 страниц CryptoLab (75 генерируемых: 62 алгоритма + 12 семейств + указатель) | `DOCS-Web/content-src/cryptolab/pages/` — ровно 98 файлов; опубликованное дерево `cryptolab/dev/` — 101 файл (98 страниц + `manifest.json`/`search.json`/`anchors.json`), плюс 98 редирект-заглушек прежних адресов по 559 Б в `cryptolab/` |
| 32 практических примера, сборка GCC и Clang, прогон, дифф stdout, привязка цитат к страницам | `content-src/cryptolab/examples/`, `examples/outputs.json` (срез 2026-12-08T04:11Z), гейт `tools/check_cryptolab_examples.py` — прогон привязан к Windows-хосту, см. §5.6 |
| покрытие примерами: 62 из 62 записей реестра | `tools/check_cryptolab_docs.py` (детектор `check_example_coverage`) |
| содержательная полнота каждой из 62 страниц (7 разделов, числа размеров/операций/параметров из снапшота, компонент и ядро названы, статус) | тот же гейт, 25 негативных контролей `--selftest` |
| внешний KAT-якорь в примерах | SP 800-185 KMAC #1–#6, RFC 8439 §2.5.2 Poly1305, SipHash-каталоги veorq, опубликованные константы xxHash |
| документационная батарея пересобрана 08.12 в 10:55Z | 16 проверок, 16 `PASS` (прогон 2026-12-08T09:27:46Z против закрепленной ревизии `18c4fdeeea47`): `build_cryptolab_pages.py --check`, `build_staging.py --verify-only` (385 файлов побайтово), пять контролей `test_*`, `source_lock.py verify`, `check_identity`, `check_cryptolab_docs` + 25 контролей, `check_cryptolab_examples` (32 примера × gcc/clang), три формы `check_cryptolab_registry` (снимок / дерево пина / живое дерево), `validate_docs.py`. Логи прогона лежат в `.scratch/` DOCS-Web и в коммит не входят — воспроизводимы командами §4 |

## 4. Быстрая проверка аудитором

```sh
# 1. Целостность ядер и манифестов
python3 tests/check_kernel_integrity.py
python3 tests/verify_sha256.py
python3 tests/gen_kernel_allowance.py >/dev/null && git diff --stat tests/PQ_KERNEL_ASM_ALLOWANCE.json

# 2. Полная матрица на Debian (8 конфигураций, ~8–20 мин на 4 ядрах)
CRYPTOLAB_REPO=$PWD JOBS=$(nproc) CTEST_TIMEOUT=900 sh scripts/verify_matrix.sh

# 3. ABI живьём
BIN=$(find build-debian -name 'test_foundation_capabilities*' -type f | head -1)
"$BIN" --dump-json > /tmp/live-dump.json
#   ожидается {"algorithm":208,"hash_ops":112,"mac_ops":160,"param_desc":56,"param_value":16}

# 4. Документационные гейты (в дереве DOCS-Web)
python3 tools/source_lock.py resolve --project cryptolab --source dev --clone ~/cryptolab
python3 tools/check_cryptolab_registry.py --source ~/cryptolab
python3 tools/check_cryptolab_docs.py --selftest && python3 tools/check_cryptolab_docs.py
python3 tools/validate_docs.py
```

Сверка снапшота реестра на воспроизводимость — отдельной командой, и путь к
живому дампу в ней обязан быть относительным: `live.origin` в снапшоте — это
строка с путём аргумента `--live`, поэтому

```sh
python3 tools/check_cryptolab_registry.py --source ~/cryptolab \
--live content-src/cryptolab/registry-live-dump.json --write-snapshot /tmp/reg.json
cmp /tmp/reg.json content-src/cryptolab/registry-snapshot.json   # совпадает побайтово
```

даёт `9c8164a2d83c85b9…` — тот же SHA-256, что у закоммиченного снапшота
(проверено на этом хосте). С абсолютным путём в `--live` дайджест отличается
ровно в одном поле, и это не расхождение данных: числа, записи и `records`
совпадают.

`tools/check_cryptolab_examples.py` в этом списке не стоит: гейт привязан к
Windows-хосту (§5.6). Его протокол `outputs.json` передан в пакете, и
`check_cryptolab_docs.py` сверяет цитаты именно по нему.

## 5. Известные отказы и открытые позиции

Это не список «недоделанного ради галочки»: каждый пункт воспроизводится прямо
сейчас, и ни один гейт ради зелёного результата не ослаблялся.

### 5.1 Два отказа цитирования в DOCS-Web (FormaGUI, не CryptoLab) — закрыто

Причина была доказана в предыдущей редакции этого пункта: `vendor/SDL` — gitlink
(mode `160000`) с пином `f00dc919…`, а `git archive` содержимое подмодулей не
выводит, поэтому `source_lock.py` распаковывал только суперпроект и две ссылки
FormaGUI на `vendor/SDL/src/video/windows/SDL_windowswindow.c` не с чем было
сверять. Сама цитата всегда была фактической (`SDL_video.c:2261` = `SDL_malloc` в
`SDL_GetAllWindowsList`); дефект был в резолвинге, а не в тексте.

Реализовано по пункту 1 релизной директивы (`tools/source_lock.py`,
`extract_submodules()`, строки 278-327): посылка подмодуля выводится из
`git ls-tree` закреплённого коммита, URL берётся из `.gitmodules` того же
коммита, дерево распаковывается во второй корень `_submodules/<путь>`, маркер
`_submodules/lock.json` хранит пару `путь → SHA` и инвалидирует кэш при её
изменении. Fail-closed проверен контролями `tools/test_source_lock.py`, и ни
одна ветка не является тихим фолбэком: если ни в одном из разрешённых деревьев
файлов нет — `fail` («цитировать его исходники не по чему»), если
`git archive` подмодуля завершился ненулевым кодом — снятое дерево удаляется и
резолвинг прерывается.

Состояние гейта сейчас: `python tools/validate_docs.py` → `RESULT: PASSED`,
`Ссылки на исходники [dev]: 542 ссылок ведут на существующие файлы и строки`.
Предупреждений нет: пин `cryptolab/dev` переведён на контрольный коммит
CryptoLab `18c4fdeeea47`, в который `cmake/` входит, и после `source_lock.py resolve`
сверка реестра идёт по распакованному дереву закреплённой ревизии
и по живому дереву CryptoLab — гейт пишет «согласован с 2 живыми источниками».
FormaGUI в этой правке не затронут: изменены только инструменты DOCS-Web.

### 5.2 `cmake/` не лежит в истории — закрыто контрольным коммитом

`cmake/CryptoComposition.cmake` (SHA-256 `0e0e5ef8…`) — источник таблицы реестра,
на которую ссылаются все числа документации, — в `070b307` отсутствовал;
файл был только в рабочем дереве, и `git archive`-проверки реестра
деградировали в предупреждение. Закрыто 2026-12-08: контрольный коммит
CryptoLab `18c4fdeeea47` включает `cmake/` (два файла), пин
`DOCS-Web/tools/source-lock.json` `cryptolab/dev` переставлен на него, и после
`source_lock.py resolve` предупреждение из вывода гейта исчезает.

### 5.3 Версия проекта против ABI — закрыто

`CMakeLists.txt` объявлял `project(CryptoLab VERSION 0.1.0)` и `SOVERSION 0`,
тогда как зафиксированный контракт — ABI v1.0.0; на этом `find_package(CryptoLab
1.0)` не работал. По директиве релизной приёмки 2026-12-08 (п. 5) числовая версия
поднята до `1.0.0`, `SOVERSION` — 1 (со скриптом символьных версий
`CRYPTOLAB_1.0`), а собираемое дерево помечено кандидатом `1.0.0-rc.1`
(`CRYPTOLAB_RELEASE_CANDIDATE`): configure печатает `CryptoLab 1.0.0-rc.1`.
Стабильный релиз не объявлен — снятие `rc.1`, тег и анонс остаются переходом
владельца после независимой верификации. Документация (`install.html`,
`verification.html`, `limitations.html`, `changelog.html`) приведена в соответствие.

### 5.4 Границы стека на Linux

Профиль доказательств в `tests/STACK_BOUND_PROOFS.json` один —
`win-x64-gcc-release-su`. `match_profile` (`tests/stack_bound.py:427-460`)
сверяет os/arch/compiler/формат объекта, поэтому на Debian 6 корней с условной
границей становятся `INCOMPLETE`, а `stack_analysis` — FAIL. Это честное
незнание, а не поломка: на Windows тот же прогон даёт
`CONTRACT_BOUNDED=6, STATIC_BOUNDED=458`.

### 5.5 Остаток CT-аудита

Релизная выборка ограничена алгоритмами, реально присутствующими в CryptoLab
(пункт 8 директивы приёмки): ML-KEM-1024, ML-DSA-87, SLH-DSA-SHA2-256f,
SPHINCS+ и sntrup1277 — по записям `cmake/CryptoComposition.cmake`.

- `SLH-DSA-SHAKE-256f` **вне рамок релиза**: этой записи в реестре нет (в SLH —
  ровно одна, `slh-dsa-sha2-256f`; снапшот реестра — 62 записи), ядро в CryptoLab
  не переносилось. Два deep-шага dudect (`sign_keyvar`, GCC и Clang), помеченные
  `INCONCLUSIVE` из-за бюджета `TMO_DUDECT_DEEP_SLH=14400`
  (`CT_AUDIT_REWORKED/run_ct_audit.sh:116-119`), остаются незакрытым
  исследованием, но не блокером v1.0. Команды добора перенесены в
  `audits/DEBIAN-COMMAND-SHEET-2026-12-08.md` §4.1.1 и помечены как out-of-scope;
  запуск — за владельцем, если он решит возобновить исследование.
- В рамках релиза по замерам остался один шаг: experiment `E5` (taint ML-KEM с
  увеличенной глубиной, `decaps_mismatch`, 8 раундов) — не выполнен; команда и
  критерии в §4.1 командного листа. Формулировку «E5 не выполнен» нельзя читать
  как шаг ML-DSA: для ML-DSA `E4–E8` — нумерация аудиторской программы
  (`CT_AUDIT_REWORKED/review/ml-dsa87/APPROVAL.md:4,32`), а для ML-KEM `E1…E5` —
  эксперименты разбора (`review/mlkem1024/MLKEM_CT_ANALYSIS.md:482`).
- SLH-DSA-SHA2-256f имеет статус `CONDITIONAL PASS`: условность — принятие
  модели угрозы `slh-public-derivative@1`, которая в
  `CT_AUDIT_REWORKED/threat_models.json` помечена `approval: "pending"`.
  Ни один скрипт пакета это поле не выставляет: переключение — действие владельца.
  Отдельный пакет для этого решения — `pq/SLH_THREAT_MODEL_PROPOSAL_v2_2026-12-06.md`.
  Окончательная адъюдикация по пункту 9 директивы —
  `audits/SLH-THREAT-MODEL-ADJUDICATION-2026-12-08.md`.
- `ML-KEM` — `CONDITIONAL`, `ML-DSA` — `NEEDS_INVESTIGATION` по итогам E4; `E5`
  не выполнен.
- Контроль `ACCEPTABLE` для находки требует `security_reviews.json` в каталоге
  прогона (схему и все проверки см. `CT_AUDIT_REWORKED/security.py:735-829`).
  В дереве репозитория такого файла нет и быть не должно; но в обоих деревьях
  ре-атрибуции (`CT_AUDIT_REWORKED/results/reattribute-2026120{5,6}/run-20261204-194050/`)
  лежит идентичный файл из 41 черновика, SHA-256
  `5fc48a171c041562da327fb925a531e363e092253d51a7b3d9506aff88d1bfe8`, каждый с
  `reviewer_status: "pending-owner-approval"` и `reviewer`, который прямо говорит
  «not yet approved». Это заготовки для экспертного решения, а не сами отзывы, и в
  `artifacts_sha256` provenance они не входят. Переключать `approval` на этих
  черновиках нельзя: `security.py` поле `reviewer_status` не читает, а
  `security.py:971` делает вердикт `FINAL` только по одобренной модели — подробнее
  §4 в `audits/SLH-THREAT-MODEL-ADJUDICATION-2026-12-08.md`.
- На этом Windows-хосте `python3 -m pytest controls/ -q` даёт
  `39 failed, 119 passed, 2 skipped`: все падения — отсутствие собранных
  harness-бинарей (`build/` нет). Набор предназначен для Debian.
- Якоря запечатанного SLH-прогона, на которые ссылается §5.5 и документ
  адъюдикации (`CT_AUDIT_REWORKED/results/reattribute-20261206/run-20261204-194050/`):

  | файл | SHA-256 |
  |---|---|
  | `campaign_gate.json` | `1c3fb984a0d14271fd39938559039e82bbbe1bacad71781cb267e120ff426954` |
  | `security_adjudication.json` | `eb4252983b9b12399cd8cec4407de95503ba8d4c7f1c3d71d4fb1817554c8264` |
  | `security_reviews.json` | `5fc48a171c041562da327fb925a531e363e092253d51a7b3d9506aff88d1bfe8` |
  | `security_provenance.json` | `33e4d3f1249438b59661e8854876b170c8f0e371c75717d05e4406af951d7aec` |

  Дайджест provenance совпадает с полем `security_provenance_sha256` внутри
  `security_adjudication.json` (самопроверяется); дайджест ревью-файла в
  provenance не входит, поэтому он зафиксирован здесь. `run_root` в обоих
  файлах — путь первичного прогона на Debian
  (`/home/xximde/pq/CT_AUDIT_REWORKED/results/run-20261204-194050`), локально
  этого каталога нет: на Windows лежат только деревья ре-атрибуции, и сверять
  привязку «вердикт ↔ артефакты» аудитор должен именно по ним и по
  `rules_digest` `3435d4e1f2d7d491b2a8acb19120e902923cfe18ca80fcd158a9319d851b4bee`.

### 5.6 Гейт примеров документации привязан к Windows-хосту

`DOCS-Web/tools/check_cryptolab_examples.py:40-44` задаёт компиляторы абсолютными
путями (`F:/System/mingw64/bin/gcc.exe`, `F:/System/LLVM/bin/clang.exe` с
`--target=x86_64-w64-mingw32`, `F:/System/mingw64/bin/objdump.exe`), сборки —
каталогами `build-m-gcc-rel`/`build-m-clang-rel`, а проверка динамической линковки
ищет в дампе `objdump -p` строку `DLL Name: cryptolab.dll`, то есть формат PE.
Переопределения через `PATH` или переменные окружения у скрипта нет (только
`--repo`), поэтому на Debian он не запускается ни в каком режиме. Из-за этого
гейт убран из §5 листа команд для Debian и в чек-листе верификации стоит как
Windows-шаг. Протокол прогонов `content-src/cryptolab/examples/outputs.json`
(срез 2026-12-08T10:55Z) передаётся как есть: независимая перезапись возможна
только на этом хосте либо после выноса путей в параметры — это отдельное решение
владельца, в релизную правку я его не включал.

## 6. Статусы: что утверждается, а что нет

| слой | статус | почему не выше |
|---|---|---|
| Публичный API/ABI | INTEGRATED | независимой проверки не было; VERIFIED присваивает не автор кода |
| 62 записи реестра | INTEGRATED + KAT PASS на Windows-матрице | Debian-подтверждение отсутствует |
| Foundation-компоненты | INTEGRATED (59 ID, 0 VERIFIED) | см. этап RD-5 |
| SLH-DSA-SHA2-256f | INTEGRATED, CT `CONDITIONAL PASS` | ожидает решения владельца по модели угрозы |
| Constant-time в целом | не заявлен как свойство библиотеки | есть `INCONCLUSIVE`-шаги и незакрытый E5 |
| Документация | COMPLETE, гейты PASS (98 страниц, 62/62 покрыто примерами) | визуальная часть завершается отдельно |

Ни один статус `VERIFIED` в этом пакете не присвоен автором реализации.

## 7. Состав пакета

```
audits/handover-2026-12-08/00-HANDOVER.md              — этот документ
audits/handover-2026-12-08/ARTIFACTS.sha256            — дайджесты ключевых файлов CryptoLab
audits/handover-2026-12-08/ARTIFACTS-DOCS-WEB.sha256   — дайджесты файлов DOCS-Web (пути — от корня DOCS-Web)
audits/COMMIT-MANIFEST-2026-12-08.md                   — список файлов для коммита (CryptoLab)
audits/COMMIT-FILES-2026-12-08.txt                     — машинный список тех же файлов
audits/DEBIAN-COMMAND-SHEET-2026-12-08.md              — команды верификации и CT-аудита
audits/KERNEL-PROVENANCE-CLOSURE-2026-12-08.md         — provenance-закрытие ядер
audits/API-SDK-FINALIZATION-2026-12-08.md              — финальный API/SDK
audits/OWNER-DECISIONS-FINAL-2026-12-08.md             — решения владельца по этапу
audits/independent-2026-12-06/                         — 15 отчётов + reproductions (предыдущая фаза)
audits/remediation-2026-12-06/                         — контроли ремедиации IA/OQ
results/mingw64_nt-10.0-26300-x86_64-20261208T004425Z/ — артефакты Windows-батареи (6 МБ, gitignored, по запросу)
```

Проверка дайджестов:

```sh
cd <корень CryptoLab> && sha256sum -c audits/handover-2026-12-08/ARTIFACTS.sha256
cd <корень DOCS-Web>  && sha256sum -c <путь>/ARTIFACTS-DOCS-WEB.sha256
```

Каталог `results/` (72 МБ сырых логов и деревьев сборки) в `.gitignore` и в
коммит не входит; при необходимости передаётся отдельным архивом.
