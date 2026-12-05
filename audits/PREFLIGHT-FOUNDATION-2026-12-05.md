# CryptoLab Foundation — Этап 0: preflight-фиксация состояния

Дата: 2026-12-05. Документ фиксирует **фактическое** состояние репозитория до
импорта upstream-кода. Никаких плановых утверждений здесь нет; план — в
задаче интеграции и в отчёте Foundation Research.

## 1. Репозиторий

| поле | значение |
|---|---|
| путь | `H:\code\Projects\CryptoLab` |
| HEAD | `60aff19` — "Implement secure zeroization of sntrup1277 secret temporaries" (commit date 2026-11-27) |
| ветка | `main` |
| отслеживаемых файлов | 211 |
| изменено (M) | 6: `CMakeLists.txt`, `README.md`, `include/crypto.h`, `tests/check_globals.py`, `tests/check_noalloc.py`, `tests/test_infra_negative.py` |
| новых (??) | 8: `AGENTS.md`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, `src/foundation/`, `tests/check_static_link.py`, `tests/foundation/`, `tests/static_link_baseline.json`, `tests/verify_foundation.py` |
| diffstat изменённых | 843 вставок / 47 удалений |

Коммиты и push не выполнялись (запрет владельца). Файлы `src/kernels/**` в этой
сессии не изменялись.

## 2. Инструменты

| инструмент | версия |
|---|---|
| gcc | 16.2.0 (MinGW-W64 x86_64-ucrt-posix-seh, r1) |
| clang | 23.1.5 (требуется `-target x86_64-w64-mingw32` для одиночных компиляций) |
| cmake | 4.4.2 |
| ninja | 1.13.2 |
| python | 3.14.4 (системный, `F:\System\Python`) |
| ОС | Windows 11 x64 (10.0.26300) |

Sanitizers: в gcc отсутствуют; UBSan — через clang в trap-режиме (не требует
runtime), ASan — только clang. Linux-верификация на этом хосте невозможна
(нет WSL/Docker/Podman), только CI.

## 3. Базовая линия тестов (до импорта Foundation)

Все конфигурации пересобраны и прогнаны после добавления Foundation-гейтов.

| каталог сборки | конфигурация | тестов | результат |
|---|---|---|---|
| `build-clang` | clang, без Foundation | 12 | 100 % pass |
| `build-su` | `-fstack-usage` + stack_analysis | 13 | 100 % pass |
| `build-testrng` | `CRYPTO_TEST_RNG=ON` | 12 | 100 % pass |
| `build-ubsan` | clang UBSan (trap) | 12 | 100 % pass |
| `build-foundation` | `CRYPTO_FOUNDATION=ON` | 14 | 13/14 — падает только `verify_foundation` (по замыслу: ни один upstream-компонент ещё не импортирован) |

`CRYPTO_FOUNDATION=OFF` по умолчанию: PQ-сборка остаётся ровно той же
библиотекой, что и до Foundation (`crypto_foundation_common` и `test_cf_util`
добавляются только при `ON`).

## 4. Гейты: фактические счётчики

| гейт | вывод |
|---|---|
| `tests/verify_sha256.py` | 171 файл extraction-манифеста + 3 патч-манифеста, несходждений нет |
| `tests/check_noalloc.py` | проверено 51 объект (coff 51, elf 0): harness 6, kernel 38, own 7 — OK |
| `tests/check_globals.py` | проверено 45 объект — OK |
| `tests/check_exports.py` | экспортов 2: `crypto_get_alg`, `crypto_get_algorithms` — OK |
| `tests/check_static_link.py` (новый, D-9) | 45 объект, 183 определённых глобалов, 116 вне префиксов `crypto_`/`cf_`, конфликтов нет — OK; selftest 5/5 |
| `tests/verify_foundation.py` (новый, D-0/D-7/D-8) | selftest 9/9; живой прогон падает до первого импорта — это ожидаемое поведение гейта |
| `tests/test_infra_negative.py` | INFRA_NEGATIVE_OK, включая новые контроли `scope_foundation_wrappers`, `scope_foundation_common`, `glob_foundation_own` |

Числа 51/45 включают устаревшие артефакты в `build-clang` (объект
`crypto_foundation_common` и `test_cf_util.dir`), оставшиеся от предыдущей
конфигурации с `CRYPTO_FOUNDATION=ON`. Это ужесточает, а не ослабляет гейты;
для финальных цифр нужны чистые каталоги сборки.

## 5. Реестр (фактический)

Из `src/crypto.c`: `.name = "kem_ml1024"` (строка 19), `"sign_ml87"` (32),
`"kem_sntrup1277"` (44). Иных записей нет. SLH-DSA в продуктовом реестре
отсутствует (кампания тестирования идёт отдельно), новые PQ-ID не добавлялись.

Типы в `crypto_algorithm_type`: `CRYPTO_ALG_KEM = 0`, `CRYPTO_ALG_SIGN = 1`,
далее добавлены Foundation-значения (`HASH, XOF, MAC, KDF, PBKDF, CIPHER,
AEAD, FAST_HASH, CHECKSUM, RNG`) — числовые значения существующих двух
записей сохранены.
## 6. Контракт D-0: где зафиксирован

| место | состояние |
|---|---|
| `README.md` | формулировка "no dynamic allocation" относится к собственному коду; ядра могут аллоцировать |
| `include/crypto.h` | то же в комментарии API |
| `AGENTS.md` | список собственных компонентов включает `src/foundation/common/` и `src/foundation/wrappers/`; upstream-корни — `src/kernels/**` и `src/foundation/upstream/**` |
| `CMakeLists.txt` | комментарий классификации гейтов (строка ~531) |
| `tests/check_noalloc.py` | `UPSTREAM_ROOTS = ("src/kernels/", "src/foundation/upstream/")` |
| `tests/check_globals.py` | тот же кортеж |
| `tests/test_infra_negative.py` | контроли в обе стороны: upstream-аллокация = NOTE, аллокация в `src/foundation/{common,wrappers}/` = FAIL |

## 7. Доступные upstream-пины (проверено локально)

`git -C <clone> rev-parse --short=12 HEAD` + `remote.origin.url`:

| компонент | rev | url |
|---|---|---|
| hacl-star | `f557259007db` | github.com/hacl-star/hacl-star |
| xkcp | `d789b57c26dd` | github.com/XKCP/XKCP |
| blake2 | `ed1974ea8343` | github.com/BLAKE2/BLAKE2 |
| blake3 | `3d2992d47ca4` | github.com/BLAKE3-team/BLAKE3 |
| libsodium | `77e1ce5d6dee` | github.com/jedisct1/libsodium |
| monocypher | `ab2b16dd619a` | github.com/LoupVaillant/Monocypher |
| siphash | `32d067603b93` | github.com/veorq/SipHash |
| ascon-c | `446347f21b20` | github.com/ascon/ascon-c |
| libaegis | `f26dfc4abaf3` | github.com/jedisct1/libaegis |
| aes-gcm-siv | `62eea479dc2c` | github.com/line/aes-gcm-siv |
| xxHash | локально `2ec67caeb18e` (dev-HEAD), целевой пин — tag v0.8.4 `c87183a77d67` | github.com/Cyan4973/xxHash |
| rapidhash | `bc4b4baa48a1` | github.com/Nicoshev/rapidhash |
| libcrc | `7719e2112a9a` | github.com/lammertb/libcrc |
| xz | `4ff438ec456a` | github.com/tukaani-project/xz |
| argon2 | `f57e61e19229` | github.com/P-H-C/phc-winner-argon2 |
| BearSSL | дерево 0.6 (`bs06/bearssl-0.6`), HEAD `7bea48e5`, tag v0.6 `7d8e767e` | bearssl.org |

Каталог `supercop` в `_research/upstreams` пуст (нет checkout) — источник для
AEGIS через SUPERCOP недоступен, использован `libaegis`.

### 7.1. Пины, разрешённые 2026-12-05 через GitHub API (полные SHA)

Короткие rev из таблицы выше — это префиксы; для `FOUNDATION_MANIFEST.json`
нужен полный 40-символьный commit. Разрешено запросом
`GET /repos/<owner>/<repo>/commits/<rev>` (значения `sha` взяты из ответа, не
вычислены вручную):

| компонент | полный commit | статус проверки |
|---|---|---|
| hacl-star | `f557259007db9933442dde10aa995c1b00bd3446` | OK |
| XKCP | `d789b57c26dd7d5f628f7527c2bd006bc33b6a93` | OK |
| BLAKE2 | `ed1974ea83433eba7b2d95c5dcd9ac33cb847913` | OK |
| BLAKE3 | `3d2992d47ca48a023da9f20dd458d1dadc3ab895` | OK |
| SipHash | `32d067603b93b47828700880649198e0bfbbcffa` | OK |
| Ascon | `446347f21b209f3921c65ece70027c366cbe1693` | OK (committer date 2026-01-28) |
| xxHash | `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0` | OK (v0.8.4) |
| libcrc | `7719e2112a9a960b1bba130d02bebdf58e8701f1` | OK |
| xz | `4ff438ec456af147cd881dc2e168c7d555ef5b51` | OK |
| argon2 | `f57e61e19229e23c4445b85494dbf7c07de721cb` | OK |
| rapidhash | `bc4b4baa48a15ff52ff4725e1ccdcda62815221c` (tag `rapidhash_v3`) | OK |
| rapidhash HEAD | `1ae7842f59f25929a338e5a76e3fa350673e48e1` | **не импорт** |
| BearSSL | пина по git нет (проекта нет на GitHub); релиз 0.6 по дайджесту | см. ниже |

Два расхождения с таблицей 7, зафиксированные явно:

1. **rapidhash**: `HEAD` отличается от tag `rapidhash_v3` — в HEAD добавлен
   второй цикл обработки для входов > 224 байт, поэтому дайджесты длинных
   сообщений расходятся. Импорт берётся строго с `rapidhash_v3` (§5.7 требует
   зафиксированной версии алгоритма).
2. **BearSSL**: записи `7bea48e5` / `7d8e767e` из таблицы выше не подтверждаются
   (у проекта нет GitHub-репозитория, API отвечает Not Found). Источник —
   релиз `bearssl-0.6.tar.gz` (765094 байта), скачанный с зеркала
   `distfiles.macports.org`, потому что `bearssl.org` отдал обрывок файла.
   Подлинность подтверждена совпадением SHA-512 со значением, которое публикует
   pkgsrc для этого релиза:
   `f9ed25683cfc6c4abe7f1203a2b82ed101ee4c9e0f9ab60755b6a09c8d1e8e4f64d413624e7bb9c4b0033f909a2e4568a1d916cc6ce4736222900691e1f8359a`,
   SHA-256 `6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14`.

Исходники для импорта распакованы в
`F:\proj\pq\upstream-refs\foundation\dl\<component>\` (кроме BearSSL —
`dl\bearssl\` из tar-архива релиза и `dl\rapidhash-v3\`).

## 8. Известные разрывы, зафиксированные до начала импорта

1. Git-ревизии PQ-ядер (mlkem-native, mldsa-native, libntruprime) **не
   записаны** в репозитории: целостность пинится хешами файлов и FINAL-деревом
   (`FINAL/SHA256SUMS`, 559 файлов, дамп листа
   `c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164`). Для
   Foundation-манифестов это учитывается как отдельное поле `revision`.
2. `verify_foundation` красный до первого импорта — гейт не позволяет включить
   `CRYPTO_FOUNDATION=ON` и ничего не проверить.
3. HACL* (проверяется) не содержит SHA-512/224 и SHA-512/256; альтернативный
   источник для этих двух ID ещё не выбран. Если подходящего portable-C
   источника нет, позиция уходит владельцу как BLOCKED (§22), а не реализуется
   вручную и не обрезается из SHA-512.
4. Кандидаты, требующие решения по namespacing (D-7): все, у которых нет
   штатного механизма префиксации, — решение фиксируется в манифесте компонента.
5. Финальные числа гейтов будут пересняты с чистых каталогов сборки (см. §4).
