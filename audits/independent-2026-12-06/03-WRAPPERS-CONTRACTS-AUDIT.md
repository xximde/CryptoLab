# Обёртки, композиция и функциональность

2026-12-06; HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Все собственные Foundation wrapper .c, четыре PQ adapters и common utility прочитаны лично. Это не утверждение о полном построчном аудите всех upstream реализаций.

## Метод и уровни независимости

Свежая production библиотека проверена собственными consumers. main_reference_check + main_extended_reference: 1 483 сравнения, 45 различных registry ID, 0 расхождений в проверенных штатных случаях. Список ID повторно сверен в main-vector-checks-results.json; argon2id-phc — операция того же ID, не 46-й алгоритм. hashlib/hmac/zlib и Crypto дают внешнюю реализацию/интерфейс; argon2-cffi разделяет официальную lineage, поэтому не считается независимо спроектированным ядром.

main_boundary_probe: 37 длин, 5 883 assertions; main_kdf_block_probe: 202 assertions. Roundtrip, one-shot/streaming и split consistency — полезные проверки композиции, но общий дефект обеих сторон может оставаться незаметен. Наличие штатного KAT не заменяет негативные контроли. Матрица 09 фиксирует области без нового исполнения.

## Обзор всех семейств

| Собственная граница | Предмет review и положительное свидетельство | Ограничение / finding |
|---|---|---|
| ML-KEM-1024 adapter | Fixed sizes, validation, RNG propagation, decapsulation implicit rejection; KAT и differential source review | Существующий KAT не запускался заново; предыдущая CT аттестация не расширена |
| sntrup1277 adapter | Fixed buffers, RNG failure bridge, approved return-int/cleanup patch chain | Оригинальный scalar ASM разрешён и неизменён; отсутствие error у malformed ct не ошибка implicit rejection |
| ML-DSA-87 adapter | Pure/empty-context boundary, fixed signature size, status translation | Не выполнена новая широкая cross-implementation кампания |
| SLH SHA2 adapter | Seeded causal comparison public/internal/pure | IA-014: public internal вместо pure; kernel KAT не покрывает public domain |
| BLAKE2 | Key/output lengths входят в initialization; состояния и clear | IA-002; нельзя исправить short digest простым truncation максимального |
| BLAKE3 | Hash/XOF, keyed и derive-key разделены; context state/clear | RESET metadata IA-002; большой XOF limit не достигнут экспериментом |
| SipHash | Fixed 16-byte key, 8-byte tag; full comparison utility | 64-bit tag и неуниверсальное назначение; нет нового независимого oracle исполнения |
| XKCP | cSHAKE customization, KMAC, TurboSHAKE domain, KT streaming/lifecycle | IA-016; Turbo one-shot scrub не очищает реальный upstream state (06) |
| HACL hash/Keccak | Fixed output, state transitions, reset, block/rate boundaries | IA-003 streaming short-output; ограничения исходных tests в 08 |
| HACL HMAC/Poly1305 | Key/tag checks, verification, HKDF composition отдельно | One-time Poly1305 key; source review не полная CT аттестация |
| HACL HKDF | Extract/expand composition, max 255 blocks, small/large boundary probes | Stack temporaries/VLA требуют корректного stack assurance; IA-013 |
| HACL ChaCha | Counter/length, exact in-place, stream split handling | Exhaustive counter-wrap и 32-bit runtime не выполнены |
| HACL ChaCha-Poly1305 | Detached/combined, verify failure cleanup | IA-003/004: error writes и ct alias AD/key/nonce |
| BearSSL AES/GCM | Key variants, block interface, GCM lengths, tag checking, local oracle comparisons | AES out/key alias — квалифицированный candidate; полный GCM machine-code review отсутствует |
| AEGIS | Tag sizes 16/32, combined/detached, failure cleanup, scalar bitslice build | IA-001 ct/tag alias; generation 32-byte tag не означает приём любой длины 16..32 |
| Ascon | AEAD128 selection, combined layout, exact in-place, tag failure | Intermediate plaintext существует до verify; bounded tamper не доказывает crash-dump secrecy |
| libsodium XChaCha | HChaCha derivation, stream/AEAD split, counter limits, authentication-before-decrypt | HChaCha codegen рассмотрен, не весь composed AEAD; upstream allocation разрешена |
| Argon2id | Parameters/PHC validation, limits, allocation failure/status, clear | IA-003 MEMORY/encode writes; data-dependent addressing предусмотрена алгоритмом |
| xxHash / rapidhash | Seed/output byte order, streaming там, где доступен, alignment | Public-data only; Python rapid reference общей lineage, не независимое криптоядро |
| CRC | Polynomial/reflect/final XOR/byte order, streaming | Generator recurrence и bitwise oracle различать; walking-bit test охватывает 64, не 512 бит |
| System RNG | NULL/zero/upper limits, OS status/cleanup, absence weak fallback | Linux paths только source review; IA-017 test-build isolation |

## Воспроизведённые failures не скрыты зелёными тестами

main_contract_cases и main_failure_alias используют реальную достаточную память и sentinel после declared capacity. AEGIS возвращает success при разрушении ciphertext собственным tag. HACL AEAD возвращает success, но tag соответствует уже изменённому aliased input. TOO_SMALL меняет output без OOB. main_oom_probe задаёт ровно один controlled malloc failure, не истощает RAM. Эти результаты воспроизводятся без модификации production исходников; часть повторена под ASan/UBSan.

На штатных disjoint inputs новые reference comparisons не обнаружили расхождений. Это не отменяет SLH mismatch, где публичная semantics проверяется относительно другого стандартизованного интерфейса, и не экстраполируется на все 62 ID/операции.

## Контрактные решения до исправления

1. Выбрать SLH pure(empty context) либо явно именованный internal API, определить миграцию старых подписей и CT evidence binding.
2. Согласовать «ничего не записано» против scrub только после реального получения sensitive output; отдельно сохранить auth/RNG failure clearing.
3. Установить полную alias matrix для writable и read-only spans; точный in-place не разрешает out/key/AD.
4. Согласовать BLAKE capability bits и доступную streaming parametrization без незаметного ABI изменения.
5. Не расширять scope до переделки upstream: найденные интеграционные ошибки устраняются на собственных границах после одобрения.

**Вердикт: PARTIAL; функциональный release approval BLOCKED.** Наблюдаемые defects перечислены в 12; 09 не выдаёт source-reviewed тест за исполненный. Исправления, полный regression run и deployment не выполнялись.
