# SLH-DSA-SHA2-256f: проверка Pure-интерфейса FIPS 205 и окончательная адъюдикация модели угрозы

Пункт 9 директивы релизной приёмки 2026-12-08. Дата: 2026-12-08. Дерево:
`H:\code\Projects\CryptoLab`, HEAD `070b307` + незакоммиченное рабочее дерево
(состав — `audits/COMMIT-MANIFEST-2026-12-08.md`).

**Статус документа: подготовлено к решению владельца. Сам документ ничего не
утверждает от имени владельца и не меняет `approval`.** Вердикт CT по
SLH-DSA-SHA2-256f остаётся `CONDITIONAL PASS` / `PENDING_OWNER_ADJUDICATION`
(код гейта `6`), а статус слоя — `INTEGRATED`, не `VERIFIED`: независимой
проверки не было (§6).

## 1. Область: ровно одна реализация

В релиз входит только `slh-dsa-sha2-256f`. Проверено по трём независимым
источникам, а не по памяти:

| источник | что показывает |
|---|---|
| `cmake/CryptoComposition.cmake` | от SLH одна запись — `slh-dsa-sha2-256f\|SIGN\|-\|slh` |
| снапшот реестра (62 записи) | ключ `slh-dsa-sha2-256f`, иных `slh*` нет |
| `src/kernels/slh-dsa-sha2-256f/slhdsa-c/` | 13 файлов; **`slh_shake.c` отсутствует** |

Третья строка — не формальность: часть зарегистрированных сайтов находок
принадлежит файлу `slh_shake.c` (`security.py::SLH_SITES`, строки 224-231), а в
собираемой библиотеке этого файла нет. Ниже показаны только те сайты, которые
физически присутствуют в shipped-коде.

`slh-dsa-shake-256f` из релизной приёмки исключена пунктом 8 директивы;
следствие для модели угрозы — §5.

## 2. Проверка Pure-интерфейса FIPS 205

### 2.1 Что именно вызывает обёртка

`src/adapters/slhdsa256f.c:82`:

```c
written = slh_sign(sig, msg, msglen, NULL, 0, sk, NULL, crypto_slh256f_prm);
```

то есть внешний интерфейс (Algorithm 22 `slh_sign`), `ctx = NULL`, `ctx_sz = 0`,
`addrnd = NULL`. Ни предхеша, ни контекста, ни дополнительной случайности публичный
API CryptoLab не выставляет — это ровно *pure* форма FIPS 205, детерминистическая
подпись.

В ядре этот вызов приводит к `slh_dsa.c:604-645` (`slh_sign_internal`), где при
`addrnd == NULL` берётся детерминистическая ветка (`opt_rand = var->pk_seed`), а
`prm->prf_msg(..., NULL, SLH_CTX_SZ_NO_CONTEXT)` ключуется `SK.prf`: в
`slh_sha2.c:185` `pad` собирается из `var->sk_prf` (`memcpy(pad, var->sk_prf, n)`
и `0x36`-ipad), то есть `R` — не «хеш от публичного pk_seed», а PRF под ключом из
секретного `SK.prf`; `pk_seed` входит в сообщение этого PRF. Domain-разделитель
`0x00` вставляется только при ненулевом контексте (`slh_sha2.c:196-203`), поэтому
на pure-пути его нет — как и требует external-интерфейс без контекста.

### 2.2 Векторы

`tests/data/slh-dsa-sha2-256f/pure_test_vectors.h` (1 303 105 Б) сгенерирован
`tests/gen_slh_kat.py --interface pure` из NIST CAVP FIPS 205 sample vectors,
версия **v1.1.0.43**, algorithm `SLH-DSA-SHA2-256f`,
`signatureInterface=external`, `preHash=pure`. Отбор зафиксирован в шапке файла:
sigGen deterministic empty-context (tcId 40), sigGen randomized empty-context
(tcId 351), sigGen deterministic с контекстом (tcId 39, только ядро), sigVer
over-long malformed (tcId 62). Дайджесты исходных файлов векторов (`sigGen
prompt/expect`, `sigVer prompt/expect`) записаны в том же заголовке — 4 SHA-256,
так что переносимость вектора проверяется без доверия к моему описанию. Каждый
встроенный подпись-байт произведён референс-реализацией NIST, а не этой обёрткой,
поэтому заголовок не может стать самоподтверждающим оракулом.

### 2.3 Прогон, выполненный при подготовке этого документа

```
ctest -R slh  →  test_kat_slhdsa Passed 0.55 s, test_slh_pure Passed 1.01 s
                 100% tests passed out of 2 (labels: api, pq, slh-dsa-sha2-256f, tier1)
```

`test_slh_pure` даёт 22 проверки и `TEST_SLH_PURE_ALL_PASS`. Существенны три
группы утверждений:

* детерминистичность: два вызова `sign` на одном ключе и сообщении дают
  побайтово равные подписи и равны вектору NIST (`test_slh_pure.c:60-70`);
* негативные: tampered same-length, truncated, подменённый ключ — все отклонены
  (`CRYPTO_ERR_VERIFY`);
* кросс-проверка interfaces: подписи, полученные по **внутреннему** интерфейсу
  NIST (tc 129-131), **отклоняются** pure-API
  (`cross: NIST internal sig tcNNN rejected by pure API`).

Третья группа — прямое доказательство того, что наш pure-API не является
переименованным внутренним вызовом: это другой, стандартный SLHDSA.SIGN, и
расхождение в байтах для него — ожидаемое и зафиксированное поведение.

### 2.4 Границы этого доказательства

Тесты сверяют байты с NIST-векторами, но не формально выводят соответствие
FIPS 205 из текста стандарта. Отдельно нигде не утверждается, что SHA-2 variant
использует PRF именно так, как §14 FIPS 205 трактует `PRF` для SHA2-наборов:
в этом ядре `prf_msg` — HMAC-образная конструкция над SHA-256/SHA-512
(`slh_sha2.c:175-221`), и совпадение с векторами NIST v1.1.0.43 показывает, что
референс-реализация Standard-а работает так же, но это эмпирическое, а не
дедуктивное утверждение. Для аудитора это повод проверить векторы, а не пересказ
раздела стандарта.

## 3. Находки strict-прогонов по shipped-коду

Сайты и аргументы публичной выводимости взяты из `security.py::SLH_SITES`
(строки 212-240) и сверены с **нашими** файлами построчно:

| id | файл:строка в shipped-ядре | предикат | почему публичный вывод | recomputes у верификатора |
|---|---|---|---|---|
| C1 | `slh_dsa.c:452` | `((vi[i] >> j) & 1) == 0` | бит `vi[i]` — base-2^b от `md`; `SIG_FORS` к моменту ветки уже в выходном буфере (`fors_sign` `:586` до `:587`) | `wots_pk_from_sig` / `fors_pk_from_sig` |
| C2 | `slh_dsa.c:272` | `((idx >> k) & 1) == 0` | индекс дерева из `split_digest(md)`, в подписи не переносится | `ht_verify` |
| C3 | `slh_sha2.c:390` | `s == 0` | длина WOTS+-цепочки из `vm = base-2^w(md)` или публичного layer root | `wots_pk_from_sig` |
| C3 | `slh_sha2.c:403` | `s == 1` | та же длина, SHA-2 специализация одношагового пути | `wots_pk_from_sig` |
| C3 | `slh_sha2.c:414` | `j < s` | граница того же цикла по публично выводимой длине | `wots_pk_from_sig` |

Итого по собираемой библиотеке: 5 сайтов правил, а конкретных находок,
ожидающих решения, — 22 (см. §3.1). Разложение точное и проверяется по
`security_reviews.json` прогона: 11 находок на компилятор = C1 (1) + C2 (1) +
C3 (3 сайта × 3 разных `instruction.frame`), и × 2 компилятора = 22. То есть 22 —
это не 22 разных места в коде, а 5 мест, учтённых гейтом по адресам инструкций и
контекстам стека: на gcc это `0x10AE0F` (C1), `0x10B599` (C2) и `0x10C8CC`,
`0x10C957`, `0x10CABA` по три раза каждое; на clang та же форма, другие адреса
(`0x10B9F6`, `0x10BEF9` и три адреса `sha2_256_chain` × 3). Разница между
наивным 5 × 2 = 10 и фактическими 22 объясняется этим умножением на контексты, и
в отзыве её надо держать в уме: иначе «22 находки» читаются как 22 независимых
секретных зависирования.

Двойной счёт границы цикла `j < s` у clang — codegen, а не дополнительная
зависимость (формулировка `security.py:228-231`); в артефактах он виден только по
SHAKE-варианту: там 2 правила C3, но 3 адреса `shake_chain` у clang и 2 × 3 у gcc,
отсюда 11 и 8 находок. Для `slhsha2256f` этот эффект не работает — там 3 правила
дают ровно 3 адреса на обоих компиляторах.

### 3.1 Что говорит sealed-гейт

`pq/CT_AUDIT_REWORKED/results/reattribute-20261206/run-20261204-194050/campaign_gate.json`:

| поле | значение |
|---|---|
| `exit_code` / `exit_symbol` | `3` / `MANDATORY_CHECKS_INCOMPLETE` |
| `technical_completion` | `COMPLETE` |
| `mandatory_checks_complete` | `false` |
| `security_verdict` | `PENDING_OWNER_DECISION` |
| `blocking_findings` | `[]` — ни одной `UNSAFE` |
| `infrastructure_failures` | `[]` |
| `pending_owner_decisions` | 41: **22 `slhsha2256f`** + 19 `slhshake256f`, все `strict/sign_keyvar`. По `slhsha2256f` — 11 на gcc + 11 на clang; по SHAKE — 11 на clang и 8 на gcc. Асимметрия объяснима из §3 (у SHAKE два правила C3, clang из них получает три адреса), но проверять её по shipped-коду не нужно: вариант вне релиза |
| `incomplete_mandatory_checks` | 4 строки, и все 4 — `slhshake256f/*/dudect/sign_keyvar` (`INCONCLUSIVE (timeout)` + `COVERAGE_GAP`) |
| `step_verdicts` | 24 шага (2 варианта × 2 компилятора × 3 метода × 2 сценария): 4 `ACCEPTABLE` — это ровно `*/strict/sign_keyvar`, остальные 20 `NEEDS_INVESTIGATION` |
| `mandatory_steps` | 24 |
| `perf_informational` | `PRESENT_BUT_UNUSABLE` (paranoia/счётчики недоступны) |
| `threat_model` | `{"declared": "unspecified", "adjudicated": "slh-public-derivative@1"}` |

Реплицируется в `security_adjudication.json` того же прогона: `status =
"pending-owner-approval"`, `threat_model = "slh-public-derivative@1"`,
`rules_digest = 3435d4e1f2d7d491b2a8acb19120e902923cfe18ca80fcd158a9319d851b4bee`,
`security_provenance_sha256 = 33e4d3f1249438b59661e8854876b170c8f0e371c75717d05e4406af951d7aec`
(совпадает с цитатой в `audits/SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md:45`),
`decided_by = "CT audit assistant, prepared for owner review … (not yet approved)"`.

Два вывода, которые из этой таблицы следуют и которые важны для приёмки:

1. Единственная причина `mandatory_checks_complete = false` — SHAKE-variant. По
   `slhsha2256f` технические проверки complete, `blocking_findings` пуст, и всё,
   что держит вердикт, — неодобренная модель угрозы. Порядок в гейте важен:
   `incomplete` проверяется раньше `pending` (`security.py:1097-1104`), поэтому
   сейчас и показан `exit 3`, а не `exit 6`. После вывода SHAKE за scope по
   пункту 8 директивы `incomplete` пустеет, `blocking_findings` пусты — остаток
   сводится к одному решению владельца, а не к новым замерам
   (замерный остаток по другим алгоритмам — E5 у
   ML-KEM, §4.1 командного листа).
2. `threat_model.declared = "unspecified"` при `adjudicated =
   "slh-public-derivative@1"`: модель принята постфактум, после закрытия
   кампании (об этом пишет и поле `note` в `security_adjudication.json`). Для
   аудитора это означает, что `env.tsv` прогона фиксирует другую декларацию, и
   привязка «вердикт ↔ модель» держится на `rules_digest` +
   `security_provenance_sha256`, а не на записи окружения прогона. Это надо
   перепроверить при независимой верификации, а не считать само собой
   разумеющимся.

Сверка с таблицей вердиктов из отчёта интеграции (`61 запись: 41 ACCEPTABLE +
20 NEEDS_INVESTIGATION, из них 18 NO_LEAK_DETECTED и 2 INCONCLUSIVE`) замкнута:
41 = 22 + 19 из `pending_owner_decisions`, а те 2 `INCONCLUSIVE` — это те же
dudect-шаги `slhshake256f`, то есть ни одно `INCONCLUSIVE` не относится к коду,
который попадает в релиз.

Кооперативные сайты деклассификации (`SLH_CANDIDATE`, `security.py:187-193`) тоже
сверены с нашим кодом и существуют в нём: `slh_dsa.c:309` (`m`), `:502` (`pk`),
`:535` (`pk_root`), `:595` (`pk_fors`), `:638` и `:687` (`R = sig[0,n)`).
**Strict-прогон ни одной из этих меток не снимает**, поэтому находки аргументируются
публичной выводимостью, а не аннотацией.

Что эти находки не покрывают: M2 (операция прервана после записи префикса) и M3
(операция завершилась ошибкой) — кампейн измеряет только завершившиеся вызовы на
корректных ключах, и `ACCEPTABLE` на эти пути не распространяется.

## 4. Что требуется владельцу, чтобы вердикт изменился

1. Пять пунктов решения — `pq/CT_AUDIT_REWORKED/THREAT_MODEL_SLH.md` §7
   (сила наблюдателя M1; точка публикации на возврате `slh_sign` либо явная
   граница release; M2/M3 остаются `NEEDS_INVESTIGATION`; §5-исключения как
   внешняя граница CT-вердикта; и пункт 5 — постановка approval после двух
   SHAKE-шагов, к нему §5 ниже).
2. Экспертные ревью по каждой находке — для релиза это 22 записи
   `slhsha2256f/{gcc,clang}/strict/sign_keyvar/<1..11>` из
   `pending_owner_decisions` (остальные 19 относятся к варианту вне scope, §3.1).
   **Поправка к более ранней формулировке этого документа:** файл
   `security_reviews.json` в каталоге прогона **не отсутствует** — он лежит в обоих
   деревьях ре-атрибуции (`results/reattribute-20261205/` и
   `results/reattribute-20261206/run-20261204-194050/`), 41 запись, SHA-256
   `5fc48a171c041562da327fb925a531e363e092253d51a7b3d9506aff88d1bfe8`, деревья
   дают побайтово идентичный файл. Каждая запись проходит проверки схемы
   `security.py:735-829` (`dependency: "PUBLIC"`, `complete_dataflow: true`,
   `source_witness{path,line,sha256_lf}` с путём `FINAL/…`, `taint_origin{function:
   "ct_provider_fill", creation: "client request"}`,
   `admissibility{proof: "exclusive-public-dataflow", verifier_recomputes: true}`,
   `generalization: "none"`, `scenario: "sign_keyvar"`, `threat_model:
   "slh-public-derivative@1"`), и каждая помечена
   `reviewer_status: "pending-owner-approval"` при
   `reviewer: "CT audit assistant, prepared for owner review from the sealed
   artifacts (not yet approved)"`.
   Значит отсутствие в релизе — не файл, а подпись: ни одна из 41 записей не
   написана экспертом, и одобрять надо содержание каждой находки, а не файл целиком.
3. Установка `approval: "approved"` в `threat_models.json` — акт владельца.
   `security.py:57-59` (`threat_approved()`) читает ровно строку `"approved"`;
   ни один скрипт пакета это поле не выставляет, и правка его кем-то кроме
   владельца была бы подделкой одобрения.
4. **Опасность, которую нужно закрыть до, а не после шага 3.** Код гейта не читает
   `reviewer_status`: `grep` по `security.py` даёт ноль совпадений этого поля, а
   `security.py:971` выставляет `adjudication = "FINAL"` только по
   `threat_approved(self.threat)`. Поэтому если переключить `approval` на
   `"approved"`, не трогая `security_reviews.json`, все 41 находка станут
   `ACCEPTABLE / FINAL` на основании черновиков, автор которых в самом файле написал
   «not yet approved». Единственная проверка, которая этому мешает, — сверка модели,
   объявленной в записях ревью, с моделью адъюдикации (`security.py:510-513`); она
   не про автора и не про подпись. Отдельно: `security_reviews.json` **не входит**
   в `artifacts_sha256` provenance (168 записей, ни одной про ревью; не входят туда
   и `campaign_gate.json` / `security_adjudication.json`), то есть это вход
   адъюдикации, который сам по себе не запечатан — его дайджест надо зафиксировать
   вручную в решении владельца. Практический вывод для приёмки: перед шагом 3 либо
   каждая из 22 релизных записей переписывается/подписывается экспертом, либо
   файл ревью перекладывается в запечатанный вход и явно хешируется в решении
   владельца; молча переключать `approval` на существующих черновиках нельзя.
5. Пересборка вердикта: `report.py` → `security.py capture` → `security.py seal`
   (коды гейта: `0 CLEAN`, `3 MANDATORY_CHECKS_INCOMPLETE`,
   `4 SECURITY_FINDINGS_BLOCKING`, `6 PENDING_OWNER_ADJUDICATION`).

Без шагов 2-4 остаётся ровно то состояние, которое зафиксировано в пакете
аудитору: `INTEGRATED`, CT `CONDITIONAL PASS`, `REPEATABILITY=REPEATED`.

Отдельно про сценарий `keypair`: модель заявлена применимой к `keypair` и
`sign_keyvar`, но в `keypair` не вынесено ни одной находки — все 12 записей
`<impl>/<compiler>/{taint,dudect,strict}/keypair` имеют `kind = NO_FINDING` и
`SECURITY_VERDICT = NEEDS_INVESTIGATION` (ещё 6 `NO_FINDING` — это
`taint`/`dudect` в `sign_keyvar`; вместе они дают те самые 18 из 20
`NEEDS_INVESTIGATION` в таблице 61, остальные 2 — `COVERAGE_GAP` по SHAKE dudect).
Значит одобрение модели не превращает `keypair` в `ACCEPTABLE`: адъюдицировать там
нечего, и это надо читать как «нет оснований для приёма», а не как «проверено
чисто».

## 5. Следствие пункта 8 для этой модели угрозы

Модель `slh-public-derivative@1` в реестре помечена
`"applies_to": ["slhshake256f", "slhsha2256f"]`, а §7.5 предлагает ставить
`approval` только после завершения двух deep-шагов dudect по `slhshake256f`. Для
релиза CryptoLab это противоречие, и его надо разрешить владельцу явно, а не
молча:

* variant, которого нет в продукте, не может быть условием приёмки продукта —
  иначе v1.0 блокируется ядром, которое в него не входит;
* `approval` в текущей схеме не разделяется по реализациям: поле одно на модель,
  значит одобрение модели формально покрывает и `slhshake256f`. Практических
  последствий для собираемой библиотеки нет (для неё аргументированы 22 находки
  на 5 сайтах из §3 и §3.1, и все они про `slhsha2256f`), но владельцу стоит
  решить, что именно оно подписывает: (а) модель как есть, признав охват второй
  реализации неизмеренным,
  (б) версию модели, ограниченную `slhsha2256f`, или (в) оставить `pending` до
  домера SHAKE.

Вариант (б) — это новая версия записи (`version: 2`), а не правка `applies_to`
задним числом. Причина механическая: вердикт привязан к модели полями, которые
пишет `pq/CT_AUDIT_REWORKED/report.py:518-526` —
`adjudicated_threat_model`, `threat_model_family`, `threat_model_version`,
`threat_model_document`, `threat_model_registry_sha256` (SHA-256 всего файла
`threat_models.json`, `security.py:69-73`), `threat_model_approval` и
`threat_model_approved`. Правка `applies_to` меняет и `version`-семантику, и
`threat_model_registry_sha256`, то есть выпущенный вердикт перестаёт ссылаться на
ту модель, при которой он был адъюдицирован. Тихая замена охвата задним числом
сделала бы вердикт несопоставимым с его собственной доказательной базой.

Ни один из вариантов не меняет §3: для shipped-кода находки измерены.

## 6. Чего этот документ не утверждает

* не `VERIFIED`: `VERIFIED` присваивает независимый проверяющий, не автор кода;
* не constant-time как свойство библиотеки: CT заявлен по одной реализации в
  измеренных сценариях `keypair`/`sign_keyvar` (см. строку статуса
  `audits/handover-2026-12-08/00-HANDOVER.md` §6);
* не распространяется на M2/M3, физические атаки, power/EM, атаки по содержимому
  кэша, сетевой тайминг, восстановление ключа и на стойкость SLH-DSA как схемы
  (`THREAT_MODEL_SLH.md` §5);
* не содержит решения по `ML-DSA` (`NEEDS_INVESTIGATION`, программа E4–E8) и по
  experiment E5 для ML-KEM — они in-scope и описаны в
  `audits/DEBIAN-COMMAND-SHEET-2026-12-08.md` §4.1.

## 7. Что проверить аудитору

```sh
cd H:/code/Projects/CryptoLab
ctest -R slh --output-on-failure
grep -n "slh_sign(sig" src/adapters/slhdsa256f.c
sed -n '604,645p' src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_dsa.c
sed -n '175,221p' src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_sha2.c
ls src/kernels/slh-dsa-sha2-256f/slhdsa-c/          # slh_shake.c нет
python tests/check_kernel_integrity.py              # ядро байт-в-байт против baseline
grep -nE "^ *(if) .*\(\(vi\[i\] >> j\)" src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_dsa.c
```

Последняя проверка и есть смысл §3: сайт C1 существует в том байт-содержимом,
которое собирается, а не только в дереве CT-кампании.

## 8. Итог

Пункт 9 закрыт подготовленной частью: pure-интерфейс FIPS 205 по
`slh-dsa-sha2-256f` проверен живым прогоном против векторов NIST v1.1.0.43 с
кросс-отклонением internal-интерфейса, пять сайтов находок сверены построчно с
shipped-ядром, кооперативные аннотации не использованы как доказательство, а
пакет для адъюдикации собран с явным указанием того, что решает владелец и чего
этот документ не утверждает. Открытым остаётся само решение по
`slh-public-derivative@1` (§4, §5) — это акт владельца, а не результат скрипта.
