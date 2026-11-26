# CT-AUDIT P2.1 — подготовка повторного аудита изменённого ядра sntrup1277

Дата: 2026-11-26. Подготовка повторно проверена и дополнена 2026-11-27 (пакет
P3.1): §1 содержит полные unified diff по всем пяти файлам (ранее в §1.4/1.5
были неполные), §4 содержит дословно воспроизводимую процедуру теневого FINAL.
Статус: подготовлено, ожидает выполнения пользователем на Debian
(динамическая часть) и/или статического разбора.

## 1. Что изменилось

Утверждённый минимальный патч P2.1 меняет только контракт передачи ошибки RNG в
ядре sntrup1277 (libntruprime 20260717, factored core). Криптографическая
математика, параметры, распределения случайных величин и форматы данных
не изменены. Фиксация: `src/kernels/sntrup1277/RNG_ERROR_PATCH.json`
(original_sha256 → patched_sha256 по каждому файлу); оригинальный
`src/kernels/EXTRACTION_MANIFEST.json` не тронут и по-прежнему
закрепляет pre-patch состояние всех 171 файлов.

Файлы патча (5) и суть изменений:

1. `src-libntruprime/glue/randombytes.h` — `void randombytes(...)` →
   `int randombytes(...)` (0 = успех, ненулевое = отказ системного RNG;
   содержимое буфера при отказе не определено).
2. `src-libntruprime/crypto_kem/sntrup1277/factored/kem.c` —
   `Short_random`, `Small_random` → `int` с проверкой результата
   `randombytes`; `crypto_kem_keypair` проверяет `Small_random` (внутри
   retry-цикла inv3), `Short_random` и финальное заполнение rho
   (`randombytes(sk+SecretKeys_bytes+PublicKeys_bytes, Small_bytes)`);
   `crypto_kem_enc` проверяет `Short_random`; `crypto_kem_dec` не менялся
   (детерминированный). Возвращаемое значение: 0 или −1. Все три точки
   вызова `randombytes` в ядре проверяются — новых непроверенных вызовов
   нет.
3. `src-libntruprime/c0/kem/sntrup1277/factored/crypto_kem.h` — extern
   `keypair`/`enc` → `int`.
4. `src-libntruprime/glue/nip_kem.h` — extern `keypair`/`enc` → `int`.
5. `adapter-nip.c` — `ref_keypair`/`ref_enc` транслируют результат ядра без
   изменений; `ref_dec` без изменений.

Ниже — полные unified diff против нетронутого P1-дерева (побайтное
соответствие зафиксировано полями original_sha256 в
`RNG_ERROR_PATCH.json`; независимая проверка: `tests/verify_sha256.py`).

### 1.1 src-libntruprime/glue/randombytes.h

```diff
--- a/src-libntruprime/glue/randombytes.h
+++ b/src-libntruprime/glue/randombytes.h
@@ -1,6 +1,11 @@
 #ifndef randombytes_H
 #define randombytes_H

-void randombytes(unsigned char *,unsigned long long);
+/* P2.1 approved patch (RNG error propagation): the contract changes from
+   void to int. Returns 0 on success and nonzero on system-RNG failure; on
+   failure the contents of the output buffer are unspecified. The patch
+   changes only this contract; random values, their distribution and the
+   bytes consumed per call are unchanged. */
+int randombytes(unsigned char *,unsigned long long);

 #endif
```

### 1.2 src-libntruprime/crypto_kem/sntrup1277/factored/kem.c

```diff
--- a/src-libntruprime/crypto_kem/sntrup1277/factored/kem.c
+++ b/src-libntruprime/crypto_kem/sntrup1277/factored/kem.c
@@ -81,28 +81,36 @@

 /* ----- higher-level randomness */

-static void Short_random(small *out)
+/* P2.1 approved patch (RNG error propagation): Short_random, Small_random,
+   crypto_kem_keypair and crypto_kem_enc now return int (0 on success, -1
+   when randombytes reports failure). Every randombytes call site checks the
+   result; the RNG stream, the values consumed and all arithmetic below are
+   unchanged. crypto_kem_dec remains deterministic and void. */
+
+static int Short_random(small *out)
 {
   uint32 L[ppadsort];
   int i;

-  randombytes((unsigned char *) L,4*p);
+  if (randombytes((unsigned char *) L,4*p)) return -1;
   crypto_decode_pxint32(L,(unsigned char *) L);
   for (i = 0;i < w;++i) L[i] = L[i]&(uint32)-2;
   for (i = w;i < p;++i) L[i] = (L[i]&(uint32)-3)|1;
   for (i = p;i < ppadsort;++i) L[i] = 0xffffffff;
   crypto_sort_uint32(L,ppadsort);
   for (i = 0;i < p;++i) out[i] = (L[i]&3)-1;
+  return 0;
 }

-static void Small_random(small *out)
+static int Small_random(small *out)
 {
   uint32 L[p];
   int i;

-  randombytes((unsigned char *) L,sizeof L);
+  if (randombytes((unsigned char *) L,sizeof L)) return -1;
   crypto_decode_pxint32(L,(unsigned char *) L);
   for (i = 0;i < p;++i) out[i] = (((L[i]&0x3fffffff)*3)>>30)-1;
+  return 0;
 }

 /* ----- Streamlined NTRU Prime */
@@ -135,11 +143,13 @@

 #include "crypto_kem.h"

-void crypto_kem_keypair(unsigned char *pk,unsigned char *sk)
+/* May leave partially written pk/sk on failure (e.g. Small_encode before a
+   later Short_random failure); the caller must zeroize on nonzero return. */
+int crypto_kem_keypair(unsigned char *pk,unsigned char *sk)
 {
   small g[p];
   for (;;) {
-    Small_random(g);
+    if (Small_random(g)) return -1;
     {
       small v[p+1];
       small vp;
@@ -154,7 +164,7 @@
   }
   {
     small f[p];
-    Short_random(f);
+    if (Short_random(f)) return -1;
     Small_encode(sk,f);
     {
       Fq h[p+1];
@@ -170,11 +180,12 @@
     sk[SecretKeys_bytes-1] = 4;
     Hash(sk+SecretKeys_bytes+PublicKeys_bytes+Small_bytes,sk+SecretKeys_bytes-1,1+PublicKeys_bytes);
     sk[SecretKeys_bytes-1] = sksave;
-    randombytes(sk+SecretKeys_bytes+PublicKeys_bytes,Small_bytes);
+    if (randombytes(sk+SecretKeys_bytes+PublicKeys_bytes,Small_bytes)) return -1;
   }
+  return 0;
 }

-void crypto_kem_enc(unsigned char *c,unsigned char *k,const unsigned char *pk)
+int crypto_kem_enc(unsigned char *c,unsigned char *k,const unsigned char *pk)
 {
   unsigned char cache[Hash_bytes];
   int i;
@@ -186,7 +197,7 @@
   }
   {
     Inputs r;
-    Short_random(r);
+    if (Short_random(r)) return -1;
     {
       unsigned char r_enc[Small_bytes+1];
       unsigned char x[1+Hash_bytes+Ciphertexts_bytes+Confirm_bytes];
@@ -196,6 +207,7 @@
       Hash(k,x,sizeof x);
     }
   }
+  return 0;
 }

 void crypto_kem_dec(unsigned char *k,const unsigned char *c,const unsigned char *sk)
```

### 1.3 src-libntruprime/c0/kem/sntrup1277/factored/crypto_kem.h

```diff
--- a/src-libntruprime/c0/kem/sntrup1277/factored/crypto_kem.h
+++ b/src-libntruprime/c0/kem/sntrup1277/factored/crypto_kem.h
@@ -14,8 +14,8 @@
 #define crypto_kem_CIPHERTEXTBYTES 1847
 #define crypto_kem_BYTES 32

-extern void crypto_kem_keypair(unsigned char *,unsigned char *);
-extern void crypto_kem_enc(unsigned char *,unsigned char *,const unsigned char *);
+extern int crypto_kem_keypair(unsigned char *,unsigned char *);
+extern int crypto_kem_enc(unsigned char *,unsigned char *,const unsigned char *);
 extern void crypto_kem_dec(unsigned char *,const unsigned char *,const unsigned char *);

 #endif
```

### 1.4 src-libntruprime/glue/nip_kem.h

```diff
--- a/src-libntruprime/glue/nip_kem.h
+++ b/src-libntruprime/glue/nip_kem.h
@@ -4,8 +4,11 @@
 /* libntruprime 20260717, selected portable implementation, compiled with
    -DCRYPTO_NAMESPACE(name)=crypto_kem_sntrup1277_nip_##name */

-extern void crypto_kem_sntrup1277_nip_kem_keypair(unsigned char *,unsigned char *);
-extern void crypto_kem_sntrup1277_nip_kem_enc(unsigned char *,unsigned char *,const unsigned char *);
+/* P2.1 approved patch (RNG error propagation): keypair/enc return int
+   (0 on success, -1 on randombytes failure); dec remains deterministic
+   and void. */
+extern int crypto_kem_sntrup1277_nip_kem_keypair(unsigned char *,unsigned char *);
+extern int crypto_kem_sntrup1277_nip_kem_enc(unsigned char *,unsigned char *,const unsigned char *);
 extern void crypto_kem_sntrup1277_nip_kem_dec(unsigned char *,const unsigned char *,const unsigned char *);

 #endif
```

### 1.5 adapter-nip.c

```diff
--- a/adapter-nip.c
+++ b/adapter-nip.c
@@ -4,12 +4,12 @@
  * -DCRYPTO_NAMESPACE(name)=crypto_kem_sntrup1277_nip_##name, symbols
  * crypto_kem_sntrup1277_nip_kem_{keypair,enc,dec}).
  *
- * The libntruprime KEM entry points return void and never fail (fixed
- * parameters); the reference interface returns int. The adapter keeps the
- * catalog public API (src/crypto_kem_sntrup1277.h, unchanged) and its
- * crypto_kem_sntrup1277_{keypair,enc,dec} aliases working for every
- * existing caller, while the round-3 reference core (src/) stays in the
- * tree for rollback (IMPL=ref) and for the official KAT.
+ * P2.1 approved patch (RNG error propagation): the core keypair/enc now
+ * return int (0 on success, -1 when randombytes fails; the only failure
+ * source inside the fixed-parameter core is the RNG). The adapter forwards
+ * that result verbatim. keypair/enc may leave partially written buffers on
+ * failure -- the caller must zeroize on nonzero return. dec is
+ * deterministic and never fails.
  */

 #include "crypto_kem_sntrup1277.h"
@@ -17,14 +17,12 @@

 int crypto_kem_sntrup1277_ref_keypair(unsigned char *pk, unsigned char *sk)
 {
-  crypto_kem_sntrup1277_nip_kem_keypair(pk, sk);
-  return 0;
+  return crypto_kem_sntrup1277_nip_kem_keypair(pk, sk);
 }

 int crypto_kem_sntrup1277_ref_enc(unsigned char *c, unsigned char *k, const unsigned char *pk)
 {
-  crypto_kem_sntrup1277_nip_kem_enc(c, k, pk);
-  return 0;
+  return crypto_kem_sntrup1277_nip_kem_enc(c, k, pk);
 }

 int crypto_kem_sntrup1277_ref_dec(unsigned char *k, const unsigned char *c, const unsigned char *sk)
```

## 2. Анализ с точки зрения CT (что должен проверить аудитор)

### 2.1 Измеряемые пути

В измеряемых (успешных) путях keypair/enc код после проверки RNG
байт-в-байт совпадает с оригиналом: проверки добавлены только ДО
существовавшей арифметики и после финального вызова randombytes. Потребление
RNG (точки вызова, длины, порядок) не изменилось — доказано дифференциальным
тестом: 65/65 дайджестов побайтно совпадают с эталоном P1
(`tests/test_differential.c`, seeds 1..5 × 13 тегов).

### 2.2 Новые ветвления по значению, полученному от RNG

Ключевой вопрос для TAINT-модели: значение возврата `randombytes` теперь
влияет на ветвление. В существующем CT_AUDIT-харнессе провайдер
(`ct_provider_*`, MODELS.md) никогда не возвращает отказ — успех фиксирован,
значит в измеряемой области новая ветка отказа недостижима и не создаёт
секретозависимых ветвлений. Тем не менее аудитор должен зафиксировать:

* возврат провайдера — 0/не-0 — не является секретом (не tainted);
* ветка `return -1` выполняется ДО любой операции с данными, зависящими от
  RNG-выхода, и сама не читает секретов;
* в `crypto_kem_keypair` проверка `Small_random` стоит внутри retry-цикла
  `for(;;)` — цикл остаётся управляемым ТОЛЬКО значением `vp` (результат
  inv3), отказ RNG немедленно покидает функцию и не взаимодействует с
  циклом повтора.

### 2.3 Пути отказа (не измеряются, но подлежат статическому разбору)

* При отказе `keypair`/`enc` могут оставить частично записанные буферы
  (например `Small_encode(sk+Small_bytes,v)` до отказа в `Short_random`).
  Обязанность обнуления лежит на вызывающем: адаптер библиотеки
  (`src/adapters/sntrup1277.c`) перед возвратом `CRYPTO_ERR_RANDOM`
  обнуляет все выходные буферы через volatile-запись
  (`zero_all`, проверено тестами `test_rng_fail`: zeroization на каждом
  call-site 1..3 и внутри retry-цикла).
* Само ядро путь отказа не обнуляет — контрактом это делегировано
  вызывающему (задокументировано в kem.c и adapter-nip.c). Полная
  инвентаризация временного секретного материала ядер и минимальный план
  очистки — `audits/SECRET-TEMP-INVENTORY-P3.1.md`.

### 2.4 Что НЕ менялось

* `crypto_kem_dec` — байт-в-байт оригинал (детерминированный, implicit
  rejection через crypto_verify_clen/wforce/Hash).
* Все модули encode/decode/core/sort/hash — не тронуты.
* Раскладка ключей/шифртекстов (SecretKeys_bytes, PublicKeys_bytes,
  Ciphertexts_bytes, Confirm_bytes) — не тронута.

## 3. Статический чек-лист аудиторa

1. Подтвердить, что каждая из трёх точек `randombytes` в ядре проверена и
   ни одного нового вызова не добавлено (grep по дереву).
2. Подтвердить, что возвращаемое значение `-1` возникает ТОЛЬКО из
   RNG-проверок (единственный класс отказа).
3. Подтвердить отсутствие изменения потребления RNG: сравнить дизасм/порядок
   вызовов с pre-patch сборкой (или положиться на дифференциальный тест 65/65).
4. Подтвердить, что retry-цикл keypair не зависит от возвращаемого значения
   RNG (отказ → немедленный выход, а не повтор).
5. Подтвердить контракт обнуления у вызывающего (адаптер библиотеки).

## 4. Динамический повторный прогон (Debian, существующая инфраструктура)

Харнесс CT_AUDIT требует каталог FINAL с контрольной суммой `SHA256SUMS`
(переменная `FINAL_DIR`, по умолчанию — исследовательский FINAL; верификация
до и после прогона). Поэтому патченное ядро подставляется в ТЕНЕВУЮ копию
FINAL: оригинальный исследовательский FINAL не изменяется ни одним байтом.

Обозначения: `$PQ_SRC` — корень исследовательского репозитория (содержит
`FINAL/` и `CT_AUDIT/`); `$CL` — корень дерева передачи CryptoLab.
Переменные задать явно, никаких абсолютных путей в самой процедуре нет.

```sh
# 0. Задать пути (пример):
PQ_SRC=/home/xximde/pq          # исследовательский репозиторий
CL=/home/xximde/CryptoLab       # дерево передачи CryptoLab
SHADOW=/home/xximde/pq/FINAL_P21  # теневой FINAL (создаётся ниже)

# 1. Теневая копия FINAL:
cp -a "$PQ_SRC/FINAL" "$SHADOW"

# 2. Подставить всё патченное дерево sntrup1277 из CryptoLab
#    (5 патченных файлов + 166 нетронутых; перезапись поверх verbatim-копии):
cp -a "$CL/src/kernels/sntrup1277/." "$SHADOW/sntrup1277/"

# 3. Контроль теневого дерева:
#    а) sntrup1277 в теневом каталоге == дереву CryptoLab (молчание = OK);
diff -r "$SHADOW/sntrup1277" "$CL/src/kernels/sntrup1277"
#    б) остальные алгоритмы == исходному FINAL (молчание = OK):
for d in fn-dsa-1024 hqc-256 ml-dsa-87 ml-kem-1024; do
  diff -r "$SHADOW/$d" "$PQ_SRC/FINAL/$d"
done
#    в) 5 патченных файлов: SHA-256 == patched_sha256 из
#       RNG_ERROR_PATCH.json; 166 остальных sntrup-файлов ==
#       sha256_production из EXTRACTION_MANIFEST.json:
cd "$CL" && python3 tests/verify_sha256.py "$CL"
cd "$OLDPWD"

# 4. Перегенерировать SHA256SUMS теневого каталога (формат харнесса:
#    "hash *path", пути относительные, отсортированы):
cd "$SHADOW"
find . -type f ! -name SHA256SUMS -print0 | sort -z \
  | xargs -0 sha256sum | sed 's/  \.\// */' > SHA256SUMS
wc -l SHA256SUMS   # должно совпасть с числом строк в $PQ_SRC/FINAL/SHA256SUMS

# 5. Прогон харнесса на sntrup (имплементации sntrup_nip и sntrup_ref):
cd "$PQ_SRC/CT_AUDIT"
FINAL_DIR="$SHADOW" ./run_ct_audit.sh full --algorithm sntrup1277 --timeout 7200

# 6. Сравнение с baseline-прогоном 2026-11-20 (results/run-<ts>): ожидается
#    идентичный профиль для dec; для keypair/enc — отсутствие новых
#    taint/dudect-находок (новые ветки недостижимы при фиксированном
#    провайдере).
```

Критерии приёмки повторного аудита:

* dudect-сценарии keypair/enc: p-values в тех же пределах, что baseline;
* taint (Valgrind Memcheck): 0 новых reports на keypair/enc/dec;
* perf-профили: распределение в пределах дисперсии baseline;
* статический чек-лист §3 подписан/пройден;
* `verify_sha256.py` в шаге 3в: mismatches: 0 (166 original + 5 patched).

## 5. Ограничения этой подготовки

Подготовка выполнена на Windows; динамический прогон (Valgrind/dudect/perf)
в этой среде невозможен — выполняется пользователем на Debian, как и
базовый аудит 2026-11-20. Пункты, не проверенные в этой среде, не
задекларированы как пройденные.
