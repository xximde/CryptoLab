# CT-AUDIT P2.1 — подготовка повторного аудита изменённого ядра sntrup1277

Дата: 2026-11-26. Подготовка повторно проверена и дополнена 2026-11-27 (пакет
P3.1): §1 содержит полные unified diff по всем пяти файлам (ранее в §1.4/1.5
были неполные), §4 содержит дословно воспроизводимую процедуру теневого FINAL.
2026-11-27 (P5.1) добавлена §1.6 — очистка временных секретов в kem.c;
2026-11-27 (P5.2) добавлена §1.7 — очистка во вложенных единицах трансляции
(8 файлов); verify_sha256.py теперь проверяет цепочку из трёх манифестов.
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

### 1.6 Дельта P5.1 (очистка временных секретов, 2026-11-27)

После подготовки этого пакета владелец утвердил и был реализован план очистки
из `audits/SECRET-TEMP-INVENTORY-P3.1.md` (задача P5.1; фиксация:
`src/kernels/sntrup1277/SECRET_SCRUB_PATCH.json`, original_sha256 =
patched_sha256 P2.1 из `RNG_ERROR_PATCH.json`). Изменён только
`src-libntruprime/crypto_kem/sntrup1277/factored/kem.c`; остальные четыре
файла патча P2.1 не изменились, `EXTRACTION_MANIFEST.json` не тронут.
Суть: статический хелпер `scrub` (volatile-байтовые записи) и вызовы на
всех выходах keypair/enc/dec и внутренних хелперов Hash/Short_random/
Small_random/Hide, включая отказы RNG и retry-цикл inv3; повторная
реверификация выявила четыре буфера сверх таблицы §3 инвентаризации
(L в Short/Small_random, h в Hide, h[64] в Hash) — все покрыты. Математика,
RNG-потребление и форматы не меняются (дифференциальный тест 65/65 после
патча). Повторный CT-прогон по §4 автоматически покрывает и эту дельту:
теневое дерево собирается из текущего состояния CryptoLab. Скрабы — записи
в секретно-производную память без новых секретозависимых ветвлений; в
taint-модели это записи, в dudect — вне измеряемых классов.

Полный unified diff P2.1 → P5.1:

```diff
--- a/src-libntruprime/crypto_kem/sntrup1277/factored/kem.c
+++ b/src-libntruprime/crypto_kem/sntrup1277/factored/kem.c
@@ -71,12 +71,31 @@
 
 #define Hash_bytes 32
 
+/* P5.1 approved patch (secret scrubbing): every secret or secret-derived
+   local buffer of Hash, Short_random, Small_random, Hide, crypto_kem_keypair,
+   crypto_kem_enc and crypto_kem_dec is zeroized by volatile byte stores on
+   every exit, including RNG-failure returns and the keypair inv3 retry
+   loop. Volatile accesses are observable side effects (C17 5.1.2.3), so
+   the optimizer cannot remove them (confirmed by disassembly at -O2/-O3).
+   Arithmetic, parameters, random-value distributions, RNG consumption and
+   all data formats are unchanged; crypto_kem_dec remains deterministic
+   and void. Tracked in SECRET_SCRUB_PATCH.json. */
+
+/* (Parameter names avoid p/q/w, which are macros in params.h.) */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 static void Hash(unsigned char *out,const unsigned char *in,int inlen)
 {
   unsigned char h[64];
   int i;
   crypto_hash_sha512(h,in,inlen);
   for (i = 0;i < 32;++i) out[i] = h[i];
+  /* h is secret-derived whenever the caller hashes r_enc/x (enc, dec). */
+  scrub(h,sizeof h);
 }
 
 /* ----- higher-level randomness */
@@ -92,13 +111,14 @@
   uint32 L[ppadsort];
   int i;
 
-  if (randombytes((unsigned char *) L,4*p)) return -1;
+  if (randombytes((unsigned char *) L,4*p)) { scrub(L,sizeof L); return -1; }
   crypto_decode_pxint32(L,(unsigned char *) L);
   for (i = 0;i < w;++i) L[i] = L[i]&(uint32)-2;
   for (i = w;i < p;++i) L[i] = (L[i]&(uint32)-3)|1;
   for (i = p;i < ppadsort;++i) L[i] = 0xffffffff;
   crypto_sort_uint32(L,ppadsort);
   for (i = 0;i < p;++i) out[i] = (L[i]&3)-1;
+  scrub(L,sizeof L);
   return 0;
 }
 
@@ -107,9 +127,10 @@
   uint32 L[p];
   int i;
 
-  if (randombytes((unsigned char *) L,sizeof L)) return -1;
+  if (randombytes((unsigned char *) L,sizeof L)) { scrub(L,sizeof L); return -1; }
   crypto_decode_pxint32(L,(unsigned char *) L);
   for (i = 0;i < p;++i) out[i] = (((L[i]&0x3fffffff)*3)>>30)-1;
+  scrub(L,sizeof L);
   return 0;
 }
 
@@ -139,6 +160,8 @@
   for (i = 0;i < Hash_bytes;++i) x[1+Hash_bytes+i] = cache[i];
   x[0] = 2;
   Hash(c+Ciphertexts_bytes,x,1+Hash_bytes*2);
+  /* h = pk*r is secret-derived; scrub on both caller paths. */
+  scrub(h,sizeof h);
 }
 
 #include "crypto_kem.h"
@@ -149,7 +172,7 @@
 {
   small g[p];
   for (;;) {
-    if (Small_random(g)) return -1;
+    if (Small_random(g)) { scrub(g,sizeof g); return -1; }
     {
       small v[p+1];
       small vp;
@@ -158,20 +181,30 @@
       crypto_declassify(&vp,sizeof vp);
       if (vp == 0) {
         Small_encode(sk+Small_bytes,v);
+        scrub(v,sizeof v);
+        scrub(&vp,sizeof vp);
         break;
       }
+      /* Retry iteration: v/vp must still be scrubbed now - the next
+         iteration may exit via Small_random failure before inv3 rewrites
+         the slot. */
+      scrub(v,sizeof v);
+      scrub(&vp,sizeof vp);
     }
   }
   {
     small f[p];
-    if (Short_random(f)) return -1;
+    if (Short_random(f)) { scrub(g,sizeof g); scrub(f,sizeof f); return -1; }
     Small_encode(sk,f);
     {
       Fq h[p+1];
       Rq_recip3(h,f); /* always works */
       Rq_mult_small(h,g);
       Rq_encode(pk,h);
+      scrub(h,sizeof h);
     }
+    scrub(f,sizeof f);
+    scrub(g,sizeof g);
   }
   {
     int i;
@@ -197,7 +230,7 @@
   }
   {
     Inputs r;
-    if (Short_random(r)) return -1;
+    if (Short_random(r)) { scrub(r,sizeof r); return -1; }
     {
       unsigned char r_enc[Small_bytes+1];
       unsigned char x[1+Hash_bytes+Ciphertexts_bytes+Confirm_bytes];
@@ -205,6 +238,9 @@
       for (i = 0;i < Ciphertexts_bytes+Confirm_bytes;++i) x[1+Hash_bytes+i] = c[i];
       x[0] = 1;
       Hash(k,x,sizeof x);
+      scrub(r,sizeof r);
+      scrub(r_enc,sizeof r_enc);
+      scrub(x,sizeof x);
     }
   }
   return 0;
@@ -225,6 +261,7 @@
       Small_decode(f,sk);
       Rq_mult_small(d,f);
       Rq_mult3(d,d);
+      scrub(f,sizeof f);
     }
     {
       small e[p];
@@ -232,6 +269,9 @@
       R3_fromRq(e,d);
       Small_decode(v,sk+Small_bytes);
       R3_mult(r,e,v);
+      scrub(e,sizeof e);
+      scrub(v,sizeof v);
+      scrub(d,sizeof d);
     }
     crypto_core_wforce((unsigned char *) r,(unsigned char *) r,0,0);
   }
@@ -248,5 +288,9 @@
     for (i = 0;i < Ciphertexts_bytes+Confirm_bytes;++i) x[1+Hash_bytes+i] = c[i];
     x[0] = 1+mask;
     Hash(k,x,sizeof x);
+    scrub(r,sizeof r);
+    scrub(r_enc,sizeof r_enc);
+    scrub(cnew,sizeof cnew);
+    scrub(x,sizeof x);
   }
 }
```

### 1.7 Дельта P5.2 (очистка временных секретов во вложенных единицах трансляции, 2026-11-27)

После финальной read-only верификации P5.1 владелец утвердил расширение
области очистки на вложенные единицы трансляции sntrup1277 (задача P5.2;
фиксация: `src/kernels/sntrup1277/EXTENDED_SCRUB_PATCH.json`; для всех восьми
файлов original_sha256 = sha256_production из `EXTRACTION_MANIFEST.json`,
поскольку P2.1 и P5.1 эти файлы не трогали — экстракционное состояние является
непосредственным предком). `tests/verify_sha256.py` расширен до цепочки из
трёх манифестов: 158 original + 13 patched, mismatches: 0.

Перед изменениями перепроверен полный граф вызовов sntrup1277: все 20
функций ядра, достижимых из keypair/enc/dec, перечислены; локальные
секретные массивы существуют ТОЛЬКО в восьми файлах патча. Чистые единицы
(без остатка): crypto_sort (uint32/useint32, int32/portable4 — сортировка
на месте), wforcesntrup1277/simpler, weightsntrup1277/ref,
crypto_verify/1847/ref (только скаляры), все кодеки (in-place либо скалярные)
— перечислены в поле "unchanged" манифеста.

Суть: в каждой из восьми единиц добавлен статический хелпер `scrub`
(volatile-байтовые записи) и вызовы на каждом выходе функции; выходные
данные очищаются ТОЛЬКО после записи/кодирования для вызывающего.
Секретозависимые ветвления и обращения к памяти не добавлены; математика,
RNG-поток, форматы и implicit rejection не изменены (дифференциальный тест
65/65 после патча). Локальная матрица: r1 GCC Release 9/9; r3 GCC TEST_RNG
9/9 + дифференциал 65/65 + TEST_RNG_FAIL_ALL_PASS; r4 GCC STACK_USAGE 10/10;
r5 Clang Release 9/9; r6 Clang trap-UBSan 9/9.

Сохранение скрабов в машинном коде подтверждено для обоих компиляторов
(GCC 16.2.0, Clang 23.1.5) на обоих уровнях оптимизации (-O2 и -O3) во всех
восьми единицах (32/32 автоматических гейта): в каждом экспортируемом
функции присутствует не менее ожидаемого числа сайтов нулевых байтовых
записей (цикл либо размотка), расположенных после последнего внешнего
вызова (encode/hash) либо после последней записи выходных данных;
дополнительно выверен порядок вручную (например, inv3 GCC -O3: запись
out[p] предшествует восьми циклам scrub перед эпилогом).

Остаточные ограничения (документированы в манифесте): скалярные
временные переменные, значения в регистрах и compiler spills, а также
любые эфемерные копии, созданные оптимизатором, средствами переносимого
C17 не покрываются. Это до-существовавшее поведение upstream, не изменённое
P5.1/P5.2.

С точки зрения CT скрабы — записи нулей в секретно-производную стековую
память без новых ветвлений; в taint-модели это записи, в dudect — вне
измеряемых классов. Повторный CT-прогон по §4 автоматически покрывает и
эту дельту: теневое дерево собирается из текущего состояния CryptoLab
(13 патченных файлов суммарно по P2.1+P5.1+P5.2).

Полный unified diff против нетронутого P1-дерева (для этих восьми файлов
он совпадает с дельтой P5.2, поскольку P2.1/P5.1 их не меняли):

```diff
--- a/src-libntruprime/crypto_hash/sha512/ref/hash.c
+++ b/src-libntruprime/crypto_hash/sha512/ref/hash.c
@@ -22,6 +22,19 @@
 
 typedef unsigned long long uint64;
 
+/* P5.2 approved patch (nested scrubbing): h ends as the full digest and
+   padded holds the final input block; whenever the hashed input is
+   secret-derived (the sntrup1277 enc/dec Hash calls over r_enc/x) both are
+   secret-derived, so both are zeroized by volatile byte stores on every
+   exit. Volatile accesses are observable side effects (C17 5.1.2.3), so the
+   optimizer cannot remove them. Arithmetic and the output bytes are
+   unchanged. Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 void crypto_hash(unsigned char *out,const unsigned char *in,long long inlen)
 {
   unsigned char h[64];
@@ -66,4 +79,6 @@
   }
 
   for (i = 0;i < 64;++i) out[i] = h[i];
+  scrub(h,sizeof h);
+  scrub(padded,sizeof padded);
 }
--- a/src-libntruprime/crypto_hashblocks/sha512/compact/blocks.c
+++ b/src-libntruprime/crypto_hashblocks/sha512/compact/blocks.c
@@ -61,6 +61,20 @@
 #define Sigma0(x) (ROTR(x,28) ^ ROTR(x,34) ^ ROTR(x,39))
 #define Sigma1(x) (ROTR(x,14) ^ ROTR(x,18) ^ ROTR(x,41))
 
+/* P5.2 approved patch (nested scrubbing): w ends holding the last processed
+   128-byte input block and state/r end as chaining state; whenever the
+   hashed input is secret-derived (the sntrup1277 enc/dec Hash calls over
+   r_enc/x) all three are secret-derived, so all three are zeroized by
+   volatile byte stores on every exit. Volatile accesses are observable side
+   effects (C17 5.1.2.3), so the optimizer cannot remove them. Arithmetic
+   and the output state are unchanged. Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
+
 #define F(r0,r1,r2,r3,r4,r5,r6,r7,w,k) \
   r7 += Sigma1(r4) + Ch(r4,r5,r6) + k + w; \
   r3 += r7; \
@@ -214,5 +228,8 @@
   for (i = 0;i < 8;++i)
     store_bigendian(statebytes+8*i,state[i]);
 
+  scrub(w,sizeof w);
+  scrub(state,sizeof state);
+  scrub(r,sizeof r);
   return inlen;
 }
--- a/src-libntruprime/crypto_core/multsntrup1277/compact/mult.c
+++ b/src-libntruprime/crypto_core/multsntrup1277/compact/mult.c
@@ -13,6 +13,20 @@
 typedef int16 Fq;
 /* always represented as -(q-1)/2...(q-1)/2 */
 
+/* P5.2 approved patch (nested scrubbing): fg and h always end as products
+   with a secret multiplier (r in enc/Hide, g in keypair, f in dec), and f/
+   f32 end secret-derived whenever the multiplicand is (keypair); all four
+   are zeroized by volatile byte stores on every exit. Volatile accesses are
+   observable side effects (C17 5.1.2.3), so the optimizer cannot remove
+   them. Arithmetic and the output bytes are unchanged. Tracked in
+   EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
+
 /* works for -7000000 < x < 7000000 if q in 4591, 4621, 5167, 6343, 7177, 7879 */
 static Fq Fq_freeze(int32 x)
 {
@@ -45,4 +59,8 @@
   for (i = 0; i < p; ++i) h[i] = Fq_freeze(fg[i]);
 
   crypto_encode_pxint16(outbytes,h);
+  scrub(f,sizeof f);
+  scrub(f32,sizeof f32);
+  scrub(fg,sizeof fg);
+  scrub(h,sizeof h);
 }
--- a/src-libntruprime/crypto_core/invsntrup1277/portable/recip.c
+++ b/src-libntruprime/crypto_core/invsntrup1277/portable/recip.c
@@ -19,6 +19,19 @@
 typedef int16 Fq;
 /* always represented as -(q-1)/2...(q-1)/2 */
 
+/* P5.2 approved patch (nested scrubbing): out ends as the inverse of a
+   secret-derived input polynomial (keygen f), and f/g/v/r hold secret-derived
+   states of the extended Euclidean iteration, so all five are zeroized by
+   volatile byte stores after the result has been encoded for the caller.
+   Volatile accesses are observable side effects (C17 5.1.2.3), so the
+   optimizer cannot remove them. Arithmetic and the output bytes are
+   unchanged. Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 /* works for -7000000 < x < 7000000 if q in 4591, 4621, 5167, 6343, 7177, 7879 */
 static Fq Fq_freeze(int32 x)
 {
@@ -175,4 +188,9 @@
 
   crypto_encode_pxint16(outbytes,out);
   outbytes[2*p] = crypto_int16_nonzero_mask(delta);
+  scrub(out,sizeof out);
+  scrub(f,sizeof f);
+  scrub(g,sizeof g);
+  scrub(v,sizeof v);
+  scrub(r,sizeof r);
 }
--- a/src-libntruprime/crypto_core/inv3sntrup1277/bits64/recip.c
+++ b/src-libntruprime/crypto_core/inv3sntrup1277/bits64/recip.c
@@ -16,6 +16,19 @@
 #define bitvec_len (ppad64>>6)
 typedef uint64 bitvec[bitvec_len];
 
+/* P5.2 approved patch (nested scrubbing): out ends as the inverse mod 3 of
+   the secret input polynomial (keygen g), and the f/g/v/r bit vectors hold
+   secret-derived states of the extended Euclidean iteration, so all eight
+   are zeroized by volatile byte stores after the result has been written
+   for the caller. Volatile accesses are observable side effects
+   (C17 5.1.2.3), so the optimizer cannot remove them. Arithmetic and the
+   output bytes are unchanged. Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 static inline int8 bitvec_bot(bitvec v)
 {
   return crypto_uint64_bottombit_01(v[0]);
@@ -154,4 +167,12 @@
   }
 
   out[p] = crypto_int16_nonzero_mask(delta);
-} 
+  scrub(f0,sizeof f0);
+  scrub(f1,sizeof f1);
+  scrub(g0,sizeof g0);
+  scrub(g1,sizeof g1);
+  scrub(v0,sizeof v0);
+  scrub(v1,sizeof v1);
+  scrub(r0,sizeof r0);
+  scrub(r1,sizeof r1);
+}
--- a/src-libntruprime/crypto_core/mult3sntrup1277/compact/mult.c
+++ b/src-libntruprime/crypto_core/mult3sntrup1277/compact/mult.c
@@ -9,6 +9,19 @@
 #define int16 crypto_int16
 typedef int8 small;
 
+/* P5.2 approved patch (nested scrubbing): f and g decode secret inputs
+   (dec R3_mult over secret-derived e and the secret key component v) and
+   fg holds their products, so all three are zeroized by volatile byte
+   stores after the frozen result has been written to the caller's output
+   buffer. Volatile accesses are observable side effects (C17 5.1.2.3), so
+   the optimizer cannot remove them. Arithmetic and the output bytes are
+   unchanged. Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 /* works for -16384 <= x < 16384 */
 static small F3_freeze(int16 x)
 {
@@ -40,4 +53,7 @@
   for (i = p; i < p + p - 1; ++i) fg[i - p] += fg[i];
   for (i = p; i < p + p - 1; ++i) fg[i - p + 1] += fg[i];
   for (i = 0; i < p; ++i) h[i] = F3_freeze(fg[i]);
+  scrub(f,sizeof f);
+  scrub(g,sizeof g);
+  scrub(fg,sizeof fg);
 }
--- a/src-libntruprime/crypto_core/scale3sntrup1277/ref/core.c
+++ b/src-libntruprime/crypto_core/scale3sntrup1277/ref/core.c
@@ -11,6 +11,18 @@
 #include "crypto_int16.h"
 typedef crypto_int16 Fq;
 
+/* P5.2 approved patch (nested scrubbing): f decodes a secret-derived input
+   (dec multiplies the ciphertext by the secret f before this 3* scaling),
+   so it is zeroized by volatile byte stores after the encoded result has
+   been written for the caller. Volatile accesses are observable side
+   effects (C17 5.1.2.3), so the optimizer cannot remove them. Arithmetic
+   and the output bytes are unchanged. Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 /* out = 3*in in Rq */
 void crypto_core(unsigned char *outbytes,const unsigned char *inbytes,const unsigned char *kbytes,const unsigned char *cbytes)
 {
@@ -28,4 +40,5 @@
     f[i] = x;
   }
   crypto_encode_pxint16(outbytes,f);
+  scrub(f,sizeof f);
 }
--- a/src-libntruprime/crypto_encode/1277x2627round/ref/encode.c
+++ b/src-libntruprime/crypto_encode/1277x2627round/ref/encode.c
@@ -7,6 +7,19 @@
 
 #define p 1277
 
+/* P5.2 approved patch (nested scrubbing): x is derived from the input
+   polynomial a, which is secret-derived on every call path (Round_and_encode
+   over pk*r in enc and dec), so it is zeroized by volatile byte stores after
+   the encoded result has been written for the caller. Volatile accesses are
+   observable side effects (C17 5.1.2.3), so the optimizer cannot remove
+   them. Arithmetic and the output bytes are unchanged.
+   Tracked in EXTENDED_SCRUB_PATCH.json. */
+static void scrub(void *s,unsigned long long len)
+{
+  volatile unsigned char *v = s;
+  while (len--) *v++ = 0;
+}
+
 void crypto_encode(unsigned char *out,const void *v)
 {
   const int16 *a = (const int16 *) v;
@@ -15,4 +28,5 @@
 
   for (i = 0;i < p;++i) x[i] = 3*((10923*a[i]+16384)>>15);
   crypto_encode_1277x2627(out,x);
+  scrub(x,sizeof x);
 }
```

## 2. Анализ с точки зрения CT (что должен проверить аудитор)

### 2.1 Измеряемые пути

В измеряемых (успешных) путях keypair/enc код после проверки RNG байт-в-байт
совпадает с оригиналом: проверки добавлены только ДО
существовавшей арифметики и после финального вызова randombytes. Потребление
RNG (точки вызова, длины, порядок) не изменилось — доказано дифференциальным
тестом: 65/65 дайджестов побайтно совпадают с эталоном P1
(`tests/test_differential.c`, seeds 1..5 × 13 тегов). Дельты P5.1/P5.2
добавляют в конец тех же путей volatile-записи нулей (§1.6/§1.7): они не
читают секретов, не создают ветвлений и не потребляют RNG.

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

* Математика `crypto_kem_dec` (детерминированность, implicit rejection через
  crypto_verify_clen/wforce/Hash) не менялась; P5.1 добавил только scrub-вызовы
  в конце путей dec, P5.2 — очистку во вложенных ядрах, вызываемых dec
  (mult3/scale3/mult/Round), см. §1.6/§1.7.
* encode/decode/core/sort/hash-модули: P5.2 добавил ТОЛЬКО volatile-записи
  нулей после передачи результата вызывающему в восьми единицах (§1.7);
  арифметика не тронута. crypto_sort, wforce, weight, verify/1847 и все
  прочие кодеки — полностью без изменений.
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
6. Подтвердить сохранение скрабов P5.1/P5.2 в машинном коде (-O2/-O3, GCC и
   Clang): в каждой экспортируемой функции восьми вложенных единиц и в
   kem.c присутствуют нулевые volatile-записи после передачи результатов
   вызывающему (в подготовке выполнено, 32/32 гейта; аудитор может
   повторить по списку файлов EXTENDED_SCRUB_PATCH.json).

## 4. Динамический повторный прогон (Debian, существующая инфраструктура)

Харнесс требует каталог-поставку с контрольной суммой `SHA256SUMS`
(переменная `FINAL_DIR`; верификация до и после прогона). С 2026-11-27
патченное ядро имеет собственное версионируемое дерево
`FINAL_REWORKED/` (13 патченных файлов по цепочке P2.1+P5.1+P5.2 + 158
нетронутых + три манифеста цепочки, SHA256SUMS перегенерированы и
проверены; см. `FINAL_REWORKED/README.md`) и адаптированный харнесс
`CT_AUDIT_REWORKED/` (автодетект контракта RNG, гейт машинного кода §6c,
санитайзеры; см. его README/MODELS.md). Теневая сборка `FINAL_P21` больше
не нужна — аудит ведётся прямо по версионируемому дереву; оригинальный
`FINAL/` не используется и не изменяется.

Обозначения: `$PQ_SRC` — корень исследовательского репозитория (содержит
`FINAL/`, `FINAL_REWORKED/` и `CT_AUDIT_REWORKED/`); `$CL` — корень дерева
передачи CryptoLab. Переменные задать явно, никаких абсолютных путей в
самой процедуре нет.

```sh
# 0. Задать пути (пример):
PQ_SRC=/home/xximde/pq          # исследовательский репозиторий
CL=/home/xximde/CryptoLab       # дерево передачи CryptoLab

# 1. Целостность версионируемого дерева:
cd "$PQ_SRC/FINAL_REWORKED" && LC_ALL=C sha256sum -c SHA256SUMS
#    (562 файла на верхнем уровне; внутренний
#    sntrup1277/src-libntruprime/SHA256SUMS — 133 файла)

# 2. Побайтная идентичность тестируемого ядра и production-ядра CryptoLab:
#    полная процедура верификации дерева (sha256sum -c двух уровней,
#    cmp-цикл по всем файлам sntrup1277 с учётом c0/→C0/, diff -rq против
#    FINAL) — блок «Проверка» в FINAL_REWORKED/README.md; ожидание:
#    IDENTITY_OK и 13 различий в diff -rq (только патченные файлы).

# 3. Контроль цепочки манифестов CryptoLab:
#    13 патченных файлов: SHA-256 == patched_sha256 последнего
#    затронувшего их манифеста из цепочки RNG_ERROR_PATCH.json →
#    SECRET_SCRUB_PATCH.json → EXTENDED_SCRUB_PATCH.json;
#    158 остальных sntrup-файлов == sha256_production из
#    EXTRACTION_MANIFEST.json:
cd "$CL" && python3 tests/verify_sha256.py "$CL"
cd "$OLDPWD"

# 4. Прогон харнесса на sntrup (имплементации sntrup_nip и sntrup_ref,
#    оба компилятора; полный профиль, не quick). Гейт машинного кода §6c
#    (tools/check_scrub_disasm.py: все 9 скраб-единиц на -O2/-O3, GCC и
#    Clang) выполняется автоматически; его отказ останавливает прогон:
cd "$PQ_SRC/CT_AUDIT_REWORKED"
export CT_ARCHIVE_DIR="$PWD/archives"
FINAL_DIR="$PQ_SRC/FINAL_REWORKED" ./run_ct_audit.sh full \
  --algorithm sntrup1277 --compiler both --timeout 7200

# 5. Дополнительно (диагностические, не входят в гейты прогона):
#    а) санитайзеры (Debian; никогда не смешивать с dudect/perf-вердиктами):
make -B FINAL_DIR="$PQ_SRC/FINAL_REWORKED" BUILD=build_san SAN=address all_gcc
make -B FINAL_DIR="$PQ_SRC/FINAL_REWORKED" BUILD=build_san SAN=undefined all_gcc
for impl in sntrup_nip sntrup_ref; do
  for sc in keypair encaps decaps_keyvar decaps_tamper; do
    build_san/bin_gcc/${impl}_taint --scenario "$sc" --rounds 2 --seed 770209441
  done
done
#    б) RNG fault injection и проверка обнуления выходов при отказах —
#       через тестовый набор CryptoLab (см. README CryptoLab,
#       CRYPTO_TEST_RNG=ON; все достижимые RNG-сайты sntrup1277, включая
#       retry-цикл inv3): см. блок «Verified configurations» и команды
#       ctest в нём.
#    в) zeroization на успешных путях — динамическая проверка остатков
#       кадра (Valgrind/poison) остаётся рекомендованной контрольной
#       точкой (см. audits/SECRET-TEMP-INVENTORY-P3.1.md §4).

# 6. Сравнение с baseline-прогоном 2026-11-20 (results/run-<ts>): ожидается
#    идентичный профиль для dec; для keypair/enc — отсутствие новых
#    taint/dudect-находок (новые ветки недостижимы при фиксированном
#    провайдере; скрабы — volatile-записи без новых ветвлений).
```

Критерии приёмки повторного аудита:

* dudect-сценарии keypair/enc: p-values в тех же пределах, что baseline;
* taint (Valgrind Memcheck): 0 новых reports на keypair/enc/dec;
* perf-профили: распределение в пределах дисперсии baseline;
* статический чек-лист §3 подписан/пройден;
* `verify_sha256.py` в шаге 3в: mismatches: 0 (158 original + 13 patched).

## 5. Ограничения этой подготовки

Подготовка выполнена на Windows; динамический прогон (Valgrind/dudect/perf)
в этой среде невозможен — выполняется пользователем на Debian, как и
базовый аудит 2026-11-20. Пункты, не проверенные в этой среде, не
задекларированы как пройденные.
