# IA-015 replay — комплектность install SDK (OQ-6 APPROVED)

Воспроизведено 2026-12-06. Дерево: `build-matrix-win/gcc-release`
(Foundation ON, static+shared). Находка IA-015: `install` не комплектуется
лицензиями и уведомлениями.

## ДО (правила install из CMakeLists до правки OQ-6)

Префикс `.scratch/ia015/prefix-before`, команда:
`cmake --install build-matrix-win/gcc-release --prefix <prefix>`.

4 файла: `bin/cryptolab.dll`, `include/crypto.h`,
`lib/libcryptolab.a`, `lib/libcryptolab.dll.a`. Ни `LICENSE`, ни
`THIRD_PARTY_NOTICES.md`, ни одного upstream-текста — дефект как записан
(список: `install-before.txt`, SHA-256
`585f7be6c60706b4…`).

## ПОСЛЕ (OQ-6: install rules + CRYPTO_FOUNDATION-условие)

Префикс `.scratch/ia015/prefix-after`, та же команда после правки.

27 файлов: библиотеки и заголовок как прежде + `share/doc/cryptolab/`:
`LICENSE`, `THIRD_PARTY_NOTICES.md` (байт-в-байт с корнем репозитория) и
21 оригинальный текст лицензий, пути повторяют дерево исходников:
`third-party/kernels/{mldsa87,mlkem1024,slh-dsa-sha2-256f/slhdsa-c,sntrup1277}/LICENSE`
(ядро всегда линкуется) и
`third-party/upstream/<компонент>/LICENSE*` ×17 — только при
`CRYPTO_FOUNDATION=ON` (Foundation OFF: 10 файлов, upstream-тексты
отсутствуют — состав отражает фактические линкуемые компоненты).
Список: `install-after.txt`, SHA-256 `e08e132990f433e0…`.

## Автоматизированная проверка

`tests/check_install_sdk.py` (CTest `check_install_sdk`, метка
`infra;tier0`): свежий чистый префикс, install дважды (повторяемость),
точная проверка множества файлов, SHA-256-сравнение всех текстов с
оригиналами, запрет лишних файлов (в том числе тестовых и тест-RNG
артефактов), чтение `CRYPTO_FOUNDATION` из CMakeCache. Результаты:

- Foundation ON (gcc-release): `checks=13 fails=0`, 27 файлов;
- Foundation OFF (`.scratch/oq6/build-foundation-off`): `checks=12 fails=0`,
  10 файлов, upstream-тексты не устанавливаются.

## Ограничение платформы

Хост Windows (MinGW). Правила платформенно-нейтральны (GNUInstallDirs,
тот же `install(DIRECTORY … FILES_MATCHING)`), конфигурация Linux install
проверена только генерацией правил, без runtime-прогона: на этом хосте нет
Linux (WSL/контейнеров нет, 2026-11-16). Непроверенные сценарии:
`make install` на Linux, RPM/DEB-упаковка, версионные симлинки
`libcryptolab.so.0.1.0 → .so.0 → .so` в prefix. Это записано как
ограничение, а не как пройденная проверка.
