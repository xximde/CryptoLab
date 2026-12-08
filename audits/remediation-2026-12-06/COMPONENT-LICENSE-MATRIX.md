# OQ-9: лицензионная матрица компонентов (APPROVED 2026-12-05)

Статус: матрица составлена и сверена с фактическими файлами. Четыре
однозначно неверных элемента собственной metadata исправлены (§8); одна
юридическая неоднозначность зафиксирована как вопрос владельцу (§11).

Метод и его границы: каждый пункт матрицы выверен по фактическим текстам в
репозитории — файлам LICENSE/COPYING, заголовкам импортированных файлов
(SPDX-перепись, census по каждому дереву) и манифестам. Ключевые цитаты
приведены дословно. Поисковые пути (grep по SPDX/ключевым словам) использовались
как указатель, а не как доказательство: каждый вывод подтверждён чтением
фактического текста гранта. Это не юридическое заключение; спорные места
переданы владельцу, не интерпретированы молча.

## §1. Сводная матрица

Тип квалификации: **OR** = получатель выбирает одну лицензию из набора (SPDX OR);
**AND** = условия нескольких лицензий должны выполняться одновременно;
**незав.** = независимые лицензии разных файлов одного компонента (не грант
выбора); **exception** = лицензионное исключение (LLVM-exception) или per-file
отклонение от лицензии компонента. Наличие двух license-файлов НЕ принималось
за dual-grant автоматически: grant фиксируется только там, где текст прямо
даёт выбор получателю (для каждого пункта ниже указано, где текст такого
выбора читается).

### 1.1. PQ-ядра (всегда в библиотеке)

| компонент | пин | лицензия upstream-репозитория | лицензия импортированных файлов (по факту) | тип | in-repo notice | install-артефакт |
|---|---|---|---|---|---|---|
| mlkem1024 (mlkem-native, форк public-domain Kyber) | FINAL-дерево аудиторского каталога; git-пин в EXTRACTION_MANIFEST отсутствует (известный provenance-gap, см. NOTICES) | Apache-2.0 OR ISC OR MIT — «All source code in mlkem/* and dev/* is licensed under your choice…» (LICENSE, все три текста внизу файла) | 32 код-файла, все без исключения `SPDX-License-Identifier: Apache-2.0 OR ISC OR MIT` (исправка 2026-12-08: прежняя клетка «голый Apache-2.0» получена обрезкой grep-шаблона на первом имени лицензии, `sort -u` по всем SPDX-строкам дерева даёт тригра́нтовый вариант) | OR (repo и per-file совпадают) | `src/kernels/mlkem1024/LICENSE` | `third-party/kernels/mlkem1024/LICENSE` |
| mldsa87 (mldsa-native, форк public-domain Dilithium) | тот же provenance-gap | Apache-2.0 OR ISC OR MIT («All new files and all files derived… are made available under…», тексты внизу); test/notrandombytes — LicenseRef-PD-hp OR CC0-1.0 OR 0BSD OR MIT-0 OR MIT; proofs/* — прочие; не импортированы | 33 код-файла, все `SPDX-License-Identifier: Apache-2.0 OR ISC OR MIT` (та же исправка 2026-12-08, что и для mlkem1024); LICENSE прямо говорит: per-file SPDX определяет применимые условия | OR (repo и per-file совпадают) | `src/kernels/mldsa87/LICENSE` | `third-party/kernels/mldsa87/LICENSE` |
| sntrup1277 (libntruprime 20260717 / ntruprime-20201007) | тот же provenance-gap | Public domain: «were submitted to NIST as public-domain software (the files carry no copyright or license restrictions)»; клей/тест-файлы пакета — «placed in the public domain» (хвост LICENSE) | 101 файл (97 C-файлов; SPDX отсутствует у всех — согласуется с public domain); никаких ограничений; 3 патч-манифеста CryptoLab — не upstream | public domain (не CC0 — текста CC0 в дереве нет) | `src/kernels/sntrup1277/LICENSE` | `third-party/kernels/sntrup1277/LICENSE` |
| slh-dsa-sha2-256f (slhdsa-c @ pq-code-package) | `dbfe42e6b0268ba31d568166550ee5bffa3be67d` (EXTRACTION_MANIFEST.provenance) | лицензия repo-репозитория шире; для импорта значимы per-file гранты | 12 код-файлов, все `SPDX-License-Identifier: Apache-2.0 OR ISC OR MIT` (проверено по каждому файлу); bundled `LICENSE` воспроизводит ТОЛЬКО текст ISC | OR per-file; тексты Apache-2.0/MIT в дерево не импортированы (см. §11-2) | `src/kernels/slh-dsa-sha2-256f/slhdsa-c/LICENSE` (ISC) | `third-party/kernels/slh-dsa-sha2-256f/slhdsa-c/LICENSE` |

### 1.2. Foundation-компоненты (линкуются при CRYPTO_FOUNDATION=ON)

| компонент | пин | лицензия upstream-репозитория | лицензия импортированных файлов (по факту) | тип | in-repo notice |
|---|---|---|---|---|---|
| HACL* (`f557259007db9933442dde10aa995c1b00bd3446`) | dist/gcc-compatible | MIT для `Hacl_*.c/h` (полный MIT-грант в каждом заголовке; 25 файлов) + «Licensed under the Apache 2.0 and MIT Licenses.» для `krml/internal` (10 файлов); bundled LICENSE = текст Apache-2.0, LLVM-exception НЕ грантирует (исправлено при IA-018) | Незав. по группам файлов; квалификация фразы krml — вопрос владельцу (§11-1) | 25×MIT + 10×«Apache 2.0 and MIT» | `src/foundation/upstream/hacl/LICENSE` |
| XKCP (`d789b57c26dd7d5f628f7527c2bd006bc33b6a93`) | по коммиту (нет тегов) | CC0/public domain + per-file exceptions | 12 файлов с CC0-waiver в заголовке («To the extent possible under law, the implementer has waived all copyright…»); **per-file override: `brg_endian.h` — Gladman, «LICENSE TERMS» из 3 условий (BSD-3-Clause-форма), Copyright (c) 1998-2008 Brian Gladman** | exception (1 файл BSD-3-форма) + 12×CC0 | `src/foundation/upstream/xkcp/LICENSE` (redistribution notice XKCP) |
| BearSSL (release 0.6, tarball-pinned) | архив `bearssl-0.6.tar.gz`, SHA-256/512 в NOTICES | MIT (Thomas Pornin, LICENSE.txt) | 25 код-файлов; все 25 несут MIT-грант Pornin в собственном заголовке (2016/2017/2018) | MIT | `src/foundation/upstream/bearssl/LICENSE.txt` |
| BLAKE2 (`ed1974ea83433eba7b2d95c5dcd9ac33cb847913`) | по коммиту | repo COPYING = CC0-1.0 | 4 файла; каждый заголовок: «You may use this under the terms of the CC0, the OpenSSL Licence, or the Apache Public License 2.0, at your option» — три опции per-file; используем CC0 | OR per-file (CC0 / OpenSSL / Apache-2.0); relying grant = CC0 | `src/foundation/upstream/blake2/COPYING` |
| BLAKE3 (`3d2992d47ca48a023da9f20dd458d1dadc3ab895`, C 1.8.9) | по коммиту | tri-licensed | 4 код-файла БЕЗ лицензионных заголовков — грант только через импортированные тексты: `LICENSE_CC0` (CC0-1.0), `LICENSE_A2` (Apache-2.0), `LICENSE_A2LLVM` (Apache-2.0 WITH LLVM-exception, текст «LLVM Exceptions to the Apache 2.0 License» в файле) | OR с exception-вариантом; грант держится на файловой тройке, не на заголовках | `LICENSE_CC0`, `LICENSE_A2`, `LICENSE_A2LLVM` |
| SipHash (`32d067603b93b47828700880649198e0bfbbcffa`) | по коммиту | tri-licensed (README upstream) | 2 код-файла; заголовки несут CC0-waiver («To the extent possible under law, the author(s) have dedicated all copyright…»); плюс тексты `LICENSE_MIT` (Copyright 2012-2024 JP Aumasson), `LICENSE_CC0`, `LICENSE_A2LLVM` | OR per-file (CC0 / MIT / Apache-2.0+LLVM-exc) | `LICENSE_MIT`, `LICENSE_CC0`, `LICENSE_A2LLVM` |
| Ascon (`446347f21b209f3921c65ece70027c366cbe1693`) | по коммиту | CC0-1.0 | 9 код-файлов без лицензионных заголовков; грант через `LICENSE` (CC0 1.0 Universal) | CC0 | `src/foundation/upstream/ascon/LICENSE` |
| Argon2 (`f57e61e19229e23c4445b85494dbf7c07de721cb`) | по коммиту | CC0 OR Apache-2.0 (LICENSE — оба текста) | 12 код-файлов; каждый заголовок: «You may use this work under the terms of a Creative Commons CC0 1.0 License/Waiver or the Apache Public License 2.0, at your option» | OR per-file (CC0 / Apache-2.0) | `src/foundation/upstream/argon2/LICENSE` |
| AEGIS / aegis-bitsliced (`1ac46c4868b749d67221ef8bc76977705a333389`) | полный SHA коммита (без тегов, owner-требование 4 RD-5) | MIT (Copyright (c) 2024-2026 Frank Denis) | 9 код-файлов без лицензионных заголовков; грант через bundled `LICENSE` (MIT) | MIT | `src/foundation/upstream/aegis/LICENSE` |
| libsodium / XChaCha20 (`77e1ce5d6dee871c49ef211222ba18ef0c486bda`) | master после 1.0.22 (ChangeLog 1.0.22, libtool 26.4); см. NOTICES о двух несовпадающих тарболах — привязка по git hash-object путей | ISC | 30 код-файлов; **per-file override: `src/libsodium/crypto_stream/chacha20/ref/chacha20_ref.c` — «Public domain.» (ref-код DJB)**; остальные без заголовков, грант через bundled `LICENSE` (ISC) | exception (1 файл public domain) + ISC | `src/foundation/upstream/libsodium/LICENSE` |
| xxHash (`c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0`, v0.8.4) | тег + тарбол | BSD-2-Clause для библиотечных файлов; `cli/` — GPLv2 на этом коммите (не импортирован) | 2 файла (xxhash.c/h); заголовки несут полный BSD-2-грант Yann Collet | BSD-2-Clause | `src/foundation/upstream/xxhash/LICENSE` |
| rapidhash (`bc4b4baa48a15ff52ff4725e1ccdcda62815221c`, rapidhash_v3) | тег + тарбол; RD-9 запрещает подмену HEAD | MIT-форма (Copyright (C) 2025 Nicolas De Carli), без требования атрибуции в бинарях сверх обычного | 1 файл; заголовок несёт тот же грант | MIT-форма | `src/foundation/upstream/rapidhash/LICENSE` |
| libcrc (`7719e2112a9a960b1bba130d02bebdf58e8701f1`, v2.0-34-g7719e21) | по коммиту | MIT (LICENSE, Copyright (c) 1999-2016 Lammert Bies) | 5 код-файлов; каждый несёт «This file is licensed under the MIT License as stated below» + granт в самом файле (копирайты 1999-2018) | MIT | `src/foundation/upstream/libcrc/LICENSE` |

libcrc — development-time tooling, в библиотеку не входит (RD-7): в install-SDK
его LICENSE попадает только при CRYPTO_FOUNDATION=ON вместе с деревом.

## §2. Test-only импорты (никогда не линкуются, D-3)

| компонент | пин | лицензия | где текст |
|---|---|---|---|
| Monocypher (оракул) | `ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f` (CHANGELOG 4.0.3) | dual 2-clause BSD OR CC0-1.0 (ORACLE_MANIFEST.json, LICENCE.md reproduced verbatim) | `tests/oracle/monocypher/` |
| XZ / crc64 (оракул crc64-xz) | `4ff438ec456af147cd881dc2e168c7d555ef5b51` (5.8.2beta, master) | 0BSD (`COPYING.0BSD`); upstream также предлагает Apache-2.0 OR GPL-2.0+ для этих файлов — не полагаемся; `check.h` — собственный файл CryptoLab (`upstream_path: null`) | `tests/oracle/xz-crc64/` |
| libsodium AEGIS-256 (оракул) | `77e1ce5d6dee871c49ef211222ba18ef0c486bda` | ISC (тот же пин, что и компонент XChaCha20; `LICENSE` 18 строк импортирован) | `tests/oracle/libsodium-aegis/` |

Test-цели не входят в `install()` (см. комментарий CMakeLists.txt:795-805 и
гейт `check_install_sdk`), поэтому лицензии оракулов в SDK не поставляются и
в THIRD_PARTY_NOTICES перечислены для полноты позиции, а не как поставка.

## §3. Тестовые данные — стандарты (не код)

`tests/foundation/data/`: RFC 10032 (extract A.3) и
draft-irtf-cfrg-xchacha-03 (полный текст). IETF-документы: «Copyright (c) …
IETF Trust…», использование разрешено положениями BCP 78 и IETF Trust's Legal
Provisions Relating to IETF Documents. Не компилируются, не линкуются, не
поставляются в SDK.

## §4. Квалификация по типам SPDX

| случай | компоненты |
|---|---|
| SPDX OR (выбор получателя, грант прямо в тексте) | mlkem1024 и mldsa87 (repo-грант; файлы — Apache-2.0), slhdsa-c per-file `Apache-2.0 OR ISC OR MIT`, BLAKE2 per-file (CC0/OpenSSL/Apache-2.0), BLAKE3 (CC0/A2/A2+LLVM-exc), SipHash (CC0/MIT/A2+LLVM-exc), Argon2 (CC0/Apache-2.0) |
| независимые лицензии разных файлов (НЕ грант выбора) | HACL*: 25 файлов MIT + 10 файлов krml/internal с фразой «Apache 2.0 and MIT»; per-file overrides внутри компонента: XKCP `brg_endian.h` (Gladman BSD-3-форма), libsodium `chacha20_ref.c` (public domain) |
| exception | BLAKE3 `LICENSE_A2LLVM` — Apache-2.0 WITH LLVM-exception (текст исключения в файле); это вариант выбора, не «исключение из обязательств» |
| public domain (не SPDX-грант) | sntrup1277 (весь компонент); libsodium `chacha20_ref.c` (per-file) |
| BSD-семейство | xxHash BSD-2; BearSSL MIT-форма Pornin; rapidhash MIT-форма; libcrc MIT; Monocypher 2-clause BSD (OR CC0); XZ 0BSD |
| CC0 как основной грант | XKCP (12 файлов), Ascon, BLAKE2 (relying), SipHash (per-file waiver) |
| Apache-2.0 тексты как bundled license | HACL* (bundled LICENSE = Apache-2.0), mldsa87/mlkem1024 (внизу LICENSE), BLAKE3 `LICENSE_A2`, SipHash `LICENSE_A2LLVM`, Argon2 `LICENSE` |

«Два license-файла = dual-grant» ни разу не принято: например, у blake2 в
дереве один COPYING (CC0), но настоящий dual/tri-грант читается в заголовках
файлов; у blake3 наоборот — три файла текстов, грант выбора зафиксирован
upstream README/структурой, а в самих код-файлах заголовков нет.

## §5. Условия ре-дистрибуции (сводно, по типам грантов в матрице)

| тип гранта | source re-distribution | binary re-distribution | патенты |
|---|---|---|---|
| MIT / ISC / MIT-форма / 0BSD / BSD-2 / BSD-3-форма (Gladman) | сохранить copyright + permission notice во всех копиях; Gladman-форма: в source — три пункта его «LICENSE TERMS», в binary — копирайт+условия в документации; имя держателя не использовать для одобрения продуктов без письменного согласия | то же; BSD-2/3 и MIT — ограничение ответственности | явного патентного гранта нет (кроме xchacha20_ref.c — public domain) |
| Apache-2.0 | копия License, NOTICE-правила, пометка изменений (§4b), attribution (§4c-d) | то же | явный патентный грант (§3), terminate при иске (§3) |
| CC0-1.0 | отказ от авторских прав, attribution не требуется | то же | отказ (кроме патентных претензий самих авторов — стандартный текст CC0) |
| Apache-2.0 WITH LLVM-exception | как Apache-2.0 + исключение для производных компиляторного llvm-project | как Apache-2.0 + исключение | как Apache-2.0 |
| Public domain | никаких условий | никаких условий | нет |
| IETF (BCP 78) | только тестовые данные, ре-дистрибуция кода не затрагивается | — | — |

Итог для SDK: ре-дистрибуция установочного дерева выполняет все условия,
потому что (а) каждый компонентский LICENSE-файл ставится рядом
(third-party/…), (б) THIRD_PARTY_NOTICES.md перечисляет компоненты и пины,
(в) Apache-компоненты не несут NOTICE-файлов upstream в импортированных
наборах (проверено: NOTICE-файлов нет ни в одном импорте).

## §6. Install-артефакты (что реально уходит в SDK)

`CMakeLists.txt:807-818`:
- всегда: `LICENSE` (Apache-2.0 CryptoLab) + `THIRD_PARTY_NOTICES.md` → `docdir`;
- всегда: `third-party/kernels/**` — все LICENSE/COPYING ядра (4 файла);
- при `CRYPTO_FOUNDATION=ON`: `third-party/upstream/**` — все LICENSE*/COPYING*
  Foundation (15 файлов: 13 компонентов; blake3 ×3, siphash ×3, blake2 = COPYING).
Полнота множества проверяется гейтом `tests/check_install_sdk.py`
(13 проверок Foundation-ON / 12 OFF; файлы с «test» в имени отвергаются).
Соответствие документ ↔ матрица: каждый лицензионный файл, перечисленный в
§1, физически существует в дереве и попадает в SDK по паттерну.

## §7. Сверка согласованности (пункт «Результат»)

| источник | состояние | действие |
|---|---|---|
| FOUNDATION_MANIFEST.json ×13 | поля license/revision/url совпадают с фактическими текстами (§1.2); hacl — AND-фраза передана дословно; blake3 — tri; argon2 — dual CC0/A2 | без изменений |
| ORACLE_MANIFEST.json ×3 | monocypher dual BSD/CC0; xz 0BSD (+ задокументированные альтернативы); libsodium-aegis ISC | без изменений |
| THIRD_PARTY_NOTICES.md | 4 ошибки исправлены (§8); в остальном согласован | §8 |
| README.md §Licensing | согласован: указывает на NOTICES и in-repo notices; отдельной лицензии не декларирует | без изменений |
| install SDK | множество лицензионных файлов соответствует NOTICES после правок (все правки — текстовые, множество файлов не меняли) | без изменений |
| integration reports (audits/FOUNDATION-…) | RD-5/RD-6 отчёты цитируют лицензии в согласии с манифестами; расхождений с §1 не найдено | без изменений |
| provenance records | EXTRACTION_MANIFEST `provenance/slh-dsa-sha2-256f/license = "Apache-2.0 OR ISC OR MIT"` — корректно для per-file SPDX slhdsa-c; provenance-gap трёх ядер (нет git-пина) уже задокументирован в NOTICES | без изменений |
| FOUNDATION_MANIFEST (blake2) | manifest прямо говорит «we record the CC0 grant» при tri-option заголовках — согласовано с §1.2 | без изменений |

## §8. Исправления собственной metadata (выполнены, до/после)

1. **THIRD_PARTY_NOTICES.md, sntrup1277**: «Public domain / CC0» → «Public
   domain (…; no CC0 text exists for this kernel)». Основание: grep по LICENSE
   даёт 0 вхождений «CC0»; public domain и CC0 — разные инструменты, подмена
   квалификации.
2. **THIRD_PARTY_NOTICES.md, mldsa87**: «Apache-2.0» → «Apache-2.0 OR ISC OR
   MIT (repo-grant, тексты внизу LICENSE); импортированные файлы несут per-file
   SPDX Apache-2.0». Основание: строка сужала repo-грант до одной лицензии,
   что не соответствует тексту LICENSE.
3. **THIRD_PARTY_NOTICES.md, BLAKE3**: «CC0 / Apache-2.0 (dual)» → tri-лицензия
   с LLVM-exception вариантом. Основание: в дереве три license-файла,
   LICENSE_A2LLVM содержит «LLVM Exceptions to the Apache 2.0 License»;
   манифест фиксировал tri, NOTICES — dual.
4. **THIRD_PARTY_NOTICES.md, BLAKE2**: «CC0 1.0» → «CC0 1.0 (the relied-on
   grant…)». Основание: заголовки файлов дают три опции; строка молча
   сужала грант до одной опции.

Оригинальные лицензионные заголовки и тексты upstream не изменялись (правки
только в собственном THIRD_PARTY_NOTICES.md).

## §9. Вопросы владельцу (неоднозначные квалификации)

1. **HACL* krml/internal (10 файлов)**. Точный текст в каждом файле:
   `Licensed under the Apache 2.0 and MIT Licenses.` — без слова «dual».
   Два прочтения: (а) dual-license, получатель выбирает (OR) — стандартное
   прочтение фразы KaRaMeL/HACL*-дистрибутивов; (б) одновременное действие
   обеих лицензий (AND) — формально читается из конъюнкции «and». Позиция
   CryptoLab: грант используется как OR (в манифесте: «Apache-2.0/MIT»);
   риск нулевой в обоих прочтениях, поскольку обе лицензии разрешают
   ре-дистрибуцию и сохранение notices уже обеспечено. Требует явной
   квалификации владельца; НЕ исправлялось молча.
2. **slhdsa-c: per-file SPDX предлагает Apache-2.0 OR ISC OR MIT, но
   bundled LICENSE воспроизводит только текст ISC.** Получатель, выбирающий
   Apache-2.0/MIT, найдёт тексты в upstream-репозитории, но не в поставке.
   Варианты: (а) оставить как есть (выбор ISC всегда доступен, грант
   состоятелен); (б) добавить тексты Apache/MIT в `slh-dsa-sha2-256f/slhdsa-c/`
   — но это дополнение дерева ядра, требующее обновления EXTRACTION_MANIFEST
   и решения о непервичном файле. Решение не принято молча.
3. **mlkem1024/mldsa87: repo-грант tri-license, все импортированные файлы
   Apache-2.0 по SPDX.** Предлагаемый downstream-grant для поставки —
   вопрос владельца: (а) перечислять repo-грант целиком (как сделано в
   NOTICES после §8), или (б) декларировать только фактически
   применимую к файлам Apache-2.0. Текущее состояние — вариант (а).
   (Посылка «файлы Apache-2.0» ошибочна — см. исправку §1 и §9.1-3.)

### §9.1 Разрешение вопросов решением D4 (2026-12-08)

Владелец утвердил консервативную лицензионную политику (D4,
`audits/OWNER-DECISIONS-FINAL-2026-12-08.md`). Применение:

1. **krml/internal** — complies with BOTH readings: оба текста
   (Apache-2.0 — байт-в-байт из импортированного HACL* `LICENSE`; MIT —
   грант-текст из заголовков импортированного кода) разложены в
   `licenses/upstream/krml/` с README, фиксирующим позицию. Дерево HACL*
   не тронуто.
2. **slhdsa-c** — выбран и задокументирован ISC-grant (вариант (а) +
   запись): `licenses/upstream/slhdsa-c/README.md`; ядро не правится,
   EXTRACTION_MANIFEST не расширяется (вариант (б) отклонён как затрагивающий
   дерево ядра без необходимости для выбранной ветви).
3. **mlkem1024/mldsa87** — вопрос снимается после сверки фактов: per-file
   SPDX = репозиторный три-grant (32/33 файла, `OR ISC OR MIT`), противоречия
   «файлы уже Apache-only» больше нет; NOTICES-формулировка варианта (а)
   сохранена и дополнена переписью. Юридическая квалификация (выбор ветви при
   перелицензировании downstream) остаётся за получателем; CryptoLab ничего не
   сужает молча.

Артефакты: `licenses/` (новый каталог), `THIRD_PARTY_NOTICES.md` (строки
§1/§HACL), install-правила `CMakeLists.txt` + гейт `check_install_sdk`
(addenda: 4 файла при Foundation ON, 1 при OFF, байт-сверка включена,
прогнано 2026-12-08: checks=15/14, fails=0). Ядра не изменялись:
`check_kernel_integrity` 188 файлов OK, `verify_sha256` mismatches 0.

## §10. Ограничения и раскрытия

1. Матрица фиксирует лицензионную позицию импортированных байтов, не «всего
   upstream-репозитория»: у mlkem1024/mldsa87/slhdsa-c лицензии test/,
   proofs/, examples/ и cli/ описаны в их LICENSE, но эти пути не
   импортированы.
2. Проверка «каждый импортированный файл несёт заявленный грант» выполнена
   переписью заголовков/SPDX по каждому дереву; для компонентов без
   per-file заголовков (aegis, ascon, blake3, libsodium — кроме отмеченного
   override) грант держится исключительно на bundled license-файле: это
   задокументировано как свойство позиции, а не как полноценное
   доказательство соответствия.
3.BearSSL не имеет git-пина — привязка тарболом с SHA-256/512 (pkgsrc-сверка);
   соответствующий provenance-gap трёх ядер задокументирован в NOTICES и
   здесь не пересматривался (вопрос trust-lock, отчёт Foundation §19).
4. Юридическая квалификация владельцем не проводилась: §9 содержит вопросы,
   не ответы. Матрица не является юридическим заключением.
5. NF-классификация находок OQ-9: исправления §8 отнесены к metadata-дефектам
   собственной документации; новые номера IA не присвоены (реестр аудита не
   расширяется без решения).

## §11. Файлы

| файл | роль |
|---|---|
| `audits/remediation-2026-12-06/COMPONENT-LICENSE-MATRIX.md` | этот документ |
| `THIRD_PARTY_NOTICES.md` | 4 правки по §8 |
| `src/kernels/EXTRACTION_MANIFEST.json` | provenance SLH (проверен, не менялся) |
| `src/foundation/upstream/*/FOUNDATION_MANIFEST.json` | источники §1.2 (не менялись) |
| `tests/oracle/*/ORACLE_MANIFEST.json` | источники §2 (не менялись) |
| `CMakeLists.txt:807-818` | install-правила (не менялись) |
| `tests/check_install_sdk.py` | гейт полноты SDK (не менялся) |


