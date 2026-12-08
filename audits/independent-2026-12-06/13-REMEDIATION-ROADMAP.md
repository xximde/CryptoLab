# Приоритеты исправления и решения владельца

2026-12-06. Основание — 18 дедуплицированных находок в 12. **Исправления не выполнялись и этим документом не авторизуются.** Планы не меняют действующие D-0/D-8/RD решения. PQ kernels, включая оригинальный scalar ASM sntrup1277, не переписывать.

## Порядок

1. **Перед внешней аттестацией:** восстановить достоверность integrity/object/export gates (IA-005/007/009), согласовать SLH domain и совместимость (IA-014). Это четыре P1, но лишь IA-014 — воспроизведённое штатное функциональное несоответствие алгоритмического интерфейса; остальные — дефекты контроля, не доказательство текущей подмены/утечки.
2. **Перед functional release:** устранить alias/error/domain/capability несоответствия IA-001–004/016 и закрыть выбранную semantics IA-014. Проверить через публичный registry, а не только internal helper.
3. **Перед доверенным полным прогоном:** IA-006/008/010–013; негативные controls должны сначала демонстрировать прежний failure, затем корректное обнаружение. Не обновлять pins/expected values под неразобранный результат.
4. **Перед binary distribution:** IA-015/018, затем test-only shipping guard IA-017. После локальных regressions — owner-approved Debian план 11 и отдельная CT программа 05.

## По каждой находке

| ID / приоритет | Минимальная область исправления | Обязательное подтверждение | Риск / повторный review |
|---|---|---|---|
| IA-001 P2 | AEGIS wrapper: проверка tag/ct до первого write | Same-start, partial, adjacent detached outputs; combined и exact in-place сохраняются | Не запретить adjacent/combined; local wrapper review, без upstream изменения |
| IA-002 P2 | Registry capabilities и согласованный public BLAKE output contract | Runtime metadata; короткий one-shot/streaming по выбранной semantics; MAC RESET без недоступной операции не заявлен | ABI при новом init/reset; BLAKE2 длина параметризует IV, truncation недопустим |
| IA-003 P2 | Failure policy собственных wrappers | Sentinel всей offered capacity и хвоста; TOO_SMALL/MEMORY до вычисления не пишут согласно выбранному контракту; recovery/state | Не убрать scrub после auth/RNG failure; affected-path memory review |
| IA-004 P2 | HACL AEAD writable/read-only alias checks | ct/key,nonce,AD exact/partial/adjacent; detached/combined; исходные входы сохранены при reject | Сохранить pt==ct; access-order review, не менять ядро |
| IA-005 P1 | Baseline exclusion coverage | Каждый excluded file покрыт другой baseline; ancestor/mutual/empty controls; все текущие 188 | Сохранить законное разделение SLH/P1; byte integrity, без patch kernels |
| IA-006 P2 | Explicit provenance mode/status/counters | Empty directory, missing member/bundle, partial set, tamper; expected==checked при strict request | Local-only режим возможен, но не называться external provenance verified |
| IA-007 P1 | COFF long-section decimal offsets и writable flags | Реальные long/short writable sections, malformed/truncated strings | Не расширить exemptions для readonly relocations/ASan; object gates review |
| IA-008 P2 | ELF byte order во всех symbol unpack | LE/BE × 32/64 fixtures; mutable global и malloc обнаружены; malformed FAIL | Это parser coverage, не автоматическая поддержка runtime всех ISA |
| IA-009 P1 | Единственная корректная semantics shared exports | FUNC UND, hidden/local/protected, version metadata, extra defined export, expected exact set | Согласовать с dedicated gate; Linux ABI run после local ELF controls |
| IA-010 P2 | Freshness coverage и unavailable-tool status | []/partial database, missing source/object/tool, stale object, checked counts | Direct single-object mode отделить от whole-build freshness; без silent PASS |
| IA-011 P2 | Debian command wrapper/docs | Ненулевой child rc сохраняется; unique run; detached launch/incomplete status; CMake>=3.24; file argument exports | Не принять launcher rc за job rc; server session policy отдельно проверить |
| IA-012 P2 | Main portability nonempty/full attribution; ASM generator status | Empty и partial configurations FAIL/incomplete; Foundation OFF valid; preprocessing failure; differs exit | --write только owner-approved с baseline verification; не расширять scalar allowance |
| IA-013 P2 | Stack analyzer certainty/roots/qualifiers | Missing frame, dynamic,bounded, recursion/indirect edges, tool failure, Foundation roots | Не обещать upper bound при uncertainty; согласовать отдельный budget, учитывать libc/tail calls |
| IA-014 P1 | Только собственный SLH adapter/public naming после решения | Public external-interface vectors; pure/internal cross-verify; prefix causal control; empty msg; deterministic/randomized scope | Старые signatures несовместимы после domain change; повтор wrapper CT/threat-model binding обязателен |
| IA-015 P2 | Install/package notice bundle | Изолированный SDK содержит все применимые полные license texts и attribution | Test-only code не включать; учесть выбранные alternatives и source/binary правила |
| IA-016 P2 | TurboSHAKE wrapper D=01..7F | 00/01/7F/80/FF; default1F unchanged; reset/custom domain; rate−1/rate/rate+1 | Ранее принятые нестандартные D начнут отклоняться; локальный domain/padding review |
| IA-017 P3 | Configure/install isolation test RNG | Tests OFF + RNG ON запрещён либо неустанавливаемый test target; release hooks/define absent | Сохранить санкционированные fault tests; no claim remote hook activation |
| IA-018 P2 | HACL per-file license metadata/notices | MIT headers, krml Apache+MIT, actual license texts согласованы; SBOM/packaging review | Не приписывать LLVM exception без grant и не редактировать upstream header под metadata |

Для всех строк сохранить воспроизводитель до изменения и после него, commands/rc и новый source/object hash. Полная повторная crypto-кампания не нужна для изменения parser/license metadata; affected gates и packaging tests нужны. Domain/secret-path изменения требуют отдельного security review, даже если functional tests зелёные.

## Решения владельца

1. **SLH API/domain:** standard pure(empty context) под текущим ID либо явно обозначенный internal interface; migration/совместимость; не молчаливое изменение подписываемого сообщения. Независимо от этого — принять/отклонить 41 pending SLH security decisions и M2 evidence conditions, не подписывать их автоматически.
2. **BLAKE ABI/semantics:** достаточно ли честно ограничить public streaming максимальным digest и поправить capabilities или нужен новый параметризованный public API.
3. **Failure/alias contract:** сохранять действующее no-write promise либо явно изменить с оценкой consumers; определить запрещённые пары spans. Предпочтение минимального исправления не заменяет решения о compatibility.
4. **Memory model:** защищаются ли upstream stack/register remnants от crash dump/local disclosure; какие операции требуют полной zeroization. Без этого не превращать все temporaries в обязательную перепись upstream.
5. **Deployment scope:** Windows x86-64 и Debian x86-64 сейчас; 32-bit/BE/MSVC не объявлять поддержанными лишь из-за portable C. Исправить заявленные parser formats независимо от решения о production ISA.
6. **Distribution:** применимые dual-license grants, notice bundle и профильная правовая проверка при неопределённости. IA-015/018 — engineering/compliance findings, не юридический приговор.
7. **Ресурсы следующего этапа:** отдельное разрешение на Debian runtime, затем Foundation CT/taint/timing с утверждённой моделью и бюджетом. В текущем аудите таких запусков нет.

## Кандидаты и ограничения вне реестра

AES out/key alias, 32-bit narrowing combined lengths, BLAKE3 XOF maximum/documentation и реальный TurboSHAKE state wipe остаются квалифицированными вопросами 02/06/12. Не включены как дополнительные подтверждённые уязвимости. Слабые test assertions перечислены в 08; улучшать affected assertions одновременно с соответствующим regression, не устраивать несогласованную переработку harness.

## Критерий завершения remediation

Нет открытых release-blocking semantic defects; critical gates имеют независимые negative controls; counts/nonempty evidence доказаны; byte/patch chain сохранена; install notices корректны; соответствующий Debian scope исполнен с достоверным status; CT/model ограничения либо закрыты свидетельствами, либо явно приняты владельцем для конкретного deployment. Ни принятие риска, ни passing test не должны переименовываться в доказательство отсутствия риска. Автоматических commit/push или следующих кампаний нет.
