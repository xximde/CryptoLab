# Независимая проверка upstream и provenance

Дата 2026-12-06; CryptoLab HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Итог локального provenance review: byte/patch consistency VERIFIED в указанном scope; supply-chain assurance в целом PARTIAL. Publisher authentication и окончательная правовая квалификация grants не установлены.

## Метод и независимость

Собственный `reproductions/main_provenance_check.py` не импортирует проектные verifier-функции. Он:

1. Находит локальный `.tar.gz` по **фактическому SHA-256**, а не по удобному имени файла.
2. Проверяет каждый upstream member по `upstream_path` и `sha256_upstream`, отказывается от повторяющихся archive paths.
3. Проверяет точный набор файлов component tree, включая patch records и единственный manifest.
4. Проверяет `sha256_final` и `sha256_patch` независимо от существующего gate.
5. Применяет все unified-diff hunks **в памяти**, строго сверяя старые строки, их позиции и счётчики без fuzz/нормализации. Итог сравнивает побайтово с поставляемым файлом.
6. Отдельно извлекает Git blobs двух PQ-baselines и сравнивает сами bytes, а не только доверяет выводу `check_kernel_integrity`.

Оригинальные source trees, manifests и bundles не изменялись. Архивы не распаковывались на диск; сеть и установка зависимостей не использовались. Чтение локального bundle не доказывает аутентичность его издателя: доверие к записанному upstream revision и archive digest остаётся границей этого offline-доказательства. Совпадение дерева с исходным архивом не является доказательством безопасности upstream.

## Фактический результат

| Component | Полный revision / версия | Imported files | Patched files | Patch records | Применено hunks |
|---|---|---:|---:|---:|---:|
| aegis | `1ac46c4868b749d67221ef8bc76977705a333389` | 10 | 1 | 1 | 1 |
| argon2 | `f57e61e19229e23c4445b85494dbf7c07de721cb` | 13 | 2 | 2 | 5 |
| ascon | `446347f21b209f3921c65ece70027c366cbe1693` | 10 | 0 | 0 | 0 |
| bearssl | 0.6, archive SHA-256 `6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14` | 26 | 1 | 1 | 3 |
| blake2 | `ed1974ea83433eba7b2d95c5dcd9ac33cb847913` | 5 | 2 | 2 | 2 |
| blake3 | `3d2992d47ca48a023da9f20dd458d1dadc3ab895` | 7 | 1 | 1 | 3 |
| hacl | `f557259007db9933442dde10aa995c1b00bd3446` | 36 | 8 | 8 | 33 |
| libcrc | `7719e2112a9a960b1bba130d02bebdf58e8701f1` | 6 | 0 | 0 | 0 |
| libsodium | `77e1ce5d6dee871c49ef211222ba18ef0c486bda` | 31 | 9 | 8 | 28 |
| rapidhash | `bc4b4baa48a15ff52ff4725e1ccdcda62815221c` | 2 | 0 | 0 | 0 |
| siphash | `32d067603b93b47828700880649198e0bfbbcffa` | 5 | 0 | 0 | 0 |
| xkcp | `d789b57c26dd7d5f628f7527c2bd006bc33b6a93` | 16 | 0 | 0 | 0 |
| xxhash | `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0` | 3 | 0 | 0 | 0 |
| **Всего** | **13 components** | **170** | **24** | **23** | **75** |

Все 170 исходных member hashes совпали, все 170 final hashes совпали, все 23 patch record hashes совпали, все 75 hunks применились точно, все восстановленные final bytes совпали; лишних/отсутствующих файлов в этих 13 каталогах не обнаружено. Подробности, абсолютные пути выбранных архивов и их digest: `reproductions/main-provenance-results.json`.

Архивы 12 компонентов найдены в `F:/proj/pq/upstream-refs/foundation/dl`; libsodium найден по требуемому digest в `H:/code/Projects/CryptoLab/.scratch/g4/research/libsodium.tar.gz`. Имя `.scratch` здесь означает только местонахождение исходного архивного свидетеля; production-объекты для аудита оттуда не использовались.

## PQ-baselines

- `1efa11b8312e60f02375396acf7016cabd7659e7`: **175** файлов после исключения own extraction record и отдельно контролируемого SLH subtree.
- `0a7fabeab64cbc64f2a648da6781e04f8f27d818`: **13** SLH-файлов.
- Итого **188** побайтовых совпадений; blob modes в baseline — regular `100644`.

Это доказательство неизменности относительно истории CryptoLab, не само по себе проверка происхождения старого P1 импорта из внешнего upstream. Сопоставление с отдельным живым PQ-деревом и детализация extraction/patch-chain записей выполнены и отражены ниже и в 10-PQ-INTEGRITY-AUDIT.

## Проверенные свойства и ограничения проектных гейтов

`verify_foundation.py:135–300` задаёт закрытый top-level/file/patch schema и digest linkage. `:303–395` проверяет текущие bytes и completeness внутри component directories. Он **не применяет patch records**: наши 75 strict hunk applications заполняют именно эту отдельную доказательную область.

`verify_foundation.py:403–448` проверяет member hashes внутри bundle, но не полноту evidence: отсутствие bundle — SKIP, exit 0 при отсутствии иных problems (`:716–725`). Независимый контроль пустого evidence directory получил **13 SKIP и 0 problems**, IA-006. В этом аудите bundles всех 13 компонентов найдены и проверены, поэтому данная слабость не подменяет результат нашей сверки.

`verify_sha256.py:197–206` при явно переданном существующем пустом P1-каталоге возвращает успех с **0 cross-checked**; это второй путь IA-006. При обычном запуске без P1 argument проверяются только локальные manifests/bytes и сообщается отсутствие внешней сверки.

`check_kernel_integrity.py:189–206` допускает исключение предка по наличию одного descendant baseline. Контроль с изменённой копией ML-KEM и `excludes=("src/kernels",)` дал success для всего 13 SLH-файлов, IA-005. Текущие неизменённые baselines охватили все 188 файлов.

## Дополнительная сверка живого PQ и test-only oracle

`reproductions/main_pq_oracle_check.py` отдельно проверил 184 extraction entries против живого `F:/proj/pq/FINAL`. Три ordered sntrup patch manifests описывают 13 уникальных изменённых файлов; проверены начальные hashes, переходы и конечные bytes, а также совпадение этих 13 файлов с `FINAL_REWORKED`. Всего в baseline 188 файлов: 184 extraction members + 4 metadata, изменяемый extraction manifest отдельно. Первоначальные отличия от FINAL поэтому не являются необъявленными патчами.

Oracle import: 25 локальных файлов совпали с собственными hashes/sizes; 16 libsodium-AEGIS и 3 XZ файла побайтово совпали с members закреплённых архивов. XZ `check.h` — документированный own shim, не upstream файл. Пять Monocypher файлов совпадают с working tree закреплённого clone, но **не с сырыми Git blobs**: замена CRLF на LF даёт точное совпадение с blob каждого файла. Например, `monocypher.c`: checkout 105 570 bytes / SHA-256 `91594377d2044c7212e88aeeab7fb5a03078f4face45e50a5b0635b52d8f89b7`; Git blob 102 582 bytes / `f1f838cdd483bdebe0df0ff5c5ed60535e496f769c6a2f933ac4c0b114207123`. Семантического изменения кода этим сравнением не обнаружено, но термин raw Git byte identity неприменим.

Результат: `main-pq-oracle-results.json`, errors=[]; первоначальное сравнение без patch/EOL attribution сохранено в `main-pq-oracle-initial-direct-comparison.json`. Сверка реального nm output свежего production static archive с 67 oracle-defined names дала пустое пересечение. Это проверка текущего link closure, не гарантия для любой будущей конфигурации.

Все 23 Foundation patch records теперь лично прочитаны. BearSSL меняет selection/compiler configuration, не AES rounds; HACL адаптации lifetime/alloc/zeroization и libsodium stateless/namespace/misuse/wipe изменения требуют проверки именно активных wrapper paths. Для volatile optblocker AEGIS/libsodium создан отдельный patched/pristine GCC/Clang codegen evidence; оно не заменяет полный CT-аудит.

## Дополнение на момент остановки этапа

- **IA-015, P2 REPRODUCED:** изолированный cmake install свежей сборки содержит только DLL, static/import archives и crypto.h, без лицензий/notices. Это недостаточность самостоятельного SDK packaging, не утверждение о факте незаконного распространения.
- **IA-018, P2 PROVEN:** THIRD_PARTY_NOTICES.md:119 и HACL FOUNDATION_MANIFEST.json:9 приписывают Apache-2.0 WITH LLVM-exception, тогда как Hacl_Hash_SHA2.c:1–23 и другие Hacl headers содержат MIT grant, krml/internal/types.h:1–2 — Apache 2.0 and MIT, а поставляемый LICENSE — Apache без LLVM exception. BLAKE3 LICENSE_A2LLVM действительно имеет LLVM exception (:204–218); переносить его на HACL нельзя. Per-file attribution требует коррекции после решения владельца, без переписывания upstream headers. Это самостоятельная причина, отличная от отсутствия install notices.
- Прочитаны тексты лицензий Foundation, четыре PQ licenses и XZ 0BSD; точный выбор применимых альтернатив и полнота всех per-file grants ещё не завершены. Наличие дополнительного внешнего grant этим обзором не опровергается.
- Генераторы AEGIS/XChaCha/CRC прошли check/selftest, rapidhash воспроизведён в памяти (245 rows); исходные headers не менялись. Подробности и ограничения происхождения KAT — 08, результат main-vector-checks-results.json. Reproducibility не является publisher authentication.

## Финальная лицензионная квалификация и остаточные ограничения

Дополнительно непосредственно прочитаны Monocypher inline grant (tests/oracle/monocypher/monocypher.c:1–52): BSD-2-Clause OR CC0-1.0, полный BSD notice в файле и CC0 dedication. Отсутствие отдельного LICENSE рядом само по себе не доказывает отсутствие лицензии. Oracle не входит в production link closure; при распространении harness его notices учитывать отдельно.

SipHash siphash.c:1–16 прямо содержит CC0 dedication; полный LICENSE_CC0 рассмотрен, включая fallback и исключение patent/trademark rights. Наличие MIT/Apache alternative files не означает, что можно без анализа заменить конкретную per-file атрибуцию. BLAKE3 LICENSE_A2LLVM теперь прочитан целиком: Apache distribution obligations и реальное LLVM exception, в отличие от ошибочной HACL metadata. У BLAKE2 заголовки допускают альтернативные grants; выбор условий binary distribution и full notice bundle должен быть документирован владельцем, а не угадан аудитором.

Таким образом, локально доступны разрешительные license texts и конкретные attribution mismatches/packaging gaps IA-015/018. **Не установлены** отсутствие всех возможных patent obligations, аутентичность каждого publisher, юридическая достаточность любой будущей комплектации и исчерпывающая per-file правовая аттестация. Это остаётся явно ограниченным compliance review, не новым обвинением в незаконном распространении. Общая криптографическая безопасность всех patches также не следует из byte replay; bounded secret-path review см. 05/06, KAT lineage — 08/09.

Итоговая сверка tracked bytes/Git state вынесена в 14 и main-final-integrity-results.json. Foundation VERIFIED не присвоен; supply-chain readiness PARTIAL, самостоятельный install SDK требует IA-015/018 remediation.
