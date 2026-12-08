# Независимая проверка PQ integrity и SLH-интеграции

Дата 2026-12-06. CryptoLab HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Итог локального PQ integrity review; внешние security approvals не подменяются этим документом. Ядра и отдельный PQ-репозиторий не изменялись.

## 1. Реальный состав и границы

Четыре production записи: `kem_ml1024`, `kem_sntrup1277`, `sign_ml87`, `slh-dsa-sha2-256f`. Первые две — KEM, следующие две — подписи. HQC и SLH-SHAKE отсутствуют в production registry. Foundation OFF не удаляет SHA2 SLH. Runtime descriptor inventory проверен независимо на свежей GCC static/shared библиотеке GCC/Clang потребителями; размеры отражены в 01.

| ID | pk / sk | Другие размеры, bytes | Адаптер |
|---|---|---|---|
| kem_ml1024 | 1568 / 3168 | ciphertext 1568, shared secret 32 | src/adapters/mlkem1024.c |
| kem_sntrup1277 | 2067 / 3059 | ciphertext 1847, shared secret 32 | src/adapters/sntrup1277.c |
| sign_ml87 | 2592 / 4896 | signature 4627 | src/adapters/mldsa87.c |
| slh-dsa-sha2-256f | 64 / 128 | signature 49856 | src/adapters/slhdsa256f.c |

Ни одной записи не присваивается VERIFIED этим документом. Функциональная интеграция и CT-аттестация различны.

## 2. Независимая сверка bytes

`main_provenance_check.py` извлёк Git blobs, не доверяя итоговой строке проектного gate:

- P1 baseline `1efa11b8312e60f02375396acf7016cabd7659e7`: 175 файлов;
- SLH baseline `0a7fabeab64cbc64f2a648da6781e04f8f27d818`: 13 файлов;
- все 188 файлов побайтово совпали; неожиданных пропусков/добавлений в контролируемом наборе не обнаружено.

`main_pq_oracle_check.py` независимо разобрал 184 extraction entries и сопоставил с живым `F:/proj/pq/FINAL`, затем применимость трёх ordered patch manifests sntrup. Число уникальных patched paths — 13, не сумма 5+1+8=14: kem.c участвует в двух последовательных стадиях. Каждый original hash равен предыдущему ожидаемому состоянию, финальный hash соответствует поставляемым bytes. Эти 13 файлов также совпали с живым `FINAL_REWORKED`.

В дереве 189 файлов с собственным extraction record. Вне 184 extraction entries находятся сам `EXTRACTION_MANIFEST.json`, `mldsa87/SECURITY_CLASSIFICATION.md` и три sntrup patch manifests. Поэтому baseline188 = 184 + 4 metadata, а extraction record проверяется отдельно. Различие с pristine FINAL для объявленных патчей не квалифицируется как скрытая подмена.

Три старых upstream revision IDs не восстановлены по догадке: shipped manifest связывает их с extraction hashes, но не с полным upstream Git commit. SLH имеет явный upstream pin `dbfe42e6b0268ba31d568166550ee5bffa3be67d`, все 13 файлов равны соответствующему live FINAL subtree. Это офлайн целостность локальных свидетелей, а не аутентификация поставщика через независимый канал.

## 3. Сам integrity gate

Текущий gate на свежем состоянии вернул rc=0, count188. Но собственный negative control выявил **IA-005, P1**: исключение `src/kernels` целиком у P1 baseline проходит configuration validation из-за наличия одной descendant SLH baseline. В fixture изменённый ML-KEM файл остаётся неохваченным, проверено13, problems=[]; обычная конфигурация тот же tamper обнаруживает. Оригинальные ядра не менялись.

Это не обход текущего unchanged gate удалённым криптографическим вводом; это неспособность гейта защитить обещанное покрытие при изменении exclusions. Сам baseline-файл и код verifier остаются доверенной политикой: атакующий, которому разрешено менять политику и её trust root, принципиально выходит за рамки локального checksum-сравнения.

Отсутствующий Git baseline должен давать ошибку, не fallback к working tree; shallow checkout необходимо отдельно комплектовать pinned history. Существование обоих точных объектов на данной машине подтверждено реальным чтением blobs. Полная Linux shallow-clone процедура в этом аудите не выполнялась.

## 4. Scalar ASM sntrup

Оригинальный x86-64 scalar inline ASM разрешён последним решением владельца D-5/D-8 и не является находкой. Сохранены исходные bytes, per-file SHA-256, region digest/multiplicity и scalar shape allowance. Увеличение allowance для подавления FAIL не выполнялось. Разрешение не распространяется на SIMD backend или CPU dispatch; baseline compiler auto-vectorisation разрешена отдельно.

## 5. SLH adapter: mode mismatch

**IA-014, P1, REPRODUCED**. `src/adapters/slhdsa256f.c:6–9` обещает pure FIPS205, но :76/:91–92 вызывает internal sign/verify. В ядре `slh_dsa.c:604–645` internal использует sentinel context length0x100; pure :648–694 с пустым контекстом добавляет `00 00` перед сообщением (`slh_sha2.c:244–250`). Отсутствие context argument в public API не отменяет domain separation стандарта.

Собственный `main_slh_mode_probe.c` использовал seeded keypair и сообщение abc, свежую production static library. Результат:

- public signature == internal signature;
- public signature != pure(empty context) signature;
- обе собственные roundtrip проходят;
- pure verify(public signature)=failure;
- public verify(pure signature)=-3;
- public verify(pure signature, `00 00 || abc`)=success.

Последний контроль привязывает дефект к конкретному префиксу. Это несовместимость на обычных корректных disjoint inputs, не утверждение о forgery/key recovery. `gen_slh_kat.py` выбирает internal-interface vectors, `test_kat_slhdsa.c` проверяет kernel напрямую: такой KAT не проверяет promised external mode. Integration report сам описывает internal — документальное противоречие сохранено, а не разрешено в пользу одного текста.

Размер подписи фиксирован49856, return1 upstream verify правильно переводится в CRYPTO_OK. Keygen получает96 случайных bytes и очищает seed; deterministic signing передаёт addrnd=NULL, выбирая PK.seed как opt_rand. RNG не нужен для sign; это не означает, что R публичен до возврата всей подписи. Решение о выборе pure либо явно названного internal API принимает владелец; молчаливая замена domain breaking-change недопустима.

## 6. Предыдущая CT-адъюдикация: новое состояние, не пересказ старого отчёта

Прочитаны live threat registry, сохранённая политика и campaign gate. `main_policy_binding.py` запускает **сохранённые** security.py с -B, не live replacement, при PYTHONHASHSEED0/1/2/42/random; primary artifacts не переписываются.

| Набор | Независимая локальная проверка |
|---|---|
| reattribute-20261205 | recorded c23e22ef… не воспроизводим: snapshot не содержит rules_digest; threat_models.json рядом отсутствует |
| reattribute-20261206 | все пять процессов дают recorded `3435d4e1f2d7d491b2a8acb19120e902923cfe18ca80fcd158a9319d851b4bee` |

В новом results.json ровно41 reviewer-status occurrence `pending-owner-approval`; campaign gate содержит41 pending decisions, `security_verdict=PENDING_OWNER_DECISION`, `exit_code=3`. Incomplete mandatory checks относятся к SHAKE timeout в первичном наборе, а не к интеграции SHAKE в CryptoLab. Наличие отдельных последующих доборов не позволяет молча переписать этот primary gate.

Следовательно, старое утверждение R-5 «текущим кодом принципиально невозможно» устарело для нового snapshot. **Локальная воспроизводимость digest закрыта новыми данными.** При этом digest таблиц правил не есть криптографическая аутентификация campaign host, не proof соответствия всех execution semantics тексту политики и не повторная независимая атрибуция всех41 trace contexts.

Модель `slh-public-derivative@1` по-прежнему pending, M2/interrupted-before-publication не покрыт; permission интегрировать не закрывает эти вопросы. Полная подпись публикуется при return, не при первой записи output bytes. Ограничения partial publication, reuse coins и failed paths остаются. Clang campaign-object scan и необъяснённый SHAKE timing signal не считаются закрытыми этим интеграционным аудитом.

## 7. Вывод

Текущая неприкосновенность PQ bytes **подтверждена относительно указанных локальных baseline/source witnesses**. Достоверность future exclusion coverage ограничена IA-005. SHA2 SLH функционально встроен, но публичный режим требует решения IA-014; CT readiness остаётся условной, не VERIFIED. Исследование не требует и не выполняло никаких изменений ядер, scalar ASM или PQ-репозитория.
