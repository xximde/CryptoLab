# Инвентарь provenance-gap (все компоненты поставки)

Дата: 2026-12-08. Основание: решение владельца D6
(`audits/OWNER-DECISIONS-FINAL-2026-12-08.md`) — отсутствие Git-pin само по
себе не дефект, если доказана provenance-цепочка; локально вычисленный хэш не
подменяет доказательство происхождения. Документ — честный список того, чем
каждый из 17 импортируемых компонентов обязан своей цепочке происхождения:
чем доказано и что остаётся. Источники полей — манифесты
(`FOUNDATION_MANIFEST.json` по компонентам, `src/kernels/EXTRACTION_MANIFEST.json`,
`THIRD_PARTY_NOTICES.md`) и живые файлы деревьев; нигде ниже локальный SHA-256
не представлен как «доказательство upstream-происхождения», если происхождение
им не связано с официальным источником.

## 1. Классы

- **G0 — закрыт полностью**: git-коммит pinned + сверка файлов.
- **G1 — официальный релизный архив вместо коммита** (допустимо по D6 при
  предъявленной цепочке): идентификатор архива + digests из независимого
  официального/зеркального record.
- **G2 — gap открыт**: нет ни коммита, ни идентифицированного официального
  артефакта; целость доказана, происхождение — нет.

Итог: 13 компонентов G0, 1 G1 (bearssl), 3 G2 (PQ-ядра mlkem1024, mldsa87,
sntrup1277).

## 2. G0 — Foundation-компоненты с git-pin (12) + SLH-ядро (1)

Поля: upstream → commit (полный SHA, из манифеста); все ре-дистрибутируемые
файлы сверены по хэшам с этим деревом; версия, где объявлена, приведена.

| компонент | official source | commit | версия | соответствие файлов |
|---|---|---|---|---|
| aegis | github.com/aegis-aead/aegis-bitsliced | `1ac46c4868b749d67221ef8bc76977705a333389` | — | манифест per-file sha256_upstream |
| argon2 | github.com/P-H-C/phc-winner-argon2 | `f57e61e19229e23c4445b85494dbf7c07de721cb` | — | same |
| ascon | github.com/ascon/ascon-c | `446347f21b209f3921c65ece70027c366cbe1693` | SP 800-232 ref | same |
| blake2 | github.com/BLAKE2/BLAKE2 | `ed1974ea83433eba7b2d95c5dcd9ac33cb847913` | — | same |
| blake3 | github.com/BLAKE3-team/BLAKE3 | `3d2992d47ca48a023da9f20dd458d1dadc3ab895` | 1.8.9 | same |
| hacl | github.com/hacl-star/hacl-star | `f557259007db9933442dde10aa995c1b00bd3446` | — | same |
| libcrc | github.com/lammertb/libcrc | `7719e2112a9a960b1bba130d02bebdf58e8701f1` | v2.0-34-g (post-tag, dated 2021-04-21) | same |
| libsodium | gitlab.com/libsodium/libsodium (test-only import) | `77e1ce5d6dee871c49ef211222ba18ef0c486bda` | — | same; test-only (D-3), в SDK не входит |
| rapidhash | github.com/Nicoshev/rapidhash | `bc4b4baa48a15ff52ff4725e1ccdcda62815221c` | v3 | same |
| siphash | github.com/veorq/SipHash | `32d067603b93b47828700880649198e0bfbbcffa` | — | same |
| xkcp | github.com/XKCP/XKCP | `d789b57c26dd7d5f628f7527c2bd006bc33b6a93` | — | same |
| xxhash | github.com/Cyan4973/xxHash | `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0` | 0.8.4 | same |
| slh-dsa-sha2-256f | github.com/pq-code-package/slhdsa-c | `dbfe42e6b0268ba31d568166550ee5bffa3be67d` | — | EXTRACTION_MANIFEST provenance + `check_kernel_integrity` (baseline `0a7fabe`) |

Re-extract воспроизводим клонированием commit'а и сверкой per-file sha256;
ограничений по D6 не остаётся (класс закрыт полностью).

## 3. G1 — BearSSL (archive instead of commit)

- upstream: BearSSL 0.6 (Thomas Pornin), official site `bearssl.org`.
- Официальный артефакт: `bearssl-0.6.tar.gz`, 765094 байта,
  SHA-256 `6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14`,
  SHA-512 `f9ed2568…359a` (полные значения — `src/foundation/upstream/bearssl/FOUNDATION_MANIFEST.json`).
- Происхождение digests: bearssl.org с этого хоста отдал урезанный файл,
  поэтому архив взят с **MacPorts distfile mirror**
  (`distfiles.macports.org/bearssl/bearssl-0.6.tar.gz`); доказательство
  привязки к официальному релизу — SHA-512 совпадает со значением, которое
  **pkgsrc** фиксирует для релиза bearssl.org (два независимых
  пакетных реестра). Git-ревизии для импорта не существует (0.6 как commit не
  публикуется; манифест честно держит `revision: null`, `version: 0.6`).
- Воспроизводимость: любой, кто скачает `bearssl-0.6.tar.gz` с любого из
  зеркал, получит те же digests и те же 26 неизменённых файлов
  (`sha256_upstream` в манифесте; 26/26 сверены 2026-12-05).
- Ограничения: цепочка опирается на пакетные реестры, а не на подпись автора;
  это Accepted-по-D6 состояние, не закрытая формально подпись.

## 4. G2 — три PQ-ядра без commit/archive-идентификатора

Общее: `EXTRACTION_MANIFEST.json` pinит SHA-256 всех 184(171+13) файлов и
объявляет byte-identity к source_tree = **FINAL (аудиторский каталог)**:
`FINAL/SHA256SUMS`, 559 файлов, digest списка
`c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164` (для SLH —
640 файлов, digest `30f4cd68…189d`, различие два списочных снапшота,
обосновано RD-10). Целость в CryptoLab-истории — baseline-объекты
`1efa11b8312e` (P1) и `0a7fabe` (SLH), гейт `check_kernel_integrity` (188
OK на 2026-12-08). Патчи — только sntrup1277, три манифеста с до/после
хэшами; `verify_sha256` mismatches 0.

Что это доказывает: доставляемые байты = извлечённые байты = байты
аудиторского FINAL-дерева. Чего НЕ доказывает: чем является FINAL-дерево по
отношению к upstream-релизам — эта ссылка сейчас документирована словами,
не идентификатором артефакта.

### 4.1 mlkem1024

- upstream: mlkem-native (форк public-domain Kyber),
  `github.com/pq-crystals/mlkem-native`.
- version: **не объявлена в манифесте**; в импортированном дереве строки
  версии не найдены (живой поиск по VERSION-файлам/макросам пуст).
- archive/commit: отсутствуют; путь в CryptoLab — через FINAL-каталог
  раунда P1 (2026-11).
- Ограничения и закрытие gap: соотнести дерево с тегом/commit mlkem-native
  (пер-файловая сверка с upstream-checkout) и записать в `provenance` —
  это trust-lock работа из §19 Foundation-исследования; D6 не делает
  существующее состояние принятым, т.к. здесь отсутствует сам
  идентификатор официального артефакта (не только Git-pin).

### 4.2 mldsa87

- Симметрично 4.1: upstream `github.com/pq-crystals/mldsa-native`
  (форк public-domain Dilithium); version/commit/archive не объявлены; тот же
  порядок закрытия.

### 4.3 sntrup1277

- upstream: libntruprime, пакет `ntruprime-20201007` (NIST Round-3),
  `ntruprime.cr.yp.to`, версия пакета «20260717» объявлена в
  `THIRD_PARTY_NOTICES.md` §1 (датировка поставщика, не git-тег — cr.yp.to
  их не публикует).
- archive: **существует официально** (tarball на cr.yp.to с публичными
  хэшами в их metadata), но ни идентификатор, ни digest в манифест не
  занесены; импортировано через FINAL-каталог.
- Закрытие gap: скачать официальный `ntruprime-*.tgz`, зафиксировать имя и
  SHA-256 в `EXTRACTION_MANIFEST.provenance`, пер-файловая сверка (учесть
  три локальных patch-манифеста RNG/scrub — они уже разделены); после этого
  компонент становится G1-принятым по D6 без Git-pin.

## 5. Тестовые oracle-импорты (не часть поставки)

libsodium (G0-аналог, commit выше; source-build только для oracle-сборок),
xz-crc64 (0BSD), aegis-oracle — per-file digests в `verify_sha256`
(25 test-only файлов OK). В SDK не устанавливаются, provenance-требования к
ним не применяются.

## 6. Что менять не нужно

Ни один G0/G1-компонент не требует действий. Единственный содержательный
остаток — три ядра §4; D6 даёт им маршрут (архив+digest достаточно), но не
закрывает gap за нас: пока идентификатор официального артефакта не записан,
строки остаются открытыми как запись этого документа и блокируют только
полноту релизной атрибуции, не функциональность.
<!-- MORE -->
