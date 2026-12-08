# Доказательства, ограничения и контрольная точка

Дата: 2026-12-06. Итоговая карта evidence и ограничений локального аудита. Контрольные точки 1–6 ниже сохранены как история; актуальный статус задаёт финальная секция после них. Завершение доступного локального scope не означает полной CT/memory/production аттестации.

## Граница состояния

CryptoLab HEAD: `070b30766f8ec1bc3ef6009be04313beda21425e`. До создания аудиторского каталога `git status --short` был пуст. Самостоятельно сохранены SHA-256 всех 591 отслеживаемых файлов в `reproductions/main-tracked-before.json`. Повторное сравнение после остановки субагентов: 591 проверен, 0 изменений.

PQ-репозиторий имеет ранее существовавшие untracked-файлы. Их перечень и исходный tracked diff сохранены отдельно в `reproductions/main-pq-status-before.txt` и `main-pq-diff-before.txt`. Они не являются результатом этого аудита и не удаляются.

## Уточнение методологии владельцем

Первоначальный §16 разрешал read-only делегирование; до уточнения владельца были запущены пять субагентов и выполнен модельный поиск карты проекта. После нового категорического запрета все пять субагентов остановлены инструментом TaskStop с подтверждением успешной остановки. Новое делегирование, модельный поиск и агентская оркестрация запрещены.

Ни один отчёт субагента не получен и не принят. Созданные ими `ct-*` и `pv-*` материалы исключены из доказательств; они сохраняются отдельно для прозрачности происхождения. Результат первоначального модельного поиска также не считается самостоятельным доказательством. Все дальнейшие выводы формулируются основным аудитором по лично прочитанным исходникам и собственным воспроизведениям.

## Самостоятельно выполнено

- Прочитаны целиком `include/crypto.h`, реестр `src/crypto.c`, решения владельца `audits/OWNER-DECISIONS-RD-2026-12-05.md` включая обе поправки от 2026-12-06.
- Прочитаны контекстные части handoff, README, notices, параметры и компоновка CMake. Полное исследование остальных документов ещё предстоит.
- Сохранено состояние Git и хэши tracked-файлов.
- С нуля собраны GCC Release static/shared production targets, Foundation ON, tests OFF, test RNG OFF; build ограничен четырьмя заданиями. Никакие существующие build directories не использовались для этой сборки.
- Создан собственный потребитель публичного заголовка `main_registry_probe.c`, автоматически извлекающий все скалярные поля ops и наличие function pointers. Собран GCC и Clang, каждый со static и shared GCC-библиотекой. Все четыре исполнения завершились с кодом 0.
- Четыре транскрипта дескрипторов совпадают побайтово: SHA-256 `5dd8678361f5eb788b08caf998e1a35f2269df292b95bc9003be7653a77c1795`.
- Реестр: 62 записи, sizeof descriptor 184, alignment 8, offset ops union 32 на этой Windows x86-64 LLP64 конфигурации. Это не проверка всех криптографических операций и не аттестация иных ABI.
- PE export table свежей DLL: ровно `crypto_get_alg`, `crypto_get_algorithms`.

Воспроизведение: `python H:/code/Projects/CryptoLab/audits/independent-2026-12-06/reproductions/main_evidence.py`. Повтор этого скрипта перезапишет его собственный исходный snapshot; для окончательного аудита сохраняется первоначальный snapshot, повторный запуск целиком не требуется.

## Ограничения

Linux/LP64, ARM, big-endian, 32-bit, MSVC не исполнялись. Сервер владельца не использовался. Новых зависимостей нет. Полная матрица и многочасовые CT-кампании не запускались. Совпадение четырёх dump-файлов не доказывает стабильность ABI между версиями и не доказывает корректность всех function pointers.

## Продолжение самостоятельной работы — контрольная точка 2

- Фаза A отражена в 01-ARCHITECTURE-INVENTORY.md; все 62 записи извлечены из исходника и runtime descriptor dump, количества пересчитаны.
- Лично прочитаны все Foundation wrapper .c, четыре PQ adapter, src/random.c, CMakeLists.txt целиком; также check_kernel_integrity, verify_sha256, check_exports, check_noalloc, check_globals, check_static_link, gate_artifacts, stack_analysis, verify_matrix.sh и Debian-план. Основная логика и selftest check_portability теперь прочитаны полностью. Это не означает прочтение всех криптографических upstream .c и всех тестов.
- main_boundary_probe: 5 883 фактических проверок состояния, chunking, in-place, tamper/zeroization на 37 длинах; failures=0. Это преимущественно сравнение реализации с собой, не independent oracle.
- main_reference_check: 925 сравнений для 25 алгоритмов с hashlib/hmac/zlib и отдельной побитовой реализацией CRC; failures=0. Недоступные oracle явно перечислены, cSHAKE пока проверен лишь с пустыми N/S.
- main_contract_cases и main_failure_alias независимо воспроизвели IA-001–004. AES out/key alias и 32-bit size arithmetic пока отдельные квалифицируемые кандидаты, а не подтверждённая удалённая уязвимость.
- main_provenance_check не импортирует project verifier: 13 локальных архивов найдены по реальному SHA-256, сверены все 170 файлов, 23 patch-records/75 hunks строго применены в памяти и восстановлены 24 изменённых файла. Все результаты совпали. Это offline consistency, не аутентификация издателя.
- Тот же независимый скрипт сравнил 175+13 PQ-файлов с точными Git blob двух baseline commits; все 188 совпали. Реальный отдельный PQ checkout и внешние oracle/KAT ещё требуют отдельного сопоставления.
- main_gate_controls воспроизвёл ancestor-exclusion bypass и vacuous explicit provenance (IA-005/006); исходные ядра и gates не изменены, проверяемые изменённые bytes только в audit fixture.
- main_object_controls воспроизвёл пропуск длинной COFF-секции, endian mismatch ELF readers, ложные ELF exports в matrix-предикате и пустой freshness preflight (IA-007–010). ELF только cross-compiled/cross-linked и прочитан, не исполнен. Little-endian и обычная COFF-секция служат положительными контролями детектора.
- Последний запуск main_object_controls дополнительно подтвердил check_portability exit=0 при 0 translation units, 0 reached sources и 0 objects. Selftest на build tree имеет отдельную защиту от нулевого coverage (:1063–1069), standalone main её не имеет; эти режимы нельзя смешивать.
- IA-011: команды исходного Debian-плана с pipe в tee теряют exit status; полный Linux-прогон не выполнялся.
- Локально доступны Crypto (version string 4.7.0) и argon2-cffi 25.1.0. Пока только обнаружены; новые сравнения с ними не включены в приведённые 925.

Существующие материалы: 01, рабочие 04/12/14 и собственные reproductions/main*. Отчёты других фаз ещё не готовы. Первоначальный main-tracked-before.json не перезаписывать и main_evidence.py целиком не перезапускать.

## Контрольная точка 3 — дополнительные самостоятельные результаты

Предыдущая контрольная точка сохранена как история, её пункты «ещё не выполнено» уточняются здесь.

- main_kdf_block_probe: 202 проверки, failures=0; AES block, HKDF ограничения/Extract+Expand, четыре bounded Argon2 configurations.
- main_extended_reference: ещё 558 сравнений, failures=0; всего с первой серией 1 483 сравнения. Crypto 4.7.0 и argon2-cffi 25.1.0 — уже установленные локальные пакеты. Argon2 external package использует родственную официальную реализацию: это не независимо спроектированное ядро.
- Свежая Clang Debug/O1 ASan + trap-UBSan static build; три собственных потребителя (boundary, KDF/block, failure alias) скомпилированы и исполнены, все rc=0. 5 883 и 202 assertions без отказов; контрактные дефекты воспроизводятся и под инструментированием. Результат main-sanitized-results.json. detect_leaks=0 обусловлен отсутствием Windows LSan; это не доказательство отсутствия утечек heap.
- main_oom_probe: контролируемый отказ одной malloc внутри upstream Argon2, rc=-7, все 32 output bytes обнулены вопреки публичному MEMORY contract; хвост сохранён, повтор без injection успешен. Реальное исчерпание RAM не создавалось; дополнение IA-003.
- main_stack_controls подтвердил пропущенный внутренний frame, dynamic,bounded qualifier и finite self-cycle estimate (IA-013); это synthetic controls, не фактическое значение стека ядер.
- main_slh_mode_probe подтвердил public==internal и public!=pure(empty context), cross-verify failure и успешный causal prefix control `00 00 || M` (IA-014). Свежая production static library, обычные disjoint inputs, upstream не изменён.
- Все 23 Foundation patch-records лично прочитаны; byte replay 75 hunks не заменяет оценку безопасности. Для AEGIS/libsodium сравнения patched/pristine скомпилированы GCC/Clang в тех же active flags. Локальные volatile optblocker stores/loads сохранились; loops comparison зависят от fixed/public length. Это ограниченный codegen review, не CT-verdict целого шифра или LTO-конфигурации.
- main_pq_oracle_check: 184 extraction entries сверены с live FINAL; 13 уникальных sntrup changes объяснены тремя approved patch manifests с проверкой каждого hash transition и совпадают с FINAL_REWORKED. Baseline 188 = 184 code/import entries + 4 metadata, extraction record отдельно. Необъяснённых изменений не найдено.
- Oracle: 25 local hashes/sizes совпали; 19 raw archive byte matches, 5 Monocypher files равны pinned clone checkout, но отличаются от raw Git blobs только CRLF/LF; 1 XZ check.h — явно own shim. Это не 25 pristine Git byte matches. Первоначальный прямой mismatch log сохранён, не скрыт. Все 67 записанных oracle-defined symbols отсутствуют в свежем production static archive.
- test_argon2.c (694 строки), test_oracle_monocypher.c (737), test_kat_mlkem.c, test_kat_mldsa.c теперь прочитаны целиком; не все Foundation test files ещё прочитаны. Обнаружены слабые checks (Argon CHECK вычисляет выражение дважды; oracle AEAD пять forgeries, scrub assert только после последней).
- main_policy_binding: snapshot 20261205 не воспроизводит recorded digest; snapshot 20261206 воспроизводит `3435d4e1f2d7d491b2a8acb19120e902923cfe18ca80fcd158a9319d851b4bee` при PYTHONHASHSEED 0/1/2/42/random. В новом results.json ровно 41 reviewer-status occurrence, все pending-owner-approval; gate pending decisions также 41, exit=3. Это закрывает локальную проверяемость нового snapshot, но не утверждение модели, M2, аутентификацию campaign host или повторную независимую атрибуцию всех 41 стеков. Старый отчёт о R-5 нельзя переносить на новый snapshot без этой оговорки. Запись в PQ tree не выполнялась; subprocess Python работал с -B.

## Контрольная точка 4 — гейты, установка и чувствительный код

- Восемь текущих project gates на свежей собственной GCC-сборке завершились rc=0: noalloc, globals, exports, static_link, portability, sha256, foundation, kernel_integrity. main-current-gates-results.json сохраняет команды и статусы. Portability исследовал 114 TUs, 382 reached sources, 114 objects, 32 разрешённых optimizer barriers и 200 разрешённых scalar kernel ASM regions в восьми файлах. Это непустая реальная проверка, но она не опровергает ранее воспроизведённые слабости негативного детектирования.
- Изолированный cmake install в reproductions/main-install создал только DLL, два архива и crypto.h; лицензий/уведомлений нет. IA-015 квалифицирован как дефект комплектации standalone install SDK, не утверждение об уже совершённом незаконном распространении.
- Создан рабочий 10-PQ-INTEGRITY-AUDIT.md. Всего в рабочем register IA-001–015: четыре P1 и одиннадцать P2; это пока не финальная консолидация.
- Лично прочитаны AES ct64 Boolean S-box/key schedule, GHASH ctmul, весь AEGIS aes-bs8.h и aegis256.c, Ascon aead/round/word/printstate, libsodium HChaCha/XChaCha/AEAD XChaCha, Argon2 ref.c и чувствительные части core.c. Argon2id ref.c:104–107,159–179 после первой половины pass0 имеет secret-derived memory addresses по конструкции; blanket strict local-trace CT для него неприменим.
- main_sensitive_codegen.py создал 12 отдельных listings для AES/GHASH/AEGIS/Ascon/HChaCha/Argon2: GCC и Clang с active flags из свежего compile_commands, без изменения build tree. Дамп макросов подтверждает AEGIS_NO_VECTOR_SBOX=1, KEEP_STATE_BITSLICED и отсутствие SBOX_VECTORIZED; ASCON_PRINT_STATE не определён. Списки branches/divisions — навигация, не CT-доказательство.
- HChaCha listings обоих компиляторов прочитаны целиком: два условных перехода относятся к публичному NULL selector констант и фиксированным десяти double rounds; обращения по ключу имеют фиксированные смещения. Остальные новые listings ещё НЕ полностью исследованы. У Argon2 имеются div instructions; их одно присутствие не является самостоятельным доказательством timing exploit.
- TurboSHAKE: cf_xkcp.c:432 отвергает только D=0; диапазон D требует сверки со спецификацией и отдельного воспроизведения. cf_xkcp.c:529,543–546 очищает локальный c, который не передаётся TurboSHAKE; реальный callee instance в upstream/TurboSHAKE.c:45–51 явно не очищается. Это пока кандидат для memory review, не утверждение о нарушении ещё не квалифицированного публичного контракта.

## Контрольная точка 5 — параметры TurboSHAKE, RNG и качество assertions

- Созданы рабочие 05-CONSTANT-TIME-AUDIT.md и 06-RNG-MEMORY-AUDIT.md, включая самостоятельный план будущего Foundation CT-аудита без запуска кампаний.
- main_turbo_domain_probe через публичный streaming API обеих реализаций воспроизвёл успешное принятие D=80/FF. RFC 9861:246,334–342 требует D=01..7F; сохранённый main-rfc9861.txt SHA-256 ce6d2bc42c4f69e435fec1c3f237e100181c35c188fc672736c92d764e65899d. Все шесть сравнений допустимых 01/1F/7F с локальным Crypto reference совпали, reference отвергает 00/80/FF. IA-016 P2; основной oneshot с D=1F не затронут.
- main_rng_shipping.py создал отдельную GCC static build с CRYPTO_BUILD_TESTS=OFF и CRYPTO_TEST_RNG=ON; configure/build/compile/run rc=0, предупреждения о сочетании нет. Внутренний hook set_seed(123) делает последующий публичный system-rng воспроизводимым. IA-017 P3 — отсутствие механического разделения test-only режима, не дефект default OFF и не удалённая атака: test-enabled режим также использует ОС, пока hook не переключён. README прямо запрещает production ON.
- Рабочий реестр содержит IA-001–017: 4 P1, 12 P2, 1 P3, 0 P0; не финальная консолидация.
- Лично завершено чтение test_hacl_keccak.c, test_rapidhash.c, test_xxhash.c, test_oracle_xz_crc64.c, test_threads.c, test_crc.c, test_hacl_hash.c целиком. Они дополняют ранее прочитанные Foundation/PQ тесты, но test_hacl_stream.c и общий test_crypto.c ещё требуют завершения обзора.
- test_hacl_hash.c:655–656 проверяет msg[8] == msg[8], что не доказывает сохранность output. test_crc.c:322–335 обходит 64 бита, а не все 512 бит объявленного 64-byte сообщения. Bounds-тест rapidhash по неизменному digest не доказывает отсутствие чтения вне входа. Это ограничения доказательной силы тестов, а не доказанные новые ошибки криптографических ядер.
- Полностью прочитаны лицензии Argon2, Ascon, libcrc и SipHash MIT. HACL notices:119 и FOUNDATION_MANIFEST.json:9 заявляют Apache-2.0 WITH LLVM-exception, тогда как импортированные Hacl_*.c/h содержат MIT License, krml headers — Apache 2.0 and MIT, а LICENSE — стандартный Apache без LLVM exception. Это отдельное подтверждаемое противоречие metadata, требует записи в provenance report/register; исходники и metadata не исправлялись.

## Контрольная точка 6 — остановка по решению владельца

Владелец потребовал завершить текущий этап без новых исследований/сборок/длительных тестов, сохранить результат и остановиться. **Аудит A–H НЕ ЗАВЕРШЁН.** Исправления, commit, push и серверные кампании не выполнялись. Эта секция уточняет исторические пункты выше, а не отменяет ограничения доказательств.

### Новые результаты после контрольной точки 5

- IA-018 P2 PROVEN записан в 12: HACL license metadata противоречит фактическим MIT/Apache+MIT headers и Apache LICENSE без LLVM exception. Всего **18 находок: 4 P1, 13 P2, 1 P3, 0 P0**. Headline confidence: 16 REPRODUCED и 2 PROVEN (IA-011/018); IA-002 имеет дополнительный статически доказанный subpart. Это не 18 удалённо эксплуатируемых уязвимостей.
- Завершено личное чтение test_hacl_stream.c (2211 строк), test_crypto.c (667), test_rng_fail.c (261), test_differential.c (329), test_kat_slhdsa.c (161), test_infra_negative.py (748), четырёх Foundation generators и ранее пропущенных концов verify_foundation.py. Все 19 Foundation test_*.c прочитаны; это не означает повторного исполнения suites.
- Создан **08-TEST-INFRASTRUCTURE-AUDIT.md**: источники evidence, дефекты assertions, lineage oracle, недостаточность negative controls, генераторы. Это законченный отчёт текущего этапа с ограниченным scope, не завершение всего аудита.
- main_vector_checks.py: check/selftest AEGIS/XChaCha/CRC — шесть subprocess rc=0; rapidhash render в памяти дал точное совпадение всех 245 rows, SHA-256 b77886d5a755059867459abc0fb56b65b4809d9d94eab2d5798f7bfd79b02e50. Исходные headers не переписывались. Результат main-vector-checks-results.json. Самостоятельно пересчитан охват reference series: **1483 comparisons / 45 registry IDs**, PHC не считается отдельным алгоритмом. Дополнительные шесть valid Turbo domain comparisons остаются отдельно.
- gen_kernel_allowance.py прочитан полностью. main-allowance-empty-result.json: штатный dry-run на собственной пустой compile database даёт units=0/files=0, DERIVED_DIFFERS_FROM_PIN и rc=0. Реальный pin не изменён; --write не запускался. Статически: preprocessing failures пропускаются (:63–64), --write хэширует текущие bytes и не вызывает Git-baseline check, вопреки header :13–17. Это вспомогательный generator, не доказанный обход отдельного kernel-integrity gate. Подробность сохранена в 08 и дополнении к IA-012; отдельный номер криптографической уязвимости не добавлен.
- Полностью прочитаны новые GCC/Clang listings AES ct64 (792/926 строк) и GHASH ctmul (414/440), дополнительно к ранее прочитанному HChaCha. AES S-box — прямолинейные Boolean операции, фиксированные смещения; key schedule branches и Rcon index зависят от публичного key length/round counters. GHASH branches — public length, padding и fixed loop counters; secret-derived operands идут в imul, без наблюдаемого secret-indexed table. Это локальное наблюдение, не CT-доказательство всех targets/CPU. SSE2 autovectorization соответствует разрешённому baseline. Caller scrub не доказывает очистку stack spills в этих upstream functions.
- AEGIS/Ascon/Argon2 новые listings **не прочитаны полностью**; их counts/navigation и source review не повышаются до полного object-level verdict. Независимая Foundation CT-кампания не запускалась.

### Состояние документов

Существуют 01, рабочие 04/05/06/10/12/14, новый 08 и итог **текущего этапа** 00. Отсутствуют **02, 03, 07, 09, 11, 13**. Их отсутствие не маскируется пустыми шаблонами. Старые формулировки «предстоит» в промежуточных секциях читать вместе с этой контрольной точкой.

### Проверено / частично / не исследовано

**Проверено в ограниченном указанном scope:** registry62/ABI Windows x64 четырьмя consumers; свежие production builds и PE exports; чтение всех собственных wrappers/adapters; independent Foundation patch replay 170 files/23 records/75 hunks; PQ baseline188 и live extraction184/13 approved changes; собственные bounded functional/reference/sanitizer reproductions; 18 зарегистрированных findings; current gates на непустом tree и отдельные false-PASS/FAIL controls.

**Частично:** API/ABI за пределами текущей платформы; полнота negative/memory/concurrency tests; все upstream cleanup paths; object CT review; license attribution и KAT publisher provenance; SLH policy binding (новый digest воспроизводится, 41 approval pending, M2 не закрыта); packaging/readiness. Целостность совпала при выполненных сверках, но окончательный повтор всех 591 tracked hashes и Git state после последней записи ещё не выполнен.

**Не выполнено:** формальная полная matrix62 с требуемыми измерениями; Linux/Debian runtime/ABI; MSVC/32-bit runtime/иные архитектуры; Foundation timing/taint campaign; полный независимый stack upper bound; итоговый Debian-план и remediation plan; финальная консолидация A–H. ELF cross-compilation/parsing не выдаётся за Linux execution. Новые источники не загружались для аутентификации всех издателей.

### Возобновление в следующей сессии, только по запросу владельца

1. Прочитать 00, этот checkpoint, 12 и 08; продолжать самостоятельно, **без субагентов и модельного поиска**. Первоначальное assignment attachment и запрет делегирования сохраняют силу.
2. Не запускать main_evidence.py целиком: он перезапишет исходный main-tracked-before.json. Не трогать excluded-delegated и чужие существующие untracked files/__pycache__.
3. Оформить 02/03 по уже прочитанным wrappers/header, 07 по имеющимся build/gate evidence. Доработать 09 matrix62, не выводить coverage из одних printed totals. Продолжить оставшийся sensitive review с явными ограничениями, не запускать многочасовые CT tests.
4. Подготовить 11 Debian plan (без соединения/исполнения; команды только однострочные, корректный exit capture, SSH detach, уникальные dirs, 28 CPU/32GB, CMake >=3.24, known IA-009/011 blockers) и 13 remediation plan, не исправляя код.
5. Завершить лицензионные/доказательные пробелы, дедупликацию и восемь отдельных readiness verdicts. В самом конце сравнить исходные tracked hashes и Git state обоих repositories, сохранив исходный snapshot. Только после этого возможна финальная формулировка scope завершённого аудита.

Работа на контрольной точке 6 была остановлена по запросу владельца. Ни один общий PASS для production, memory safety или CT не выдавался.

## Финальная консолидация после разрешённого возобновления

Владелец отдельно разрешил экономно завершить доступный локальный объём A–H, без делегирования, новых полных матриц/длительных кампаний и изменений production. Эта секция заменяет прежние формулировки «отчёты отсутствуют/продолжение предстоит», сохраняя историю фактического состояния.

### Выполнено после checkpoint 6

- Созданы полные отчёты 02 API/ABI, 03 wrappers/contracts, 07 build/gates на уже собранных доказательствах; повторных сборок и suites ради написания не было.
- Создана 09 matrix всех 62 ID с отдельными KAT/oracle/differential/boundary/zero/invalid/overlap/stream/negative/failure/memory/CT колонками. E обозначает новое ограниченное исполнение, R — чтение, U — отсутствие установленного свидетельства, не отсутствие кода. Generated HMAC-SHA3/HKDF384/512 vectors не названы official KAT (test_hacl_hash.c:442–443,476–479).
- Дополнен 05: полные AES/GHASH/HChaCha listings; лично рассмотрены AEGIS detached decrypt outer functions GCC :2004–2241 / Clang :818–1109; Ascon tails/final tag reduction GCC :3850–4158 / Clang :2420–2629; Argon fill_segment GCC :641–884 / Clang :16–263. Все listings — main-sensitive-* в reproductions. Остальные transitive paths не выданы за полный object review.
- AEGIS final cleanup branch зависит от полного verify result; Ascon 16-byte tag reduction не имеет early byte exit в рассмотренных binaries; public tail shifts отделены от secret contents. Argon data-dependent pseudo_rand → lane/index → reference-block address подтверждён по объектному коду; это алгоритмическое свойство, не новая находка. CPU latency/полная campaign не доказаны.
- Дополнен 06: Ascon wrapper scrub после error, AEGIS plaintext-before-verify и отсутствие полного stack wipe в эпилоге, Argon heap clear-before-free и пределы этого свидетельства. Остатки upstream stack/registers не объявлены удалённым exploit без модели.
- Завершён bounded license review: Monocypher inline BSD OR CC0 grant, SipHash source dedication + CC0 text, полный BLAKE3 Apache+LLVM text; IA-015/018 остаются. Выбор альтернатив и юридическая аттестация поставки — внешний owner/compliance вопрос, не молчаливый PASS.
- Подготовлен 11: неисполненный Debian-план, IA-009/011 blockers, CMake>=3.24, unique directories, direct shared-file exports, SSH nohup и отдельный atomic exit file, бюджет 28 CPU/32 GiB с build jobs8/tests1. Команды однострочные, сервер не использовался.
- Создан 13 с минимальным направлением и regression/re-audit требованиями каждой из 18 находок. Исправления не выполнялись.
- Консолидированы 00–14: восемь отдельных verdicts; 18 находок, без дубля за ASM generator или тестовые слабости. Нулевые P0 не означают доказанного отсутствия критических неизвестных дефектов.

### Проверено / частично / не исследовано / заблокировано

**VERIFIED в узком scope:** registry62 и локальный ABI, конкретные successful bounded assertions/reference comparisons, 170-file/75-hunk offline replay, 188 PQ baseline comparisons, конкретные воспроизведённые defects/negative controls. Это свойства конкретных bytes/configurations, а не security status всех алгоритмов.

**PARTIAL:** functional completeness, architecture/API compatibility, testing credibility, memory/zeroization/stack assurance, supply-chain/compliance, CT source/object review. Восемь отдельных итогов находятся в 00; пооперационные различия — в 09.

**UNEXAMINED:** Debian/Linux runtime и ABI, MSVC/32-bit/BE runtime, полный transitive object/cleanup review, exhaustive guards/fuzz/race/failure injection, новая Foundation timing/taint campaign, publisher authentication всех archives/KAT, полная юридическая аттестация. Не было внешней попытки выполнить эти пункты и не было скрытого PASS.

**BLOCKED:** production approval и приёмочный Debian verdict до remediation/решений. SLH 41 approvals и M2 открыты; новая policy digest воспроизводима, но не утверждает модель. Domain decision IA-014 отдельно от security approvals.

### Карта воспроизводимости

| Evidence | Основные локальные файлы |
|---|---|
| Baseline/ABI | main-tracked-before.json, main-*-status-before.txt, main-registry-*.tsv, main_registry_probe.c |
| References/boundaries | main_reference_check.py, main_extended_reference.py, main_boundary_probe.c, main_kdf_block_probe.c, соответствующие results |
| Functional defects | main_contract_cases.c, main_failure_alias.c, main_oom_probe.c, main_slh_mode_probe.c, main_turbo_domain_probe.c |
| Scanner controls | main_gate_controls.py, main_object_controls.py, main_stack_controls.py, main-allowance-empty-result.json |
| Import/patch binding | main_provenance_check.py, main_pq_oracle_check.py и сохранённый initial direct mismatch log |
| CT/codegen/policy | main_ct_codegen.py, main_sensitive_codegen.py, main-sensitive-*.s, main_policy_binding.py и results |
| Build/sanitizers/install | main_evidence.py (НЕ повторять целиком), main_sanitized_probe.py, main_current_gates.py, main_rng_shipping.py и logs/results |
| Vector lineage | main_vector_checks.py, main-vector-checks-results.json, main-rfc9861.txt |
| Финальные документы | main_report_validation.py / main-report-validation-results.json |
| Финальная read-only сверка | main_final_integrity.py / main-final-integrity-results.json |

Все пути таблицы относительно reproductions. Полные commands/rc находятся в scripts/results/logs; не все scripts безопасно повторять без анализа записи — особенно main_evidence.py перезаписывает исходный snapshot. Raw output сохранён; агентские ct-/pv-материалы по-прежнему исключены и не используются.

### Финальная сверка

Выполнено main_final_integrity.py, rc=0, 2026-12-06T15:47:20.265470+00:00. [Машиночитаемый результат](reproductions/main-final-integrity-results.json): pass=true, errors=[].

- CryptoLab: все **591/591 SHA-256 совпали**; изменённых/пропавших файлов нет, tracked paths не добавлены и не удалены.
- Исходный main-tracked-before.json сохранён побайтово; SHA-256 `c1fdbc76375a00ae686d358a5313b0c4127071d3f8bc53442e86da6bbb3c1e46`.
- CryptoLab HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`, PQ HEAD `b872204020dc080cb355bc5acfea95397d5dfad3` совпадают с исходными.
- Для обоих репозиториев git status --short и git diff HEAD --stat совпали с сохранёнными первоначальными логами; отдельные staged и unstaged diffs пусты. Raw final outputs сохранены в reproductions/main-{cryptolab,pq}-{status,diff}-final.txt.
- Первоначальный сохранённый CryptoLab status уже содержал `?? audits/independent-2026-12-06/`; финальный содержит ровно ту же запись. Все исходные untracked записи PQ сохранились в status.

Граница доказательства: 591 byte hashes относятся к исходным tracked файлам CryptoLab. Для всех существовавших untracked/ignored bytes отдельного PQ нет полного первоначального hash snapshot; Git-state equality не доказывает их побайтовую неизменность. После проверки изменён только текст результата в собственных 00/14. Работа завершена без новых исследований, сборок, исправлений, commit или push.

