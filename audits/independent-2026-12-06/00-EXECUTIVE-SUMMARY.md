# Независимый аудит CryptoLab — итог локального исследования

**Дата: 2026-12-06.** CryptoLab HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`; PQ HEAD `b872204020dc080cb355bc5acfea95397d5dfad3`.

**Актуализация 2026-12-08:** часть измерений этого документа устарела — после
финализации API дескриптор `crypto_algorithm` занимает 208 байт (было 184),
введены таблицы параметров и `ctx_init_ex`. Сводка состояния, реестр находок с
исправлениями и протоколы свежих батарей — [15](15-CONSOLIDATION-2026-12-08.md).
Текст ниже не правится: это протокол наблюдения на 2026-12-06.

Доступный разрешённый локальный объём A–H консолидирован в документах 00–14. Это **завершение данного аудиторского задания в ограниченном локальном scope, не полная security/production аттестация**. Debian execution, длительные Foundation CT/taint/timing campaigns и решения владельца не выполнены и не заменены формальным PASS. Исходный код и действующие политики не исправлялись.

## 1. Главный вывод

Архитектура компактного immutable registry и caller-owned buffers реализована; Windows x86-64 ABI и значительная часть функциональности подтверждены ограниченными независимыми опытами. Одновременно обнаружены штатное SLH domain несоответствие, дефекты contracts/alias validation и недостоверные результаты нескольких защитных gates. **Production approval не выдан.**

**18 дедуплицированных находок: 0 P0, 4 P1, 13 P2, 1 P3.** У 16 есть самостоятельное воспроизведение; IA-011/018 доказаны семантикой shell/файлов. Это не перечень 18 удалённых exploit: условия и влияние каждой находки отдельно указаны в [12](12-FINDINGS-REGISTER.md).

## 2. Что установлено самостоятельно

- 62 уникальных registry ID при Foundation ON; default OFF по исходнику — четыре PQ. Два KEM и две подписи, HQC/SHAKE-SLH отсутствуют. Полный inventory — [01](01-ARCHITECTURE-INVENTORY.md), покрытие всех 62 — [09](09-ALGORITHM-COVERAGE-62.md).
- Прочитаны public header/registry, все собственные wrappers, четыре adapters, RNG, CMake, ключевые gates и все 19 Foundation tests; исходные зелёные suites не принимались за самостоятельное доказательство.
- Fresh GCC production static/shared; GCC/Clang × static/shared consumers совпали. Windows LLP64 descriptor: size184 (на 2026-12-08 — 208, см. [15](15-CONSOLIDATION-2026-12-08.md)), align8, union offset32; PE exports ровно два. Clang sanitizer build — отдельный bounded опыт, не Linux validation.
- 1 483 reference comparisons для 45 ID; ещё шесть valid Turbo-domain comparisons отдельно. 5 883 boundary assertions и 202 AES/HKDF/Argon assertions без ошибок. Bounded ASan/trap-UBSan без диагностик; Windows LSan не поддерживается. Self-consistency и common-lineage oracle явно отделены от независимого reference.
- Foundation: 13 архивных компонентов, 170 files, 23 patch records/75 hunks; строгий независимый replay восстановил 24 изменённых файла. PQ: все 188 baseline bytes совпали, 184 live extraction entries и 13 approved sntrup changes сверены. Test-only oracle provenance квалифицирована: 19 raw matches, пять CRLF-only Monocypher, один own XZ shim; 67 oracle symbols отсутствуют в production archive.
- Восемь текущих gates прошли на непустой свежей build; отдельные negative controls при этом воспроизвели их ограничения. Никакой логической эквивалентности «gate зелёный → scanner корректен» не предполагается.
- Source review AES/GHASH/AEGIS/Ascon/HChaCha/Argon2; полные локальные GCC/Clang listings AES ct64/GHASH/HChaCha, адресные decrypt/final-compare/fill_segment участки остальных. Весь transitive machine code и универсальная CT assurance не исследованы полностью.

## 3. Реестр приоритетов

| Приоритет | ID | Подтверждённый дефект |
|---|---|---|
| P1 | IA-014 | Public SLH подписывает internal, а не заявленный pure FIPS205; cross-verify несовместим |
| P1 | IA-005 | Ancestor exclusion может оставить 175 PQ files вне integrity coverage; текущая подмена не обнаружена |
| P1 | IA-007 | Mutable global в длинной COFF section пропускается scanner |
| P1 | IA-009 | Debian matrix считает ELF imports exports и получает ложный FAIL |
| P2 | IA-001 | AEGIS detached ct/tag overlap возвращает success с разрушенным ciphertext |
| P2 | IA-002 | BLAKE capabilities/short streaming расходятся с публичным API |
| P2 | IA-003 | TOO_SMALL/MEMORY изменяют output вопреки no-write contract |
| P2 | IA-004 | HACL AEAD ct alias с AD/key/nonce меняет входы до расчёта tag |
| P2 | IA-006 | Explicit provenance request получает rc0 без внешних свидетелей |
| P2 | IA-008 | Big-endian ELF symbols ошибочно читаются little-endian |
| P2 | IA-010 | Пустая compile database/missing tool допускают freshness PASS |
| P2 | IA-011 | Debian pipeline в tee теряет статус matrix; старый план также не обеспечивает detach |
| P2 | IA-012 | Standalone portability принимает zero coverage; ASM generator supplement не fail-closed |
| P2 | IA-013 | Неполный stack analysis выдаёт TOTAL/OK, не гарантированный bound |
| P2 | IA-015 | Standalone install SDK не содержит license/notices |
| P2 | IA-016 | TurboSHAKE streaming принимает D=80/FF вне RFC9861; default1F корректен |
| P2 | IA-018 | HACL license metadata не соответствует MIT/Apache+MIT headers и actual LICENSE |
| P3 | IA-017 | Нет механического shipping guard test RNG при tests OFF; default OFF, remote activation не показана |

Условия эксплуатации, source lines, команды/evidence, последствия, направления минимального исправления и regression risk — [12](12-FINDINGS-REGISTER.md). AES out/key alias, 32-bit narrowing, BLAKE3 XOF limit и upstream stack cleanup оставлены квалифицированными вопросами, не искусственно добавлены как новые уязвимости. Scalar ASM sntrup разрешён и не является finding; D-0 не запрещает upstream allocation.

## 4. Восемь отдельных вердиктов

| Область | Итог | Основание / незакрытая граница |
|---|---|---|
| Architecture readiness | **PARTIAL** | Registry/layers/own-vs-upstream установлены; public capability/ABI evolution и SLH domain требуют решения |
| Functional correctness | **PARTIAL; release BLOCKED** | Значимые positive comparisons, но воспроизведены IA-001–004/014/016; нет доказательства всех операций |
| Testing credibility | **PARTIAL** | KAT/oracle/negative infrastructure содержательна; false PASS/FAIL gates и слабые assertions запрещают blanket доверие |
| Memory safety | **PARTIAL** | Bounded ASan/UBSan и sentinels, без exhaustive fuzz/guard/concurrency/LSan и stack upper bound |
| Supply-chain integrity | **PARTIAL** | Локальная byte/patch consistency VERIFIED; publisher authentication и полный compliance не установлены; IA-015/018 |
| CT assurance | **PARTIAL, НЕ УСТАНОВЛЕНА В ЦЕЛОМ** | Локальные source/object наблюдения; Foundation campaign отсутствует; Argon2id имеет конструктивную data dependence; SLH approvals/M2 открыты |
| Debian readiness | **BLOCKED для приёмочного прогона** | IA-009/011 и слабые gates; безопасный план подготовлен, Linux runtime **UNEXAMINED** |
| Production readiness | **BLOCKED** | Открытые функциональные/аттестационные/поставочные вопросы; ни один общий PASS не выдан |

VERIFIED означает только конкретно проверенное свойство/конфигурацию. PARTIAL не равно «почти безопасно»; UNEXAMINED не равно «дефект отсутствует»; BLOCKED не всегда требует переписывания криптографического ядра.

## 5. Выполнение A–H и документы

| Фаза | Доступный результат | Остаток |
|---|---|---|
| A inventory | [01](01-ARCHITECTURE-INVENTORY.md), 62 descriptors и active composition | Иные platforms/configurations runtime |
| B API/wrappers | [02](02-API-ABI-AUDIT.md), [03](03-WRAPPERS-CONTRACTS-AUDIT.md) | Owner contract/compatibility decisions и исправления |
| C provenance | [04](04-UPSTREAM-PROVENANCE-AUDIT.md), [10](10-PQ-INTEGRITY-AUDIT.md) | Publisher trust, полная правовая аттестация |
| D CT/RNG/memory | [05](05-CONSTANT-TIME-AUDIT.md), [06](06-RNG-MEMORY-AUDIT.md) | Transitive CT/cleanup, campaigns, M2/approvals |
| E build | [07](07-BUILD-GATES-AUDIT.md) | Исправления scanners, Debian execution |
| F tests | [08](08-TEST-INFRASTRUCTURE-AUDIT.md), [09](09-ALGORITHM-COVERAGE-62.md) | Непокрытые operations/negative/failure/concurrency |
| G Debian plan | [11](11-DEBIAN-READINESS-PLAN.md), one-line commands/unique dirs/exit capture | Разрешение, blocker fixes, реальное исполнение |
| H consolidation | [12](12-FINDINGS-REGISTER.md), [13](13-REMEDIATION-ROADMAP.md), [14](14-EVIDENCE-AND-LIMITATIONS.md) и этот итог | Remediation только после решения владельца |

## 6. Непроверенное и решения владельца

Не выполнены Debian/Linux runtime/LP64 ABI, MSVC/32-bit/BE runtime, long Foundation CT/taint/timing, полное object/stack/cleanup доказательство, exhaustive allocator/RNG failure injection, Foundation concurrency/race campaign, аутентификация всех источников и самостоятельная переатрибуция всех 41 SLH trace contexts. ELF cross-compilation — не Linux execution. Новая SLH policy digest воспроизводится при пяти PYTHONHASHSEED; это не принятие модели: **41 pending approvals и M2 остаются открыты**, SHAKE не добавлена в registry.

Приоритет владельцу: SLH pure/internal domain и миграция signatures; BLAKE public semantics/ABI; failure/alias contract; memory-disclosure model; лицензии/упаковка; разрешение на Debian и затем отдельную CT кампанию. Детальный порядок и regressions всех 18 — [13](13-REMEDIATION-ROADMAP.md). Не начинать с полной матрицы в надежде, что её зелёный итог устранит контрактные дефекты.

## 7. Финальная целостность и остановка

Заключительная read-only сверка выполнена 2026-12-06 в 15:47:20 UTC: **PASS, 591/591 tracked hashes совпали**, tracked paths не добавлены и не удалены. HEAD, git status и diff HEAD --stat обоих репозиториев совпали с первоначальными снимками; staged/unstaged diffs пусты. Исходный main-tracked-before.json сохранён побайтово. Результат: [JSON](reproductions/main-final-integrity-results.json), подробности и границы — [14](14-EVIDENCE-AND-LIMITATIONS.md). Для существовавших untracked/ignored файлов PQ полного исходного byte snapshot нет: совпадение Git state не выдаётся за такую проверку. После сверки записан только её результат в собственные 00/14.

Все новые материалы находятся только в audits/independent-2026-12-06. Production/upstream/adapters/tests/CMake/manifests/старые отчёты и отдельный PQ не редактировались. Установка зависимостей, серверное соединение, Debian runtime, новые длительные кампании, commit/push не выполнялись. После записи результата финальной сверки работа прекращается; исправления и следующие кампании — отдельное решение владельца.
