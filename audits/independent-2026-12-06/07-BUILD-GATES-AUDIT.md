# Сборка, объектные ограничения и надёжность gates

2026-12-06; HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. CMakeLists.txt, scripts/verify_matrix.sh и основные gate scripts прочитаны лично. Полная существующая матрица не повторялась.

## Собственные исполненные сборки

| Артефакт | Конфигурация | Наблюдение |
|---|---|---|
| main-build-gcc | GCC 16.2, Release, Foundation ON, tests OFF, test RNG OFF, static/shared | Fresh configure/build успешны; четыре ABI consumers; ровно два PE exports |
| main-build-clang-sanitize | Clang 23.1.5, Windows GNU target, Debug/O1, ASan + trap UBSan, static | Три bounded consumers rc=0; 5 883+202 assertions без ошибок; контрактные failures не исчезли |
| main-build-rng-tests-off | GCC, tests OFF, test RNG ON | Успешно, internal hooks доступны static consumer; IA-017, не default RNG defect |
| main-install | Изолированный prefix первой build | Четыре SDK-файла, без notices/licenses: IA-015 |
| Synthetic COFF/ELF fixtures | Реальная cross-compilation/link, без Linux execution | Контроли парсеров IA-007/008/009, не Linux ABI validation |

C17 с C extensions OFF относится к собственному коду; импорт регулируется актуальным D-8. Hardware-dependent computational backends/runtime dispatch запрещены, baseline compiler autovectorization разрешена. SSE2 в x86-64 objects не нарушение. Pinned scalar sntrup ASM остаётся разрешённым. Если в command присутствуют -O3 и последующий -O2, effective optimization — O2.

## Gates: положительная проверка и способность обнаруживать нарушения

Все восемь текущих gates на свежем непустом production дереве rc=0 (main-current-gates-results.json). Это проверка конкретного дерева, а не доказательство корректности самих scanners.

| Gate | Реальная проверка | Независимый negative/control результат |
|---|---|---|
| check_noalloc | 114 COFF, 28 own / 86 upstream; upstream allocator NOTE допустим | IA-008 BE ELF symbol decoding; D-0 не распространять на весь dependency graph |
| check_globals | Current Windows objects приняты | IA-007 long-name COFF writable section пропущена; IA-008 BE ELF |
| check_exports | Production DLL ровно два symbols; synthetic ELF тоже правильно | Dedicated gate не равен faulty matrix readelf predicate IA-009 |
| check_static_link | Fresh archive accepted | Проверка link surface не полный анализ динамической достижимости всех путей |
| check_portability | 114 TUs, 382 reached sources, 114 objects, 32 optimizer barriers, 200 kernel ASM sites | IA-012 standalone empty set PASS; selftest защищает от данного вакуума |
| verify_sha256 | Local pinned bytes проходят | IA-006 explicit empty P1 evidence directory даёт cross=0 и rc=0 |
| verify_foundation | Manifest/patch consistency текущего tree проходит | IA-006 explicit empty bundle set: 13 SKIP, rc=0; local integrity не внешняя provenance |
| check_kernel_integrity | Все 188 baseline files совпадают | IA-005 ancestor exclusion может оставить 175 без проверки; текущие kernels не объявлены изменёнными |
| gate_artifacts preflight | Fresh build действительно создана заново | IA-010 [] database + missing build tool даёт PREFLIGHT_OK |
| stack_analysis | Новый полный library stack upper bound не установлен | IA-013 missing 8208-byte frame → TOTAL48; qualifier/cycle/indirect limitations |
| gen_kernel_allowance | Production pin не перегенерировался | IA-012 supplement: dry-run 0 units, differs, rc=0; --write не проверяет обещанную baseline, не запускался |

## Платформы и упаковка

Минимум CMake 3.24, а не 3.20 из старого Debian-плана. Windows LSan недоступен: detect_leaks=0, поэтому leak assurance не получена. BearSSL имеет существующее function-sanitizer исключение. Минорные отличия ABI/санитайзеров не дают права убрать проверки или нейтрализовать runtime failure.

Production shared export surface и static symbol surface различаются. Все 67 записанных oracle-defined symbols отсутствуют в свежем production archive. Test oracle sources не следует включать в production ради лицензий; нужен отдельный packaging notice bundle. Default Foundation OFF не испытан заново полной сборкой: состав установлен исходником, не выдаётся за новый runtime result.

IA-009 блокирует доверие текущей Debian ABI matrix; IA-011 — статус команд обёртки над матрицей. Исправленный однострочный способ сохранения статуса в 11 не исправляет сам parser. Внешний HEAD после будущих исправлений должен быть заново закреплён в evidence, а не оставлен равным аудированному.

## Вердикт

**PARTIAL.** Локальная сборка и конкретные непустые gates VERIFIED в заданном scope. Fail-closed надёжность инфраструктуры нарушена подтверждёнными controls; Debian/LP64 runtime UNEXAMINED, полная аттестационная готовность BLOCKED. Никакие CMake, scanners, manifests, compiler settings или kernels в ходе аудита не исправлялись.
