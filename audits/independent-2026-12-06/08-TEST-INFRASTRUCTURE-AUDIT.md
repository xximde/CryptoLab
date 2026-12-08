# Аудит тестов и контрольной инфраструктуры

Дата: 2026-12-06. HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Самостоятельный read-only review, без принятия прежней зелёной матрицы за доказательство. Итог общей консолидации — в 00; поалгоритмное покрытие — в 09.

## 1. Что действительно выполнено

Лично прочитаны все 19 Foundation `test_*.c`, общий `test_crypto.c`, `test_threads.c`, `test_rng_fail.c`, `test_differential.c`, три PQ KAT tests, `test_infra_negative.py`, четыре Foundation Python-генератора, SLH KAT generator и проектные gates. Чтение теста не означает его исполнение в этом аудите. Полная существующая матрица повторно не запускалась.

Собственные исполнения на свежих production objects:

- 5 883 assertions на 37 длинах: streaming/oneshot, состояния, in-place, tamper и очистка. Большинство — self-consistency, не независимый oracle.
- 202 дополнительных assertions AES block/HKDF/Argon2; отдельные reference scripts дали 925 + 558 = **1 483 сравнения для 45 различных registry ID**, failures=0. `argon2id-phc` — операция существующего `argon2id`, не 46-й ID.
- Те же bounded boundary/KDF probes и failure-alias probe исполнены под свежей Clang ASan/trap-UBSan сборкой без диагностик; это не полное покрытие памяти.
- Отдельные отрицательные контроли независимо воспроизвели IA-001–004, IA-014, IA-016; controllable Argon malloc failure дополнил IA-003. Они демонстрируют, почему зелёного roundtrip недостаточно.
- Восемь существующих gates на собственной непустой GCC production build дали rc=0. Одновременно независимые fixtures выявили IA-005–010, IA-012–013. Текущая корректная конфигурация и способность детектора ловить будущую ошибку — разные свойства.

Точные команды/выводы: `reproductions/main-*-results.json`, `main-object-controls.json`, `main-gate-controls.json`, `main-stack-controls.json`, исходники соответствующих `main_*.py/c`. Сторонние агентские материалы исключены.

## 2. Разновидности свидетельств

| Свидетельство | Что подтверждает | Чего не подтверждает |
|---|---|---|
| Official/published KAT | Совпадение выбранного режима и конкретных входов с опубликованным ответом | Полное пространство входов, wrapper API, CT |
| Upstream KAT | Совпадение с зафиксированными upstream semantics | Независимость реализации/спецификации |
| Python translation rapidhash | Иная арифметическая реализация, включая 128-bit multiply | Независимую трактовку алгоритма: структура перенесена из того же header |
| P1 differential | Отсутствие наблюдаемого интеграционного дрейфа относительно P1 | Независимый crypto oracle; тест сравнивает 64-bit fingerprints, а не все bytes |
| Monocypher | Иной код для пересекающихся примитивов | Корректность вне общего режима/набора входов |
| libsodium-AEGIS | Дифференциальное сравнение двух реализаций | Отсутствие общего авторства/lineage; Frank Denis участвует в обеих |
| Argon2 Python binding | Внешний пакет/обвязка | Независимое ядро: родственная официальная реализация |
| Roundtrip/streaming equivalence | Согласованность двух путей | Совместимость со стандартом: IA-014 проходит собственный roundtrip |
| Sentinel/digest stability | Отсутствие замеченного изменения выбранных байтов | Отсутствие чтения вне входа или записи тех же значений |
| ASan/UBSan | Отсутствие диагностированного дефекта на выполненных путях | Отсутствие всех UB/OOB, CT, stack upper bound |

`test_differential.c:133–150,313–320` использует FNV-подобный 64-bit fingerprint, пять seeds, 13 выходов на seed (65 reference digests), три первоначальных PQ алгоритма. Это полезный regression witness, не доказательство byte identity без возможности коллизии; SLH сюда не включён. Reference branch :156–188 игнорирует kernel return codes; production compare branch их проверяет. Исторический reference header не был повторно сгенерирован в исходном дереве.

## 3. PQ tests и RNG failures

`test_crypto.c:285–657` содержит корректно возвращающие failure assertions: malformed ML-KEM pk с очисткой; implicit rejection ML-KEM/sntrup; wrong key/message/signature/length для ML-DSA/SLH; NULL, overlap и adjacent buffers. Это хорошие integration controls, но каждый режим подписывает и проверяет собственным же adapter.

`test_kat_slhdsa.c:3–7,88–121` честно ограничен **internal** interface и вызывает kernel напрямую. Поэтому он не проверяет заявленный adapter pure mode и не ловит IA-014. Randomized vector передаёт явный `addrnd`; он не означает randomized public signing. В `test_rng_fail.c:208–255` проверяется обратное: public SLH sign deterministic и не потребляет RNG.

`test_rng_fail.c:85–257` отравляет outputs перед injected failure, проверяет полное обнуление и recovery. Для sntrup отдельно охвачены три keygen RNG calls, encaps и второй проход retry loop через pattern 0xAA с обязательным fail_after(2). Такой pattern без armed failure мог бы не завершиться; текущий тест failure ставит. Count assertions SLH сбрасывают накопительный счётчик перед отдельными операциями.

## 4. Качество Foundation tests: конкретные границы

| Тест/место | Установленное свойство или ограничение |
|---|---|
| `test_hacl_hash.c:655–656` | `msg[8] == msg[8]` — тавтология, не проверка сохранности overlap output |
| `test_hacl_hash.c:901–953` | Short/finalize tests ожидают scrub; могут быть зелёными вопреки общему NOTHING_WRITTEN contract, IA-003 |
| `test_hacl_hash.c:1040–1047` | Long-key output-changed assertion использует не заново установленный sentinel; самостоятельная сила ограничена |
| `test_hacl_stream.c:63–70` | CHECKRC повторяет выражение при failure для печати; не создаёт первый ложный PASS, но может повторно изменить state и исказить диагностику |
| `test_hacl_stream.c:1686–1698` | Проверяются все 128 одиночных tag-bit flips; scrub не утверждается отдельно после каждой итерации |
| `test_hacl_stream.c:1723–1729` | Девять пар длин AD/message, не Cartesian grid 9×9 |
| `test_hacl_stream.c:1982–2076` | Есть ct/pt/tag overlap, но нет ct/key, ct/nonce, ct/AD, пропущенных IA-004 |
| `test_hacl_stream.c:2184–2211` | Устаревший oracle-plan comment: Monocypher уже импортирован; указанные crypto_stream/crypto_aead_ietf имена не являются используемым Monocypher API |
| `test_crc.c:322–335` | Walking-bit loop проверяет 64 бита (первые восемь байт), не 512 бит всего 64-byte сообщения |
| `test_rapidhash.c:174–200` | Digest stability с соседними байтами не доказывает отсутствие OOB reads; размер fixture проверяется после вызова. Текущие pinned fixtures допустимы |
| `test_aes.c:77–181` | Часть descriptor assertions проверяет локальную копию, не actual registry; собственный runtime inventory восполняет это лишь для текущей сборки |
| `test_blake.c:197–216,317–320` | Short streaming digest проверяется через внутренний ctx_init_len; public limitation/VARIABLE metadata IA-002 остаётся невидимым |
| `test_xkcp.c:269,302` | Некоторые длинные SHAKE outputs пропускаются, хотя printed COUNT остаётся общим; registry SHA3 реализован HACL, не XKCP |
| `test_hacl_keccak.c:305–315` | Comment обещает inplace, assertion фактически ожидает INVALID; считать источником истины исполняемое условие, противоречие сохранить |
| `test_argon2.c` | CHECK expression вычисляется повторно; не переносить такой macro на stateful/fault-injection операции |
| `test_oracle_monocypher.c` | Пять AEAD forgeries, scrub assertion после последней; не доказательство scrub каждой ветви |
| `test_oracle_libsodium_xchacha.c` | 48 stream + 84 AEAD pairs; CryptoLab decrypts oracle ciphertext, но обратный AEAD decrypt не исполнен. Формулировка «оба направления» требует уточнения |
| `test_aegis.c` | Нет ct/tag overlap IA-001; отдельные wrong-key/nonce cases совмещены с изменённым AD, поэтому не изолируют причину отказа |
| `test_ascon.c:177–184,365–448` | Один KAT tamper следует за in-place decrypt и мутирует уже plaintext; отдельный verify test обеспечивает более корректный isolated control |
| `test_xxhash.c` | XXH3 streaming — subset i%4; negative cases не образуют полную матрицу ID×ошибка; длинные inputs преимущественно self-comparison |

Ни одно из этих ограничений само по себе не объявлено дополнительной уязвимостью ядра. Причины IA-001–004/014/016 уже дедуплицированы в реестре.

`test_threads.c` проверяет четыре PQ algorithms четырьмя workers, не Foundation. Foundation concurrency в этом аудите runtime не проверена. Раннее взятие `&descriptor->ops` до NULL-check и отсутствие join ранее запущенных workers при create failure — ограничения harness failure handling, не доказанный production race.

## 5. Гейты: положительные и отрицательные контроли

| Gate | Свежая реальная build | Собственное ограничение/контроль |
|---|---|---|
| noalloc | 114 COFF; 28 own + 86 upstream; PASS | D-0 path scope правильный для наблюдаемого дерева; ELF BE символы читаются неверно, IA-008 |
| globals | PASS | Long COFF section пропускает mutable variable, IA-007; ELF BE IA-008 |
| exports | PE ровно два, PASS | Dedicated ELF parser корректен на собственном import fixture; matrix readelf filter некорректен, IA-009 |
| static_link | PASS | Ни один из 67 oracle symbols не присутствует в production archive |
| portability | 114 TUs/382 reached sources/114 objects, PASS | Empty [] standalone PASS, IA-012; отдельный selftest имеет nonempty protection |
| kernel_integrity | Все 188 baseline files совпали | Ancestor exclusion gap IA-005 |
| sha256/foundation | PASS; independent byte replay также совпал | Explicit empty external witness success IA-006; gate сам не воспроизводит patch hunks |
| artifact freshness | Fresh build реально создана с нуля | Empty database + missing tool PASS, IA-010 |
| stack_analysis | Не использован как bound | Missing frame/qualifier/cycle IA-013; Foundation roots и budget отсутствуют |

`test_infra_negative.py:77–229` строит только короткие COFF section names и little-endian ELF64. Поэтому существующие синтетические контроли не накрывают IA-007/008. :540–545 проверяет отсутствующую database, а не существующую пустую []; :705–711 явно принимает missing build tool с NOTE. Негативный test при этом проверяет немало полезных границ: oracle symbols/hash pin deletion, own/upstream/harness attribution, ASan service-name qualification, ELF version-node exception, unknown/truncated formats, stale source/object/cache. Наличие таких тестов нельзя отрицать; их полноту нельзя предполагать. Assertions предполагают обычный Python без `-O`. Live compiler control может SKIP при отсутствии компилятора; это явно печатается.

### ASM allowance generator — не независимый gate

`gen_kernel_allowance.py:34,63–64,96–99,145–183` использует тот же parser, пропускает preprocessing failures, хэширует текущие bytes, печатает mismatch, но в dry-run возвращает 0. Собственное исполнение на empty fixture: **units=0, files=0, DERIVED_DIFFERS_FROM_PIN, rc=0**, `main-allowance-empty-result.json`. Реальный pin не изменён.

Header :13–17 утверждает отказ при изменённом kernel, однако `--write` здесь не вызывает Git-baseline integrity check и записывает текущие hashes. Эта ветка не исполнялась. Не заявляется обход всей защиты: отдельный `check_kernel_integrity.py` остаётся обязательным, текущие kernel bytes совпали. Генератор требует owner-controlled review; его exit=0 нельзя использовать как эквивалент DERIVED_MATCHES_PIN. Это дополнение к риску неполного evidence, без отдельного номера криптографической уязвимости.

## 6. Генераторы и происхождение векторов

Собственный `main_vector_checks.py` прочитал/использовал существующие generators только в check/selftest либо render-in-memory режимах. Шесть subprocess rc=0:

- AEGIS: byte-pinned RFC section → девять vectors, пять positive и четыре negative; два tag sizes. Parser защищает numbering, lengths, failure markers. Дублирующая numbering condition :75–78 безвредна. DOC_SHA256 напечатан в metadata, но full document в данном check не загружается.
- XChaCha: byte-pinned expired draft (не RFC), три vectors; parser проверяет counter/heading, XOR relation, overlap keystream при counters 0/1, fixed zero nonce prefix. Comments о самостоятельном историческом пересчёте не считаются новым исполнением этого аудита.
- CRC: значения повторно получены polynomial recurrence; все три emitted headers совпали. Selftest включает reflected polynomial и catalogue check values. В текущем вызове optional external `--precalc` не задавался; сравнение CRC64 с XZ присутствует в исходном C test, а собственный CRC oracle использует bitwise recurrence.
- rapidhash: 245 строк заново сформированы в памяти, точное byte-match, SHA-256 `b77886d5a755059867459abc0fb56b65b4809d9d94eab2d5798f7bfd79b02e50`. Main генератора перезаписывает source header, поэтому он намеренно не вызывался. Перевод опирается на тот же upstream header; это не официальный независимый KAT.

Векторы SHA/AES/ChaCha/Poly/HKDF содержат опубликованные anchors; generated/derived и official нельзя объединять одним статусом. Historical `.scratch` extraction scripts и все исходные публикации не были заново аутентифицированы. Upstream Ascon/BLAKE/xxHash fixtures имеют common-lineage ограничение. Собственные public-reference comparisons дополняют, но не отменяют его.

## 7. Вердикт и направления исправлений

**Testing credibility: PARTIAL / недостаточно для production attestation.** Система содержит значимый набор KAT, oracle и negative controls; утверждать «тестов нет» неверно. Но воспроизведённые false PASS/false FAIL gates, ошибочные assertions и public-vs-internal mode gap не позволяют опираться на единый зелёный итог.

После решения владельца: исправлять по одной root cause с regression fixtures из этого аудита; отдельно проверить public descriptors, все writable/read-only alias пары, полные sentinels и сохранность state при short output, отдельную причину каждого tag failure; добавить real COFF long sections/ELF BE, empty/partial coverage, generator exit semantics и Foundation concurrency/guard-page проверки. Не обновлять expected vectors под ошибочный результат и не править PQ kernels для согласования тестов. Полный rerun — только после целевых regressions и по согласованному Debian-плану.
