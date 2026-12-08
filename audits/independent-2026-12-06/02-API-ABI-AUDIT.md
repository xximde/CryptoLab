# Публичный API и ABI — независимый аудит

2026-12-06. HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Итог доступного локального исследования, не сертификат переносимости.

## Область и доказательства

Полностью прочитаны include/crypto.h и src/crypto.c; все 62 дескриптора независимо извлечены из свежей GCC production static/shared библиотеки четырьмя потребителями: GCC/Clang × static/shared. Основание: reproductions/main_registry_probe.c, main-registry-*.tsv, main-source-registry.json. Транскрипты совпали, SHA-256 `5dd8678361f5eb788b08caf998e1a35f2269df292b95bc9003be7653a77c1795`.

На Windows x86-64 LLP64 sizeof descriptor=184, alignment=8, offset ops=32. Это измерение дата-специфично: на 2026-12-08 дескриптор — 208 байт (вариант ABI, утверждённый владельцем; см. [15](15-CONSOLIDATION-2026-12-08.md)). PE shared exports ровно crypto_get_alg и crypto_get_algorithms. Это проверка потребителей двух компиляторов с одной GCC-библиотекой, не четыре независимые реализации. Clang sanitizer static library — отдельный инструментированный артефакт, не подтверждение release ABI Linux.

## Архитектура контракта

| Поверхность | Установлено | Обязательство caller / ограничение |
|---|---|---|
| Lookup и перечисление | Неизменяемый registry; неизвестный/NULL ID возвращает NULL; count при перечислении optional (header:574–589) | Проверять результат и type перед чтением tagged union; список зависит от Foundation option |
| Состав | Foundation ON: 62; default OFF по исходнику: 4 PQ | Нельзя полагаться на число 62 в любой сборке; полная таблица в 01 |
| Управление памятью | Caller предоставляет output/context; нет возвращаемого owned allocation | Проверка размера не доказывает доступность произвольного указателя; lifetime и фактический размер остаются ответственностью caller |
| Context | Размер/выравнивание в descriptor; init/update/final/clear, optional reset/clone различаются по типу | XXH3 требует alignment 64, обычный byte array не гарантирует его; очищать секретные контексты после использования |
| Ошибки | Статусы различают INVALID, VERIFY, TOO_SMALL, MEMORY и RNG | Atomicity promises противоречат части scrub paths: IA-003 |
| KEM | Фиксированные pk/sk/ct/ss; implicit rejection не обязан сообщать malformed ciphertext как VERIFY | Предоставить реальные буферы фиксированной длины; не превращать implicit rejection в oracle |
| Подписи | Фиксированные signature_size; verify не принимает отдельную длину подписи | Отсечь короткий сетевой пакет до вызова; публичный SLH domain не соответствует pure заявлению: IA-014 |
| Hash/XOF/MAC | Hash и XOF разделены; MAC verify должен сравнивать полный заданный tag | BLAKE capabilities/короткий streaming выход расходятся: IA-002; Poly1305 key одноразовый |
| KDF/PBKDF | HKDF и BLAKE3 derive не заменяют password hashing; Argon2id имеет пределы затрат | Нельзя принимать произвольный PHC из сети без ограничений policy; BLAKE3 printable/nonempty info — локальное ограничение API |
| CIPHER/AEAD | AES block не режим шифрования; AEAD имеет tag и AD; точный in-place отличается от partial overlap | Уникальность nonce обеспечивает caller, не registry; IA-001/004 показывают неполную alias validation |
| RNG | Системный источник, нет публичного seed API | Test-enabled build не production: IA-017 |
| Fast hash/checksum | Отдельные категории | Не использовать как MAC или криптографический digest |

## Подтверждённые несоответствия

- IA-002: BLAKE2 short one-shot существует, public streaming init длину не выбирает; VARIABLE отсутствует вопреки описанию. Keyed BLAKE выставляет RESET, но MAC ops не имеет reset member.
- IA-003: TOO_SMALL/MEMORY обещают отсутствие записи, а некоторые пути очищают output. Нельзя считать scrub универсальным исправлением любой ошибки.
- IA-014: публичный slh-dsa-sha2-256f работает в internal domain, а не pure(empty context). Это штатная interop ошибка, не только misuse input.
- IA-016: TurboSHAKE streaming принимает D=80/FF вне RFC 9861; default D=1F не затронут.
- IA-001/004: валидация пересечений не согласована между AEAD wrappers; точные условия и квалификация контракта в 12.

## ABI и изменение версии

В descriptor нет version/struct-size negotiation (header:550–571). Это не самостоятельная доказанная ошибка: при фиксированном header/library ABI работоспособен. Но добавление MAC reset, параметризованного hash init или нового union member нельзя объявлять совместимым без анализа layout и потребителей. Exactly-two shared exports не ограничивает namespace static archive; oracle symbol absence проверена отдельно в 04/10.

Не выполнены C++ consumer runtime, MSVC, Linux LP64 ABI, 32-bit, big-endian runtime, межверсионная совместимость и dynamic loader deployment. ELF parser control в 07 не является Linux runtime.

## Открытые квалифицированные вопросы

AES out/key alias не имеет явного публичного разрешения, поэтому воспроизведённое различие не повышено до новой уязвимости. BLAKE3 XOF предел 0xFFFFFFFF против «arbitrarily long» остаётся статическим вопросом контракта: опыт меньшего размера не проверяет предел. Combined arithmetic при narrowing в size_t требует отдельного 32-bit исследования. Выбор совместимой semantics принадлежит владельцу; upstream и заголовок не изменены.

**Вердикт: PARTIAL.** Реестр и локальный ABI VERIFIED в обозначенной конфигурации; универсальная корректность публичного контракта опровергнута перечисленными находками, переносимость ABI остаётся UNEXAMINED вне Windows x86-64.
