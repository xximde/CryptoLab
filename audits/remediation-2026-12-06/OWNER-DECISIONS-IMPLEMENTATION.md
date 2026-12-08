# Реализация решений владельца OQ-1…OQ-11 (этап 2 remediation)

Дата: 2026-12-07. Постановка этапа 2 от 2026-12-06 утвердила все одиннадцать
вопросов. Этот документ отслеживает **реализацию** каждого решения: что
изменено, чем доказано, что осталось. Статусы — словарь §12 (FIX_IMPLEMENTED,
LOCAL_VERIFIED, PARTIAL, BLOCKED_OWNER_DECISION, BLOCKED_EXTERNAL_VALIDATION);
VERIFIED не присваивается до прогона оригинальных репродукций и Debian-прогона.

| OQ | Решение | Статус | Что изменено | Доказательства | Остатки |
|---|---|---|---|---|---|
| OQ-1 | SLH-DSA pure FIPS 205 вместо internal (IA-014) | FIX_IMPLEMENTED | адаптер SLH на `slh_sign`/`slh_verify` (pure, пустой контекст, без fallback); реестр и ABI не тронуты; новые KAT-векторы NIST provenance | `SLH-PURE-FIPS205-VALIDATION.md`; `controls/ia014/`; ctest `test_slh_pure` зелёный во всех 9 конфигурациях; негативная кросс-верификация Pure↔Internal | Debian-прогон + CT-кампании подписи — см. §16-дополнение |
| OQ-2 | `*written` при отказе: 0, NULL разрешён | FIX_IMPLEMENTED | 15 функций в 6 обёртках приведены к контракту; алиас-проверка `written` до записи нуля | `WRITTEN-CONTRACT-MATRIX.md`; `test_foundation_refusal` 897 checks OK (все конфигурации) | реплей-дельта: `chacha20-poly1305 written=777→0` подтверждена свежим прогоном аудитора |
| OQ-3 | XOF нулевая длина = OK, written=0 | FIX_IMPLEMENTED | обёртки XKCP/BLAKE3/HACL приведены к единой семантике | `XOF-ZERO-LENGTH-VALIDATION.md`; тесты закрепляют оба пути | нет: NF-04 закрыта этой же реализацией; derived-вопрос OQ-13 закрыт 2026-12-08 как дубль (D2, `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`) |
| OQ-4 | Дискретные размеры тега: capability/модель | BLOCKED_OWNER_DECISION (проект готов) | код не менялся; ABI не менялся | `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.1/§3.10/§4.1/§6 | 2026-12-08: направление модели утверждено (D1); ожидается утверждение конкретного ABI |
| OQ-5 | TurboSHAKE D вне 01..7F отклонять (IA-016) | FIX_IMPLEMENTED | `cf_xkcp.c` init+oneshot: валидация диапазона | реплей `controls/ia016/`; свип 256 значений в `test_xkcp.c`; свежий реплей аудитора: `D=80/ff init=-1` (было `init=0`) — дельта подтверждена | нет |
| OQ-6 | Лицензии/notices в install tree (IA-015) | FIX_IMPLEMENTED | `CMakeLists.txt` install rules (kernels всегда, upstream при Foundation); гейт `check_install_sdk` | `controls/ia015/`; `check_install_sdk` зелёный во всех конфигурациях; свежая установка сверяется байт-в-байт | Linux runtime не проверялся (нет Linux-хоста) — Debian-прогон |
| OQ-7 | RNG-глобалы: точечный allowlist + изоляция | FIX_IMPLEMENTED | `check_globals` allowlist symbol+target с пин-дисциплиной; twin `crypto_core_testrng` → только `libcryptolab_testrng.a`; гейт `check_test_rng_isolation`; unregister убран | `TEST-RNG-ISOLATION.md`; `controls/ia017/stage2/`; живой прогон: `check_globals`/`check_exports`/`check_test_rng_isolation` присутствуют и зелёные в gcc-testrng (49/49) | нет |
| OQ-8 | Числовой лимит стека и HKDF | FIX_IMPLEMENTED (вариант C+ реализован 2026-12-08, ждёт независимой проверки) | реализован механизм условно доказанных границ стека (`tests/stack_analysis.py`, `tests/STACK_BOUND_PROOFS.json`, контролиру `stack_bound_controls`); код ядер/upstream/ABI не менялся; честный FAIL сохранён как fail-closed поведение | `HKDF-STACK-INVESTIGATION.md`; `STACK-BOUND-PROOF-MODEL.md`; контроли 38/38, батарея 2026-12-08 | Debian-прогон и linux-профиль (ожидаемо INCOMPLETE=6 без него — см. DEBIAN-VALIDATION-PLAN §10) |
| OQ-9 | Гранты для мультилицензионных компонентов (IA-018) | FIX_IMPLEMENTED | 4 однозначно неверных элемента NOTICES исправлены по фактическим текстам; `verify_foundation` зелёный | `COMPONENT-LICENSE-MATRIX.md` (полная матрица + сверка 8 источников); `check_install_sdk` зелёный после правок | 2026-12-08: неоднозначности §9 разрешены решением D4 — каталог `licenses/` (krml: оба текста; slhdsa-c: зафиксирован ISC-grant; mlkem/mldsa: per-file SPDX испр. на три-grant живой переписью), гейт расширен проверкой addenda (15/14 checks, fails=0) |
| OQ-10 | BLAKE2 streaming: параметрический init | BLOCKED_OWNER_DECISION (проект готов) | код не менялся; NOTE в `test_foundation_capabilities` сохранены | `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.5/§3.4/§4.1: универсальный `ctx_init_ex`, две стадии AT_OPERATION/AT_INIT | 2026-12-08: направление модели утверждено (D1); ожидается утверждение конкретного ABI |
| OQ-11 | Область `CRYPTO_CAP_VARIABLE`, sentinel-семантика | BLOCKED_OWNER_DECISION (проект готов) | код не менялся | `PUBLIC-API-PARAMETER-MODEL-PROPOSAL.md` §1.6-1.8/§3.13/§4/§9: инвентарь 62 ID живым дампом (`.scratch/oq10-probe/registry_dump.txt`), форма+стадия+режим, sentinel-политика | 2026-12-08: направление модели утверждено (D1), sentinel-политика конкретизирована в `FINAL-PUBLIC-API-DESIGN.md`; ожидается утверждение конкретного ABI |

## 1. Сводка

- FIX_IMPLEMENTED: OQ-1, OQ-2, OQ-3, OQ-5, OQ-6, OQ-7, OQ-8, OQ-9 (8; OQ-8 —
  вариант C+, реализован 2026-12-08, ждёт независимой проверки).
- BLOCKED_OWNER_DECISION с готовым проектом/исследованием: OQ-4, OQ-10, OQ-11
  (3; 2026-12-08 направление утверждено владельцем как D1, ожидается
  утверждение конкретного ABI — `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`).
- Везде, где решение меняло принимаемые входы (OQ-1, OQ-2, OQ-3, OQ-5),
  дельта поведения подтверждена свежим прогоном репродукций аудитора
  (`controls/stage2-battery/replay2/`): TurboSHAKE D≥0x80 `init=-1`,
  SLH `public_equals_pure_empty_context=1` / `public_verify_pure_signature=0`
  / `prefixed=-3`, refusal `written=0`; остальные строки реплея байт-в-байт
  совпадают с зафиксированными.
- Ни одно решение не реализовано сверх одобренной области; ABI `include/crypto.h`
  не менялся (`sizeof=184 align=8 count=62`, проба `.scratch/oq10-probe/abi_probe.txt`).
