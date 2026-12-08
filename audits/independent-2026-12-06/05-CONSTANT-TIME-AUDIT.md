# Независимый аудит constant-time

Дата: 2026-12-06. CryptoLab HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. **Итог локального ограниченного review; CT assurance всей библиотеки НЕ УСТАНОВЛЕНА.** Источники и воспроизведения исследованы основным аудитором лично. Длительные timing/taint-кампании не запускались.

## 1. Что именно означает результат

Функциональный KAT, отсутствие SIMD, отсутствие mutable globals и отсутствие найденной timing-аномалии не доказывают constant-time. В этом аудите разделяются: алгоритмические свойства, исходный текст, конкретный машинный код, эксперимент с конкретной моделью наблюдения и принятое владельцем исключение. Вывод на одном уровне не переносится автоматически на другой.

Публичные длины, размеры ключа, выбранный вариант, фаза контекста и итоговый verify status могут управлять ветвлением, если это явно допускается моделью. Содержимое ключа, пароль, промежуточный MAC, количество совпавших байтов тега и скрытые промежуточные значения не становятся публичными из-за удобства проверки. Секретность сообщения определяется вызывающим протоколом; hash без key parameter не означает публичное сообщение.

## 2. Исследованные чувствительные конструкции

| Поверхность | Личное наблюдение | Граница вывода |
|---|---|---|
| `cf_util.c:9–31` | scrub — volatile byte stores; equality — XOR/OR всего публичного n, маскирование результата; masked copy проходит все n байтов | C-идиома не заменяет проверку каждого compiler/flags; NULL/length branches публичны |
| BearSSL `aes_ct64.c` | Boolean bitsliced S-box, фиксированные перестановки; key schedule определяется публичным размером AES | Не table-AES; это не полная бинарная аттестация AES+GCM |
| BearSSL `ghash_ctmul.c` | GHASH использует умножение с операндами, зависящими от ключа/данных; table indexing по секрету в прочитанном коде не обнаружен | Требуется подтверждение latency целевой инструкции умножения на целевом CPU; portable C не даёт универсального CT |
| AEGIS `aes-bs8.h`, `aegis256.c` | Scalar Boolean S-box и bitsliced state; actual macros: AEGIS_NO_VECTOR_SBOX=1, KEEP_STATE_BITSLICED, SBOX_VECTORIZED отсутствует | Макросы получены с реальными build flags, а не выбраны вручную для удобства аудита |
| AEGIS comparison patch | GCC/Clang patched/pristine comparison listings: локальный volatile optblocker сохраняется, fixed-length comparisons не превращены в ранний byte mismatch exit | Проверено локальное изменение comparison, не весь AEAD и не все будущие оптимизаторы |
| libsodium comparison patch | Аналогичный локальный optimizer blocker без прежнего mutable global; два compiler codegen рассмотрены | Нет основания объявлять весь libsodium либо все его backends проверенными |
| HChaCha20 | Оба полных GCC/Clang listings: фиксированные key/nonce offsets, ARX, 10 double rounds; два условных перехода — NULL selector публичной константы и round counter | Положительное локальное наблюдение для сохранённых listings; не доказательство всей XChaCha AEAD композиции |
| Ascon `aead.c`, `round.h`, `word.h`, `printstate.h` | Boolean/rotate permutation; длины управляют block/tail processing; debug printing выключено в реальной конфигурации | Ветка окончательного success/failure допустима только после полного compare; полный object-level review ещё не завершён |
| HACL* wrappers | Валидация длины/фазы и общий comparison отделены от секретных вычислений upstream | Формальная верификация upstream не автоматически покрывает собственные wrappers, compiler lowering и локальную композицию |
| Argon2id | После первой половины начального прохода адреса зависят от предыдущих блоков памяти | Это предусмотренное свойство Argon2id, не новая ошибка интеграции и не strict local-trace CT |
| fast hashes / CRC | Предназначены для публичных данных; CRC использует индексируемые таблицы | Не использовать как криптографические keyed primitives; N/A по секретам не означает CT PASS |

Основание по Argon2: `src/foundation/upstream/argon2/src/ref.c:104–107` выбирает data-independent addressing только для Argon2i либо первой половины pass0 Argon2id. `:159–179` в остальных сегментах извлекает pseudo_rand из предыдущего memory block, выбирает lane/index и обращается по вычисленному адресу. `core.c:225–266` дополняет выбор индекса. Для remote timing/локального наблюдателя нужны разные, явно утверждённые модели. Нельзя «исправить» это подменой Argon2id другим алгоритмом без решения владельца.

## 3. Машинный код и границы покрытия

`reproductions/main_ct_codegen.py` и `main-ct-codegen-results.json` сохраняют команды и десять listings локальных comparisons/utilities. Взяты фактические compile flags собственной свежей production GCC build; Clang — отдельный целевой compiler для сравнения. В командах могут быть и -O3, и последующий -O2: фактическую оптимизацию определяет последний параметр, поэтому нельзя обозначить их просто как O3.

`main_sensitive_codegen.py` создал ещё 12 listings: AES, GHASH, AEGIS, Ascon, HChaCha, Argon2, каждый GCC/Clang. Дампы макросов сохранены рядом. HChaCha, AES ct64 и GHASH listings обоих компиляторов прочитаны полностью. Для оставшихся шести выполнен ограниченный адресный review, перечисленный ниже; полный transitive branch/address adjudication не заявляется. Количество `jcc`, отсутствие `div` или поиск строки `memcmp` — лишь навигация, не verdict.

### Финальный bounded object review

Все номера далее относятся к `reproductions/main-sensitive-<component>-<compiler>.s`.

- **AES:** GCC :8–245 и Clang :16–255 — S-box как straight-line XOR/AND/NOT с фиксированными state/stack offsets. Key schedule GCC :515–718, Clang :599–823 ветвится по публичному размеру ключа и счётчикам; Rcon индекс GCC :619–620 / Clang :693–695 — номер раунда, не key byte. Ortho/interleave — фиксированные перестановки и допустимая SSE2 autovectorization. Отдельные encrypt/decrypt translation units не имеют полного нового machine-code review.
- **GHASH:** полные GCC/Clang listings имеют public-length/tail ветви и фиксированный цикл девяти partial products; key-derived operands доходят до IMUL, но не обнаружено secret-derived адреса/перехода в рассмотренной функции. GCC SSE2 reduction разрешена baseline. CPU latency assumption умножения не подтверждена измерением; это не общий GCM CT PASS.
- **AEGIS:** GCC :2004–2241 и Clang :818–1109 — полностью рассмотрены detached-decrypt outer functions. AD/message loops и padding зависят от публичных длин; NULL output selector — публичный указатель. Выбор verify16/32 зависит от публичного tag length. GCC :2102–2137 и Clang :1067–1095 ветвятся по итоговому verify status для cleanup, а не по позиции первого несовпадения. Compare callees рассмотрены отдельными patched/pristine listings ранее. Plaintext записывается до verify; стековый state этим epilogue не стирается. Все permutation/inlined callees этих TUs по машинному коду целиком не аттестованы.
- **Ascon:** GCC :3850–4158 и Clang :2420–2629 — tails/finalization/tag reduction. GCC :3981–4006 и Clang :2572–2611 читают весь 16-byte tag и выполняют XOR/OR reduction, арифметически возвращая status без bytewise early exit. Переменные shifts/BTC в tails используют публичные длины/индексы. Это адресный review финального участка, не полное доказательство всех предшествующих permutation paths. Caller output очищает собственный wrapper после error (cf_ascon.c:173–177), не upstream tag reduction.
- **Argon2:** полностью рассмотрены fill_segment GCC :641–884 и Clang :16–263. Два DIV вычисляют public position modulo lane length; третий (GCC :761, Clang :208) получает старшие биты pseudo_rand, которые в data-dependent фазе прочитаны из предыдущего секретозависимого memory block. Последующий index_alpha/lane результат участвует в адресе reference block (GCC :707–718, Clang :228–239). Таким образом, различие public arithmetic и secret-derived addressing подтверждено не одним подсчётом DIV. Это ожидаемая конструкция Argon2id, не новая интеграционная находка. Полный fill_block lowering и index_alpha object review не заявляются.

Эта выборка завершает доступный bounded sensitive review без новой кампании; непокрытые transitive paths остаются PARTIAL, а не искусственно закрываются.

LTO, Debian GCC/Clang ABI, иные CPU, 32-bit и big-endian runtime здесь не аттестованы. Санитайзер меняет машинный код и не служит CT-свидетелем production binary. Разрешённый скалярный ASM sntrup1277 не является нарушением portability/CT только по факту его наличия; 200 разрешённых regions подтверждены pinned gate и отдельной byte integrity проверкой.

## 4. Существующие PQ результаты

Новый snapshot SLH reattribution от 2026-12-06 независимо проверен сохранённой с ним policy, без подстановки live policy. Digest воспроизводится при пяти PYTHONHASHSEED; подробности в `10-PQ-INTEGRITY-AUDIT.md`. Все 41 reviewer-status occurrence остаются pending-owner-approval, campaign gate exit=3. Техническая завершённость кампании не означает security approval.

SHAKE имеет нерешённые timing/model ограничения; SHA2 ранее получил условный результат в конкретной модели публикации полной подписи. M2 не закрыта. Этот аудит не переатрибутировал лично все 41 trace и не повторил многочасовую кампанию. IA-014 дополнительно показала, что публичная SHA2 обёртка использует internal, а не заявленный pure domain; при изменении adapter semantics прежние привязки evidence надо пересмотреть. SHAKE в CryptoLab не зарегистрирована.

Предыдущие статусы ML-KEM/ML-DSA/sntrup не повышаются этим отчётом. Побайтовая неизменность импортированного кода помогает переносимости свидетельств, но не доказывает тождество compiler, options, host или внешней обёртки.

## 5. Независимый план будущего CT-аудита Foundation — НЕ ЗАПУЩЕН

1. Согласовать threat model по операциям: key/password/message secrecy, публичные lengths/parameters, declassification verify bit, remote timing против local branch/cache trace. Argon2id классифицировать отдельно с разрешённой алгоритмической data-dependent адресацией; CRC/fast-hash — public-data only.
2. Зафиксировать исходный commit, полные patch chain, compile database, версии compiler/linker, baseline flags, SHA-256 objects/library, CPU/microcode/OS. Production RNG OFF для тестовых hooks; передача детерминированных входов через отдельный harness, а не незаметная подмена production binary.
3. Сначала статический taint review и object review: AES S-box/key schedule, GHASH multiply, AEGIS/Ascon compare+failure paths, ChaCha/Poly1305, BLAKE keyed modes, HMAC/KMAC, HKDF, Argon2 password/PHC comparison, own cf_ct_eq/cpy/scrub. Проследить адреса и condition flags от секретов, включая inlined callees.
4. Для каждого compare — неизменная длина, правильный tag, mismatch в первом/среднем/последнем байте. Для ciphers/AEAD — fixed-vs-random keys и plaintext при одинаковых публичных lengths; для HKDF/MAC — secret keys/IKM при одинаковых lengths. Не объединять разные public lengths в классы и не объявлять закономерный length timing secret leak.
5. Границы длин: ноль, один, block/rate−1, block/rate, block/rate+1, несколько blocks, границы tails и streaming splits. Валидность authentication — отдельная наблюдаемая категория; разные return paths не подмешивать в secret-content experiment.
6. Negative controls: отдельный заведомо early-exit compare/table-index toy в harness обязан обнаруживаться выбранным taint/timing методом; fixed-trace toy — проходить. Ошибка/timeout/ноль образцов/пропущенная операция означают INCOMPLETE, не PASS.
7. Timing: назначить sample budget и stopping rule заранее, независимые seed replicas, сохранять raw samples/class schedule; учитывать multiple testing, warmup, affinity, CPU governor и шум. Большие времена Argon2 не маскировать искусственным уменьшением production parameters; сначала отдельный короткий pilot после санкции владельца.
8. Никаких blanket ACCEPTABLE по совпадению функции или substring. Для разрешённой утечки — конкретный source/object site, dataflow, модель, rationale и утверждение владельцем. Отдельно хранить technical completion, measured result и security adjudication.
9. Кампания на сервере 28 CPU/32 GB — только после отдельного решения владельца; timing jobs не конкурируют друг с другом. Этот документ не авторизует её запуск.

## 6. Решение на этой стадии

Нет основания для общего CT PASS. Положительные локальные свидетельства перечислены с точной областью действия; алгоритмические исключения, ещё не рассмотренный codegen, незакрытая модель SLH и отсутствие новой Foundation timing/taint кампании остаются видимыми. Функциональные IA-001/004/016 нельзя автоматически переименовывать в timing-уязвимости.
