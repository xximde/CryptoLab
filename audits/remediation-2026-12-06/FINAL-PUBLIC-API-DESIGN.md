# Финальный проект публичного API CryptoLab (вариант A)

Статус: **УТВЕРЖДЁН И РЕАЛИЗОВАН 2026-12-08** — вариант ABI 208 байт с
таблицами параметров и `ctx_init_ex`; вариант 200 отклонён, перенос расширенной
инициализации на следующий релиз не требуется. Фиксация layout, гейты
соответствия и proof-list — `API-ABI-FINAL-2026-12-08.md` (тот же каталог).
Ниже документ остаётся тем проектом, по которому принято решение: исторические
строки про «код не изменён» относятся к моменту написания и не переписываются.

К моменту утверждения код не был изменён: ни `include/crypto.h`, ни обёртки, ни
реестр, ни ядра. Документ развивает и конкретизирует
`PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` (направление утверждено владельцем
2026-12-08 как D1, `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`) и отвечает на
его открытые вопросы §6/§9. После утверждения владельцем layout/правил этого
документа реализация пошла волной M1–M5 (пропозал §7).

Дата: 2026-12-08. Основа доказательств: живой дамп
`.scratch/oq10-probe/registry_dump.txt` (62 ID), проба ABI
`sizeof(crypto_algorithm)=184 align=8`, значения окон — пропозал §3.1–§3.12
(сам дамп, не пересказ документации). Добавлено 2026-12-07T20:1x–20:2xZ: полные
декларации §2/§3/§4 существуют как компилируемый кандидатский заголовок
`.scratch/api-final/inc/crypto.h`, измеренный layout — §0.4, consumer-модель
прогнана на GCC и Clang (§11). `include/crypto.h` по-прежнему не изменён.

## 0. Исправления к пропозалу

Прежде чем от проекта можно требовать точности на уровне реализации, в нём
исправлены пять вещей:

1. **Раскладка `crypto_param_desc` пересчитана.** В пропозале §4.1 заявлено
   sizeof 48/align 8 на 64-битах; заголовок там же посчитан как «8 байт
   (2+1+1+1+1+2+2)», что в сумме даёт 10, и учтено 4×size_t до указателя.
   Фактическая раскладка GCC 16.2 `-std=c17` (проверено живым компилируемым
   пробником 2026-12-08): **sizeof 56, alignof 8** на 64-битах
   (заголовок 10 → pad 6 → 3×size_t 24 → указатель 8 → size_t 8);
   на гипотетическом 32-битном target — 32/4 (вне официальной области D3,
   приводится только для полноты описания). `crypto_param_value` — 16/8
   (32-бит: 8/4), как и заявлено.
   Проверка воспроизводима: `.scratch/abi_layout_probe.c` компилируется против
   живого `include/crypto.h` (`gcc -std=c17 -Iinclude`) и печатает
   `sizeof(crypto_algorithm)=184 align=8`,
   `sizeof(crypto_param_desc)=56 align=8` (`offsetof(…, min)=16`),
   `sizeof(crypto_param_value)=16 align=8`,
   `sizeof(descriptor + param_table + param_count)=200`,
   `offsetof(param_table)=184`, `offsetof(param_count)=192` (переснято
   2026-12-08, GCC 16.2.0, Windows x86-64 LLP64). На другой libc/ABI числа не
   измерялись: на этом хосте нет Linux-конфигурации, поэтому значения
   фиксируются ABI-пробой в каждом официальном target, а не одним запуском здесь.
   Числа «200 / 184 / 192» в этом пункте получены на обёртке
   `struct { crypto_algorithm base; … }`; пункт 4 ниже заменяет их замером с
   настоящего объявления.
2. **Пример hkdf в пропозале §4.1 имел несогласованный порядок инициализаторов**
   ( поля `rule`/`other_id` шли до `min/max` в другом порядке относительно
   объявления). Здесь все примеры используют designated initializers, порядок
   полей в скобках больше не значим.
3. **Потолок XOF XKCP — не «нет лимита».** Код `cf_xkcp_*_squeeze`
   проверяет `out_len > CF_XKCP_MAX_BYTES`, а это `SIZE_MAX/8`
   (`cf_xkcp.h:65`), то есть реальный impl-предел, а не sentinel. Blake3 —
   `CF_BLAKE3_XOF_MAX_OUTPUT = 0xFFFFFFFF` (`cf_blake3.h:44`). В таблицах
   ниже это отражено как фактические максимумы.
4. **Раскладка дескриптора переснята с настоящего объявления, а не с обёртки.**
   Пункт 0.1 мерил «дескриптор + два поля» как `struct { crypto_algorithm base;
   … }`, то есть молча предполагал, что union к этому моменту остаётся 152
   байта. Фактическая правка `include/crypto.h` (append *внутрь*
   `crypto_algorithm`, после union-члена) даёт **sizeof 208, align 8,
   `offsetof(param_table) = 192`, `offsetof(param_count) = 200`**: слот
   `ctx_init_ex` из §4 вырастает `crypto_mac_ops` со 152 до 160, а это
   крупнейший член union, живущего внутри дескриптора — то есть +8 приходят из
   §4, а не из §3. Число 200 верно только для варианта «поля дескриптора без
   ops-слота» и измерено отдельно. Замер — кандидатский заголовок
   `.scratch/api-final/inc/crypto.h` (полный вариант) и
   `.scratch/api-final/inc_tail/crypto.h` (без слотов), GCC 16.2.0 и
   Clang 23.1.5, `-std=c17 -pedantic-errors -Wall -Wextra`, вывод компиляторов
   совпал побайтово; пробы `layout_common.c` (ни одно существующее смещение не
   сдвинулось: `name` 0, `type` 8, `public_key_size` 16, `secret_key_size` 24,
   union 32 — все двенадцать членов union на 32) и `layout_added.c`. Разница
   200/208 — вопрос владельцу, §11.5.
5. **Модель не зависит от состава реестра** — прямое требование директивы
   («ABI независимо от конфигурации сборки») к финальному API.
   Декларации §2/§3 не содержат ни одного `#if`, ни `CRYPTO_ENABLE_ALG_*`, ни
   включений из generated-заголовка: probe, собранный с
   `-include crypto_composition.h` дерева `CRYPTO_ENABLE_AEAD=OFF` (55 записей
   из его собственного `crypto_composition.json`), печатает ровно те же числа,
   что и без него (`.scratch/api-final/out_cand_comp.txt`,
   `out_add_comp.txt` — diff пуст). Таблица параметров — статические данные при
   каждой записи реестра, поэтому отключение семейства меняет *число*
   доступных записей, но не раскладку и не смысл строк.

## 1. Инварианты, которые дизайн не трогает

- Два экспортируемых символа: `crypto_get_alg`, `crypto_get_algorithms`
  (гейт `check_exports`). Новый API — данные и указатели функций внутри
  существующих дескрипторов, третьих экспортов не появляется.
- Реестр неизменяем, статичен, `.rodata`; ничего не строится при init.
- Ни одной аллокации в собственном API и обёртках; контексты принадлежат
  вызывающему; ядра (`src/kernels/**`, `src/foundation/upstream/**`) не
  правятся.
- Строгий C17 без расширений в собственном коде; никаких new-зависимостей.
- Раскладка и словарь не зависят от конфигурации сборки: ни одной
  препроцессорной развилки `CRYPTO_ENABLE_*` в модели, таблица параметров —
  статические данные при каждой записи реестра. Замерено в §0.5.
- Никакого «универсального динамического типа параметров», runtime-интерпретатора
  строковых ключей или рефлексии: модель — статические таблицы, closed-set
  словари id/shape/rule, компилируемый consumer loop.
- Потребитель: один способ discover (`param_table`), один способ вызвать
  (`ctx_init_ex` со парами id/значение), отсутствие параметра в таблице
  означает «моделью не описано», а не ошибку.

## 2. Типы: полные C17-декларации

```c
/* ---- identifiers: закрытый словарь, append-only ---- */
enum crypto_param_id {
    CRYPTO_PARAM_OUTPUT_SIZE   = 0,   /* digest/tag/key-out этого вызова   */
    CRYPTO_PARAM_KEY_SIZE      = 1,
    CRYPTO_PARAM_NONCE_SIZE    = 2,
    CRYPTO_PARAM_SALT_SIZE     = 3,
    CRYPTO_PARAM_SECRET_SIZE   = 4,
    CRYPTO_PARAM_INFO_SIZE     = 5,
    CRYPTO_PARAM_MEMORY_KIB    = 6,
    CRYPTO_PARAM_ITERATIONS    = 7,
    CRYPTO_PARAM_LANES         = 8,
    CRYPTO_PARAM_SEED          = 9,   /* size_t seed, см. §3.11 fast_hash  */
    CRYPTO_PARAM_MAX_REQUEST   = 10,  /* RNG ceiling                         */
    CRYPTO_PARAM_CUSTOM_SIZE   = 11,  /* длина custom/crypt_params payload   */
    CRYPTO_PARAM_PASSWORD_SIZE = 12,
    CRYPTO_PARAM_HASHLEN       = 13   /* синтетический источник для DEPENDS  */
    /* 14..31 зарезервированы за библиотекой; consumer-расширений нет. */
};

/* ---- shape: как выглядит допустимое множество значений ---- */
enum crypto_param_shape {
    CRYPTO_PARAM_SHAPE_FIXED   = 0,   /* ровно min (max==min, step==0)      */
    CRYPTO_PARAM_SHAPE_RANGE   = 1,   /* непрерывно [min..max]              */
    CRYPTO_PARAM_SHAPE_STEP    = 2,   /* min, min+step, ... <= max          */
    CRYPTO_PARAM_SHAPE_SET     = 3,   /* {set[0..set_len-1]}, up to 16      */
    CRYPTO_PARAM_SHAPE_DEPENDS = 4    /* окно = f(other_id) через rule      */
};

/* ---- stage: когда значение фиксируется ---- */
enum crypto_param_stage {
    CRYPTO_PARAM_STAGE_AT_OPERATION = 0, /* аргументом one-shot операции    */
    CRYPTO_PARAM_STAGE_AT_INIT      = 1  /* ctx_init_ex при инициализации   */
};

/* modes: маска CRYPTO_MODE_*; 0 — описательная строка, не параметр вызова
   (напр. синтетический HASHLEN). Значения совпадают с битами 0x1/0x2
   пропозала §4.1. */
#define CRYPTO_MODE_ONE_SHOT   0x1u
#define CRYPTO_MODE_STREAMING  0x2u

/* ---- rule: закрытый словарь зависимых ограничений ---- */
enum crypto_param_rule {
    CRYPTO_PARAM_RULE_NONE         = 0, /* не DEPENDS                       */
    CRYPTO_PARAM_RULE_DEP_EQUAL    = 1, /* value(self) == value(other_id)   */
    CRYPTO_PARAM_RULE_DEP_MIN_MULT = 2  /* value(self) >= factor*value(other_id),
                                           factor хранится в step           */
};

/* flags (байт `reserved` пропозала становится значащим — см. §5.4) */
#define CRYPTO_PARAM_F_OPTIONAL  0x01u /* параметр можно не передавать:
                                          значение по умолчанию — поле
                                          дескриптора (digest_size и т.п.)  */

typedef struct crypto_param_desc {
    uint16_t id;         /* enum crypto_param_id                            */
    uint8_t  shape;      /* enum crypto_param_shape                         */
    uint8_t  stage;      /* enum crypto_param_stage                         */
    uint8_t  modes;      /* CRYPTO_MODE_* bitmask; 0 = описание             */
    uint8_t  flags;      /* CRYPTO_PARAM_F_*                                */
    uint16_t rule;       /* enum crypto_param_rule, nonzero iff DEPENDS     */
    uint16_t other_id;   /* id источника для DEPENDS, иначе 0               */
    size_t   min;        /* FIXED: значение; иначе нижняя граница          */
    size_t   max;        /* верхняя граница; FIXED: == min                  */
    size_t   step;       /* STEP: шаг; DEPENDS+DEP_MIN_MULT: factor; 0      */
    const uint64_t *set; /* SET: массив значений; иначе NULL                */
    size_t   set_len;    /* SET: длина (0..16); иначе 0                     */
} crypto_param_desc;
/* 64-bit: sizeof 56, alignof 8 (проверено пробником). */

typedef struct crypto_param_value {
    uint16_t id;         /* enum crypto_param_id                            */
    size_t   value;
} crypto_param_value;    /* 64-bit: sizeof 16, alignof 8 (проверено). */
```

Правила словаря (все — append-only, удаление значения в v1.x запрещено):
`SET` ограничен 16 значениями (все реальные множества — 2..3); больше не
потребуется без нового shape. Новые id — только с конца диапазона 0..13;
значения 14..31 заняты библиотекой. `rule` 3..15 зарезервированы.

## 3. Изменения `crypto_algorithm`

К union-family существующего дескриптора добавляются ровно два поля (append
после текущих членов, до `crypto_crc_params` — порядок внутри фиксирован и
покрывается ABI-тестом):

```c
struct crypto_algorithm {
    /* ... все существующие поля без изменений (sizeof 184 → 200) ... */
    const crypto_param_desc *param_table; /* NULL = «семья не моделируется»;
                                             в v1.0 NULL запрещён для всех
                                             62 ID (см. §7) */
    uint32_t                 param_count; /* 0 = смоделировано, параметров
                                             нет; строки таблицы — статичны */
};
```

- Измеренная раскладка настоящего объявления: `sizeof(crypto_algorithm)`
  184 → **208**, align 8, `param_table` на 192, `param_count` на 200. Хвост
  стоит *после* union, поэтому на размер влияет и growth ops-структур из §4;
  если слот `ctx_init_ex` в этот раунд не добавлять, получается 200
  (`param_table` 184, `param_count` 192). Оба числа сняты с кандидатских
  заголовков пробой §0.4, не с расчётной схемы.
- Ни одно существующее поле не переопределяется, не меняет смещения до
  хвоста union-области и не меняет семантику; source-совместимость полная,
  binary-совместимость — нет (это и есть отдельный вопрос утверждения ABI).
- Таблицы — `static const` в `.rodata` библиотеки, время жизни — весь
  процесс; consumer вправе кешировать указатели и строки (§8.2).

## 4. Изменения таблиц операций

Только два семейства получают новый слот — там, где существует
`ctx_init`, чьё поведение нужно параметризовать (OQ-10):

```c
struct crypto_hash_ops {
    /* ... hash, ctx_init, ctx_absorb, ctx_squeeze/finalize, ctx_reset,
       ctx_clone — без изменений ... */
    int (*ctx_init_ex)(void *ctx, const crypto_param_value *vals,
                       size_t count);   /* append, последний слот */
};
struct crypto_mac_ops {
    /* ... generate, verify, ctx_init, ... — без изменений ... */
    int (*ctx_init_ex)(void *ctx, const crypto_param_value *vals,
                       size_t count);   /* append, последний слот */
};
```

- `ctx_init(ctx)` ≡ `ctx_init_ex(ctx, NULL, 0)`: значения по умолчанию —
  штатные поля дескриптора (`digest_size`, `tag_size`). Старый путь не
  помечается deprecated и продолжает работать (миграция M6 — отдельное
  решение позже v1.0).
- KDF/PBKDF/cipher/AEAD **не** получают `ctx_init_ex`: их переменные входят
  аргументами в сами one-shot функции (уже в ABI), а streaming-инициализации
  с числовым выбором нет ни у одного ID этих семейств (cipher-контекст
  chacha20 не параметризуется; xchacha20 streaming отсутствует — конвенция
  RD-6, фиксируется таблицей modes, §7.9).
- Прогу `ctx_init_ex == NULL` для hash/mac означает «параметрической
  инициализации нет» — корректно для фиксированных sha2/sha3 и всех фиксированных
  MAC; вызов через NULL-слот потребителем — ошибка использования, не API-состояние.
- Побочный эффект, который надо видеть при утверждении: `crypto_mac_ops` —
  крупнейший член union внутри дескриптора (152 байта), поэтому append слота
  добавляет 8 байт не только к ops-структуре (`sizeof` 152 → 160; у hash_ops
  104 → 112), но и к самому `crypto_algorithm` (§3, проба `.scratch/api-final/
  layout_common.c`). Само по себе это не ломает ни один существующий offset:
  fields до union стоят там же, где стоили.

## 5. Семантика модели

### 5.1 Форма (shape)

| shape | допустимые значения | инварианты строки |
|---|---|---|
| FIXED | ровно `min` | `max == min`, `step == 0`, `set == NULL` |
| RANGE | `[min..max]` непрерывно | `step == 0`, `set == NULL`, `max >= min` |
| STEP | `min + k*step <= max` | `step > 0`, `set == NULL` |
| SET | `{set[i]}` | `set != NULL`, `1 <= set_len <= 16`, строго возрастает, `min == set[0]`, `max == set[set_len-1]` |
| DEPENDS | окно задано `rule` | `rule != NONE`, `other_id` — другой id этой же таблицы или дескрипторное поле (см. 5.3) |

### 5.2 Стадия (stage) и режимы (modes)

`AT_OPERATION` — значение передаётся аргументом операции (`hash(out_len)`,
`mac_generate(tag_len)`, `kdf(out_len, secret_len, info_len, ...)`).
`AT_INIT` — значение фиксируется `ctx_init_ex` и более не меняется до
`ctx_reset` (blake2-выход в streaming, §7.4). `modes` говорит, в каких
режимах алгоритма параметр вообще осмыслен (ONE_SHOT / STREAMING / оба);
для `AT_INIT`-строк modes обязан содержать STREAMING.

Уточнение, применённое при реализации (иначе конвенция читается двусмысленно):
`AT_INIT` — это ровно «значение можно зафиксировать через `ctx_init_ex`».
Аргумент инициализации, у которого для этого есть отдельная сигнатура
(`xof.ctx_init_params` с N/S, `mac.generate_ext`/`verify_ext` с name/suffix,
`fast_hash.ctx_init_seeded` с seed), остаётся строкой `AT_OPERATION`: значение
фиксируется на весь контекст, но канал для него — именованный вызов, а не
таблица. Таблица в этом случае описывает Accepted set того же аргумента, а `modes`
указывает, каким путём он передаётся. Инвариант гейта: строка `AT_INIT`
допустима только у записи, у которой `ctx_init_ex` ненулевой, — «стадия обещает,
вызвать нельзя» не проходит.

Это решает «момент выбора» из §3.13 пропозала: у blake2b one-shot —
OUTPUT_SIZE AT_OPERATION, у blake2b streaming — тот же id AT_INIT; обе строки
живут в одной таблице, consumer читает пару (id, stage).

### 5.3 Зависимые ограничения (rule)

Закрытый двухэлементный словарь. `DEP_EQUAL`: значение self обязано равняться
значению источника (`hkdf` output == synthetic HASHLEN). Источник-константа
(равенство длине хэша, жёстко вшитой в ID) моделируется **синтетической
строкой** `HASHLEN` с `modes == 0`: она ничего не принимает в
`ctx_init_ex`, только информирует и связывается `other_id`. `DEP_MIN_MULT`:
`value(self) >= step * value(other_id)` — стандарт argon2 `mem_kib >=
8*lanes` (`step == 8`, `other_id == LANES`). Иных правил v1 не содержит;
полное покрытие — §7.

### 5.4 Отсутствующие, неограниченные и sentinel-значения

Итоговая политика (конкретизирует вопрос пропозала §9.3, в духе D4):

1. **param_table — источник истины.** Sentinel-соглашения legacy-полей
   (`max_request=2^32-1`, `maxdata=0` у AES, `SIZE_MAX` у kmac/xchacha20)
   не отменяются и не правятся (это сломало бы consumers M0), но больше
   ничего не значат: точное окно читается из строки таблицы.
2. **В таблицах sentinel запрещён.** `max` обязан равняться пределу, который
   реально проверяет обёртка (`CF_BLAKE3_XOF_MAX_OUTPUT`, `CF_XKCP_MAX_BYTES`,
   `CF_HACL_KDF_INFO_LIMIT`, …). Гейт M2 компилирует пробник и сверяет
   число из таблицы с константой — «модель врёт про лимит» становится
   падающей проверкой, а не прозой.
3. **Немоделируемый параметр просто отсутствует в таблице**; отсутствие —
   не ошибка и не «ноль». (Пример: KEM ct/ss не параметры вызова.)
4. **Опциональность** — флаг `CRYPTO_PARAM_F_OPTIONAL`: параметр можно не
   передавать в `ctx_init_ex` (тогда значение по умолчанию из legacy-поля);
   `min == 0` при этом не требуется и не подменяет смысл (salt_len=0 vs
   salt omitted различаются именно флагом).
5. Флаг UNLIMITED из черновиков **не вводится**: после §0.3 «безлимитных»
   стримов не осталось (везде есть конечный impl-предел, кроме xchacha20,
   чей суммарный поток 2^70 превышает `size_t` — для него используется
   `RANGE [1..SIZE_MAX]` + документированное примечание «stream-период шире
   addressable window»; отдельного бита не нужно). Байт flags освобождён
   для будущего append.

## 6. Правила валидации

### 6.1 `ctx_init_ex`

Порядок проверок фиксирован (существующие коды ошибок, новые не вводятся):

1. `ctx == NULL` → `CRYPTO_ERR_INVALID_ARG`; magic/тип контекста →
   `CRYPTO_ERR_CONTEXT` (как в штатных ctx-путях).
2. `vals == NULL && count > 0` → `INVALID_ARG`; `count == 0` — валидно,
   ≡ `ctx_init` (все значения по умолчанию).
3. Дубликат `id` в `vals` → `INVALID_ARG`.
4. Для каждой пары: id существует в таблице, `stage == AT_INIT`,
   `modes & CRYPTO_MODE_STREAMING != 0`, иначе `INVALID_ARG`
   («параметр не принимается на этой стадии» — не отдельная ошибка).
5. Значение проверяется по shape (§5.1). DEPENDS-строки проверяются вторым
   проходом после сбора всех vals (источник мог идти позже в массиве).
6. Любое неуспешное место — контекст **не** модифицирован (fail-closed,
   без частичной фиксации); `*written` не определяется (контракт OQ-2).

Не-OPTIONAL-параметр, отсутствующий в `vals`, принимается со значением по
умолчанию только если у него есть дескрипторный default; сейчас таких
параметров без default нет, правило резервируется словарём flags.

### 6.2 One-shot операции

Сигнатуры и проверки не меняются. Таблица **описывает** уже существующие
валидации; расхождение «код принимает иначе, чем таблица» — дефект гейта
`check_param_tables` (M2), а не поведение API. Единственное изменение
поведения в v1-волне отсутствует: реализация модели — add-only.

### 6.3 Lookup-семантика

«Параметра нет в таблице» ≠ ошибка: это «моделью не описано / не настраивается».
Consumer-loop (§9) обязан обрабатывать отсутствие строки штатно. Передача в
`ctx_init_ex` id, которого нет в таблице алгоритма, — `INVALID_ARG` (п.4).

## 7. Применимость: все 62 registry ID

Обозначения строк: `id:shape[окно]@стадия/режимы{flags}`; op = AT_OPERATION,
in = AT_INIT; 1/2/3 = modes ONE_SHOT/STREAMING/оба; def = OPTIONAL с
дескрипторным default. Окна — живой дамп реестра и константы обёрток (§0.3).

### 7.1 KEM (2) — `param_count = 0`

ml-kem-1024, sntrup1277: пользовательских числовых параметров нет; pk/sk/ct/ss
— capacity-поля дескриптора, не параметры вызова. Смоделировано пустой
таблицей.

### 7.2 Sign (2) — `param_count = 0`

ml-dsa-87, slh-dsa-sha2-256f: параметры вызова отсутствуют; pure-only
(`crypto.h:143-145`) — ограничение режима, а не параметр; остаётся текстом
контракта + caps (остаток §7.13-2).

### 7.3 RNG (1)

system-rng: `MAX_REQUEST:RANGE[1..2^32−1]@op/1` (impl-предел BCrypt —
константа привязана гейтом). Sentinel-«огромное число» из §3.3 превращается
в проверяемое окно.

### 7.4 Hash (10)

| ID | строки таблицы |
|---|---|
| blake2b | `OUTPUT_SIZE:RANGE[1..64]@op/3{def=64}` + `OUTPUT_SIZE:RANGE[1..64]@in/2{def=64}` |
| blake2s | то же с [1..32], def=32 |
| sha224/256/384/512, sha3-224/256/384/512 | `OUTPUT_SIZE:FIXED[d]@op/3` |

Две стадии одного id — ответ на OQ-10: streaming-выбор длины выхода blake2
фиксируется `ctx_init_ex(..., {OUTPUT_SIZE, n})`; один меньший finalize без
инициализации остаётся `INVALID_ARG` (асимметрия §3.4 сохранена как факт, но
теперь она **данные**, а не проза).

### 7.5 XOF (9)

| ID | строки |
|---|---|
| shake128/256 | `OUTPUT_SIZE:RANGE[1..SIZE_MAX]@op/3` (addressable window, §5.4-5) |
| blake3-xof | `OUTPUT_SIZE:RANGE[1..0xFFFFFFFF]@op/3` (impl, `cf_blake3.h:44`) |
| cshake128/256 | `OUTPUT_SIZE:RANGE[1..SIZE_MAX/8]@op/3` (`CF_XKCP_MAX_BYTES`) + `CUSTOM_SIZE:RANGE[...]@op/3{def}` |
| turboshake128/256 | `OUTPUT_SIZE:RANGE[1..SIZE_MAX/8]@op/3` + `CUSTOM_SIZE`(домен D — остаток §7.13-1) |
| kt128/256 | `OUTPUT_SIZE:RANGE[1..SIZE_MAX/8]@op/3` + `CUSTOM_SIZE:RANGE[0..CF_XKCP_KT_CUSTOM_MAX]` |

### 7.6 MAC (13)

| ID | строки |
|---|---|
| blake2b-keyed | `KEY_SIZE:RANGE[1..64]@in/2` + `OUTPUT_SIZE:RANGE[1..64]@in/2{def=64}` + `OUTPUT_SIZE:RANGE[1..64]@op/3{def=tag}` |
| blake2s-keyed | то же [1..32] |
| blake3-keyed | `KEY_SIZE:FIXED[32]@in/2`, `OUTPUT_SIZE:FIXED[32]@op/3` (impl-сужение std — §7.13-3) |
| siphash-2-4 | `KEY_SIZE:FIXED[16]@op/1`, `OUTPUT_SIZE:FIXED[8]@op/1` |
| kmac128 | `KEY_SIZE:RANGE[16..2^61−1]@op/3{def — см. 7.13-4}`, `OUTPUT_SIZE:RANGE[8..2^61−1]@op/3{def=64}`, `CUSTOM_SIZE` |
| kmac256 | `KEY_SIZE:RANGE[32..2^61−1]`, `OUTPUT_SIZE:RANGE[8..2^61−1]`, `CUSTOM_SIZE` |
| hmac-sha2{256,384,512}, hmac-sha3-{256,384,512} | `KEY_SIZE:RANGE[1..2^32−1]@op/1` (impl), `OUTPUT_SIZE:FIXED[t]@op/1` |
| poly1305 | `KEY_SIZE:FIXED[32]@op/1`, `OUTPUT_SIZE:FIXED[16]@op/1` |

`2^61−1` у kmac — теперь **стандартный ceil как число**, а не «SENT»-звёздочка
из §3.6: SP 800-185 ceiling записан в max, гейт сверяет с проверкой обёртки.

### 7.7 KDF (4)

| ID | строки |
|---|---|
| blake3-derive-key | `OUTPUT_SIZE:RANGE[1..2^20]@op/1` (impl), `SECRET_SIZE:RANGE[0..SIZE_MAX]@op/1{def}`, `CUSTOM_SIZE` |
| hkdf-sha256 | `HASHLEN:FIXED[32]@·/0`, `OUTPUT_SIZE:RANGE[1..8160]@op/1`, `SECRET_SIZE:DEPENDS(rule=DEP_EQUAL, other=HASHLEN)@op/1`, `INFO_SIZE:RANGE[0..4096]@op/1{def=0}` |
| hkdf-sha384 | то же, [1..12240], HASHLEN 48 |
| hkdf-sha512 | то же, [1..16320], HASHLEN 64 |

COND `prk_len == hashlen` (`cf_hacl_kdf.c:148`) становится DEPENDS-строкой;
скрытый `info ≤ 4096` (`CF_HACL_KDF_INFO_LIMIT`) — явной INFO_SIZE-строкой;
оба — в той же таблице, что и остальное.

### 7.8 PBKDF (1)

argon2id: `OUTPUT_SIZE:RANGE[4..1024]@op/1` (impl), `SALT_SIZE:RANGE[8..256]@op/1`,
`PASSWORD_SIZE:RANGE[0..2^20]@op/1{def}`, `MEMORY_KIB:DEPENDS(RANGE[8..4194304],
rule=DEP_MIN_MULT, other=LANES, step=8)@op/1`, `ITERATIONS:RANGE[1..64]@op/1`,
`LANES:RANGE[1..8]@op/1`. Стандартное `mem ≥ 8·lanes` — первый и единственный
не-равенственный rule словаря.

### 7.9 Cipher (5) и AEAD (7)

| ID | строки |
|---|---|
| aes-128/192/256 | `KEY_SIZE:FIXED[k]@op/1` (без nonce-строки; `maxdata=0` — legacy-конвенция §5.4-1) |
| chacha20 | `KEY_SIZE:FIXED[32]`, `NONCE_SIZE:FIXED[12]` @op/3 |
| xchacha20 | `KEY_SIZE:FIXED[32]`, `NONCE_SIZE:FIXED[24]` @op/1 (ctx=0 ⇒ STREAMING нет — caps, конвенция RD-6) |
| ascon-aead128 | `KEY_SIZE:FIXED[16]`, `NONCE_SIZE:FIXED[16]`, `OUTPUT_SIZE:FIXED[16]` @op/1 |
| aegis-256 | `KEY_SIZE:FIXED[32]`, `NONCE_SIZE:FIXED[32]`, `OUTPUT_SIZE:SET{16,32}@op/1` — ядро OQ-4 |
| aes-{128,192,256}-gcm | `KEY_SIZE:FIXED[k]`, `NONCE_SIZE:FIXED[12]` (impl-сужение std — §7.13-3), `OUTPUT_SIZE:FIXED[16]` |
| chacha20-poly1305 | `KEY_SIZE:FIXED[32]`, `NONCE_SIZE:FIXED[12]`, `OUTPUT_SIZE:FIXED[16]` |
| xchacha20-poly1305 | `KEY_SIZE:FIXED[32]`, `NONCE_SIZE:FIXED[24]`, `OUTPUT_SIZE:FIXED[16]` + sentinel-потолок потока — §5.4-5 |

Capacity-числа (`max_pt`, `max_ad`) параметрами не являются и остаются
поля дескриптора (их std/impl-различие — §7.13-3).

### 7.10 fast_hash (5)

xxh32: `OUTPUT_SIZE:FIXED[4]@op/3`, `SEED:RANGE[0..SIZE_MAX]@op/3{def=0}`;
xxh64/xxh3-64/rapidhash: [8]; xxh3-128: [16]. `SEED`-строка делает скрытый
аргумент seed (`crypto.h:507-512`) частью модели. rapidhash: modes=1.

### 7.11 checksum (3)

crc32/crc32c/crc64-xz: `param_count = 0`; описательный под-дескриптор
`crypto_crc_params` (прецедент §3.12) остаётся каналом — битовые поля poly/
refin/… не size-параметры и в словарь id не входят.

### 7.12 Итог покрытия

62/62 ID имеют модель (NULL-таблица не используется ни для одного); все семь
дефектов §3.13 пропозала покрыты, кроме шести остатков ниже.

### 7.13 Остатки модели v1 (записаны честно)

1. Домен-байт `D ∈ [0x01..0x7F]` TurboSHAKE — не size-параметр; словарём id
   v1 не выражается, остаётся валидацией кода (OQ-5) + текстом.
2. `pure-only` sign-режима и «нет detached/streaming»-ограничения — caps/текст,
   не таблица (число их не описывает).
3. Различие «impl-сужение стандарта vs свойство алгоритма» (gcm nonce/tag,
   hmac без truncation, blake3-keyed variable-out) — аннотируется только
   документацией: модель говорит «что принимается», а не «почему».
4. Окна kmac `key` для oneshot-пути: def-значение читать из legacy-поля
   key_size при реализации M1 (живой дамп пока не даёт единого canonical),
   зафиксировать пробой, не догадкой. — Закрыто при реализации:canonical взят
   из live-дампа реестра, а не из памяти о legacy-поле.
5. HKDF: prk — промежуточное значение, а не параметр вызова; ни один id
   словаря v1 его не описывает. Равенство «extract → expand» одному `derive`
   и согласованность пары (`extract == NULL` ровно когда `expand == NULL`)
   остаются поведенческими проверками, не строками таблицы.
6. Keyed-MAC: у инициализатора `ctx_init(ctx, key, key_len, nonce, nonce_len)`
   уже есть аргументы, и `ctx_init_ex` не даёт канала «ключ + длина тега» в
   одном вызове, поэтому слот `mac_ops.ctx_init_ex` в 1.0 заполнен нулём у всех
   13 записей семейства. Длина тега описана строками `AT_OPERATION` (commit в
   `ctx_init` у blake2-keyed, выбор в `ctx_generate` у KMAC). Это не
   незакрытая часть M3, а осознанный остаток модели v1.

## 8. Lifetime, ABI и расширяемость

### 8.1 Время жизни дескрипторов

`param_table`, строки, массивы `set` — `static const` внутри библиотеки,
валидны всю жизнь процесса, идентичны между вызовами `crypto_get_alg` для
одного id. Вызывающий не копирует и не освобождает их. `vals` для
`ctx_init_ex` принадлежит вызывающему и читается только во время вызова
(значения копируются в контекст; аллокаций нет).

### 8.2 Правила расширения словарей

- Все enum-значения и биты — append-only в рамках мажорной версии; удаление,
  переименование и смена смысла запрещены. Зарезервированные диапазоны
  (id 14..31, rule 3..15, биты flags 0x02..0x80, mode-биты 0x4+) — только
  через новое решение владельца.
- Новые слоты в ops-таблицах — только в конце структуры (как `ctx_init_ex`),
  детектируются consumer'ом по NULL.
- Строка таблицы обязана проходить инварианты §5.1; гейт M2 проверяет их над
  всем реестром (включая «FIXED ⇒ min==max», «SET ⇒ отсортированно и
  согласовано с min/max», «DEPENDS ⇒ rule≠NONE и other_id в той же таблице»,
  «AT_INIT ⇒ modes содержит STREAMING»).
- Формат таблицы не самоописываемый (нет версии внутри): версия = версия
  библиотеки; layout зафиксирован компилируемым ABI-тестом `tests/test_abi.c`
  (`crypto_param_desc` 56/8, `crypto_param_value` 16/8, `crypto_algorithm`
  208/8, смещения новых полей 192/200, слоты `ctx_init_ex` 104 у hash_ops и 152
  у mac_ops). Вариант 200/184+192 из чек-листа §11.5 отклонён владельцем.

### 8.3 Совместимость

- Source: весь существующий код consumers компилируется без правок (поля не
  тронуты, `ctx_init` жив).
- Binary: разрыв 184 → 208 совершился в волне реализации 2026-12-08 —
  осознанная цена модели; пересборка consumers обязательна, о чём CHANGELOG 1.0.0
  говорит явно. Привязан к релизу 1.0.0 (D7). Состав реестра на раскладку не
  влияет (§0.5), так что один и тот же заголовок годится для любой конфигурации
  `CRYPTO_ENABLE_*`; `test_abi` регистрируется в каждой конфигурации.

## 9. Примеры: старый и новый API (C17)

### 9.1 Фиксированный хэш — без изменений

```c
const crypto_algorithm *a = crypto_get_alg(CRYPTO_ID_HASH_SHA256);
uint8_t d[32]; size_t written = 0;
if (a->u.hash.hash(d, sizeof d, CRYPTO_OUT_HASH, msg, msg_len, &written) != CRYPTO_OK) { /* ... */ }
```

### 9.2 Blake2b streaming с укороченным выходом (закрытие OQ-10)

```c
/* было: digest_size из дескриптора (64), финал на 32 — INVALID_ARG */
uint8_t ctx[288];
const crypto_param_value v[] = { { CRYPTO_PARAM_OUTPUT_SIZE, 32 } };
int rc = a->u.hash.ctx_init_ex(ctx, v, 1);          /* было: ctx_init(ctx) */
/* ... ctx_absorb ... */
rc = a->u.hash.ctx_finalize(d, 32, ctx);            /* теперь OK */
```

### 9.3 Discover дискретного множества тегов (закрытие OQ-4)

```c
const crypto_algorithm *a = crypto_get_alg(CRYPTO_ID_AEAD_AEGIS256);
for (uint32_t i = 0; i < a->param_count; i++) {
    const crypto_param_desc *p = &a->param_table[i];
    if (p->id == CRYPTO_PARAM_OUTPUT_SIZE && p->shape == CRYPTO_PARAM_SHAPE_SET) {
        for (size_t k = 0; k < p->set_len; k++)
            printf("tag %llu\n", (unsigned long long)p->set[k]); /* 16, 32 */
    }
}
```

### 9.4 Argon2id с зависимым ограничением (многопараметрический случай)

```c
/* std-ограничение mem >= 8*lanes видно из таблицы как DEP_MIN_MULT; */
/* consumer может проверить его до вызова, а может положиться на */
/* INVALID_ARG обёртки — поведение вызова не изменилось.            */
uint8_t out[32]; size_t written;
rc = kdf(out, sizeof out, pwd, pwd_len, salt, salt_len,
         19 /*t*/, 65536 /*m KiB*/, 4 /*lanes*/);
```

### 9.5 Универсальный печать-лимит (XOF, без угадывания sentinel)

```c
int print_xof_max(const crypto_algorithm *a) {
    for (uint32_t i = 0; i < a->param_count; i++) {
        const crypto_param_desc *p = &a->param_table[i];
        if (p->id == CRYPTO_PARAM_OUTPUT_SIZE && p->stage == CRYPTO_PARAM_STAGE_AT_OPERATION) {
            if (p->shape == CRYPTO_PARAM_SHAPE_RANGE) {
                printf("max squeeze = %zu\n", p->max); /* 0xFFFFFFFF, SIZE_MAX/8, ... */
                return 1;
            }
        }
    }
    return 0; /* не XOF — молча, не ошибка */
}
```

### 9.6 HKDF: зависимость и скрытый лимит стали данными

```c
/* было: info<=4096 проверялся молча; prk_len==hashlen — текстом */
const crypto_param_desc *hk = find_param(a, CRYPTO_PARAM_INFO_SIZE);
assert(hk && hk->max == 4096);                 /* CF_HACL_KDF_INFO_LIMIT */
const crypto_param_desc *prk = find_param(a, CRYPTO_PARAM_SECRET_SIZE);
assert(prk->shape == CRYPTO_PARAM_SHAPE_DEPENDS &&
       prk->rule == CRYPTO_PARAM_RULE_DEP_EQUAL); /* == HASHLEN-строка */
```

## 10. План реализации и проверки (после утверждения ABI)

| Шаг | Содержание | Доказательство |
|---|---|---|
| M1 | типы/слова в `include/crypto.h`, append полей и слотов, заполнение 62 таблиц (+ kmac def — пробой), `sizeof`-фиксация | сборка 8 конфигураций; `abi_probe` 200/56/16 |
| M2 | гейт `tests/check_param_tables.py`: инварианты §5.1/§8.2, сверка окон с константами обёрток (компилируемый пробник), сверка capability-выводимости | negative controls в `test_infra_negative.py` в обе стороны (сдвинутая граница FAIL, легитимная таблица PASS) |
| — | реализовано иначе: инварианты в `tests/test_crypto.c` (сверка окон прямо с полями дескриптора, без промежуточного пробника), соответствие таблицы поведению — sweep'ом в `tests/foundation/test_capabilities.c` с `--selftest` из четырёх мутаций; файла `check_param_tables.py` нет намеренно | см. `API-ABI-FINAL-2026-12-08.md` §3 |
| M3 | `ctx_init_ex` во всех hash/mac-обёртках с окном blake2 AT_INIT; `ctx_init` переимплементируется как тонкая обёртка поверх него (один код) | `test_foundation_capabilities` NOTE-строки blake2 исчезают; новые KAT-сценарии blake2 short-finalize |
| M4 | capability-выводимость `VARIABLE` для всех семейств + обновление `check_registry` | 62/62 согласованы; diff capability-слов пуст |
| M5 | документация: README, `include/crypto.h` kernel-doc, страницы DOCS-Web API-секции | validate_docs coverage |

Итог волны (2026-12-08): M1–M4 закрыты, M5 в процессе. M3 выполнено иначе, чем
сформулировано в этой строке: слот `ctx_init_ex` добавлен в обе ops-таблицы, но
ненулевой он только там, где есть параметр, не являющийся аргументом
существующего инициализатора, — в 1.0 это `blake2b` и `blake2s`; у 13 MAC-записей
слот NULL по остатку §7.13-6. Доказательства и замеренные числа —
`API-ABI-FINAL-2026-12-08.md`; полный набор тестов на этой ноге 53/53.

CT/алгоритмического поведения изменения не касаются: ни одна существующая
валидация не ослабляется и не ужесточается (add-only, §6.2); единственная
новая поверхность — `ctx_init_ex`, покрытая собственными негативными
тестами (unknown id, wrong stage, duplicate, bounds, alias vals-буфера).

## 11. Что именно утверждает владелец (чек-лист ABI)

Декларации §2/§3/§4 существуют не как текст: кандидатский заголовок собран и
прогнан в двух вариантах, consumer-модель (§9) собрана и прогнана на GCC 16.2.0
и Clang 23.1.5 с `-std=c17 -pedantic-errors -Wall -Wextra` без единого
предупреждения, 11/11 проверок модели дали `ok`, вывод компиляторов совпал.
Файлы: `.scratch/api-final/{inc,inc_tail}/crypto.h`,
`layout_common.c`, `layout_added.c`, `consumer_probe.c`.

1. Layout и словарь §2 (param_desc 56/8, param_value 16/8) — да/нет.
2. Append `param_table/param_count` к дескриптору и `ctx_init_ex` только в
   hash_ops/mac_ops (§3, §4) — да/нет.
3. Sentinel-политика §5.4 (таблицы — источник истины, legacy-поля не
   правятся, UNLIMITED-бита нет) — да/нет.
4. capability-выводимость VARIABLE без нового бита за дискретность — да/нет.
5. Число ABI-разрыва: **208** (полный вариант: поля + ops-слоты, §0.4) или
   **200** (поля дескриптора, `ctx_init_ex` отложен до отдельной волны) —
   что фиксируем в ABI-тесте. Расхождение с прежней оценкой документа
   (200 «для всего») — следствие роста union из §4, а не новая идея.
6. Список остатков §7.13 принимается как «не моделируется в v1» — да/нет.
7. Независимость раскладки от состава реестра (§0.5) принимается как часть
   контракта: ни `#if CRYPTO_ENABLE_*`, ни CFG-зависимых строк в модели — да/нет.
8. Момент бинарного ABI-разрыва — привязать к релизу 1.0.0 (D7) — да/нет.

Ответы владельца получены 2026-12-08. Явно назван пункт 5: **208** (вариант 200
отклонён, перенос расширенной инициализации на следующий релиз не требуется).
Остальные пункты чек-листа закрыты одной формулировкой директивы —
«реализовать окончательный API согласно согласованной параметрической модели и
всем ранее выданным замечаниям», то есть модель §2/§3/§4/§5.4 с
capability-выводимостью VARIABLE принимается как написанная; независимость
раскладки от состава реестра (пункт 7) и привязка разрыва к 1.0.0 (D7, пункт 8)
отдельного ответа не требовали. Отдельных построчных «да» по 1–4 и 7–8 не было —
здесь зафиксировано ровно то, что сказано владельцем, без домысла. Пункт 6 на
момент ответа касался четырёх остатков: §7.13-5 и §7.13-6 дописаны по факту
реализации и ничего в модели не меняют — только фиксируют, чего v1 не выражает.

До получения этих ответов код не менялся ни на байт: `include/crypto.h`,
обёртки и реестр на момент написания документа были нетронуты (кандидат жил в
`.scratch/`). Реализация пошла после утверждения.
