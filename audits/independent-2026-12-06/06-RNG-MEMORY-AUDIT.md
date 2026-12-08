# Независимый аудит RNG и памяти

Дата: 2026-12-06. HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. **Итог локального ограниченного review; полная memory safety НЕ УСТАНОВЛЕНА.** Ниже отделены исполненные проверки от source evidence и будущих требований.

## 1. Граница запрета аллокаций

Решение D-0 запрещает динамическую аллокацию собственному коду: registry/core, adapters, RNG bridge, Foundation common/wrappers и harness. Оно не запрещает внутреннюю аллокацию импортированным kernels/Foundation upstream. Caller сам предоставляет output/context, библиотека не возвращает ему новый heap buffer и не требует free.

Свежая GCC production build обследована текущим noalloc gate: 114 COFF objects, из них 28 own и 86 upstream. Разрешённые malloc/free у Argon2 и allocator symbols у HACL* отмечены как NOTE; это не нарушение D-0. Наличие символа allocator в object не доказывает достижимость каждой аллокации через каждую публичную функцию. Обратное тоже неверно: отсутствие аллокации в wrapper не доказывает allocation-free транзитивное замыкание.

Gate имеет воспроизведённые ограничения (IA-008 big-endian symbol decoding, IA-010 freshness); результат именно этой свежей непустой Windows build не переносится на непроверенные форматы.

## 2. Системный RNG

`src/random.c` прочитан полностью. Windows :150–179 использует BCryptGenRandom с BCRYPT_USE_SYSTEM_PREFERRED_RNG, проверяет NULL/размер до ULONG conversion, при неуспехе volatile scrub всего output. Linux :192–242 использует SYS_getrandom с flags=0, дробит запрос на максимум 16 MiB, повторяет EINTR, на partial read продвигает filled и повторяет остаток, на нулевом чтении либо иной ошибке очищает весь исходный буфер. При отсутствии SYS_getrandom — compile error, слабого fallback нет. Другие ОС явно не поддерживаются.

Нулевой запрос возвращает успех без обращения к указателю. Foundation `system-rng` задаёт общую границу 0xFFFFFFFF. Entropy, качество реализации BCrypt/getrandom и поведение реального Debian kernel этим аудитом не доказаны. Два разных случайных буфера в тесте — smoke check, не статистическая аттестация CSPRNG. Linux partial/EINTR/error paths рассмотрены статически, не исполнены на Linux.

Системного обязательного init/deinit, скрытого DRBG state или user callback RNG в production OFF коде не обнаружено. PQ adapter error propagation исследована вместе с соответствующими kernel bridges; для sntrup переход return-void к return-int объяснён approved patch chain, а не самовольной правкой.

## 3. Test RNG и риск конфигурации

Default CRYPTO_TEST_RNG=OFF; production DLL имеет ровно два API exports. Не следует трактовать fault-injection сборку как production. В новой изолированной конфигурации tests OFF + test RNG ON CMake не возразил: static library содержит hooks, и потребитель после set_seed(123) получает одинаковые 32-byte outputs через публичный registry RNG. IA-017 — P3 hardening, поскольку README прямо запрещает production с этой опцией, а по умолчанию deterministic mode даже в test-enabled библиотеке не активирован.

Свидетельства: `reproductions/main_rng_shipping.py`, `main_rng_shipping_probe.c`, `main-rng-tests-off-results.json`, `main-rng-tests-off-run.log`. Четыре этапа configure/build/compile/run rc=0. Не показано дистанционное включение hook, и не утверждается наличие hook exports в default DLL.

## 4. Caller-visible failures и aliasing

| Свойство | Результат |
|---|---|
| AEAD authentication failure | Собственные bounded tamper checks наблюдают error и zeroized plaintext; это не доказательство отсутствия промежуточной записи до возврата |
| AEGIS encrypt detached | tag/ct overlap не отвергнут, tag разрушает ciphertext при success: IA-001 |
| HACL ChaCha20-Poly1305 | ct alias с AD/key/nonce приводит к tag для уже изменённых входов: IA-004 |
| OUTPUT_TOO_SMALL | SHA-256 streaming, ChaCha20-Poly1305 combined, Argon2 encode меняют offered output вопреки «Nothing is written»: IA-003 |
| Argon2 OOM | Контролируемый единственный malloc failure возвращает MEMORY, но очищает 32 output bytes вопреки «No output is written»: тот же IA-003 |
| AES out/key alias | Воспроизведено изменение результата из-за копирования input до key schedule; контракт разрешения этого alias не установлен, отдельная уязвимость пока не заявлена |
| 32-bit combined lengths | uint64_t arithmetic с дальнейшим size_t narrowing требует отдельной проверки; 32-bit runtime не выполнялся |

OOM воспроизводился linker `--wrap=malloc` только в собственной probe, без реального исчерпания RAM: один отказ, rc=-7, 32/32 bytes zero, tail unchanged, следующий вызов без injection успешен. Изменение data-before-return без выхода за buffer bounds — контрактный дефект, а не автоматически heap corruption.

`cf_spans_overlap` использует разность uintptr_t вместо потенциально переполняющегося end address; NULL/zero-length spans считаются пустыми. Это логика для валидных caller-provided spans, не способ проверить, что произвольный адрес действительно доступен. Ошибочные указатели и поддельные размеры не превращаются C API в memory-safe sandbox.

## 5. Zeroization: три разных объекта доказательства

1. **Буфер caller.** Проверяемые failure paths и ctx_clear очищают указанные области; собственные reproductions используют sentinel и проверяют хвост. На ошибках TOO_SMALL/MEMORY очистка, наоборот, нарушает обещанную атомарность — нельзя бездумно добавлять scrub ко всем return.
2. **Явные временные массивы wrapper.** `cf_scrub` (`src/foundation/common/cf_util.c:9–14`) использует volatile stores. Это запрещает удаление этих stores как dead writes в обычной C abstract machine; не обещает очистку всех регистров, compiler spills и копий в callees.
3. **Stack/heap upstream.** Требуется отдельный inventory каждой реально достижимой операции. Argon2 clearing allocation before free не равно clearing локальных blockR/tmp; HChaCha stack spills в двух рассмотренных listings не имеют явной очистки. Допустимость зависит от модели memory disclosure и утверждённого zeroization contract.

Конкретный source-level разрыв: `cf_xkcp.c:529,543–546` очищает локальную `c`, но не передаёт её `TurboSHAKE`. Реальная sponge instance находится в `src/foundation/upstream/xkcp/TurboSHAKE.c:45–51` и перед возвратом не очищается. Поэтому эти два wrapper scrub не доказывают стирание sponge state. Это фиксируется как ограничение assurance, а не объявляется удалённой утечкой или нарушением несуществующего универсального promise стирать любой hash input. Возможное исправление должно использовать реально очищаемый контекст через существующий streaming путь; импортированное ядро без утверждённого patch manifest менять нельзя.

AEGIS/Ascon при decrypt вычисляют plaintext до окончательной проверки и очищают при failure; libsodium XChaCha AEAD проверяет tag до decrypt. Во всех случаях требование «ничего не доступно caller после error» слабее защиты от concurrent observer/debugger/crash dump до возврата. Shared output между одновременно работающими потоками не разрешён публичным contract.

## 6. Исполненные bounded проверки

- `main_boundary_probe.c`: 37 длин, 5 883 assertions, 0 failures; streaming, split, lifecycle, in-place, tamper/zeroization. Основная часть — consistency, не независимый mathematical oracle.
- `main_kdf_block_probe.c`: 202 assertions, 0 failures, AES/HKDF/Argon2; memory costs специально ограничены.
- Fresh Clang x86_64-w64-mingw32 O1/debug static build, ASan + trap-mode UBSan, frame pointers. Boundary, KDF/block и failure-alias consumers собраны и исполнены; все rc=0, diagnostics не наблюдались. Контрактные дефекты IA-003/004 остаются воспроизводимы под instrumentation.
- ASAN_OPTIONS: detect_leaks=0:allocator_may_return_null=1:halt_on_error=1. Windows LSan недоступен, поэтому это **не** отрицательный результат leak test. У BearSSL есть уже существующее исключение function sanitizer; оно не скрывается общим словом UBSan.
- Не выполнены exhaustive fuzzing, memory-pressure campaign, exact-boundary guard-page corpus на всех 62 ID, race detector, Debian sanitizer run, exhaustive error injection внутренних allocator/callee paths.

## 7. Стек

IA-013 показывает, что текущий stack_analysis не даёт гарантированного upper bound: missing internal frame засчитывается как ноль, qualifier dynamic,bounded пропускается, self-cycle становится конечным числом; Foundation roots отсутствуют. Собственный объект с leaf frame 8208 bytes и root 48 bytes дал напечатанный TOTAL=48/OK при удалённом из проверяемой выборки leaf .su. Оригинальные objects не удалялись: контроль изолирован.

Это не измерение стека CryptoLab и не доказательство реального overflow. Но ссылаться на этот gate как на доказанный stack budget нельзя. Особого review требуют large PQ stack frames, HKDF variable-length temporaries и комбинация client thread stack + sanitizer overhead. `tests/test_threads.c` создаёт четыре PQ workers с примерно сотней KiB только под две SLH signatures; Foundation concurrency в нём не проверяется.

## 8. Финальное уточнение cleanup evidence

Адресный codegen review добавил AEGIS detached decrypt целиком на GCC/Clang: plaintext появляется до verify, при failure вызывается memset output, а epilogue освобождает stack без очистки всего state. Ascon final tag reduction не очищает plaintext: собственный cf_ascon.c:173–177 выполняет volatile cf_scrub после error. AES ct64 key-schedule temporaries и HChaCha spills также не получили общего wipe в рассмотренных listings. Это доказательство границы очистки, не воспроизведение извлечения секрета через чужой процесс.

Argon2 core.c:115–123 вызывает clear_internal_memory до allocator free; :161–164 делает wipe без прежнего mutable flag. На Windows :149–150 используется const volatile function pointer на memset, на поддержанном glibc исходник выбирает explicit_bzero. Последний путь не исполнялся в этом аудите. Это положительное source evidence очистки основной heap allocation, не доказательство очистки каждого локального blockR/tmp, compiler spill или всех путей allocation failure.

Сводный memory verdict остаётся **PARTIAL**: конкретные bounded sanitizer и output-canary проверки выполнены; полная zeroization policy для upstream stack/registers не определена/не доказана. Владелец должен определить модель memory disclosure прежде, чем требовать новые upstream patches. Новых находок только из наличия живых stack temporaries не добавлено.

## 9. Требуемое продолжение

Нужны контрактное решение по failure writes/alias, packaging guard test RNG, адресный stack inventory с явным incomplete status, целевые exact-boundary и allocation-failure тесты, а затем санкционированный Linux/LP64 runtime. Ни исправления, ни серверные кампании настоящим аудитом не выполняются. Полный PASS по памяти на этой стадии не выдан.
