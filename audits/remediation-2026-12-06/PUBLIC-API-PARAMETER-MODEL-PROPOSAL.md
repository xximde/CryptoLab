# OQ-4/OQ-10/OQ-11: единая модель параметров публичного API (ПРОЕКТ, APPROVED 2026-12-05)

Статус: **проектирование, не реализация.** Конкретное изменение публичного ABI
не утверждено; ни один прототип не входит в production; `include/crypto.h` в
части ABI не изменялся. Документ подготовлен для решения владельца.

Данные инвентаризации получены не чтением документации, а живым дампом
реестра: проба `.scratch/oq10-probe/registry_dump.c` линкуется с
production-библиотекой (build-m-su, Release) и печатает все поля всех
дескрипторов; дамп — `.scratch/oq10-probe/registry_dump.txt`, 62 записи
(`registry_count=62`).

---

## §1. Проблемы текущей модели

Все пункты подтверждены живым дампом или дословными текстами `include/crypto.h`.

1. **Дискретные множества не представимы.** `aegis-256`: `tag=[16..32]` в
   дескрипторе, множество допустимых значений — {16, 32}; 24 отвергается
   валидацией, но потребитель узнаёт об этом только из прозы
   (`crypto.h:452-455`). Одного бита `CRYPTO_CAP_VARIABLE` недостаточно:
   у AEGIS он намеренно НЕ установлен (encrypt пишет ровно tag_size), хотя
   выбор длины получателем существует при decrypt_detached.
2. **Sentinel-значения неотличимы от реальных пределов.** KMAC:
   `max_key_size = max_tag_size = 2305843009213693951 = SIZE_MAX/8` —
   стандартный предел SP 800-185, а не sentinel; xchacha20 `max_data_size =
   SIZE_MAX` и blake3-derive-key `max_secret_size = SIZE_MAX` —
   «ограничено адресным пространством». Потребитель не может отличить одно
   от другого (registered §5.3 реестра этапа 1, IA-002).
3. **Параметры, проверяемые обёрткой, отсутствуют в metadata.** HKDF:
   обёртка отвергает `info_len > 4096` (`CF_HACL_KDF_INFO_LIMIT`,
   `cf_hacl.h:67`), но в `crypto_kdf_ops` нет ни поля, ни механизма
   сообщить об этом; consumer узнаёт по ошибке INVALID_ARG.
4. **XOF-потолок squeeze не отчётлив.** `crypto.h:255-256`: «the cap belongs
   to the component, and this interface has no field that reports it».
   blake3 ограничивает план до 2^32-1, shake/turboshake — не ограничивают;
   наблюдатель это не видит.
5. **Асимметрия one-shot/streaming (OQ-10).** blake2b-hash: one-shot
   принимает out_len 1..64 (`out=[1..64]`, VARIABLE), но streaming
   `ctx_init` без параметров фиксирует digest_size=64, и `ctx_finalize`
   с меньшей длиной возвращает INVALID_ARG (`crypto.h:214`). То же для
   MAC blake2b-keyed/blake2s-keyed: tag_size фиксируется при ctx_init
   (`crypto.h:296`). KMAC — контрпример: принимает любую длину окна
   в ctx_generate. Поведение валидно, но необнаружимо из metadata.
6. **`CRYPTO_CAP_VARIABLE` перегружен (OQ-11).** Сегодня бит означает
   «существует окно, выбираемое получателем» в трёх разных смыслах:
   выход hash (blake2b/s), длина тега MAC (blake2-keyed, kmac), длина выхода
   XOF (shake). Для AEAD бит не установлен даже там, где выбор есть
   (aegis-256 decrypt_detached принимает 16 и 32). Момент выбора (init vs
   operation) бит не различает (см. crypto.h:296 — комментарий честно
   описывает разницу текстом).
7. **Момент выбора нигде не закодирован.** Для hash/MAC/KDF/AEAD выбор
   длины выхода происходит в operation; для streaming BLAKE2 — в init;
   для argon2 — в operation с семью параметрами. Поле в модели отсутствует.
8. **Условные ограничения не представимы.** Пример: у HKDF `prk_len` в
   expand() обязан равняться hashlen соответствующего дескриптора —
   зависимость от другого параметра (и от того, какая операция вызывается).
   Проверка есть (`cf_hacl_kdf.c:148`), представления нет.
9. **Различия режимов (KEM/Sign) вне модели.** ML-DSA pure-подпись с
   фиксированным пустым контекстом (`crypto.h:143-145`) — ограничение
   режима, известное из комментария; контекстные параметры подписи в
   дескрипторе отсутствуют.

---

## §2. Требования к новой модели (по §12.1 постановки)

Универсальный машиночитаемый API должен представлять, для каждого параметра
каждого registry ID:

| требование | что означает |
|---|---|
| фиксированное значение | единственное допустимое |
| непрерывный диапазон | [min..max], все значения внутри допустимы |
| дискретное множество | конечный список допустимых (AEGIS {16,32}) |
| шаг | допустимы значения min + k·step ≤ max (в реестре пока нет таких, модель должна допускать) |
| условное ограничение | правило, невыразимое min/max (зависимость от другого параметра или операции) |
| момент выбора | параметр фиксируется при init (streaming) или при operation (one-shot/вызов) |
| реальные максимумы | implementation limit (то, что обёртка отвергнет) |
| стандартные максимумы | limit стандарта (может быть шире) |
| текущее значение metadata | что сегодня читает потребитель |
| проверяемость | можно ли узнать через существующий API без hardcoded-знаний |

Жёсткие ограничения (§12.6): strict C17, caller-owned contexts, без
динамических аллокаций, без mutable global state, без новых зависимостей,
immutable registry, portability, статическая и динамическая линковка, ядра
не трогаются, ровно два экспорта (`crypto_get_alg`, `crypto_get_algorithms`);
изменение структур, возвращаемых этими функциями, — отдельное ABI-решение.

---

## §3. Полная инвентаризация 62 registry ID

Обозначения: **FIX** — фиксированное; **RANGE** — непрерывный диапазон;
**SET** — дискретное множество (не выразимо текущей моделью); **COND** —
условное ограничение (не выразимо). «момент»: **op** — выбирается в операции,
**init** — фиксируется при streaming-инициализации. «лимит»: **impl** —
предел реализации (обёртка отвергнет), **std** — предел стандарта,
**sent** — sentinel-соглашение. Все числовые значения — живой дамп
(`registry_dump.txt`), не документация.

### §3.1 KEM (2)

| ID | pk | sk | ct | ss | примечание |
|---|---|---|---|---|---|
| kem_ml1024 | FIX 1568 | FIX 3168 | FIX 1568 | FIX 32 | FIPS 203, фиксированные |
| kem_sntrup1277 | FIX 2067 | FIX 3059 | FIX 1847 | FIX 32 | NIST submission, фиксированные |

Проблем: нет. Единственный тип, где текущая модель полна.

### §3.2 Sign (2)

| ID | pk | sk | sig | контекст |
|---|---|---|---|---|
| sign_ml87 | FIX 2592 | FIX 4896 | FIX 4627 | FIX пусто (pure-only, `crypto.h:143-145`) |
| slh-dsa-sha2-256f | FIX 64 | FIX 128 | FIX 49856 | FIX пусто |

Проблема: режим pure-only известен только из комментария; модель не несёт
«ограничение режима» как данные.

### §3.3 RNG (1)

system-rng: maxreq = 2^32-1 — **impl**-предел (BCryptGenRandom
`max_request_size`); std-предела нет. Oneshot. Проблема: sentinel-подобное
«огромное» значение неотличимо от «неограничено».

### §3.4 Hash (10)

| ID | digest | out | block | ctx | VARIABLE | момент | лимиты |
|---|---|---|---|---|---|---|---|
| blake2b | 64 | **RANGE [1..64]** | 128 | 288 | да | op (one-shot) / **init** (streaming) | std = impl = 64; асимметрия `crypto.h:214` |
| blake2s | 32 | **RANGE [1..32]** | 64 | 160 | да | op / **init** | std = impl = 32 |
| sha224 | 28 | FIX [28..28] | 64 | 216 | нет | — | std = impl |
| sha256 | 32 | FIX [32..32] | 64 | 216 | нет | — | std = impl |
| sha384 | 48 | FIX [48..48] | 128 | 216 | нет | — | std = impl |
| sha512 | 64 | FIX [64..64] | 128 | 216 | нет | — | std = impl |
| sha3-224 | 28 | FIX | 144 | 392 | нет | — | std = impl |
| sha3-256 | 32 | FIX | 136 | 392 | нет | — | std = impl |
| sha3-384 | 48 | FIX | 104 | 392 | нет | — | std = impl |
| sha3-512 | 64 | FIX | 72 | 392 | нет | — | std = impl |

Проблемы: OQ-10 асимметрия — у blake2b/s one-shot-выбор длины в op,
streaming-выбор в init и **не возвратен** (ctx_finalize короче — INVALID_ARG,
`crypto.h:219-224`); из дескриптора момент и асимметрия не выводимы.

### §3.5 XOF (9)

| ID | ctx | ctx_init_params | squeeze-потолок | лимит |
|---|---|---|---|---|
| blake3 | 2048 | нет | 2^32-1 на one-shot план | **impl**, моделью не отчётлив (`crypto.h:252-257`) |
| cshake128 | 448 | да (custom) | нет | SIZE_MAX (**sent**) |
| cshake256 | 448 | да | нет | SIZE_MAX (**sent**) |
| turboshake128 | 256 | да | нет | SIZE_MAX (**sent**) |
| turboshake256 | 256 | да | нет | SIZE_MAX (**sent**) |
| kt128 | 768 | да | нет | SIZE_MAX (**sent**) |
| kt256 | 768 | да | нет | SIZE_MAX (**sent**) |
| shake128 | 392 | нет | нет | SIZE_MAX (**sent**) |
| shake256 | 392 | нет | нет | SIZE_MAX (**sent**) |

Проблемы: потолок blake3 существует в обёртке, но в модели нет поля; выбор
длины — в op; SIZE_MAX не отличим от «настоящего» предела.

### §3.6 MAC (13)

| ID | key | tag | ctx | VARIABLE | режимы | лимиты |
|---|---|---|---|---|---|---|
| blake2b-keyed | **RANGE [1..64]** | **RANGE [1..64]** | 288 | да | oneshot+streaming | std = impl; tag фиксируется в **init** (`crypto.h:296`) |
| blake2s-keyed | **RANGE [1..32]** | **RANGE [1..32]** | 160 | да | oneshot+streaming | то же, **init** |
| blake3-keyed | FIX 32 | FIX 32 | 2048 | нет | oneshot+streaming | std допускает variable; наш MAC API — нет (**impl**) |
| siphash-2-4 | FIX 16 | FIX 8 | 0 | нет | oneshot | std = impl |
| kmac128 | **RANGE [16..2^61-1]** | **RANGE [8..2^61-1]** | 288 | да | oneshot+streaming, custom | 2^61-1 = SIZE_MAX/8 — **sent**; std допускает больше; канонические key=32/tag=64 |
| kmac256 | **RANGE [32..2^61-1]** | **RANGE [8..2^61-1]** | 288 | да | oneshot+streaming, custom | то же |
| hmac-sha256 | **RANGE [1..2^32-1]** | FIX 32 | 0 | нет | oneshot | 2^32-1 — **impl**; std не ограничивает; усечение тега std допускает — мы нет |
| hmac-sha384 | RANGE [1..2^32-1] | FIX 48 | 0 | нет | oneshot | то же |
| hmac-sha512 | RANGE [1..2^32-1] | FIX 64 | 0 | нет | oneshot | то же |
| hmac-sha3-256 | RANGE [1..2^32-1] | FIX 32 | 0 | нет | oneshot | то же |
| hmac-sha3-384 | RANGE [1..2^32-1] | FIX 48 | 0 | нет | oneshot | то же |
| hmac-sha3-512 | RANGE [1..2^32-1] | FIX 64 | 0 | нет | oneshot | то же |
| poly1305 | FIX 32 | FIX 16 | 0 | нет | oneshot | std = impl |

Проблемы: момент выбора tag у blake2-keyed — init, у kmac — op (любая длина
окна в ctx_generate): BITS одинаков (VARIABLE), поведение различно;
SIZE_MAX/8 у KMAC — стандартный предел-ceil, записанный как sentinel.

### §3.7 KDF (4)

| ID | out | secret | info | лимиты |
|---|---|---|---|---|
| blake3-derive-key | max 2^20 | **RANGE [0..SIZE_MAX]** | — | 2^20 **impl**; SIZE_MAX **sent** |
| hkdf-sha256 | max 8160 = 255·32 | RANGE [0..2^32-1] | **≤ 4096, в модели отсутствует** | 255·H — **std** (RFC 5869); secret/info — **impl** |
| hkdf-sha384 | max 12240 = 255·48 | RANGE [0..2^32-1] | ≤ 4096, не в модели | то же |
| hkdf-sha512 | max 16320 = 255·64 | RANGE [0..2^32-1] | ≤ 4096, не в модели | то же |

Проблемы: **COND** prk_len == hashlen при expand — проверяется
(`cf_hacl_kdf.c:148`), не представим; info-cap 4096 — единственный
«скрытый» параметр этого класса (NF-класс из OQ-8).

### §3.8 PBKDF (1)

argon2id — единственный алгоритм с настоящей многопараметрической моделью:

| параметр | окно (live) | лимит |
|---|---|---|
| out | [4..1024] | impl; std допускает 4..2^32-1 |
| salt | [8..256] | impl; std допускает больше |
| pwd | [0..2^20] | impl |
| mem (KiB) | [8..4194304] | impl (4 GiB ceiling); std — mem ≥ 8·lanes |
| iterations | [1..64] | impl; std ≥ 1 |
| lanes | [1..8] | impl |
| phc-строка | cap 512 | impl |

COND в стандарте (mem ≥ 8·lanes) не выражен; окна — все impl.

### §3.9 Cipher (5)

| ID | key | nonce | block | ctx | maxdata | режимы |
|---|---|---|---|---|---|---|
| aes-128 | FIX 16 | — | FIX 16 | 0 | **0** | oneshot+inplace |
| aes-192 | FIX 24 | — | FIX 16 | 0 | **0** | oneshot+inplace |
| aes-256 | FIX 32 | — | FIX 16 | 0 | **0** | oneshot+inplace |
| chacha20 | FIX 32 | FIX 12 | 0 | 64 | 2^32-1 (**impl**, std по блокам больше) | oneshot+streaming+inplace |
| xchacha20 | FIX 32 | FIX 24 | 0 | **0 — streaming отсутствует** | SIZE_MAX (**sent**) | oneshot+inplace |

Проблемы: **третье соглашение о sentinel** — `maxdata=0` у AES означает
«неограничено»; вместе с SIZE_MAX и SIZE_MAX/8 — три несовместимых
соглашения; отсутствие streaming у xchacha20 — решение RD-6, модель его
не выражает (caps это показывают, но связь ctx=0 ↔ «нет streaming» —
конвенция чтения).

### §3.10 AEAD (7)

| ID | key | nonce | tag | maxpt | maxad | режимы |
|---|---|---|---|---|---|---|
| ascon-aead128 | FIX 16 | FIX 16 | FIX [16..16] | 2^64-1 (impl) | 2^64-1 (impl) | oneshot, combined+inplace, **нет detached** |
| aegis-256 | FIX 32 | FIX 32 | **SET {16, 32}, записан как [16..32]** | 2^64-1 (impl) | 2^64-1 (impl) | oneshot, detached+combined+inplace; VARIABLE нет; выбор — при op (decrypt_detached) |
| aes-128-gcm | FIX 16 | FIX 12 (**std** допускает переменную) | FIX [16..16] (**std** — 12..16) | 16(2^32-2)=68719476704 (**std**) | 2^61-1 (**std**) | oneshot, detached+combined, нет inplace |
| aes-192-gcm | FIX 24 | FIX 12 | FIX [16..16] | 68719476704 | 2^61-1 | то же |
| aes-256-gcm | FIX 32 | FIX 12 | FIX [16..16] | 68719476704 | 2^61-1 | то же |
| chacha20-poly1305 | FIX 32 | FIX 12 | FIX [16..16] | 2^32-1 (**impl**, std больше) | 2^32-1 (**impl**) | oneshot, detached+combined+inplace |
| xchacha20-poly1305 | FIX 32 | FIX 24 | FIX [16..16] | 2^64-17 (**impl**) | 2^64-1 (**impl**) | то же |

Проблемы: AEGIS SET {16,32} — ядро OQ-4; GCM-ограничения nonce=12 и
tag=16 — impl-сужения стандарта, неотличимые от свойств алгоритма;
различие caps-наборов (inplace/detached) корректно, но как «ограничения
параметров» операции не проверяемы без знаний. Сумма по семьям:
2+2+1+10+9+13+4+1+5+7+5+3 = 62 — сходится с дампом.

### §3.11 fast_hash (5)

| ID | out | ctx | align | режимы |
|---|---|---|---|---|
| xxh32 | FIX 4 | 56 | 4 | oneshot+streaming+seeded |
| xxh64 | FIX 8 | 96 | 8 | то же |
| xxh3-64 | FIX 8 | 640 | 64 | то же |
| xxh3-128 | FIX 16 | 640 | 64 | то же |
| rapidhash | FIX 8 | 0 | 0 | oneshot+seeded (нет streaming) |

Скрытый параметр: **seed** (size_t, [0..SIZE_MAX]) — передаётся аргументом,
в дескрипторе отсутствует (`crypto.h:507-512`). Отметить как параметр,
не представленный моделью (как info у HKDF).

### §3.12 checksum (3)

crc32 / crc32c / crc64-xz: out 4/4/8, ctx 16, align 4/4/8; полные
описательные параметры (poly/init/xor/width/refin/refout/check) — через
указатель на `const crypto_crc_params` (`crypto.h:517-538`). Это уже
**прецедент** «описательного под-дескриптора», на который опирается
вариант A (§4).

### §3.13 Сводка дефектов модели по семьям

| дефект | затронуто | пример |
|---|---|---|
| SET не выразим | aegis-256 | tag {16,32} как [16..32] |
| COND не выразим | hkdf×3 | prk_len==hashlen; info≤4096 |
| sentinel × 3 соглашения | kmac, xchacha20, aes, blake3-derive-key | SIZE_MAX, SIZE_MAX/8, 0=unbounded |
| момент выбора не закодирован | blake2b/s hash+keyed | op vs init |
| скрытые параметры | hkdf info; fast_hash seed | отсутствуют в дескрипторе |
| impl-сужение std неотличимо | gcm, hmac, argon2id, chacha20 | nonce=12, tag=16, окейно impl-лимиты |
| режим-ограничения вне модели | sign (pure-only), ascon (нет detached), xchacha20 (нет streaming) | только caps + проза |

---

## §4. Архитектурные варианты

Общая часть для всех вариантов — **словарь параметров и форм** (новые типы,
не меняющие существующие структуры):

```c
/* crypto_param_id:-generic имена параметров; расширяемо. */
enum crypto_param_id {
    CRYPTO_PARAM_OUTPUT_SIZE = 0,   /* digest/tag/out/(sig уже FIX)/squeeze plan */
    CRYPTO_PARAM_KEY_SIZE    = 1,
    CRYPTO_PARAM_NONCE_SIZE  = 2,
    CRYPTO_PARAM_SALT_SIZE   = 3,
    CRYPTO_PARAM_SECRET_SIZE = 4,   /* ikm/prk/secret */
    CRYPTO_PARAM_INFO_SIZE   = 5,
    CRYPTO_PARAM_MEMORY_KIB  = 6,
    CRYPTO_PARAM_ITERATIONS  = 7,
    CRYPTO_PARAM_LANES       = 8,
    CRYPTO_PARAM_SEED        = 9,
    CRYPTO_PARAM_MAX_REQUEST = 10,
    CRYPTO_PARAM_CUSTOM_SIZE = 11,  /* cshake/kmac customization strings */
    CRYPTO_PARAM_PASSWORD_SIZE = 12,
    CRYPTO_PARAM_HASHLEN     = 13,  /* derived: digest length of underlying hash
                                       (source for KDF DEPENDS rules) */
    /* 14.. зарезервировано */
};

enum crypto_param_shape {
    CRYPTO_SHAPE_FIXED   = 0,  /* min == max, set_len == 0 */
    CRYPTO_SHAPE_RANGE   = 1,  /* [min..max], все значения допустимы */
    CRYPTO_SHAPE_STEP    = 2,  /* min + k*step <= max */
    CRYPTO_SHAPE_SET     = 3,  /* конечный список set[0..set_len-1] */
    CRYPTO_SHAPE_DEPENDS = 4   /* правило rule от другого параметра other_id */
};

enum crypto_param_stage {
    CRYPTO_STAGE_AT_OPERATION = 0, /* фиксируется в one-shot/финальном вызове */
    CRYPTO_STAGE_AT_INIT      = 1  /* фиксируется при streaming-инициализации */
};

#define CRYPTO_MODE_ONE_SHOT  0x1u
#define CRYPTO_MODE_STREAMING 0x2u

/* правила для DEPENDS; словарь закрыт и мал (см. §6) */
enum crypto_param_rule {
    CRYPTO_DEP_EQUAL          = 0,  /* == значение other_id (prk == hashlen) */
    CRYPTO_DEP_MIN_PRODUCT    = 1,  /* >= k * other (argon2 mem >= 8*lanes) */
};
```

### §4.1 Вариант A — статические таблицы параметров в дескрипторе

**Идея.** Каждому алгоритму в immutable-реестр добавляется указатель на
статическую таблицу `crypto_param_desc` — описательную, не исполняемую.
Обёртки продолжают валидировать как сегодня; таблицы — истина о границах,
проверяемая гейтом. OQ-10 решается параметризованной streaming-инициализацией.

**Точные C17-объявления (проект, в include/crypto.h — только по решению
владельца):**

```c
typedef struct crypto_param_desc {
    uint16_t id;        /* enum crypto_param_id */
    uint8_t  shape;     /* enum crypto_param_shape */
    uint8_t  stage;     /* enum crypto_param_stage */
    uint8_t  modes;     /* CRYPTO_MODE_ONE_SHOT | CRYPTO_MODE_STREAMING */
    uint8_t  reserved;  /* 0 */
    uint16_t rule;      /* enum crypto_param_rule при DEPENDS, иначе 0 */
    uint16_t other_id;  /* параметр, от которого зависит; иначе 0 */
    size_t   min;       /* FIXED: значение; RANGE/STEP/SET: нижняя граница */
    size_t   max;       /* верхняя граница (реальный impl-предел) */
    size_t   step;      /* STEP: шаг; иначе 0 */
    const uint64_t *set;/* SET: значения; иначе NULL */
    size_t   set_len;   /* SET: длина; иначе 0 */
} crypto_param_desc;
```

Расширение дескриптора (append к union, до `crypto_crc_params`):

```c
struct crypto_algorithm {
    /* ... существующие поля без изменений ... */
    const crypto_param_desc *param_table; /* NULL, если не моделируется */
    uint32_t                 param_count;
};
```

Параметризованная streaming-инициализация (OQ-10; append к hash_ops и
mac_ops):

```c
/* vals — массив пар (param_id, значение), принадлежит вызывающему;
   алгоритм копирует значения в контекст, аллокаций нет. */
typedef struct crypto_param_value { uint16_t id; size_t value; } crypto_param_value;

int (*ctx_init_ex)(void *ctx, const crypto_param_value *vals, size_t count);
```

**Пример дескриптора — aegis-256 (ядро OQ-4):**

```c
static const uint64_t aegis256_tag_set[] = { 16, 32 };
static const crypto_param_desc aegis256_params[] = {
    { CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_SHAPE_SET, CRYPTO_STAGE_AT_OPERATION,
      CRYPTO_MODE_ONE_SHOT, 0, 0, 0,
      16, 32, 0, aegis256_tag_set, 2 },
    /* ключ/nonce остаются в существующих полях key_size/nonce_size (FIX) */
};
/* в дескрипторе: .param_table = aegis256_params, .param_count = 1 */
```

Потребитель теперь машиночитаемо узнаёт, что 24 недопустимо:

```c
const crypto_param_desc *p = find_param(alg, CRYPTO_PARAM_OUTPUT_SIZE);
if (p != NULL && p->shape == CRYPTO_SHAPE_SET && !in_set(p, want)) {
    /* отклонить ДО вызова, с точной причиной */
}
```

**Пример — blake2b-hash (OQ-10, обе стадии):**

```c
static const crypto_param_desc blake2b_hash_params[] = {
    /* one-shot: длина выхода выбирается в операции */
    { CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_SHAPE_RANGE, CRYPTO_STAGE_AT_OPERATION,
      CRYPTO_MODE_ONE_SHOT, 0, 0, 0, 1, 64, 0, NULL, 0 },
    /* streaming: та же величина фиксируется при инициализации контекста */
    { CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_SHAPE_RANGE, CRYPTO_STAGE_AT_INIT,
      CRYPTO_MODE_STREAMING, 0, 0, 0, 1, 64, 0, NULL, 0 },
};
```

**Пример использования BLAKE2 streaming (универсальная клиентская логика):**

```c
void *ctx = malloc(alg->hash.ctx_size);          /* caller-owned, как сегодня */
crypto_param_value v = { CRYPTO_PARAM_OUTPUT_SIZE, 24 };
if (alg->hash.ctx_init_ex(ctx, &v, 1) != 0) { /*...*/ }
alg->hash.ctx_update(ctx, msg, msg_len);
uint8_t out[24];
alg->hash.ctx_finalize(ctx, out, 24);            /* теперь корректно */
```

`ctx_init` (старая форма) сохраняет текущее поведение = commit 64/32.

**Пример — hkdf-sha256 (COND):**

```c
static const crypto_param_desc hkdf_sha256_params[] = {
    { CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_SHAPE_RANGE, CRYPTO_STAGE_AT_OPERATION,
      CRYPTO_MODE_ONE_SHOT, 0, 0, 0, 1, 8160, 0, NULL, 0 }, /* max 255*32 */
    { CRYPTO_PARAM_SECRET_SIZE, CRYPTO_SHAPE_RANGE, CRYPTO_STAGE_AT_OPERATION,
      CRYPTO_MODE_ONE_SHOT, 0, 0, 0, 0, 4096, 0, NULL, 0 },
    { CRYPTO_PARAM_INFO_SIZE,   CRYPTO_SHAPE_RANGE, CRYPTO_STAGE_AT_OPERATION,
      CRYPTO_MODE_ONE_SHOT, 0, 0, 0, 0, 4096, 0, NULL, 0 }, /* был скрыт */
    { CRYPTO_PARAM_SECRET_SIZE, CRYPTO_SHAPE_DEPENDS, CRYPTO_STAGE_AT_OPERATION,
      CRYPTO_MODE_ONE_SHOT, 0, CRYPTO_DEP_EQUAL, CRYPTO_PARAM_HASHLEN,
      32, 32, 0, NULL, 0 }, /* prk_len == hashlen (sha256: 32), expand() */
};
```

**Универсальный потребитель** (замена .scratch-пробы, без hardcoded знаний):

```c
for (const crypto_algorithm *a = crypto_get_algorithms(); a->id != 0; ++a)
    for (uint32_t i = 0; i < a->param_count; ++i)
        print_param(a, &a->param_table[i]);   /* id/shape/stage/modes/min/max/step/set */
```

**Неизвестные параметры и ошибки.** Поиск параметра, отсутствующего в
таблице, возвращает NULL — семантика «параметр не моделируется», а не ошибка.
`ctx_init_ex` с неизвестным id, id не из stage/modes записи, или значением
вне shape — INVALID_ARG (существующий код возврата, новых кодов не нужно).
Таблицы только описательные: никто, кроме гейта, не «исполняет» их.

**Семантика валидации.** Обёртки не меняются; новый гейт
`tests/check_param_tables.py` сопоставляет таблицы с реальным
отклоняющим поведением (negative controls: каждое значение вне shape →
INVALID_ARG, каждое внутри — успех на эталонных векторах). Это делает
таблицу **проверяемой**, а не декларативной.

**Раскладка памяти и sizeof/alignof.** `crypto_param_desc`:
64-бит — sizeof 48, alignof 8 (8 байт заголовок: 2+1+1+1+1+2+2; затем
4×size_t = 32; затем указатель 8). 32-бит — sizeof 28, alignof 4
(заголовок 8 + 4×4 = 16 + указатель 4). `crypto_param_value`: 16/8.
Все объекты — static const в .rodata; вызов не аллоцирует.

**ABI.** Добавление полей в union и в hash_ops/mac_ops меняет
`sizeof(crypto_algorithm)` и смещения — **бинарный** ABI-разрыв
(компиляция потребителей против нового заголовка обязательна);
source-совместимость сохраняется (старый код компилируется без изменений,
 новые поля инициализированы в реестре). Это отдельное решение владельца —
именно поэтому документ, а не реализация.

**Стоимость вызова.** Ноль во время операций; запросы — чтение памяти
(индексация таблицы). `ctx_init_ex` — та же стоимость, что `ctx_init`
(копирование нескольких size_t в контекст).

**Объём metadata.** ~62 алгоритма × 1–8 записей × 48 Б ≈ 10–20 КБ
(.rodata, 64-бит); таблицы множеств — считанные uint64.

**Сложность интеграции.** Реестр: записи для 62 ID (механическая работа
по §3); обёртки: 2 новые функции `ctx_init_ex` (blake2b/s hash,
blake2b/s-keyed mac — 4 объекта); валидация внутри `ctx_init_ex`
переиспользует существующие проверки one-shot путей. Гейт — новый
`check_param_tables.py` + negative controls.

**Расширяемость.** Новые param_id — append enum; новые shape/rule —
append enum (зарезервированные диапазоны); новые алгоритмы заполняют
таблицы при интеграции. Никаких колбэков — данные остаются данными.

**Обратная совместимость.** Источники потребителей: компилируются как
раньше; бинарники: пересборка. Старые поля (min/max окна в ops-структурах)
не удаляются на этапе миграции (§7) — дублирование поглощается гейтом
консистентности, удаление — отдельный шаг.

### §4.2 Вариант B — интерфейс запросов (query callback)

**Идея.** Один новый указатель функции на алгоритм; потребитель спрашивает
атрибуты по одному. Обёртка отвечает из внутренних данных — условия
вычислимы, словарь не ограничен.

```c
typedef enum crypto_query_kind {
    CRYPTO_QUERY_SHAPE    = 0, /* enum crypto_param_shape */
    CRYPTO_QUERY_STAGE    = 1,
    CRYPTO_QUERY_MODES    = 2,
    CRYPTO_QUERY_MIN      = 3,
    CRYPTO_QUERY_MAX      = 4,
    CRYPTO_QUERY_STEP     = 5,
    CRYPTO_QUERY_SET_LEN  = 6,
    CRYPTO_QUERY_SET_ELEM = 7, /* index -> *out */
    CRYPTO_QUERY_RULE     = 8,
    CRYPTO_QUERY_OTHER_ID = 9,
} crypto_query_kind;

/* возврат: 0 ok, CRYPTO_ERR_INVALID_ARG (нет параметра/не SET для ELEM) */
typedef int (*crypto_param_query_fn)(const crypto_algorithm *alg,
                                     uint16_t param_id,
                                     enum crypto_query_kind kind,
                                     size_t index,
                                     size_t *out);
```

Append к `crypto_algorithm`: `crypto_param_query_fn param_query;`
(один общий слот; каждая семья — одна функция-диспетчер на свой тип,
внутри читающая свои статические данные).

**Пример дескриптора (функция семьи aead):**

```c
static int aead_param_query(const crypto_algorithm *alg, uint16_t id,
                            enum crypto_query_kind k, size_t i, size_t *out) {
    switch (id) {
    case CRYPTO_PARAM_OUTPUT_SIZE:
        if (alg->type == CRYPTO_ALG_AEGIS_256 && k == CRYPTO_QUERY_SHAPE)
            { *out = CRYPTO_SHAPE_SET; return 0; }
        /* ... */
    }
    return CRYPTO_ERR_INVALID_ARG;
}
```

**BLAKE2 streaming usage (OQ-10):** так же, как в A — параметризованный
init нужен и здесь; вариант B добавляет `ctx_init_ex` тем же способом,
поэтому различие вариантов только в **представлении метаданных**, не в
механизме init.

**AEGIS tag-size discovery:**

```c
size_t shape, len, v;
q(alg, CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_QUERY_SHAPE, 0, &shape);
if (shape == CRYPTO_SHAPE_SET) {
    q(alg, CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_QUERY_SET_LEN, 0, &len);
    for (size_t i = 0; i < len; ++i)
        q(alg, CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_QUERY_SET_ELEM, i, &v);
}
```

**Универсальный потребитель:** тот же цикл, но 8–10 вызовов колбэка на
параметр вместо чтения таблицы.

**Неизвестные параметры:** все query — INVALID_ARG; семантика та же.

**Валидация/ошибки:** идентичны A (`ctx_init_ex` общий для A/B).

**Раскладка/sizeof:** новый слот — 8 Б (64-бит) / 4 Б (32-бит) на алгоритм;
`param_value` 16/8; никаких таблиц в публичной памяти.

**ABI:** тот же разрыв (sizeof union +1 указатель), тот же статус —
отдельное решение.

**Стоимость вызова:** один непрямой вызов на атрибут; перечисление SET
{16,32} — 3 вызова; полный дамп реестра — порядка 2–3 тыс. вызовов.
В сравнении с A: каждый запрос пересекает границу функции.

**Объём metadata:** 62 × 8 = ~0.5 КБ указателей + внутренние данные;
но внутренние данные всё равно нужны (те же таблицы, уже непубличные) —
реального выигрыша в объёме нет.

**Сложность интеграции:** выше — 12 функций-диспетчеров (по числу семей)
+ внутренние таблицы + обработка kind/индексов; тестирование поведенческое,
а не табличное.

**Расширяемость:** максимальная — любые условия вычислимы; но новые kinds
всё равно требуют расширения enum и диспетчеров.

**Обратная совместимость:** аналогично A.

### §4.3 Вариант C — гибрид (таблицы + query для условий)

**Идея.** Статические таблицы варианта A как основа; дополнительно одна
функция `param_query` на **семью** (не на алгоритм) только для
`CRYPTO_SHAPE_DEPENDS`-записей, которые вычисляют границу от текущего
значения зависимого параметра.

**Добавка к A:** тот же `crypto_param_query_fn`, append к union; таблицы
публичны как в A. Смысл: потребитель hkdf может спросить
«prk_len при hashlen=48» без правила-словаря — диспетчер вычислит.

**Все пункты §12.7, отличающиеся от A:**

- descriptor/BLaKE2/AEGIS/consumer/unknown/validation — идентичны A;
- sizeof: как A + 8/4 Б на алгоритм;
- ABI: как A (тот же разрыв);
- стоимость: ноль для не-DEPENDS; 1 вызов для DEPENDS-оценок;
- metadata: как A + 12 диспетчеров (семьи);
- интеграция: самая высокая из трёх (два механизма с пересекающейся
  семантикой; риск расхождения таблицы и диспетчера требует
  дополнительного гейта);
- расширяемость: правила-словарь A покрывает оба сегодняшних COND
  (EQUAL, MIN_PRODUCT); гибрид оправдан только при появлении условий,
  невыразимых в замкнутом словаре.

---

## §5. Сравнительная таблица

| критерий | A: статические таблицы | B: query callback | C: гибрид |
|---|---|---|---|
| SET {16,32} (OQ-4) | да, явный список | да (SET_ELEM) | да |
| скрытые параметры (info, seed) | да | да | да |
| момент выбора (OQ-11) | да, поле stage+mode | да (STAGE/MODES) | да |
| BLAKE2 parametric streaming (OQ-10) | да (ctx_init_ex) | да (ctx_init_ex) | да |
| COND (prk==hashlen) | да, замкнутый словарь правил | да, произвольно | да, произвольно |
| sentinel-проблема | исчезает (max — реальный impl-предел, «неограничено» = SIZE_MAX с пометкой в docs либо отдельный флаг) | исчезает | исчезает |
| стоимость запроса | чтение памяти | непрямой вызов ×N | вызов только для DEPENDS |
| immutable/статичность | полностью (.rodata) | функции + данные | функции + данные |
| гейт-проверяемость | табличная, механическая | поведенческая | табличная + поведенческая |
| объём публичной metadata | ~10–20 КБ .rodata | ~0.5 КБ указателей (+скрытые данные всё равно) | как A |
| сложность интеграции | средняя (данные для 62 ID) | высокая (12 диспетчеров) | наибольшая |
| расширяемость | словари enum (append) | произвольная, но тоже enum+код | произвольная для условий |
| ABI | разрыв (append полей) | разрыв | разрыв |
| source-совместимость | да | да | да |
| риск расхождения данных и поведения | один механизм; гейт сверяет | тот же | два механизма; двойной гейт |

---

## §6. Рекомендация

**Вариант A** (статические таблицы параметров + `ctx_init_ex`).

Основания:
1. **Соответствие контракту.** Immutable-реестр, нулевая стоимость во время
   операций, отсутствие аллокаций и колбэков — те же свойства, что у
   существующего API; вариант B вносит исполняемые интерфейсы туда, где
   достаточно данных.
2. **Оба сегодняшних COND выразимы замкнутым словарём из двух правил**
   (EQUAL для prk==hashlen; MIN_PRODUCT для argon2 mem≥8·lanes).
   Универсальность варианта B сегодня не покупает ничего, кроме сложности.
3. **Гейт-проверяемость.** Таблица — данные: `check_param_tables.py`
   механически сверяет её с реальным поведением обёрток (negative controls
   в обе стороны). Поведенческий query-интерфейс B допускает расхождение
   «ответил ≠ отвергает» без простого табличного контроля.
4. **Расширяемость сохранена.** Словари enum расширяемы; при появлении
   условия вне словаря — точечный переход к C (query только для таких
   записей) без переделки A-части.

Обязательные элементы рекомендации: `ctx_init_ex` входит в тот же пакет
(OQ-10 без него не решён); sentinel-политика — `max` всегда реальный
impl-предел, а «неограничено» фиксируется отдельным флагом записи
(предложение: бит 0x8000 в `modes`-слове или отдельное поле `flags`;
точное место — вопрос владельца, §9.4).

## §7. Migration plan (после отдельного одобрения владельца)

Все шаги выполняются в порядке, каждый — один логический коммит;
`src/kernels/**` и `src/foundation/upstream/**` не затрагиваются ни на
одном шаге.

| шаг | содержание | проверки |
|---|---|---|
| M1 | новые типы в include/crypto.h (param_id/shape/stage/rule/desc/value), append `param_table/param_count` к union, `ctx_init_ex` к hash_ops/mac_ops; заполнение таблиц KEM/Sign (FIX) как пилотных | сборка 8 конфигов; sizeof-фиксация (48/28) в ABI-тесте |
| M2 | таблицы для остальных семей из §3 (механическая работа по живому дампу); Реестр immutable | сборка; новый probe печатает 62×N записей |
| M3 | `ctx_init_ex` для blake2b/s hash и blake2b/s-keyed mac: повторное использование существующих one-shot-проверок; BLAKE2 KAT при out=1..64 через streaming путь | известные векторы BLAKE2 всех длин; streaming vs one-shot equivalence |
| M4 | гейт `tests/check_param_tables.py`: (а) каждая запись — значение вне shape отвергается обёрткой; (б) каждое граничное значение внутри — принимается (эталонный вектор); (в) консистентность с legacy-полями (min/max окон) | negative controls в обе стороны; регистрация в CTest (tier0) |
| M5 | THIRD_PARTY_NOTICES/README/SDK-документация: новый раздел «параметрическая модель»; probe включается в install SDK как пример | `check_install_sdk` зелёный |
| M6 | удаление legacy-дублирования (min/max окон в ops-структурах) — **отдельное решение** после стабильности M1–M5 | ABI-разрыв в этой точке фиксируется отдельно |

Откат на каждом шаге — git revert шага; ядро не затронуто, поэтому откат
всегда локален по обёрткам/реестру.

## §8. Verification plan

- **Матрица**: все 8 конфигов + Foundation OFF + install SDK — как в
  RD-13-матрице (порядок: configure → build → ctest -L tier0 → полная
  ctest).
- **Новые тесты**: `check_param_tables.py` (M4) с negative controls;
  ABI-фиксация sizeof/alignof `crypto_param_desc` (48/28), `crypto_param_value` (16/8),
  `crypto_algorithm` (числа фиксируются на M1) на 32- и 64-бит.
- **Поведенческие**: BLAKE2 streaming (1..64/1..32) равно one-shot на
  открытых векторах; AEGIS decrypt_detached с tag 16/32 и отказ 24 ДО
  вызова (потребительская логика по таблице); hkdf с info=4096 (успех)
  и info=4097 (INVALID_ARG, теперь обнаружимо по таблице).
- **Инфраструктура**: probe-скрипт включается как пример универсального
  потребителя; дамп до/после миграции сверяется (62 ID, значения §3).
- **Статические**: check_exports (ровно 2 экспорта), check_noalloc,
  check_globals, check_portability, verify_sha256 — без изменений, все
  продолжают проходить.

## §9. Открытые вопросы владельцу

1. **Одобрение направления**: вариант A (§6) как основа будущей модели —
   да/нет; если да — M1–M5 в отдельном окне работ (не в remediation).
2. **`ctx_init_ex` в hash_ops+mac_ops только, или и в xof_ops** (KMAC
   custom-строки при streaming сегодня задаются `ctx_init_params`;
   унифицировать через param-механизм или оставить как есть)?
3. **«Неограничено»**: отдельный флаг в записи (предложение — бит в
   новом поле `flags`) или соглашение «SIZE_MAX в max = impl-неограничено»
   с фиксацией в документации? (Третье соглашение `maxdata=0` у AES
   предлагается искоренить при миграции: 0 → SIZE_MAX+флаг.)
4. **Sentinel-значения KMAC** (2^61-1 = SIZE_MAX/8): оставить как
   реальный max (SP 800-185 ceil) или ввести std-limit поле, отличное от
   impl-limit? (Модель A имеет один `max`; поле std-предела — опция.)
5. **Pure-only у sign и отсутствие detached у ascon**: кодировать как
   параметры (DEPENdent) или оставить в caps? (Рекомендация: caps —
   режимы, не параметры.)

## §10. Файлы и доказательства

- Документ: `audits/remediation-2026-12-06/PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` (этот).
- Живой дамп реестра: `.scratch/oq10-probe/registry_dump.txt` (62 записи),
  проба `.scratch/oq10-probe/registry_dump.c`, линковка с
  `build-m-su/static/libcryptolab.a` (+ `-lbcrypt`).
- Текущая модель: `include/crypto.h` (capability bits :187-197, nonce
  policy :203-205, BLAKE2-асимметрия :214, hash_ops :230-246, XOF-зазор
  :255-256, MAC-коммит тега в init :296, AEGIS-комментарий :452-455,
  crc-под-дескриптор :517-525, descriptor union :584-605, экспорт
  :616-623).
- Скрытые параметры: `cf_hacl.h:67` (info limit), `cf_hacl_kdf.c:148/157`
  (prk/hashlen, info-cape); seed — `crypto.h:497-512`.
- Ограничение документа: проект без реализации; цифры §3 — живые значения
  дампировки 2026-12-07; std-лимиты приведены только там, где подтверждены
  первоисточником (RFC 5869, SP 800-38D, SP 800-185, FIPS 203), в остальных
  местах помечены impl.




