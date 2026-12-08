# Итоговый реестр независимого аудита

**18 находок: 0 P0, 4 P1, 13 P2, 1 P3; 16 REPRODUCED и 2 PROVEN (IA-011/018).** HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`, 2026-12-06. Только самостоятельные наблюдения основного аудитора; материалы остановленных субагентов исключены. Номера сохраняются при консолидации; отсутствие находки в ещё не проверенной области не означает PASS.

## IA-001 — AEGIS detached допускает пересечение двух выходов

- Серьёзность: **P2**. Доказательства: **REPRODUCED**.
- Алгоритм: `aegis-256`, encrypt_detached.
- Место: `src/foundation/wrappers/aegis/cf_aegis.c:78–103`, особенно отсутствие пары tag/ct среди проверок :81–96.
- Контракт: detached ciphertext и tag — отдельные выходы; обёртка обещает валидацию overlap. Внутренний комментарий :78–80 прямо запрещает tag делить байты с чем-либо.
- Механизм: проверки tag/pt, tag/ad, tag/nonce, tag/key есть; tag/ct нет. При `ct == tag`, но отдельном plaintext, после вычисления ciphertext tag перезаписывает его начало. Возвращается `CRYPTO_OK`.
- Условия: вызывающий передал перекрывающиеся writable spans. Не доказана удалённая эксплуатация или раскрытие ключа; это ложный успех и повреждение криптографического результата.
- Доказательство: `reproductions/main_contract_cases.c`, `main-contract-results.txt:1–4`: baseline=0, tag_equals_ct_rc=0, ciphertext_unchanged=0, decrypt=-3. Контроли AES-GCM, ChaCha20-Poly1305 и XChaCha20-Poly1305 отклоняют вызов кодом -1.
- Направление исправления: добавить проверку пересечения tag/ct до kernel call; тест same-start, partial, adjacent. Ничего не исправлено.
- Риск регрессии: не запретить допустимые adjacent spans и combined API.
- Повторный криптоаудит: локальный review wrapper и негативных тестов; пересмотр ядра не нужен.

## IA-002 — Публичные capability/параметры BLAKE расходятся с доступным API

- Серьёзность: **P2**. Доказательства: **REPRODUCED** для переменного hash output и **PROVEN** для RESET-поля.
- Алгоритмы: blake2b, blake2s, blake2b-keyed, blake2s-keyed, blake3-keyed.
- Места: `include/crypto.h:171–188,202–214,272–310`; `src/crypto.c:123–250`; `src/foundation/wrappers/blake2/cf_blake2.c:149–164,194–219,299–317,390–418`.
- Контракт: CRYPTO_CAP_VARIABLE означает выбираемую длину выхода; hash contract прямо обещает этот бит для BLAKE2. CRYPTO_CAP_RESET означает ctx_reset без init.
- Механизм: BLAKE2 поддерживает короткую one-shot выдачу, min_output_size=1, но capability VARIABLE отсутствует. Public ctx_init фиксирует максимальную длину, изменить её через ops невозможно; ctx_finalize(16) возвращает -1 при успешном hash(16). Внутренние ctx_init_len существуют, однако не экспортируются через public API. Все три keyed BLAKE descriptors выставляют RESET, хотя crypto_mac_ops вообще не содержит ctx_reset.
- Последствия: generic caller не может корректно вывести доступные режимы из metadata; реализация короткого streaming BLAKE2 через public API недоступна. Не заявляется ошибочный digest при штатном вызове поддерживаемой длины.
- Доказательство: `main-contract-results.txt:8–9`, runtime descriptor dump `main-registry-gcc-static.tsv:7–12`; header прочитан целиком.
- Исправление: согласовать capabilities и документировать отдельные one-shot/streaming ограничения; если нужен публичный init с длиной, изменение ABI требует решения владельца. Ничего не исправлено.
- Регрессия: generic consumers и существующие ABI; нельзя просто обрезать BLAKE2 digest, длина входит в IV.
- Повторный криптоаудит: семантика variable-output/KAT после выбранного решения, не переписывание upstream.

## IA-003 — Ошибки OUTPUT_TOO_SMALL и MEMORY изменяют буфер вопреки публичному контракту

- Серьёзность: **P2**. Доказательства: **REPRODUCED**.
- Алгоритмы: SHA-256 streaming, ChaCha20-Poly1305 combined encrypt, Argon2id encode воспроизведены; тот же путь SHA-224/384/512 и SHA3 streaming подтверждён статически.
- Контракт: `include/crypto.h:72–73` — OUTPUT_TOO_SMALL: «Nothing is written».
- Места: `cf_hacl_hash.c:395–399`, `cf_hacl_keccak.c:247–251`, `cf_hacl_aead.c:82–85,320–321,360–361`, `cf_argon2.c:308–313` (пути относительно соответствующих foundation/wrappers каталогов).
- Механизм: размер отклонён до криптографического вычисления, но общая политика очистки вызывает cf_scrub на переданном коротком output. Это не очистка неаутентифицированного plaintext; в этих опытах секрет в output ещё не записывался.
- Условия/последствия: обычный запрос с недостаточной ёмкостью, полностью доступный выходной буфер; изменение данных при обещанном атомарном отказе, возможная потеря буфера caller. Не доказано нарушение границы памяти.
- Доказательство: `reproductions/main_failure_alias.c`, `main-failure-alias-results.txt:1–8`: rc=-5, preserved=0 у трёх путей; canary за объявленной ёмкостью сохранён. SHA-256 one-shot и четыре прочих AEAD сохраняют буфер.
- Направление: согласовать реализацию с публичной семантикой; не удалять zeroization после authentication/RNG failure. Регрессия: sentinel до/после каждого TOO_SMALL, повтор с достаточной ёмкостью, сохранность streaming state.
- Дополнительный независимый контроль MEMORY: `main_oom_probe.c` посредством linker `--wrap=malloc` отказывает только выделению внутри Argon2 normal-cost вызова. `main-oom-results.txt`: rc=-7, malloc_attempts=1, изменены и обнулены 32/32 output bytes, tail_changed=0; после снятия отказа recovery=0. `include/crypto.h:77–80` обещает «No output is written», но `cf_argon2.c:262–270` очищает выход. Реального исчерпания RAM не создавалось. Общая причина та же: политика scrub не согласована с error contract, поэтому это не отдельная находка.
- Повторный криптоаудит: локальный review failure semantics; ядра менять не требуется. Исправления не выполнялись.

## IA-004 — HACL AEAD не проверяет alias выходного ciphertext с AD/key/nonce

- Серьёзность: **P2**. Доказательства: **REPRODUCED**.
- Алгоритм: chacha20-poly1305. Detached encrypt воспроизведён; combined encrypt имеет аналогичное отсутствие проверок.
- Места: `src/foundation/wrappers/hacl/cf_hacl_aead.c:215–225,247–256,325–332`; `src/foundation/upstream/hacl/Hacl_AEAD_Chacha20Poly1305.c:573–577`.
- Механизм: wrapper проверяет out/in/tag, но не out/key/nonce/AD. Upstream сначала пишет ciphertext, затем повторно читает key/nonce для Poly1305 one-time key и AD для MAC. Поэтому alias заменяет эти входы до их последнего чтения.
- Контракт/оговорка: публичный API разрешает in-place только out==in; общего явного разрешения out/key/AD нет. Находка — неполная валидация wrapper и ложный успех на опасном alias, не ошибка криптографического ядра при корректных disjoint inputs и не доказанная удалённая атака.
- Последствия: ciphertext соответствует исходным входам, tag — уже изменённым key/nonce/AD. Обычный decrypt с исходными входами возвращает VERIFY.
- Доказательство: `main-failure-alias-results.txt:9–11`: для ct_ad, ct_key, ct_nonce baseline=0, rc=0, ct_same=1, tag_same=0, decrypt_original_inputs=-3. Все объекты имеют достаточный реальный размер, OOB для получения результата не требуется.
- Направление: до первого write проверять все пары writable/read-only, сохранить разрешённый точный pt/ct in-place. Тесты detached/combined, exact/partial/adjacent alias, key/nonce/AD, authentication и отсутствие write при отклонении.
- Повторный криптоаудит: review wrapper + upstream access order; менять ядро не требуется. Не исправлено.

## Кандидаты, ещё не повышенные до итоговых находок

- AES block `out == key`: успех с ciphertext, отличным от disjoint key (`main-contract-results.txt:5–7`). `cf_bearssl.c:45–62` копирует input в output до развёртки ключа; :71–82 проверяет только out/in. Нужно окончательно установить контракт aliasing key/output: публичный заголовок явного разрешения этого alias не содержит. Поведение воспроизведено, квалификация остаётся открытой.
- Combined size arithmetic на 32-bit: AEGIS/Ascon/libsodium вычисляют сумму в uint64_t, затем сужают к size_t без проверки total > SIZE_MAX; BearSSL складывает size_t. Реальные 32-bit сборки не выполнены; не выдавать за воспроизведённый дефект Windows x86-64.
- BLAKE3 XOF общий лимит 0xFFFFFFFF против «arbitrarily long» в public header; короткий опыт на 1 114 112 байтах НЕ достиг лимита, поэтому не является воспроизведением этой границы. Статическая проверка :107–110 остаётся кандидатом API-документации.
- HACL/Argon2 scrub на OUTPUT_TOO_SMALL подтверждён и перенесён в IA-003; охват остальных путей отказа продолжается.

## IA-005 — Исключение родительского каталога выключает контроль первоначальных PQ-ядер

- Серьёзность: **P1** для контрольного механизма, не утверждение о подмене текущих ядер. Доказательства: **REPRODUCED**.
- Место: `tests/check_kernel_integrity.py:189–206`, особенно `c["path"].startswith(x + "/")` на :195; подсчёт и обход :209–220.
- Контракт: исключение может передать покрытие другой baseline, но не оставить файл без контроля; это явно заявлено в :24–29 и :83–87.
- Механизм: наличие baseline для одного потомка принимается за покрытие всего исключённого предка. При excludes=("src/kernels",) у P1 baseline присутствие SLH baseline удовлетворяет config_problems; 175 старых файлов перестают проверяться, остаётся 13 SLH.
- Доказательство: `reproductions/main_gate_controls.py` и `main-gate-controls.json`. Изолированная копия одного ML-KEM файла изменена добавлением строки. Обычные baselines дают violation и count=188; расширенное исключение даёт problems=[] и count=13. Git-свидетели читаются из оригинального репозитория; проверяемые working bytes — только из копии. Оригинальные исходники и gate не менялись.
- Условия/влияние: требуется изменение конфигурации baseline в gate (не удалённый криптографический ввод). Негативный контроль не препятствует будущему ошибочному расширению исключений; текущая конфигурация проверила 188 файлов без расхождений.
- Направление исправления: проверять покрытие каждого исключённого baseline-файла другой baseline; не считать одного потомка покрытием предка, запретить вакуумные baseline. Добавить отрицательные контроли ancestor exclusion, взаимные exclusions, empty retained set.
- Регрессия: законное разделение старой baseline и SLH должно остаться допустимым; EXTRACTION_MANIFEST остаётся отдельной own-записью.
- Повторный криптоаудит: исходники ядер не требуют правки; повтор integrity/negative controls обязателен.

## IA-006 — Явно запрошенная сверка provenance может завершиться успехом без свидетелей

- Серьёзность: **P2**. Доказательства: **REPRODUCED**.
- Места: `tests/verify_sha256.py:197–206`; `tests/verify_foundation.py:403–448,716–725`.
- Контракт/оговорка: Foundation прямо документирует optional provenance и SKIP, поэтому это не скрытая ложь в текстовом отчёте. Однако exit code 0 не различает полную сверку и отсутствие всех bundles; P1 missing members даже не получают отдельной диагностики.
- Механизм: explicit существующий пустой P1-каталог проверяет 0 файлов; explicit пустой Foundation bundle-каталог даёт 13 SKIP и problems=[]; main возвращает 0 при problems=[].
- Доказательство: `main-gate-controls.json`, `main-empty-p1.log`, `main-empty-provenance.log`. P1: rc=0, cross=0. Foundation: 13 SKIP, 0 problems. Контроль целостности локальных manifests при этом — другая, не отменённая проверка.
- Влияние: автоматизация, использующая только exit status, принимает неполный provenance за успешно исполненную запрошенную фазу. Не доказано, что фактические upstream-файлы подменены.
- Направление: explicit strict mode/согласованный отдельный exit для неполных свидетельств, обязательный численный expected/checked/missing; отсутствующий P1 member должен быть явно ошибкой при запрошенной полной сверке.
- Регрессия: обычная локальная hash-проверка без external evidence должна остаться возможной, но её статус не должен называться upstream provenance verified.
- Повторный криптоаудит: не требуется, нужны контроли отсутствующего каталога, пустого каталога, одного пропущенного member/bundle и tamper.

## IA-007 — COFF-парсер пропускает mutable global в секции с длинным именем

- Серьёзность: **P1** для gate assurance. Доказательства: **REPRODUCED**.
- Место: `tests/check_globals.py:103–110`. ASCII-ссылка `/nnn` на имя секции ошибочно распаковывается как little-endian uint32 вместо десятичного числа. Получается адрес вне string table и пустое имя; writable_section его не распознаёт.
- Контракт: проверка всех library globals в writable sections; отсутствие разбора должно FAIL, а не считаться пустым результатом.
- Доказательство: `reproductions/main_object_controls.py`, `main-object-controls.json`. Реально скомпилированный Clang COFF: `volatile unsigned audit_mutable` в `.data` даёт rc=1; тот же global в `.data.auditmutable` даёт `CHECK_GLOBALS_OK`, rc=0.
- Влияние: незамеченное запрещённое mutable state при именованных секциях или data-sections; текущая библиотека не объявляется содержащей такой global только из-за дефекта сканера.
- Исправление: корректный разбор decimal long-name offsets с границами, учитывать реальные WRITE-флаги секции; негативные контроли длинных имён и malformed offsets.
- Регрессия: immutable relocated tables и ASan-исключения не должны стать blanket exemptions. Повторный криптоаудит не нужен; повтор object gates на всех production-конфигурациях нужен.

## IA-008 — Big-endian ELF принимается, но symbol table читается как little-endian

- Серьёзность: **P2** (вне текущего x86-64 deployment). Доказательства: **REPRODUCED**.
- Места: `tests/check_globals.py:204,223–234`; `tests/check_noalloc.py:203,220–249`.
- Контракт: ELF 32/64 обоих byte orders; код section parser распознаёт EI_DATA, но дальнейшие unpack используют жёсткий `<`.
- Доказательство: реальный `aarch64_be-unknown-linux-gnu` object, только cross-compilation и чтение, без запуска ОС/бинаря. `audit_mutable` и ссылка `malloc` существуют; globals и noalloc дают rc=0 и пустой набор. Little-endian контроль ловит оба свойства. Первоначальная попытка PowerPC была недоступна в toolchain; после перечисления backends выбран поддерживаемый AArch64 BE.
- Влияние: ложный PASS на заявленном формате, не доказанный дефект текущей x86-64 библиотеки.
- Исправление: использовать endianness из header при каждом symbol unpack, одинаковая политика malformed/empty tables, LE/BE 32/64 контроли.
- Повторный криптоаудит не требуется; за пределами x86-64 остальные ограничения библиотеки остаются отдельно непроверенными.

## IA-009 — Debian ABI-матрица считает импортируемые ELF-функции экспортами

- Серьёзность: **P1** для готовности Debian-плана. Доказательства: **REPRODUCED** для parser path, полный Debian-прогон **НЕ ВЫПОЛНЕН**.
- Места: `scripts/verify_matrix.sh:152–168,524–535`.
- Механизм: ветка readelf выбирает все FUNC/OBJECT, не исключая Ndx=UND, local/hidden и version-definition metadata. Её вывод объединяется с корректно ограниченным nm -D --defined-only. Импорты затем объявляются unexpected exports.
- Доказательство: `main-elf-surface-linked.so` — локально cross-linked ELF со строго двумя определёнными API-символами и FUNC UND malloc. `check_exports.py` даёт ровно два и rc=0; точный Type-only предикат матрицы добавляет malloc, что ведёт к FAIL. ELF не исполнялся; никакого libc или Linux runtime не устанавливалось.
- Влияние: ложный FAIL нормальной ELF shared library; процедура готового Debian-плана сейчас ненадёжна. Сам dedicated check_exports на этом контроле корректен.
- Исправление: согласовать symbol semantics с dedicated parser (defined GLOBAL/WEAK DEFAULT, точечное version metadata исключение), проверять exact expected set и ошибки инструментов. Контроли imported FUNC, protected/hidden, version node и реальный лишний export.
- Повторный криптоаудит не требуется; нужен целевой ELF parser regression и затем санкционированный Debian ABI run.

## IA-010 — Freshness preflight допускает пустую compile database без build tool

- Серьёзность: **P2**. Доказательства: **REPRODUCED**.
- Места: `tests/gate_artifacts.py:139–169,184–186,252–262`.
- Контракт: «невозможность связать артефакты с текущими sources останавливает проверку», :12–16 и :243–244.
- Механизм: [] проходит без единой пары source/object; отсутствующие source/object и непарсируемые записи пропускаются; недоступный build tool только NOTE. `PREFLIGHT_OK` возможен без выполненной проверки свежести.
- Доказательство: isolated CMakeCache с правильным source root, [] compile_commands и несуществующим ninja: problems=[], rc=0, PREFLIGHT_OK (`main-object-controls.json`). Это не утверждение, что свежая собственная audit build stale: она действительно собрана с нуля.
- Влияние: standalone object gates могут принять неполные/stale деревья за допустимые; matrix fresh configure/build снижает риск, но не исправляет обещанную независимую проверку.
- Исправление: непустая валидная database, обязательные objects/sources, checked counters, unknown build plan — отдельный inconclusive/fail при требовании freshness. Нужны контроли каждого пропуска и удаления одного object.
- Регрессия: synthetic individual-object режим можно сохранить с явно иной семантикой. Повторный криптоаудит не требуется.

## IA-011 — Однострочные команды Debian-плана скрывают код завершения матрицы

- Серьёзность: **P2**. Доказательства: **PROVEN** по POSIX pipeline semantics.
- Места: `audits/DEBIAN-VALIDATION-PLAN-2026-12-06.md:128,139,145`; основной скрипт корректно возвращает overall в `scripts/verify_matrix.sh:588`.
- Механизм: `sh scripts/verify_matrix.sh 2>&1 | tee ...` без pipefail возвращает статус tee, а не матрицы. В dash POSIX pipefail не предполагается. Вызов может выглядеть успешным для automation при MATRIX_FAIL. Человек, читающий весь лог, увидит FAIL.
- Дополнительно: §3 не содержит SSH-detach механизма; foreground pipe не гарантирует завершение после разрыва соединения. Минимальный CMake в плане 3.20 (:37), а проект требует 3.24 (CMakeLists.txt:1); direct check_exports получает directory (:163), хотя script принимает shared-library-file.
- Исправление: писать вывод напрямую в log и отдельно сохранять rc; просмотр лога отделить от процесса. Для SSH — отдельная однострочная nohup-команда с уникальными BUILD_ROOT/RESULTS_DIR и итоговым exit-code файлом. Уточнить 3.24 и путь к shared artifact.
- Регрессия: не потерять stderr, не запускать два прогона в одном build tree. Повторный криптоаудит не нужен; shell-контроль ненулевого exit и interrupted run обязателен.

## IA-012 — Standalone portability gate принимает нулевую выборку

- Серьёзность: **P2**. Доказательства: **REPRODUCED**.
- Места: `tests/check_portability.py:612–739,1463–1482`; отличие selftest: :1063–1069 явно отклоняет нулевые objects/reached imports.
- Механизм: корректный JSON [] даёт stats, а не None; отсутствующие translation units и objects не добавляют problems. Main возвращает 0. Недостающие импортированные исходники объявлены «not part of this configuration» даже при полном отсутствии конфигурации.
- Доказательство: `main-object-controls.json:114–120`: exit=0, checked 0 translation units, 0 reached sources, 0 objects. Fixture содержит CMakeCache с текущим source root и отсутствующим build tool (связь с IA-010); реальные исходники не изменены.
- Контракт/влияние: необследованная конфигурация не должна получать положительный вердикт. Текущая полная CTest-матрица дополнительно вызывает selftest и имеет защиту от именно этого вакуума; standalone main её лишён. Это не доказательство аппаратного backend в актуальной библиотеке.
- Исправление: в основной процедуре требовать непустое ожидаемое покрытие и валидную атрибуцию, одинаково для CLI/selftest; различать Foundation OFF и полное отсутствие library units. Регрессия: минимальная PQ-only сборка должна оставаться допустимой.
- Повторный криптоаудит не нужен; обязательны empty/partial database controls и проверки обеих конфигураций Foundation.

### Дополнение к IA-012: вспомогательный ASM generator

`tests/gen_kernel_allowance.py:63–64,145–183` также не обеспечивает fail-closed машинный статус проверки покрытия. В `reproductions/main-allowance-empty-result.json` сохранён штатный dry-run: 0 units, 0 files, DERIVED_DIFFERS_FROM_PIN, **rc=0**. Доказательства этого поведения: **REPRODUCED**. Отдельный номер не добавляется: это дополнительное ограничение автоматизации evidence, не новая криптографическая уязвимость.

Статически PROVEN: header :13–17 обещает отказ при изменённом kernel, однако collect :96–99 хэширует текущие bytes, а --write :179–181 записывает их без baseline verification. Preprocessing failures пропускаются. **--write не запускался**, реальный pin не изменён. Генератор не заменяет `check_kernel_integrity.py`; обход всей совокупности gates этим опытом не доказан. Направление: различать mismatch/incomplete/match по exit status, требовать полное успешное replay и отдельно проверенную baseline до owner-approved regeneration. Риск регрессии: не спутать разрешённое scalar ASM и законные отличия активных конфигураций с запрещённым widening. Полный crypto re-audit не требуется для исправления статуса генератора; integrity/negative controls обязательны.

## IA-013 — Stack analysis печатает TOTAL/OK при отсутствующем внутреннем frame

- Серьёзность: **P2**. Доказательства: **REPRODUCED** для missing-frame, qualifier и cycle handling; полный upper-bound security claim не доказан.
- Места: `tests/stack_analysis.py:28–36,60–72,85–90,126–147,181–198`.
- Контракт: :5–15 обещает total/upper bound; Debian-план :410–413 описывает контроль лимита стека. Однако порога размера в скрипте нет, Foundation roots отсутствуют, missing internal frame добавляет 0 и даже исключается из печатного списка пропусков.
- Доказательство: `main_stack_controls.py`, `main-stack-controls.json`. Собственный GCC -O0 object содержит crypto_audit_leaf со стеком 8208 байт (реальная .su запись сохранена вне обследуемого дерева). Все 12 synthetic adapter roots вызывают этот leaf, root frame=48. Его object присутствует, .su отсутствует. CLI печатает TOTAL=48 для всех roots и STACK_ANALYSIS_OK, rc=0; отсутствующий internal frame скрыт, виден только внешний ___chkstk_ms.
- Дополнительно: синтаксически корректная запись `dynamic,bounded` не парсится из-за `\w+`; self-cycle с frame=64 даёт конечное 64 без uncertainty. Objdump failure может лишь WARN/continue; indirect edges не разрешаются. Не утверждается, что текущие ядра реально рекурсивны или что их измеренный стек равен синтетическому.
- Влияние: числа не являются гарантированными верхними пределами и не подтверждают соблюдение эксплуатационного stack budget; omission Foundation особенно существенен для HKDF VLA и криптографических stack temporaries.
- Исправление: явный статус incomplete/unbounded, internal coverage, корректные qualifiers, обработка indirect/recursive paths, roots всех заявленных операций и отдельно согласованный лимит; не выдавать сумму известной части за total.
- Регрессия: libc uncertainty нужно сохранить как ограничение, tail-call semantics не должны искусственно завышать/занижать анализ. Криптоядра менять не требуется; memory/stack assurance требуется пересчитать.

## IA-014 — Публичный SLH-DSA подписывает internal, а не pure FIPS 205

- Серьёзность: **P1**, нарушение идентичности публичного режима подписи/interop, не доказанное извлечение ключа. Доказательства: **REPRODUCED**.
- Места: `src/adapters/slhdsa256f.c:6–9,76,91–92`; `src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_dsa.c:604–645,648–694,735–777`; `slh_sha2.c:244–250`; `tests/gen_slh_kat.py:45–69,142–147`.
- Контракт: registry ID `slh-dsa-sha2-256f`, комментарий адаптера обещает «pure form of FIPS 205». Отсутствие параметра контекста не тождественно отсутствию FIPS domain separation: pure с пустым контекстом подписывает `00 00 || M`, internal — непосредственно `M`.
- Механизм: adapter вызывает slh_sign_internal/slh_verify_internal, передающие sentinel ctx_sz=0x100. Это отключает добавление двухбайтового префикса, тогда как pure ctx_sz=0 добавляет два нуля. Это выбор адаптера, не изменение или ошибка импортированного ядра.
- Доказательство: `reproductions/main_slh_mode_probe.c`, `main-slh-mode-results.txt`. Одинаковые seeded keys и сообщение abc: public==internal, public!=pure(empty context); обе собственные roundtrip проходят; pure verify(public sig)=0, public verify(pure sig)=-3. Public verify(pure sig, 00 00||abc)=0 подтверждает конкретную причину, а не случайную ошибку key/signature. Компилирование связано со свежей собственной production static library.
- Условия/влияние: обычные disjoint буферы, штатный вызов sign/verify. Несовместимость со стандартным pure SLH-DSA, риск ошибочного выбора домена протоколом. Возможность криптографической подделки не установлена.
- Почему KAT не ловит: generator намеренно выбирает только signatureInterface=internal; test_kat_slhdsa вызывает ядро напрямую. Исторический integration report прямо описывает internal; это противоречие с pure-комментарием и неотмеченным публичным ID, а не скрываемая замена доказательств.
- Направление: владелец должен выбрать стандартный pure(empty context) для текущего ID либо явно именованный низкоуровневый internal API/ID с ограничением использования. Нельзя молча поменять signed-message domain: уже выданные подписи перестанут проходить. Ядро не менять.
- Регрессия/повторный криптоаудит: official external-interface deterministic/randomized vectors, cross-implementation verify, domain separation, empty message, malformed signatures; обновление threat-model binding и аудит изменённого wrapper path. Исправление не выполнялось.

## IA-015 — CMake install не комплектует библиотеки обязательными лицензиями и уведомлениями

- Серьёзность: **P2**, готовность дистрибутива. Доказательства: **REPRODUCED**.
- Место: `CMakeLists.txt:716–724`; обязательства: `src/foundation/upstream/bearssl/LICENSE.txt:11–12`, `aegis/LICENSE:14–15`, `libsodium/LICENSE:7–9`, `xxhash/LICENSE:13–15`; пути последних трёх относительно `src/foundation/upstream/`.
- Контракт: MIT/ISC требуют сохранения copyright и permission notice в копиях; BSD-2-Clause требует notices/disclaimer в материалах binary distribution. Apache-2.0 также требует копию лицензии. Исходное дерево содержит эти тексты, но install rule переносит только targets и header.
- Воспроизведение: `main_current_gates.py`, установка свежей Foundation ON GCC сборки в **изолированный audit prefix**, не в систему. rc=0; полный набор из четырёх файлов: bin/cryptolab.dll, include/crypto.h, lib/libcryptolab.a, lib/libcryptolab.dll.a. Ни LICENSE, ни THIRD_PARTY_NOTICES, ни upstream licenses не установлены (`main-current-gates-results.json:106–111`).
- Условия/влияние: распространение результата cmake install как самостоятельного binary SDK без дополнительного packaging шага. Не утверждается, что владелец уже незаконно что-либо распространил: внешний distributor может вручную приложить notices, но проектный install этого не обеспечивает.
- Направление: после решения владельца комплектовать install tree применимыми лицензиями и notices, сохраняя component attribution и правила выбранных dual-license grants; добавить проверку состава isolated installation.
- Регрессия: не включить test-only код в production ради его notices; не выдать одни лишь URLs за требуемые полные тексты. Криптографический переаудит не требуется, проверка packaging обязательна. Исходный CMake не изменён.

## IA-016 — TurboSHAKE принимает домен вне диапазона RFC 9861

- Серьёзность: **P2**, несоответствие границы API стандарту. Доказательства: **REPRODUCED**.
- Алгоритмы: turboshake128, turboshake256; публичный ctx_init_params с suffix_len=1.
- Места: `src/foundation/wrappers/xkcp/cf_xkcp.c:427–433,538–539`; RFC 9861 §2.1 и §2.2, локальный `reproductions/main-rfc9861.txt:241–259,334–342`.
- Контракт: RFC разрешает D только от 01 до 7F. Старший бит должен оставаться свободным для последнего бита pad10*1; отсутствие параметра означает D=1F.
- Механизм: собственная обёртка отвергает только 00, остальные 255 значений передаёт в более общий sponge delimiter API upstream. Значения 80 и FF получают CRYPTO_OK при init, absorb и squeeze, хотя стандарт TurboSHAKE их не определяет. Внутренние one-shot `_d` имеют ту же неполную проверку; публичная one-shot использует корректный default 1F.
- Воспроизведение: `main_turbo_domain_probe.c`, `main-turbo-domain-results.txt:1–12`, свежая production static library. На обоих алгоритмах D=00 отвергнут, D=01/1F/7F принят, D=80/FF ошибочно принят. Для трёх допустимых доменов выводы совпали с установленным Crypto.Hash.TurboSHAKE; reference отвергает 00/80/FF (`main-turbo-domain-reference.json`). При D=1F streaming равен default one-shot.
- Влияние: caller получает успешный нестандартный режим и теряет интероперабельность; не доказаны коллизия, раскрытие секрета или неправильность допустимых доменов. Требуется явно передать недопустимый параметр.
- Источник стандарта: публичный RFC скачан по URL из существующего KAT header; SHA-256 `ce6d2bc42c4f69e435fec1c3f237e100181c35c188fc672736c92d764e65899d`. Это отдельная сверка спецификации, не доверие комментарию wrapper.
- Направление: после решения владельца ограничить D диапазоном 1..127 в общей валидации wrapper, согласовать внутренний header; upstream не менять. Добавить границы 00/01/7F/80/FF, длины сообщений rate−1/rate/rate+1 и reset с допустимым пользовательским D.
- Риск регрессии: нестандартные ранее принятые значения начнут отклоняться; стандартные D и default не должны менять digest. Повторный криптоаудит — локальный review domain/padding и KAT, не переписывание Keccak. Исправлений нет.

## IA-017 — Test RNG можно включить в собираемую библиотеку при отключённых тестах

- Серьёзность: **P3**, защитная конфигурационная проверка отсутствует; не дефект default production RNG. Доказательства: **REPRODUCED**.
- Места: `CMakeLists.txt:22–23,649–651,716–724,729`; `src/random.c:26–41,64–85,108–141,162–167`; предупреждение `README.md:580–582`.
- Контракт/оговорка: опция названа test-only; README прямо требует OFF для production. Default действительно OFF. Пользователь, явно включивший её, нарушает документированное условие production. Однако CMake не связывает её с CRYPTO_BUILD_TESTS и не отделяет полученный архив от обычного install target.
- Механизм: CRYPTO_TEST_RNG добавляет mutable global state и callable test hooks в crypto_core независимо от сборки тестов. Новая отдельная Release-конфигурация Foundation ON, tests OFF, test RNG ON успешно настроена и собрала static library без предупреждения о сочетании опций.
- Воспроизведение: `main_rng_shipping.py`, `main_rng_shipping_probe.c`, `main-rng-tests-off-results.json` и четыре лога. Static consumer вызывает существующий internal hook set_seed(123) и затем публичный registry system-rng; две переинициализации дают одинаковые 32 байта, оба rc=0. До вызова hook режим остаётся системным. Это не утверждение о предсказуемом output default OFF сборки.
- Условия/влияние: ошибочное включение build option и вызов hook из локально связанного кода; возможна поставка test-enabled архива с тем же именем, несоответствие production no-state/thread-safety contract. Не показан удалённый способ включить test mode и не заявляется экспорт hook через production DLL.
- Направление: явный configure guard для tests OFF + test RNG ON и/или отдельные неустанавливаемые test-only targets; проверка отсутствия hook symbols и compile define в release packaging. Не заменять такой guard одной договорённостью о имени каталога.
- Риск регрессии: сохранить санкционированные RNG fault/differential tests и правильные production OFF артефакты. Повторный криптоаудит не нужен для guard; повтор проверки RNG build isolation обязателен. Ничего не исправлено.

## IA-018 — Лицензионная атрибуция HACL не соответствует импортированным файлам

- Серьёзность: **P2** (supply-chain metadata/compliance), доказательства: **PROVEN**.
- Места: `THIRD_PARTY_NOTICES.md:119`; `src/foundation/upstream/hacl/FOUNDATION_MANIFEST.json:9`; `src/foundation/upstream/hacl/Hacl_Hash_SHA2.c:1–23`, аналогичные заголовки остальных Hacl_*.c/h; `krml/internal/types.h:1–2`; `hacl/LICENSE:1–201`.
- Контракт: описание лицензии должно соответствовать точным импортированным bytes и не обещать исключений, которых в представленном grant нет.
- Механизм: manifest прямо утверждает, что импортированный KaRaMeL C output содержит Apache-2.0 WITH LLVM-exception header, и ссылается на LICENSE. В действительности Hacl_*.c/h несут полный MIT grant, runtime krml — Apache 2.0 and MIT; LICENSE содержит стандартный Apache 2.0 без LLVM exception. Notices повторяет неверную единую классификацию.
- Затронуто: HACL component, его HACL hash/XOF/MAC/KDF/cipher/AEAD entries и документация поставки; не арифметическая корректность этих алгоритмов.
- Условия/влияние: downstream составляет SBOM/уведомления или выбирает условия распространения по metadata; возможно пропустить MIT notices либо полагаться на отсутствующее LLVM exception. Это не заключение о незаконности уже состоявшейся поставки и не утверждение об отсутствии любых дополнительных upstream grants вне исследованных артефактов.
- Доказательство: непосредственная сверка заголовков и license text; независимый byte replay связывает именно эти файлы с pinned archive (04). Простое наличие Apache LICENSE не изменяет фактический MIT header; checksum gate семантику license string не проверяет.
- Направление: после согласования восстановить точную per-file/component лицензионную атрибуцию, сверить выбор grant с upstream и подготовить notice bundle. Не редактировать upstream headers для подгонки под ошибочный manifest. При правовой неопределённости требуется профильная проверка.
- Риск регрессии: изменение hashes metadata требует согласованного provenance обновления, но не модификации криптографического кода. Криптоаудит повторно не требуется; packaging/license review требуется. Отлично от IA-015: там файлы не устанавливаются вообще, здесь неверно описан grant даже в полном source tree.

