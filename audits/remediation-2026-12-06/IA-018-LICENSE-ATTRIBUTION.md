# IA-018 — Лицензионная атрибуция HACL не соответствовала импортированным байтам

## 1. Находка и что она на самом деле утверждает

`12-FINDINGS-REGISTER.md:210–223` (P2, PROVEN): и `THIRD_PARTY_NOTICES.md:119`,
и `src/foundation/upstream/hacl/FOUNDATION_MANIFEST.json` описывали импорт как
`Apache-2.0 WITH LLVM-exception`. Аудитор говорит, что в дереве этого нет:
KaRaMeL-выход несёт MIT-grant, `krml` — «Apache 2.0 and MIT», а приложенный
`LICENSE` — чистый Apache-2.0 без исключения. Это находка про метаданные
поставки, а не про код: криптографическая корректность HACL-обёрток здесь ни при
чем, и переносить формулировку с BLAKE3 (где `LICENSE_A2LLVM` действительно
содержит текст исключения) нельзя.

## 2. Проверка фактов, прежде чем что-либо править

Сверка по байтам импорта (скрипт обхода, только чтение; результат —
`controls/ia018/license-survey.txt` и `controls/ia018/hacl-header-census.txt`; всего 36 записанных файлов = 25 + 10 + `LICENSE`):

| Что | Число файлов | Что в тексте заголовка |
|---|---|---|
| `Hacl_*.c`, `Hacl_*.h`, `Hacl_Spec.h`, `Hacl_Streaming_Types.h` | 25 | полный MIT grant (`/* MIT License … INRIA, CMU and Microsoft Corporation … */`) |
| `krml/internal/*.h` | 10 | `Licensed under the Apache 2.0 and MIT Licenses.` |
| `LICENSE` | 1 | стандартный текст Apache-2.0 |
| файлы с текстом LLVM-exception | 0 | `grep -rli llvm` в компоненте до правки находил только сам `FOUNDATION_MANIFEST.json`, то есть только утверждение |

Находка подтверждена независимо, включая деталь аудитора: исключение не
встречается нигде, кроме описания.

## 3. Исправление

Три правки, все в собственных метаданных CryptoLab; ни один upstream-файл не
редактировался и не переписывался:

1. `src/foundation/upstream/hacl/FOUNDATION_MANIFEST.json`, поле `license` —
   теперь описывает MIT для KaRaMeL-выхода и Apache-2.0/MIT для `krml`-заголовков
   и явно говорит, что импорт не даёт никакого исключения. Одно изменённое слово
   в diff (:9); schema RD-14 не тронут, новых полей нет.
2. `THIRD_PARTY_NOTICES.md:119` — строка HACL* в таблице компонентов.
3. `audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` — сам отчёт не
   переписывался (это датированный артефакт этапа интеграции), под неверной
   строкой добавлена датированная заметка об исправлении со ссылкой на IA-018.

Гейт, который не даст утверждению вернуться: `tests/verify_foundation.py`
проверяет форму `WITH <exception>` в поле `license` по тексту самого импорта
(`EXCEPTION_CLAIM` рядом с `ASM_EXT`, хелпер `license_grant_problems`, вызывается
из `check_manifest` после сверки дайджестов файлов). Логика выбрана узкой
намеренно: SPDX-исключение — это обещание дополнительного разрешения, которого в
представленном grant нет, и оно доказуемо по наличию текста исключения; спорить о
названиях лицензий по подстроке было бы хуже (см. §5).

## 4. Доказательство

| Проверка | Результат |
|---|---|
| `verify_foundation.py` на дереве с исправленным правилом и старой метаданной | rc=1, `FOUNDATION_PROBLEM hacl: LICENSE CLAIM UNSUPPORTED … never state llvm, exception` (`controls/ia018/license-claim-before-fix.txt`) |
| то же после правки `license` | rc=0, `checked 13 foundation components, 170 pinned files, problems: 0` (`controls/ia018/license-claim-after-fix.txt`) |
| `verify_foundation.py --selftest` | новые контроли `PASS control: unsupported license exception caught` и `PASS control: evidenced license exception accepted` (двусторонний: правило нельзя обойти, удалив утверждение) |
| Survey по всем 13 манифестам | 0 строк `EXCEPTION CLAIM WITHOUT TEXT`; blake3 и siphash с `WITH LLVM-exception` подтверждены текстом `LICENSE_A2LLVM` |
| Ядра и upstream-байты | `check_kernel_integrity` без изменений требований; `git status` по `src/foundation/upstream/**` показывает только изменённый `FOUNDATION_MANIFEST.json` HACL |

## 5. Что осталось и почему не сделано

- Правильность атрибуции остальных компонентов проверена тем же survey, но
  гейт намеренно покрывает только форму `WITH`. Строки вида
  `informational: no MIT word in the import text` для bearssl, rapidhash и
  siphash — артефакт поиска по слову, а не ошибка метаданных: у BearSSL и
  rapidhash разрешительный текст без букв MIT, у siphash MIT лежит в имени файла
  `LICENSE_MIT`. Делать из этого правило значило бы либо расширять allowlist,
  либо красный FAIL на корректных данных.
- Какой именно grant предлагается downstream для мультилицензионных
  компонентов (HACL: MIT vs Apache-2.0 AND MIT; argon2, blake3, siphash) —
  юридическое решение, а не техническое: OQ-9.
- Юридическая проверка формулировок специалистом не выполнялась; в аудите она
  прямо названа условием при неопределённости.
- Заметка в отчёте 2026-12-05 — компромисс между «не переписывать датированный
  документ» и «не оставлять ложное утверждение без пометки»; если владелец
  предпочитает правку таблицы в самом отчёте, это отдельное решение.
