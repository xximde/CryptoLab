# Классификация ML-DSA-87 (mldsa-native v2.0.0) — APPROVED_WITH_LIMITATIONS

Provenance: этот документ переносит оригинальную классификацию из
исследовательского репозитория PQ (`CT_AUDIT_REWORKED/review/ml-dsa87/APPROVAL.md`,
решение владельца проекта от 2026-11-26) без изменений по существу. Она
относится к той же реализации: в дереве передачи ядро
`src/kernels/mldsa87/mldsa/` побайтно идентично `FINAL/ml-dsa-87/mldsa/`
(фиксация — `src/kernels/EXTRACTION_MANIFEST.json`, компонент mldsa87);
композиция трансляций и флаги сборки — см. корневой `CMakeLists.txt`
(совпадают с перечисленными ниже, за исключением строгого `-std=c17`
вместо `-std=c99` и отказа от единой транслируемой единицы `mldsa_native.c`).

## Утверждение алгоритма: ML-DSA-87 (mldsa-native v2.0.0, FIPS 204 final)

Статус владельца проекта: **APPROVED_WITH_LIMITATIONS** (решение зафиксировано
2026-11-26 на основании аудиторской программы E4–E8 и заключительного perf-прогона
verify/verify_prehash). Утверждение не означает формального доказательства
constant-time: **строгого математического доказательства CT для данной сборки не
существует и не составлялось**.

## 1. Выбор реализации

| Параметр | Значение |
|---|---|
| Production-реализация | **mldsa-native v2.0.0**, portable build (без AVX2/SIMD/asm-бэкендов) |
| Upstream | https://github.com/pq-code-package/mldsa-native, tag `v2.0.0` = commit `834a90d5e846ffa1e1611bd24e160bb2e9b86d35` |
| Исходный архив | `mldsa-native-v2.0.0.tar.gz`, SHA-256 `97a7305c32b62cbcae97891823176e18ca96d9eaafc3728587d75bb113862a40` |
| Каталог ядра | `FINAL/ml-dsa-87/mldsa/` (verbatim; каталог в составе 155 записей `FINAL/SHA256SUMS`); в дереве передачи — `src/kernels/mldsa87/mldsa/` |
| Production-композиция | 11 единиц трансляции `mldsa/src/{ct,debug,packing,poly,poly_kl,polyvec,polyvec_lazy,sign}.c` + `mldsa/src/fips202/{fips202,fips202x4,keccakf1600}.c`; заголовки `mldsa/mldsa_native.h`, `mldsa/mldsa_native_config.h`, `mldsa/src/**`; `mldsa_native.c` (unity) и `mldsa_native_asm.S` не компилируются |
| Флаги | `-Wall -Wextra -Wpedantic -O3 -std=c99 -DMLD_CONFIG_PARAMETER_SET=87 -DMLD_CONFIG_NAMESPACE_PREFIX=mld` (1:1 каталог; taint-flavor добавляет `-DMLD_CONFIG_CT_TESTING_ENABLED`) |
| Размеры | pk 2592 B, sk 4896 B, signature 4627 B, rnd 32 B, mu (CRH) 64 B |
| Лицензия | Apache-2.0 OR ISC OR MIT (tri-license, SPDX в каждом файле) |
| Незавершённые схемы | Falcon-1024 (INTEGRATION_BLOCKED), HQC-256 (CONFIRMED local-trace violation, не утверждён), FrodoKEM (не начат) — в production не включаются |

## 2. Фиксация целостности

- Полный список файлов: `FINAL/SHA256SUMS` (559 файлов), SHA-256 списка
  `c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164`.
- Целостность FINAL проверена before/after в каждом серверном прогоне E6–E8
  (559/559 OK, 0 modified, 0 missing) — см. `security_provenance.json` архивов.
- Все прогоны выполнены на commit `c98e05c` рабочей копии CT_AUDIT_REWORKED
  (инфраструктурные контроли E6.2 включены).

## 3. Обоснование: доказательная база E4–E8

| Артефакт | Путь / архив | SHA-256 архива | Содержание |
|---|---|---|---|
| E4: строгий taint, production-объекты | `investigation/run-20261120-035138.tar.gz` | `8da6c920a60908c3db5368fdd74445ded0aa438ee1c94b941d9fa6dccb38e015` | 6 strict-проверок, 224 находки, 0 memory errors; verdict NEEDS_INVESTIGATION |
| E6: quick strict ×3 (E6.1/E6.2) | `investigation/run-20261126-202011/202039/202056.tar.gz` | `e68152a0…`, `96458140…`, `90672c55…` | контроли 48/48 PASS, provenance v2 OK, FINAL 559/559 |
| E7: финальная атрибуция (chat-only) | каталог `review/ml-dsa87/` исходного репозитория | — | 11 уникальных сайтов, dual-class-разрешение, вердикт CONDITIONAL |
| E8: full ×3 (dudect+taint+perf) | `investigation/run-20261126-205628/205926/210013.tar.gz` | `28054887…`, `42f55f0d…`, `7d64a28a…` | контроли 54/54; dudect 12 ячеек (45 батчей, 10269–21516 измерений); taint 28+2 (26 чистых, 2 fail-closed отказа); perf 24/24 |
| E8b: perf verify/verify_prehash | `investigation/run-20261126-211656.tar.gz` | `9929387b92eaa5473648d4ebcce84a0173d93877a5b55cbff31efa200199573a` | perf-only, gcc+clang × 2 сценария × 2 класса, 8/8 OK, FINAL 559/559 |

Ключевые результаты независимой атрибуции:

- **taint (production-strict, E7):** 11 уникальных сайтов — sign: poly_kl.c:618/620
  (SampleInBall), sign.c:603/859/876 (rejection-ветвления), rounding.h:208 ×3
  инлайн-копии (make_hint); keypair: poly_kl.c:243/250 (rej_eta), poly.c:585
  (rej_uniform); pk_from_sk: sign.c:1682 (validity), poly.c:585. Все ветвления
  decision-type на секретно-производных значениях; ни одного доступного
  обращения к секретной памяти по секретному адресу вне `c->coeffs[j]`.
- **taint (annotated, E8):** все 11 strict-сайтов затухают при включении
  upstream-деклассификаций (`MLD_CT_TESTING_DECLASSIFY`, sys.h:245-260).
  Единственная выжившая сырая находка — poly.c:585 при rho_only = ветвление на
  **публичном** входе rho (диагностическая маркировка harness'а). Clang-специфичные
  packing.c:117/:0 (E4) атрибутированы: та же ветвь make_hint, кодоген-атрибуция,
  нового семантического сайта нет. Отсутствие отчётов после деклассификации —
  подтверждение политики upstream, **не** независимое доказательство безопасности.
- **dudect (production, E8, 45 батчей):** sign_keyvar/extmu/prehash — NO_LEAK при
  21516 измерений × 2 компилятора (max t +2.70); **keypair — воспроизводимый
  SUSPECTED_LEAK на обоих компиляторах** (gcc +13.46/10269, clang +20.38/20049,
  reruns LEAKAGE_FOUND) = счётчики rejection-циклов rej_eta/rej_uniform на
  H(ξ)-потоках; pk_from_sk — нестабильные сигналы (оба SUSPECTED не
  воспроизвелись, 2 NO_LEAK).
- **Машинный код:** div_idiv=0, fp_ops=0 во всех 22 объектах; taint_diff =
  только annotation-хунки (-O3 в обоих flavors); классы perf для verify дают
  идентичные входы по конструкции harness (mld_fill_chunk) — различия = шум
  (медианы классов в пределах ±0.5%).
- **Classifier:** все формальные вердикты NEEDS_INVESTIGATION (rule-каталог для
  mldsa в security_policy отсутствует); атрибуция выполнена вручную и
  документирована в E7/E8.

Статус APPROVED_WITH_LIMITATIONS — решение владельца, не детекторный вывод.

## 4. Ограничения и остаточные риски (документируются, не устраняются)

1. **Keypair — секрет-зависимый тайминг keygen.** Воспроизводимый канал:
   счётчики rejection-циклов на потоках PRF(η, ρ′) (ρ′=H(ξ), ξ — секретный seed
   в sk) и SHAKE(rho). Info content ограничен (распределение счётчиков; инверсия
   в ξ не следует). Тот же класс, что уже принят с ограничениями для sntrup1277
   (openly non-CT coin retries) и falcon1024 (keypair). Upstream осознанно
   деклассифицирует t_valid per-sample (poly_kl.c:242/249) — policy-решение.
2. **Sign — дисперсия числа попыток.** Perf фиксирует max/median ≈ 6.8×;
   dudect при 21516×6 не находит класс-коррелированного сигнала. Попытки
   dual-class (K+rnd); отсутствие сигнала при данном бюджете не доказательство.
3. **Cache-паттерн секретно-индексированной загрузки.** `c->coeffs[j]`
   (poly_kl.c:620), j из H-потока: для отклонённых попыток c̃ не публичен →
   cache-set паттерн теоретически наблюдаем локальным атакующим. Не покрыт ни
   memcheck (модель V-битов), ни dudect (разрешение по времени).
4. **Деклассификация промежуточных значений отклонённых попыток.** Обоснование
   upstream (FIPS 204 §6.1, «t0 reconstructable», sign.c:888-898) полноценно
   только для принятых попыток; w0/w1/c̃ отклонённых попыток атакующим не
   восстановимы. Принято как policy-решение upstream, задокументировано как
   ограничение.
5. **Production-сборка содержит секретозависимые decision-ветвления** (z/w0norm/h
   rejection, make_hint, SampleInBall) — «закрытые» только policy-деклассификациями
   annotated flavor; branch-prediction-анализ (аналог S1 sntrup) для mldsa87 не
   выполнялся.
6. **verify/verify_prehash — perf-only покрытие.** Структурно потребляют только
   публичные входы (sig, pk, msg) — секретной taint-границы нет; dudect/taint для
   verify не выполнялись (классы harness идентичны по входам —
   дискриминирующей силы у dudect для этого сценария нет).
7. **NO_LEAK_DETECTED — отсутствие сигнала, не доказательство constant-time.**
8. Threat model аудита — local-trace; выводы не переносятся автоматически на
   другие модели. Валидно для gcc 14.2.0 / clang 19.1.7, x86-64 Debian; другие
   тулчейны/архитектуры не покрыты. Бюджеты: strict — quick (1 seed/компилятор),
   dudect — 45 батчей, taint — rounds=1.
9. Формальные classifier-вердикты остаются NEEDS_INVESTIGATION до появления
   mldsa rule-каталога в security_policy (обязанность владельца; добавление
   ACCEPTABLE-правил исполнителю аудита запрещено).

## 5. Условия повторного аудита

Повторный аудит обязателен при: изменении ядра/флагов/композиции; обновлении
mldsa-native (любая версия ≠ v2.0.0/834a90d5); смене компиляторов (версии),
threat model или целевой архитектуры; включении AVX2/asm-бэкендов; появлении
новой уязвимости в mldsa-native v2.0.0. Для дерева передачи дополнительно:
изменение флагов/композиции относительно корневого `CMakeLists.txt`
(например, включение `mldsa_native.c` или AVX2) является таким условием.

## 6. Запреты

`FINAL/ml-dsa-87/` не изменять (verbatim, 559-файловый манифест). Разделение
flavors (production/annotated) и аннотации upstream сохранять как есть. Хеш-каталог
и security_policy не менять в рамках данного утверждения. Для дерева передачи:
ядро `src/kernels/mldsa87/mldsa/` должно оставаться побайтно идентичным
вербатим-копии (контроль — `tests/verify_sha256.py`).
