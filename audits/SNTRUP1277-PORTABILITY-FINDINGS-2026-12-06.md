# SNTRUP1277: разбор 1 140 находок гейта `check_portability`

Дата: 2026-12-06. Режим: read-only расследование (решение владельца, пункт 7). Дерево:
`H:\code\Projects\CryptoLab`, ветка `main`, HEAD `70f612b`. Ничего в репозитории не
изменено: `src/kernels/**` и `tests/**` не тронуты, коммитов нет. Артефакты — только в
`.scratch/g4/sntrup/` (создан этим расследованием) и этот файл. Заголовок описывает
момент расследования: после него `tests/check_portability.py` изменён решениями
владельца 1 и 6 (счётчик закрытия и preflight свежести), а раздел 7 добавлен
пересчётом на уже изменённом гейте; `src/kernels/**` по-прежнему не тронут.

## Итог одной строкой

**1 140 находок — это не 1 140 нарушений и не ложные срабатывания.** Это 200 уникальных
x86-64 asm-сайтов в 8 cryptoint-заголовках, повторённых выводом 45 раз по числу трансляцион-
ных единиц, которые эти заголовки включают. Все 200 истинны на препроцессорном уровне; до
машинного кода библиотеки доходят **12** из них. Главное новое обстоятельство: вариант
«просто добавить `-D__FILC__`», описанный в `audits/D8-PORTABILITY-GATE-2026-12-05.md:122-124`
и `README.md:37-38` как готовый, **компонует нерабочую библиотеку** — 15 undef-ссылок на
`ntruprime_*_optblocker`, которым нет определений нигде в дереве.

Числа этого абзаца подтверждены независимым пересчётом основной сессии (раздел 7):
1 140 находок, 200 уникальных сайтов, распределение по восьми заголовкам и
11 единиц с 15 undef-ссылками под `-D__FILC__` воспроизведены тем же гейтом и той
же переписью объектов на том же дереве. Разбор эмиссии в машинный код (12 сайтов)
разделом 7 не перепроверялся.

---

## 1. Что проверяли и чем

### 1.1 Предмет

`tests/check_portability.py` — гейт клаузы D-8 (редакция владельца 2026-12-05, `AGENTS.md`).
Он препроцессит каждую единицу из `compile_commands.json` реальными флагами сборки, атрибути-
рует строки по маркерам `# N "file"` и ищет не-портативные конструкции только в строках,
отнесённых к `IMPORTED`-корням (`src/kernels/**`, `src/foundation/upstream/**`). Второй слой
— объектный (`objdump -d -t` по предметам библиотеки).

### 1.2 Инструменты (одна команда, вывод дословно)

```
F:/System/mingw64/bin/gcc.exe --version | head -1; F:/System/LLVM/bin/clang.exe --version | head -1; \
F:/System/mingw64/bin/objdump.exe --version | head -1; F:/System/Python/python.exe -V; git rev-parse --short HEAD
```
```
gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0
clang version 23.1.5 (https://github.com/llvm/llvm-project 392dfff97d29b59d77e5cac6d4b6ef2585fe7117)
GNU objdump (Binutils for MinGW-W64 x86_64, built by Brecht Sanders, r1) 2.47.20260726
Python 3.14.4
70f612b
```

### 1.3 Точная команда гейта

Взята из `build-found/CTestTestfile.cmake` (регистрация — `CMakeLists.txt:1089`):

```
F:/System/Python/python.exe H:/code/Projects/CryptoLab/tests/check_portability.py \
  H:/code/Projects/CryptoLab/build-found --objdump F:/System/mingw64/bin/objdump.exe
```

Вывод целиком: `.scratch/g4/sntrup/gate_found.txt` (193 626 байт, 1 143 строки: 2 `NOTE`,
1 140 `PORTABILITY_PROBLEM`, 1 сводная). Код возврата — 1.

### 1.4 Оговорка о версии гейта (важно для воспроизводимости)

На момент начала сессии `tests/check_portability.py` совпадал с HEAD: 712 строк,
32 732 байта, sha256 начинается с `afe937dcece4e2f0` (копия — `gate_HEAD.py`).
На момент написания этого отчёта файл в рабочем дереве другой агент правит:

```
wc -l tests/check_portability.py; python -c "import hashlib;print(hashlib.sha256(open('tests/check_portability.py','rb').read()).hexdigest()[:16])"
```
```
1015
ec1614ca9f8fa161          # HEAD-версия: 712 строк, afe937dcece4e2f0 — файлы различаются
```

Число находок от этого не зависит — проверено на обеих версиях и на трёх деревьях:

```
python .scratch/g4/sntrup/gate_HEAD.py build-found …      # problems: 1140   (gate_found.txt)
python tests/check_portability.py build-found …           # problems: 1140   (gate_worktree_now.txt)
python tests/check_portability.py build-off …             # problems: 1140   (gate_off.txt, 49 TU / 44 объекта)
python tests/check_portability.py build-m-clang-rel …     # problems: 1140   (gate_clang.txt, 139 TU / 109 объектов, clang)
```

В ходе сессии HEAD сместился с `8a363a0` на `70f612b`, и один прогон падал на
`SyntaxError` в параллельно редактируемом `tests/check_noalloc.py`
(`.scratch/g4/sntrup/selftest.txt`); после согласования дерева все числа сняты заново.

### 1.5 Сопутствующие гейты (чтобы отделить «падает только D-8»)

```
ctest --test-dir build-found -R 'check_portability_selftest|check_globals|check_exports|check_noalloc|check_static_link|test_crypto|verify_sha256'
→ 100% tests passed out of 8
```
`check_portability` — единственный падающий тест.

### 1.6 Измерительные скрипты (все в `.scratch/g4/sntrup/`)

| скрипт | что меряет | главный вывод |
|---|---|---|
| `report_data.py` | разбирает `gate_found.txt`, сводит к таблице 2.3 | 1 140 / 200 |
| `sites.py` → `sites.json` | guard, функция, шаблон для каждого из 200 сайтов | один guard на все 200 |
| `census.py`, `verify_claims3.py` | все asm-операторы 8 заголовков по веткам | 584 = 200+200+80+104 |
| `recompile.py` → `recompile.json`, `objs/*.obj` | 27 единиц sntrup, plain и `-D__FILC__`, + undef-ссылки | 27/27 собирается, **15 undef** под FILC |
| `appasm.py` → `app_asm.json` | что дошло до ассемблера (маркеры GCC `/APP`…`/NO_APP` в `gcc -S`) | **12** эмитировано, 188 нет |
| `surface2.py`, `twosided.py` | те же снимки средствами самого гейта | 200→0, новых 0 |
| `linktest.py`, `drv_verify.c` → `lk_filc.txt` | компоновка `verify.c` + драйвер | plain rc=0, FILC rc=1 |
| `globals/ob.c`, `globals/cv.c` | можно ли просто определить `optblocker` | `check_globals` FAIL / ошибка квалификаторов |
| `repro_gate.py`, `repro/` | минимальный синтетический TU | гейт: 2 находки, ассемблер: 1 блок |
| `costs.py` | цена правки (байты/строки) | см. 5.2 |

---

## 2. Полный разбор 1 140 находок

### 2.1 Подтверждение числа и класса

Сводная строка (`gate_found.txt:1143`):

```
checked 135 translation unit(s) in the active configuration (427 project source file(s)
reached), 32 permitted assembler barrier(s), 109 library object(s), problems: 1140
```

Класс один на все 1 140:

```
grep -c '(live inline assembler)' .scratch/g4/sntrup/gate_found.txt   # 1140
grep -c  PORTABILITY_PROBLEM      .scratch/g4/sntrup/gate_found.txt   # 1140
grep -ci mingw                    .scratch/g4/sntrup/gate_found.txt   # 0
```

Ни `CPU dispatch`, ни `target attribute`, ни `non-baseline instruction`, ни
`UNATTRIBUTABLE`, ни `OBJECT`-находок. Системный asm из `F:/System/mingw64/include/_mingw.h`
в вывод не попал (0 совпадений) — корректно отсеян атрибуцией по репозиторию.

Объектный слой гейта (те же 109 объектов) даёт **0 находок**. Ручная перепроверка на самом
плотном по asm объекте (`build-found/CMakeFiles/crypto_kernel_sntrup_*.dir` содержит ровно
27 sntrup-предметов):

```
F:/System/mingw64/bin/objdump.exe -d \
  build-found/CMakeFiles/crypto_kernel_sntrup_inv3.dir/src/kernels/sntrup1277/src-libntruprime/crypto_core/inv3sntrup1277/bits64/recip.c.obj \
  | grep -cE 'ymm|zmm|vmov|vpshuf'
→ 0
```
(полный листинг этого объекта сохранён: `.scratch/g4/sntrup/objdump_inv3_recip.txt`)

### 2.2 Таблица «файл → класс → количество → строки»

Все 1 140 одного класса — `live inline assembler`. Префикс пути опущен:
`src/kernels/sntrup1277/src-libntruprime/cryptoint/`. Источник — `parsed.tsv`
(1 140 строк), переснят `report_data.py`.

| файл | находок | уникальных сайтов | TU, включающих файл |
|---|---:|---:|---:|
| `crypto_int8.h` | 182 | 26 | 7 |
| `crypto_int16.h` | 390 | 26 | 15 |
| `crypto_int32.h` | 156 | 26 | 6 |
| `crypto_int64.h` | 52 | 26 | 2 |
| `crypto_uint8.h` | 48 | 24 | 2 |
| `crypto_uint16.h` | 168 | 24 | 7 |
| `crypto_uint32.h` | 120 | 24 | 5 |
| `crypto_uint64.h` | 24 | 24 | 1 |
| **итого** | **1 140** | **200** | 45 вхождений |

`182+390+156+52+48+168+120+24 = 1140`; `26·4 + 24·4 = 200`; `1140/200 = 5.7`.
Заголовков 8, а не 4: **360 из 1 140** (и 96 из 200 уникальных) — в `crypto_uint*.h`.
Это расхождение с формулировкой задачи («все находки в `crypto_int{8,16,32,64}.h`»); с
`audits/D8-PORTABILITY-GATE-2026-12-05.md:60-63` расхождения нет — там перечислены оба
семейства.

Строки уникальных сайтов (полностью, из `report_data.py`):

```
crypto_int8.h   46,72,116,140,164,181,199,222,260,286,312,336,360,382,404,422,440,458,475,496,519,547,568,589,607,638
crypto_int16.h  50,76,120,144,168,185,203,226,263,287,311,333,355,375,395,411,427,443,458,477,499,525,544,563,579,609
crypto_int32.h  58,84,128,152,176,193,210,230,265,289,313,335,357,377,397,413,429,445,460,479,501,527,546,565,581,612
crypto_int64.h  74,100,144,168,192,210,228,248,283,307,331,353,375,395,415,431,447,463,478,497,519,545,564,583,599,631
crypto_uint8.h  46,72,104,128,152,169,187,210,248,274,300,322,344,362,380,398,415,436,459,487,508,529,547,578
crypto_uint16.h 50,76,108,132,156,173,191,214,251,275,299,319,339,355,371,387,402,421,443,469,488,507,523,553
crypto_uint32.h 58,84,116,140,164,181,198,218,253,277,301,321,341,357,373,389,404,423,445,471,490,509,525,556
crypto_uint64.h 74,100,132,156,180,198,216,236,271,295,319,339,359,375,391,407,422,441,463,489,508,527,543,575
```

### 2.3 Дедупликация и общий guard

200 уникальных сайтов, у всех — один и тот же guard (`sites.py` → `sites.json`, подсчёт в
`report_data.py`):

```
guard[200]: (defined(__GNUASM__) || (defined(__GNUC__) && !defined(__FILC__))) && defined(__x86_64__)
```

Ни `__FILC__`, ни `__GNUASM__` в конфигурации не определены:

```
grep -rn '__FILC__\|__GNUASM__' CMakeLists.txt src/kernels/sntrup1277 | grep -v 'src-libntruprime/cryptoint/' | wc -l
→ 0
```

Значит 200 сайтов — это **одно** решение сборки («GCC/Clang, x86-64, без `__FILC__`»),
размазанное по 200 функциям. Функции все разные: `verify_claims3.py` даёт 200 различных
имён, 28 различных операций в 8 вариантах типа:
`negative_mask`, `nonzero_mask`, `zero_mask`, `unequal_mask`, `equal_mask`, `smaller_mask`,
`leq_mask`, `positive_mask`, `bottombit_mask`, `bitinrangepublicpos_mask`, `signed_negative_mask`,
`minmax`, `min`, `max`, `shlmod`, `shrmod`, `bottomzeros_num`, `*_01`-варианты и т. д.

Шаблоны: 57 различных мнемоник, все базового x86-64 (`report_data.py`):
`and{b,l,q,w}`, `bsf{l,q,w}`, 27 форм `cmov*`, `cmp{b,l,q,w}`, `mov{l,q,w}`,
`sar{b,l,q,w}`, `shl{b,l,q,w}`, `shr{b,l,q,w}`, `test{b,l,q,w}`, `xor{l,q,w}`.
Ни одной SIMD-инструкции, ни одного обращения к памяти (см. 4.2).

### 2.4 Как заголовки попали в область гейта (это не «просачивание»)

- `CMakeLists.txt:144` — `SNTRUP_NIP = src/kernels/sntrup1277/src-libntruprime`;
- `CMakeLists.txt:180` — `add_library(crypto_kernel_sntrup_${mod} OBJECT …)` (27 модулей);
- `CMakeLists.txt:193-194` — в include-dirs добавлены `…/glue` и **`…/cryptoint`**, поэтому
  `#include "crypto_int8.h"` резолвится внутрь `src/kernels/**`;
- `CMakeLists.txt:195` + `:41` — каждой единице дано `-Wall -Wextra -O2`, **без `-D__FILC__`**;
- `CMakeLists.txt:17` — `CMAKE_EXPORT_COMPILE_COMMANDS ON`, поэтому у гейта есть реальные
  флаги 135 единиц, включая 27 sntrup;
- `IMPORTED`-корень `src/kernels/**` (константа `IMPORTED` в `check_portability.py`,
  `UPSTREAM_ROOTS` из `tests/check_noalloc.py`) делает эти строки подсудными.

Всё это соответствует действующей формулировке D-8 в `AGENTS.md`: судить активную
конфигурацию по препроцессированному виду.

---

## 3. Классификация

### 3.1 Итог

| группа | число | статус |
|---|---:|---|
| (a) живые asm-сайты в активной конфигурации | **200** уникальных / **1 140** строк вывода | находки истинны |
| (a′) из них реально в машинном коде библиотеки | **12** сайтов (20 вхождений в 11 TU) | `/APP` + дизассемблирование |
| (b) ложные срабатывания (гейт утверждает ложь) | **0** | см. 3.2 |
| (b′) завышение формы вывода | 940 строк (×5.7) и 188 «мёртвых» сайтов | дефект отчётности, не чтения |
| (c) неактивные ветки, гейтом НЕ помеченные | **384** asm-оператора | aarch64 200, SPARC v8 104, arm32 80 |
| (d) пустые барьеры | 32 учтены отдельно | в sntrup их 0 |

Перепись всех asm-операторов 8 заголовков по веткам guard'а
(`verify_claims3.py`, тот же алгоритм, что `census.py`):

```
total asm stmts: 584  {'x86_64': 200, 'aarch64': 200, 'arm32': 80, 'sparc_v8': 104}
```

`200 (x86) + 384 (не-x86) = 584`; 200 помечены, 384 — нет. Совпадение с находками точное.

### 3.2 Почему группа (b) пуста

Разобран посимвольно каждый из 200 сайтов (`sites.py`) и выбранная строка проверена в
источнике. Пример: `crypto_int8.h:46` действительно содержит
`__asm__ ("sarb $7,%0" : "+r"(crypto_int8_x) : : "cc");` внутри x86-ветки guard'а из 2.3, и
эта строка есть в препроцессированном выводе
(`.scratch/g4/sntrup/h2.plain.i`, `sarb $7` встречается; в `h2.filc.i` — 0 раз). Ни один из
200 не является:

- неактивной веткой (все 384 не-x86-оператора гейт пропустил, 3.4);
- пустым барьером (`BARRIER` в `tests/check_portability.py:85` требует `\(\s*""`, а все 200
  имеют непустой шаблон; `LIVE` их корректно отличает);
- системным заголовком или артефактом атрибуции (0 упоминаний `mingw` в выводе).

Единственная претензия к истинности — слово **live** и отсутствие дедупликации (3.3).

### 3.3 200 против 12: препроцессорная живость ≠ эмиссия

Метод — маркеры GCC `/APP` … `/NO_APP` в `-S` выводе: они появляются только там, где
asm-оператор дошёл до ассемблерного файла. `appasm.py` прогоняет все 27 sntrup-единиц с
флагами из `compile_commands.json` twice (plain и `-D__FILC__`) и атрибутирует `/APP`-блоки
файлам cryptoint:

```
python .scratch/g4/sntrup/appasm.py        # -> app_asm.json
flagged_total                    : 200
cryptoint asm reaching assembly (as-built)        : 12
  of which ARE in the gate-flagged 200            : 12
cryptoint asm reaching assembly (-D__FILC__)      : 0
flagged sites that NEVER reach assembly           : 188
asm in assembly but NOT gate-flagged              : 0
```

12 сайтов, которые реально сидят в `libcryptolab` сегодня (число — сколько единиц их
эмитируют; сумма вхождений 20):

| сайт | функция | ×TU |
|---|---|---:|
| `crypto_int8.h:140` | `crypto_int8_bottombit_01` (`andb $1,%0`) | 4 |
| `crypto_int16.h:50` | `crypto_int16_negative_mask` (`sarw $15,%0`) | 4 |
| `crypto_int16.h:263` | `crypto_int16_nonzero_mask` (`xorw/movw/testw/cmovnew`) | 3 |
| `crypto_int16.h:311` | `crypto_int16_positive_mask` | 1 |
| `crypto_int16.h:427` | `crypto_int16_equal_mask` | 1 |
| `crypto_int32.h:501` | `crypto_int32_minmax` | 1 |
| `crypto_int64.h:100` | `crypto_int64_unsigned_topbit_01` (`shrq $63`) | 1 |
| `crypto_int64.h:168` | `crypto_int64_bottombit_01` (`andq $1`) | 1 |
| `crypto_int64.h:228` | `crypto_int64_shlmod` (`shlq %%cl`) | 1 |
| `crypto_uint64.h:156` | `crypto_uint64_bottombit_01` | 1 |
| `crypto_uint64.h:216` | `crypto_uint64_shlmod` | 1 |
| `crypto_uint64.h:236` | `crypto_uint64_shrmod` | 1 |

Единицы с эмиссией — 11 из 27, всего 20 пар «сайт × единица» (`perunit.py`):

```
 8  crypto_core/inv3sntrup1277/bits64/recip.c
 3  crypto_core/invsntrup1277/portable/recip.c
 1  crypto_verify/1847/ref/verify.c
 1  crypto_decode/1277x7879/int16/decode.c
 1  crypto_decode/1277x2627/int16/decode.c
 1  crypto_core/weightsntrup1277/ref/weight.c
 1  crypto_core/wforcesntrup1277/simpler/wforce.c
 1  crypto_core/scale3sntrup1277/ref/core.c
 1  crypto_core/mult3sntrup1277/compact/mult.c
 1  crypto_core/multsntrup1277/compact/mult.c
 1  crypto_sort/int32/portable4/sort.c
 0  остальные 16 единиц
```

Корреляция с машинным кодом (независимое измерение, тот же `/APP`-набор объектов):

```
objdump -d .scratch/g4/sntrup/objs/verify_1.plain.obj | sed -n '/^ *bc:/,/^ *c7:/p'
  bc:  66 31 c0        xor    %ax,%ax
  bf:  66 ba ff ff     mov    $0xffff,%dx
  c3:  66 45 85 c9     test   %r9w,%r9w
  c7:  66 0f 45 c2     cmovne %dx,%ax      # = crypto_int16.h:263
objdump -d .scratch/g4/sntrup/objs/verify_1.filc.obj | grep -c cmov           # 0
grep -c cmovg .scratch/g4/sntrup/objs/sort23.plain.txt                         # 10
grep -c cmovg .scratch/g4/sntrup/objs/sort23.filc.txt                          # 0
grep -cE '(shl|shr|sar)[lqw]? .*%cl' .scratch/g4/sntrup/objdump_inv3_recip.txt # 20
grep -c bsf     .scratch/g4/sntrup/objs/sort23.plain.txt                       # 0
```

Состав 12 эмитированных сайтов по типам инструкций (`verify_claims3.py`): 4 сайта —
одиночные сдвиги/маски с сразу известным счётчиком (`sarw $15`, `shrq $63`, `andq $1`,
`andb $1`), 4 — цепочки `xor/mov/test|cmp + cmov*`, 3 — сдвиги с переменной шириной
(`shlq`/`shrq %%cl`: `crypto_int64.h:228`, `crypto_uint64.h:216`, `crypto_uint64.h:236`),
1 — `minmax` (`cmpl/movl/cmovgl`). Ни один из **8** сайтов с `bsf*` (`crypto_int{8,16,32,64}.h`
строки 638/609/612/631, `crypto_uint{8,16,32,64}.h` строки 578/553/556/575) в машинный код
не попал — все они входят в 188 «мёртвых». Это существенно для раздела 4: `bsf` — единственная
мнемоника здесь с не-O(1) латентностью на части микроархитектур, и её в бинарнике нет.

Синтетический воспроизводитель рассогласования (2 сайта, 1 блок в ассемблере):

```
python .scratch/g4/sntrup/repro_gate.py
GATE FINDINGS on this 2-site fixture: 2
'sarl $31' occurrences in probe.s: 1
fake_NEVER_CALLED present in probe.s: False
=> the gate reports 2 findings, machine code contains 1 asm block.
```

### 3.4 Двусторонний контроль для группы (c)

| ветка | операторов | что сделало бы её живой | задаётся ли сборкой | доказательство |
|---|---:|---|---|---|
| `__x86_64__` | 200 | уже живая | да (`__x86_64__` предопределён; `__FILC__` не определён — 2.3) | все 200 помечены |
| `__aarch64__` | 200 | сборка на aarch64 или `-D__aarch64__` | **нет** | `h2.plain.i`/`surface.i`: 0 вхождений `asr w0`, `csinv` |
| `__arm__` | 80 | `-D__arm__` + ARMv7 | нет | 0 вхождений `mov r0, r0, asr` |
| `__sparc_v8__` | 104 | `-D__sparc_v8__` | нет | 0 вхождений `sra 31` |
| `#else` (портативная) | по одной на сайт | `-D__FILC__` | нет | `surface2.json`: `plain_active 200 → filc_active 0, introduced 0` |

Прямой замер (`twosided.py`, использует `active_lines()`/`scan_active()` самого гейта):

```
{"plain_raw": 1140, "plain_unique": 200, "filc_raw": 0, "filc_unique": 0, "filc_remaining": []}
```

Гейт не ошибается ни в одну сторону: неактивных не помечает, при переключении ветки ничего
нового не пропускает.

---

## 4. D-8 и constant-time: что от чего зависит

### 4.1 По клаузам D-8 (`AGENTS.md`, раздел «D-8, revised …»; `audits/D8-PORTABILITY-GATE-2026-12-05.md:36-47`)

| клауза | затронута? | доказательство |
|---|---|---|
| «каждый алгоритм должен иметь портативную скалярную реализацию, и **именно её** производит сборка» | **да — в этом суть** | guard 2.3 истинен; 12 asm-блоков в объектах (3.3) |
| «импортированный upstream **может** сохранять нативные расширения компилятора, ассемблерные барьеры и платформенные заголовки» | формально прикрывает, по смыслу — нет | здесь asm не барьер и не расширение синтаксиса, а **замена вычислительного пути** (`sarb $7` вместо `x >>= 7`); если читать клаузу широко, D-8 обнуляется |
| «аппаратно-зависимые вычислительные бэкенды и рантайм-диспатч отключены» | **нет** | 0 dispatch-находок, 0 `__builtin_cpu_*`, 0 target-атрибутов, 0 non-baseline инструкций в 109 объектах (2.1) |
| «авто-векторизация в пределах целевой архитектуры разрешена» | **нет** | в `verify_1.obj` 14 SSE2-инструкций от авто-векторизации — и ровно столько же в FILC-объекте (3.3, `verify_claims3.py`): они от гейта не зависят |

Разрешение клаузы «портативная скалярная реализация существует» не оспаривается: `#else`
есть у всех 200 функций. Спорно только «именно её производит сборка».

### 4.2 Влияние на constant-time

Измерено по всем 200 шаблонам (`verify_claims3.py`, поле `template` в `sites.json`):

- шаблонов с мнемоникой перехода (`j*`) — **0**;
- шаблонов с операндом-памятью (скобка) — **0**; только регистры `+r/=r/r` и `$imm`;
- 32 шаблона — сдвиг с переменной шириной (`%%cl`), из них в код идут 3.

Вывод: x86-ветка здесь branchless и не обращается к памяти, т. е. **не вносит** утечек;
её удаление (или `__FILC__`) не делает код менее constant-time. Дискретный контроль на
`sort.c`: plain 10 × `cmovg` → FILC 0 × `cmovg`, при этом условных переходов по данным в
FILC-листе тоже нет (`.scratch/g4/sntrup/objs/sort23.filc.txt`).

Что влияет на CT косвенно, но в другую сторону: портативная ветка читает `extern volatile`
оптимизационный блокер (`crypto_int8.h:12` и 7 аналогов). Это константная загрузка из
`.bss`, адрес не зависит от секрета — CT-профиля не меняет, но именно она ломает компоновку
(5.1).

Полноценный CT-вердикт sntrup1277 этим отчётом **не выдаётся** (см. 6.5).

### 4.3 Что влияет только на портативность сборки

- 940 дублей строк — только шум вывода.
- 188 «мёртвых» сайтов — не влияют на бинарник сегодня, оживут при другом `-O`, другой
  единице или другом компиляторе (в `build-m-clang-rel` число находок то же: 1 140).
- 32 барьера и `int $3`/`int $0x29` из `F:/System/mingw64/include/_mingw.h` не попали в
  вывод: гейт корректно отсекает их по атрибуции строк (0 совпадений `mingw`, см. 2.1).

---

## 5. Варианты устранения: измеренная цена и что остаётся сильным

Ни один вариант не применён.

### 5.1 Вариант A — `-D__FILC__` (как записано в D8-note §4 «Вариант 2» и `README.md:37-38`)

Что подтвердилось из существующих документов:

- 27/27 единиц sntrup собираются с `-D__FILC__`, код возврата 0 у всех
  (`recompile.json`: `statuses: {'ok': 27}`);
- активных asm-сайтов становится **0**: `two_sided.json` (`filc_raw: 0`),
  `surface2.json` (`filc_active: 0, introduced: 0`), `app_asm.json`
  (`filc_emitted: []`);
- 200 исходных утверждений «200 различных операторов … в 1 140 находках»
  (`D8-…md:60-63`, `README.md:36`) подтверждены с точностью до состава файлов (uint — тоже).

Чего в этих документах нет, и что меняет цену варианта: **объекты под `-D__FILC__` не
компонуются.** Замер по всем 27 объектам (`units_detail.py`):

```
units with undefined optblocker refs under -D__FILC__: 11   total refs: 15
distinct symbols: 5   ntruprime_int16_optblocker ×7, int8 ×4, int64 ×2, int32 ×1, uint64_signed_optblocker ×1
units: verify_1 decode_3 decode_4 weight_15 wforce_16 core_17 recip_18 recip_19 mult_20 mult_21 sort_23
plain-сборка: 0 undef-ссылок
```

Минимальный воспроизводитель (`.scratch/g4/sntrup/linktest.py` + `drv_verify.c`,
`verify.c` — файл ядра, не изменён):

```
plain: gcc verify_1.plain.obj drv_verify.c -o lk_plain.exe   → rc 0 (lk_plain.txt пуст)
FILC : gcc verify_1.filc.obj drv_verify.c -o lk_filc.exe     → rc 1
  ld.exe: objs/verify_1.filc.obj:verify.c:(.rdata$.refptr.ntruprime_int16_optblocker+0x0):
          undefined reference to `ntruprime_int16_optblocker'
```

Причина: 8 заголовков только объявляют блокеры — `crypto_int8.h:11-12`:

```
#define crypto_int8_optblocker ntruprime_int8_optblocker
extern volatile crypto_int8 crypto_int8_optblocker;
```

а определения нет нигде:

```
grep -rn 'ntruprime_' src/ include/ tests/ CMakeLists.txt | grep -v 'src-libntruprime/cryptoint/' | wc -l   # 0
```

**Наивные починки измерены и не проходят:**

- добавить own-TU `volatile int8_t ntruprime_int8_optblocker;` →
  `python tests/check_globals.py .scratch/g4/sntrup/globals/ob.obj` даёт
  `FAIL … ntruprime_int8_optblocker in .bss` (×2, `CHECK_GLOBALS_FAIL=2`) — контракт
  «нет mutable-глобалов» нарушается;
- определить как `volatile const int8_t ob_a = 0;` →
  `error: conflicting type qualifiers for 'ob_a'` (`globals/cv.c`, GCC 16.2), потому что
  заголовок объявляет не-`const`.

Значит вариант A — **не «флаг сборки», а изменение исходников ядра**; формулировка
`D8-…md:124` («патч-манифест не нужен») этому противоречит.

### 5.2 Вариант B — патч 8 cryptoint-заголовков по образцу `CL-AEGIS-01`

Канал в проекте уже существует и работает в двух видах:

- ядра: `tests/verify_sha256.py:43-47` — `PATCH_MANIFESTS` для sntrup1277, три записи лежат
  (`src/kernels/sntrup1277/{RNG_ERROR,SECRET_SCRUB,EXTENDED_SCRUB}_PATCH.json`), цепочка
  `original_sha256 → patched_sha256` проверяется (`verify_sha256.py:149-175`);
- Foundation: `src/foundation/upstream/aegis/FOUNDATION_MANIFEST.json:34-45` — запись
  `CL-AEGIS-01`, diff на месте
  (`src/foundation/upstream/aegis/PATCHES/CL-AEGIS-01-optblocker-local.diff`, 531 байт,
  sha256 патч-записи `fbbd4fc392f9…`), файл переведён в `status: "patched"`.

Сам приём ровно наш случай: upstream-глобал `static volatile uint16_t optblocker_u16`
локализован внутри функции как `const volatile uint16_t optblocker_u16 = 0U;`
(`src/foundation/upstream/aegis/src/common.c:12`) — по той же причине, по которой у нас
падает `check_globals`. Обоснование в манифесте включает дизассемблирование GCC/Clang с
`-flto` и идентичный KAT.

Измеренная цена для sntrup:

```
8 файлов, 4 874 сырых строк, 584 asm-оператора (200 x86-64 + 384 не-x86),
1 650 строк содержат «__asm__|optblocker|#if|#el|#endif»   (verify_claims3.py)
```

Прокси объёма диффа: 200 правок (убрать x86-ветку) либо 200 (локализовать `optblocker`,
чтобы заработала портативная ветка). Второй путь меньше и безопаснее: он не трогает
вычисляющую ветку, а делает компонуемой `#else`, которую можно включать флагом.

Риски: правится audited-артефакт (`AGENTS.md`: «Never modify code under `src/kernels/**`
without an approved patch manifest»); 9 записей
`src/kernels/EXTRACTION_MANIFEST.json` с `byte_identical: true`
(`crypto_int{8,16,32,64}.h`, `crypto_uint{8,16,32,64}.h`, `crypto_declassify.h`) обязаны
стать `false` с новой парой хэшей; снимается x86-оптимизация в 12 живых сайтах, из них 8 —
в горячем `inv3sntrup1277/bits64/recip.c` (скорость не измерялась, см. 6.6).

### 5.3 Вариант C — не менять ничего (позиция `D8-…md` §5: «это не дефект гейта»)

Цена 0. Аргумент: находки истинны (3.2). Контр-аргумент: вывод приписывает сборке 1 140
«живых» asm, тогда как их 12, и живой `vmovdqu`/`-mavx2`-бэкенд утонет в этом массиве;
гейт помечен `tier0` (`build-found/CTestTestfile.cmake`, `_BACKTRACE_TRIPLES …:1089`), т. е.
красный `ctest` становится нормой и перестаёт нести сигнал.

### 5.4 Вариант D — правка отчётности гейта (не ослабление) — **описана, не применена**

По инструкции задача не правала `tests/check_portability.py`; здесь только точечные места и
измеренный эффект.

| правка | место (HEAD-версия) | измеренный эффект | что остаётся сильным |
|---|---|---|---|
| дедуп по (файл, строка) + «×N единиц» | цикл `for row in rows` в `run_gate()` (`check_portability.py:400-402`) | 1 140 → **200** | все находки, все корни, все `-D` |
| снять слово `live` или добавить слой `-S` (`/APP`) | метка в `LIVE` + вывод `:402` | 200 → **12** «в коде» + «188 в препроцессоре» | препроцессор остаётся авторитетом для веток; слой `-S` только уточняет |
| ничего не менять в `LIVE`/`BARRIER` (`:85`) и не вводить allow-list | — | контроль `check_portability_selftest` обязан остаться зелёным | негативные контроли `tests/test_infra_negative.py` |

Важная оговорка ко втор пункту: D-8 в `AGENTS.md` прямо требует судить **препроцессированный
вид активной конфигурации**. Перенос авторитета на кодогенерацию — это изменение решения
владельца, а не техническая правка гейта; поэтому он вынесен как отдельный вопрос (6.2).
У второго пункта есть и технический минус: verdict, зависящий от кодогенерации, перестаёт
быть свойством исходника — тот же заголовок даст «0» или «200» в зависимости от того, какая
единица его включает и с каким `-O` собрана (у меня 8 из 27 единиц не эмитируют ничего,
16 — тоже; в не собранной на этом хосте единице «мёртвые» 188 могут ожить).

### 5.5 Какой гейт после какого варианта остаётся сильным

Состояние смежных гейтов по вариантам — не прогнозное, а выведенное из замеров 5.1 (строки
«падает» получены прямыми запусками `check_globals.py` и `gcc`-линковки):

| вариант | `check_portability` | `check_globals` | компоновка/`test_crypto` | замечание |
|---|---|---|---|---|
| A: только `-D__FILC__` | зелёный (0 находок) | без изменений | **падает**: 15 undef-ссылок в 11 объектах | зелёный вердикт при нерабочей библиотеке — худший из возможных исходов |
| A′: `-D__FILC__` + own-определение блокера в `.bss` | зелёный | **падает** (`FAIL … ntruprime_int8_optblocker in .bss`, `CHECK_GLOBALS_FAIL=2`) | линкуется | значит, что A без патча ядра нет: либо падает линковка, либо падает запрет mutable-глобалов |
| A″: `-D__FILC__` + определение в `.rdata` | зелёный | формально зелёный (`.rdata` в `IGNORED_SECTIONS`, `tests/check_globals.py:38-40`) | не измерено | **не измерялось** (6.7); требует `__attribute__` в own-коде под `-pedantic-errors` |
| B: патч заголовков (`CL-AEGIS-01`-стиль) | зелёный честно (и `-E`, и `-S` = 0) | зелёный (константа внутри функции) | линкуется; нужна KAT/ACVP-регрессия | все гейты сохраняются; цена — патч-манифест на 8 файлов ядра |
| C: ничего | красный, 1 140 | зелёный | зелёный | сигнал теряется в объёме вывода |
| D1: дедуп отчёта | красный, 200 | зелёный | зелёный | ни один контроль не ослабевает |
| D2: слой `-S` в гейте | зелёный/жёлтый по факту эмиссии | зелёный | зелёный | ослабевает сам принцип D-8 (авторитет препроцессора) — требует owner-решения |

### 5.6 Рекомендация (решение за владельцем)

1. **D, пункт 1 (дедуп)** — единственный шаг, который не требует ни owner-решения, ни
   патч-манифеста на ядро, и не меняет контракт: вердикт становится «200 уникальных
   x86-64 asm-сайтов в 8 заголовках, 45 вхождений», а не 1 140.
2. **B по образцу `CL-AEGIS-01`** (локализовать `optblocker` в 8 заголовках) — тогда
   вариант A превращается в однострочный `-D__FILC__` в `CRYPTO_SNTRUP_FLAGS`
   (`CMakeLists.txt:41`) и даёт одновременно 0 находок и **компонующуюся** библиотеку.
   Требует патч-манифеста и явного решения владельца.
3. Отдельно исправить `README.md:37-38` и `D8-…md:122-124`: там `-D__FILC__` назван
   изменением флагов без патч-манифеста; измерено, что компоновка падает (5.1).

---

## 6. Открытые вопросы и что осталось недоказанным

1. **Другие архитектуры.** 384 не-x86-оператора не собирались: кросс-компилятора aarch64 /
   arm / sparc на хосте нет. На aarch64 та же конфигурация дала бы 200 находок в другой
   ветке. «Портативность вне x86-64» не доказана.
2. **Что считать авторитетом — препроцессор или кодогенерацию.** Я измерил и то, и другое
   (200 vs 12), но выбор за владельцем: D-8 сейчас предписывает препроцессор (см. 5.4).
3. **Byte-identity cryptoint vs upstream.** `EXTRACTION_MANIFEST.json` содержит 9 записей
   `byte_identical: true` с совпадающими `sha256_final`/`sha256_production`
   (`crypto_declassify.h`, `crypto_int{8,16,32,64}.h`, `crypto_uint{8,16,32,64}.h`), и
   `python tests/verify_sha256.py` на этом хосте проходит:
   `checked 158 original repo files + 13 patched files … mismatches: 0`.
   Но: у sntrup **нет** сохранённого upstream-архива — в
   `src/kernels/sntrup1277/` лежат только `adapter-nip.c`, `src`, `src-libntruprime`,
   `LICENSE` и 3 патч-манифеста; каталогов `UPSTREAM/` и `FINAL/` для sntrup нет, в отличие
   от aegis с `bundle`/`archive_bytes`/`evidence`. Значит проверка сверяет диск с
   манифестом, а не с upstream. Кроме того, `crypto_int8.h:1-2` говорит о себе:
   `auto-generated: cd cryptoint; ./autogen` и `cryptoint 20250414 (plus __FILC__ tweak)` —
   т. е. файлы **уже** отличаются от апстрима, при `byte_identical: true`. Это противоречие
   я фиксирую, не разрешая.
4. **`target_standard` манифеста не соответствует сборке.**
   `src/kernels/EXTRACTION_MANIFEST.json` (поле `target_standard`) —
   `"C17 (portable reference C, no SIMD/asm backends)"`, при этом в объектах 12 живых
   asm-блоков (3.3). Формально «no SIMD» верно (0 векторных инструкций из asm), «no asm
   backends» — нет.
5. **Constant-time sntrup1277 целиком не аудитировался.** Доказано только отсутствие
   переходов и память-операндов в 200 шаблонах (4.2). Ни один вывод отчёта нельзя читать
   как «SNTRUP1277 constant-time подтверждён».
6. **Цена скорости не измерена.** Просадка от снятия x86-ветки в `inv3/bits64/recip.c`
   (8 живых сайтов) — вывод из структуры кода, а не замер; бенчмарков я не запускал.
7. **Вариант «определить блокер в `.rdata`» не измерялся.** `tests/check_globals.py:38-40`
   игнорирует `.rdata`, так что own-TU с `__attribute__((section(".rdata")))` формально
   прошёл бы `check_globals`. Не проверял и не рекомендую: это обход strict-C17 для
   собственного кода (`CMakeLists.txt:45` — `-pedantic-errors`).
8. **Стабильность числа привязана к состоянию дерева.** Все числа сняты на HEAD `70f612b`;
   `tests/check_portability.py` в рабочем дереве в этот момент изменён другим агентом
   (1 015 строк, sha `ec1614ca…`), но вердикт даёт тот же: 1 140 (1.4).
9. **Возможные будущие `-D`.** Проверено, что в текущей конфигурации `__FILC__`/`__GNUASM__`
   не заданы (grep = 0). Не проверялось, не появятся ли они из toolchain-файла или
   `add_compile_definitions` в других конфигурациях (в репозитории 15 каталогов `build*` верхнего уровня, проверены 3).

## 7. Независимый пересчёт основной сессией (2026-12-06)

Пересчёт сделан после правок гейта по решениям владельца 1 и 6 (в гейт добавлены
счётчик закрытия hardware-имён и preflight свежести артефактов), на дереве
`build-found`, тем же гейтом, которым меряется поставка. Цель — проверить числа
этого отчёта, а не пересмотреть вывод.

Подтверждено дословно:

- `python tests/check_portability.py build-found` → `checked 139 translation
  unit(s) in the active configuration (433 project source file(s) reached), 32
  permitted assembler barrier(s), 109 library object(s), problems: 1140`;
- класс всех 1 140 находок — `(live inline assembler)`; находок вне
  `src/kernels/sntrup1277/**` — 0; объектный слой (те же 109 объектов) — 0
  находок;
- 200 различных сайтов; по файлам находок: `crypto_int16.h` 390,
  `crypto_int8.h` 182, `crypto_uint16.h` 168, `crypto_int32.h` 156,
  `crypto_uint32.h` 120, `crypto_int64.h` 52, `crypto_uint8.h` 48,
  `crypto_uint64.h` 24 (сумма 1 140); уникальных сайтов — 26 на четырёх `int`-
  заголовках и 24 на четырёх `uint`-заголовках;
- запись §2.1 про `checked 135 translation unit(s) … (427 project source
  file(s)` остаётся корректной для своего момента; текущее дерево даёт 139/433
  из-за добавленных после этого снимка Foundation-единиц, число находок не
  изменилось.

По варианту A (`-D__FILC__`) — числам отчёта соответствует независимая
перепись по каждой записанной команде компиляции
(`.scratch/g4/sntrup/verify_filc6.py`, символы читаются тем же парсером COFF,
которым построен гейт `check_noalloc`, а не текстом `objdump`):

```
entries: 28
units_with_refs: 11   total_undef_refs: 15   distinct_symbols: 5
  u01 crypto_verify/1847/ref/verify.c                 1  int16
  u03 crypto_decode/1277x7879/int16/decode.c          1  int16
  u04 crypto_decode/1277x2627/int16/decode.c          1  int16
  u15 crypto_core/weightsntrup1277/ref/weight.c       1  int8
  u16 crypto_core/wforcesntrup1277/simpler/wforce.c   1  int16
  u17 crypto_core/scale3sntrup1277/ref/core.c         1  int16
  u18 crypto_core/invsntrup1277/portable/recip.c      2  int16, int64
  u19 crypto_core/inv3sntrup1277/bits64/recip.c       4  int16, int64, int8, uint64_signed
  u20 crypto_core/mult3sntrup1277/compact/mult.c      1  int8
  u21 crypto_core/multsntrup1277/compact/mult.c       1  int8
  u23 crypto_sort/int32/portable4/sort.c              1  int32
plain-сборка (без флага): 0 undef-ссылок
```

Все пути даны относительно `src/kernels/sntrup1277/src-libntruprime/`. `N` —
число различных символов-блокеров, объявленных в объекте как внешние и не
определённых нигде (поэтому «всего ссылок» 15 — это сумма по единицам, а не число
инструкций).

Совпадение с §5.1 полное: 11 единиц, 15 ссылок, 5 различных символов. Промежуток,
который нужно закрыть, чтобы этот вывод не «поправили» обратно: первая
перепроверка дала 10 единиц и 14 ссылок, потому что ключевалась хвостом пути после
`sntrup1277/`, а `crypto_core/mult3sntrup1277/compact/mult.c` и
`crypto_core/multsntrup1277/compact/mult.c` имеют одинаковый хвост и слиплись в
одну строку. Перепись по индексу команды (`u01…u23`) даёт 11/15 — это и есть
правильное число; артефакт вызван ключом, а не свойством объектов.

Число записей в базе компиляции: 28 единиц с `sntrup` в пути = 27 единиц ядра
(27 объектов `crypto_kernel_sntrup_*`, как в §2.4) плюс собственный адаптер
`src/adapters/sntrup1277.c`; адаптер к находкам не относится (это собственный код
под `-pedantic-errors`) и опблокеров не ссылается.

Вывод раздела 5 не меняется: `-D__FILC__` убирает все 200 активных asm-сайтов.
На самом плотном файле замер так: препроцессированный вид
`crypto_kem/sntrup1277/factored/kem.c` по записанной команде содержит 128
вхождений `__asm__`, с `-D__FILC__` — 2, и обе они `int {$}3` / `int {$}0x29` из
заголовков тулчейна, то есть вне импортированных корней; находок гейта по этому
файлу было 126, после флага — 0. Картина одинакова на `gcc -O2`, `gcc -O0` и
`clang --target=x86_64-w64-mingw32 -O2`: 11 единиц, 15 ссылок, 5 символов.
Утверждение `audits/D8-PORTABILITY-GATE-2026-12-05.md:122-124` и
`README.md:37-38`, что этот флаг — готовое решение сборки, остаётся ошибочным.
Ядро не изменялось, гейт не ослаблялся, исключений не вводилось.

---

## Приложение: артефакты

```
H:\code\Projects\CryptoLab\.scratch\g4\sntrup\
  gate_found.txt (1 143 строки)  gate_worktree_now.txt (правленная гейт-версия, тоже 1 140)
  gate_off.txt  gate_clang.txt  gate_HEAD.py (копия HEAD гейта)  parsed.tsv  selftest.txt
  sites.py/sites.json (200 сайтов)  report_data.py  census.py  verify_claims{,2,3}.py  units_detail.py
  recompile.py/recompile.json  objs/*.plain.obj *.filc.obj (27×2)  objs/sort23.{plain,filc}.txt
  appasm.py/app_asm.json (12 эмитированных, метод /APP…/NO_APP)
  surface2.py/surface2.json  twosided.py/two_sided.json  costs.py  all_hdrs.c  h2.{plain,filc}.i
  linktest.py drv_verify.c lk_plain.txt lk_filc.txt  globals/{ob,cv}.{c,obj}
  repro_gate.py repro/{fake_int.h,probe.c,probe.i,probe.s}
  objdump_kem_plain.txt objdump_inv3_recip.txt
```

---

## Итог: решение владельца (2026-12-06)

Находки этого отчёта закрыты не правкой ядра, а уточнением политики D-5/D-8
(бриф владельца от 2026-12-06; нормативная запись —
`audits/OWNER-DECISIONS-RD-2026-12-05.md`, пополнение 2026-12-06). Ядро остаётся
байт-идентичным baseline `1efa11b`; оригинальные скальные ASM-примитивы
`cryptoint` разрешены в рамках базовой ISA целевой архитектуры. Ни один из
вариантов, предполагавших вмешательство в ядро (`-D__FILC__` в сборку, правка
источника, исключение алгоритма), не применён; собранный бинарный набор не
изменился, поэтому перевыполнения CT- и security-аудита sntrup1277 не требуется.

Гейт `tests/check_portability.py` классифицирует теперь каждый активный
ASM-участок ядра против пина `tests/PQ_KERNEL_ASM_ALLOWANCE.json` (SHA-256
файла + дайджест шаблона участка + кратность + правило скальной формы). По
измерению: 200 участков в 8 файлах, из них все 200 классифицированы как
скальные; мнемоники пина — только integer-формы AT&T (`mov*`, `cmp*`, `add*`,
`sub*`, `adc*`, `sbb*`, `and*`, `or*`, `xor*`, `not*`, `test*`, `shl/shr/sar*`,
`cmov<cc>`, `set<cc>`, `bsf/bsr`, `lea`, `push/pop`, `call/ret`, переходы), без
векторных регистров и без ассемблерных директив.

Изменённый вердикт на `build-found`: `problems: 0`
(`200 permitted kernel assembler region(s) across 8 kernel file(s)`).
Добавлен независимый контроль целостности `tests/check_kernel_integrity.py`
(CTest: `check_kernel_integrity`, `check_kernel_integrity_selftest`,
`infra;tier0`), нарушающий сборку при любом отклонении `src/kernels/` от
baseline — это правило 8 брифа, и оно действует независимо от пина портативности.
