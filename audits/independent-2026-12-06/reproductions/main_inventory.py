import json
from pathlib import Path
import re

root=Path('H:/code/Projects/CryptoLab')
out=root/'audits/independent-2026-12-06'
rp=out/'reproductions'
source=json.loads((rp/'main-source-registry.json').read_text())
raw=(rp/'main-registry-gcc-static.tsv').read_text().splitlines()
source_text=(root/'src/crypto.c').read_text()
starts=list(re.finditer(r'\.name\s*=\s*"([^"]+)"',source_text))
entries={}
for index,m in enumerate(starts):
    entries[m[1]]=source_text[m.start():starts[index+1].start() if index+1<len(starts) else source_text.index('#endif',m.start())]
manifests={p.parent.name:json.loads(p.read_text()) for p in (root/'src/foundation/upstream').glob('*/FOUNDATION_MANIFEST.json')}

def component(name):
    if name.startswith(('kem_','sign_','slh-')):return 'PQ'
    if name.startswith(('hkdf','hmac','sha','poly1305','chacha20')):return 'hacl'
    if name.startswith(('cshake','turboshake','kt','kmac')):return 'xkcp'
    if name.startswith('aes'):return 'bearssl'
    if name.startswith('blake2'):return 'blake2'
    if name.startswith('blake3'):return 'blake3'
    if name.startswith('siphash'):return 'siphash'
    if name.startswith('xchacha'):return 'libsodium'
    if name.startswith('xxh'):return 'xxhash'
    if name.startswith('ascon'):return 'ascon'
    if name.startswith('aegis'):return 'aegis'
    if name.startswith('argon'):return 'argon2'
    if name=='rapidhash':return 'rapidhash'
    if name.startswith('crc'):return 'own CRC'
    return 'OS RNG'

fields={}
for line in raw[1:]:
    parts=line.split('\t')
    fields[parts[0]]=dict(item.split('=',1) for item in parts[2:])

text=['# Независимая карта архитектуры и инвентарь','',
'Дата: 2026-12-06; HEAD `070b30766f8ec1bc3ef6009be04313beda21425e`. Фаза A. Последующие фазы аудита ещё не завершены.',
'', '## 1. Архитектура и границы доверия','',
'- Публичный контракт: единственный `include/crypto.h:43–589`; descriptors неизменяемы, ops находятся в tagged union. Lookup по строке `src/crypto.c:1223–1237`, без регистрации в runtime и обязательного init.',
'- Четыре PQ adapter → четыре закреплённых kernel subtree. ML-KEM-1024 и sntrup1277 — KEM; ML-DSA-87 и SLH-DSA-SHA2-256f — подписи. HQC в production-реестре отсутствует. Отсутствие HQC не подменяется классификацией ML-DSA как KEM.',
'- Foundation включается `CRYPTO_FOUNDATION=ON` (`CMakeLists.txt:27,52–60`); default OFF. Поэтому 62 — состав ON-сборки, а не любой сборки по умолчанию. OFF по исходнику имеет четыре PQ entry, не три (устаревший README:213–215).',
'- Foundation wrappers/common — собственная валидация, контексты и scrub; `upstream` — импортированные реализации с манифестами. libcrc — инструмент генерации таблицы, не production kernel; XZ/Monocypher и libsodium-AEGIS oracle — отдельные тестовые импорты.',
'- `src/random.c` — общая OS randomness boundary. Ключи/nonce/messages и memory spans приходят извне; дескриптор не подтверждает фактическую ёмкость указателя.',
'- Объектные библиотеки объединяются в static/shared (`CMakeLists.txt:623–714`). Два DLL-экспорта не означают двух глобальных символов static archive.',
'- D-0: собственные компоненты и harness не аллоцируют; imported upstream может. D-8 в актуальной редакции допускает upstream extensions, baseline autovectorization и pinned scalar sntrup ASM, но не hardware computation backends/CPU dispatch. RD-10 допускает только SHA2 SLH, статус не повышен до VERIFIED.',
'', '## 2. Пересчёт, а не принятие ожидаемой таблицы','',
'Извлечено regex-списком и независимо через свежую production-библиотеку: **62 уникальных ID**. Одинаковый результат GCC/Clang consumers × static/shared. Полные поля и нулевые указатели сохранены в `reproductions/main-registry-gcc-static.tsv`; источник — `main-source-registry.json`.',
'', '| Тип C API | Количество |', '|---|---:|']
for k,v in source['counts'].items():text.append(f'| {k} | {v} |')
text.extend(['','Отличия от таблицы задания: BLAKE3 принадлежит XOF (hash 10 / XOF 9, не 11/8); KDF 4 + PBKDF 1; cipher 5 означает AES×3 + ChaCha20 + XChaCha20, а не пять потоковых шифров; KEM 2 / SIGN 2, не 3/1. Итог 62 при этом совпадает.',
'', '## 3. Источники и заявленные pins','',
'Пины ниже лично извлечены из файлов, но пока не означают независимо подтверждённую provenance; результаты сравнения оригиналов должны быть в отчёте 04. Для ранних трёх PQ точный Git pin в shipped manifest отсутствует (`THIRD_PARTY_NOTICES.md:32–36`); выдумывать его по названию/внешнему HEAD нельзя.',
'', '| Компонент | Версия | Полный revision / архив |', '|---|---|---|'])
for name,m in manifests.items():
    version=m.get('version') or 'release version не записана'
    pin=m.get('revision') or 'archive SHA-256 '+str(m.get('archive_sha256'))
    text.append(f'| {name} | {version} | `{pin}` |')
text.extend(['| SLH | slhdsa-c | `dbfe42e6b0268ba31d568166550ee5bffa3be67d` |',
'| ML-KEM / ML-DSA | mlkem-native / mldsa-native; версия в shipped provenance не закреплена | file-hash/baseline binding, не эквивалент upstream revision |',
'| sntrup1277 | libntruprime 20260717 согласно notices | точный upstream Git pin не представлен |',
'', '## 4. Все 62 дескриптора','',
'Все перечисленные записи фактически **INTEGRATED**; VERIFIED данным аудитом ни одной не присваивается. Для Foundation CT-кампания не выполнена; fast-hash/checksum не требуют CT по текущему контракту. Для PQ прошлые условные/ограниченные решения не заменяют интеграционный аудит. Пооперационное тестовое покрытие: отчёт 09 (предстоит); параметры CT/threat model: отчёт 05 (предстоит).',
'', 'Размеры — байты; context = size/alignment; 0 означает отсутствие caller context. k/n/t = key/nonce/tag, pk/sk/ct/ss/sig = PQ размеры. Хэши не имеют размера ключа. Output limits — не оценка криптографической стойкости. Полный набор min/max/flags во вложенном TSV.',
'', '| Registry ID / строка src/crypto.c | Тип | Реализация | Размеры и ограничения descriptor | Context | Публичные операции |', '|---|---|---|---|---|---|'])
for e in source['entries']:
    name=e['name']; f=fields[name]; block=entries[name]
    ops=re.findall(r'\.(\w+)\s*=\s*((?:cf_|crypto_)\w+)\s*,',block)
    limits=[]
    wanted=['pk','sk','ciphertext_size','shared_secret_size','signature_size','key_size','nonce_size','tag_size','digest_size','output_size','min_output_size','max_output_size','max_data_size','max_plaintext_size','max_ad_size','max_request_size']
    for key in wanted:
        if key in f and (f[key]!='0' or key not in ('pk','sk')):limits.append(key+'='+f[key])
    if e['type']=='CRYPTO_ALG_PBKDF':limits.extend(k+'='+f[k] for k in ['max_memory_kib','max_iterations','max_lanes','phc_string_capacity'])
    ctx=f.get('context_size','0')+'/'+f.get('context_alignment','0')
    text.append(f'| `{name}` :{e["line"]} | {e["type"].replace("CRYPTO_ALG_","")} | {component(name)} | '+', '.join(limits)+f' | {ctx} | '+', '.join(x[0] for x in ops)+' |')
text.extend(['','## 5. Параметры безопасности и операционные ограничения','',
'- ML-KEM-1024, ML-DSA-87, SLH-DSA-SHA2-256f — соответствующие параметрические наборы уровня NIST category 5, не доказательство CT конкретного бинаря. sntrup1277 — фиксированный NTRU Prime набор, не FIPS ML-KEM и не HQC.',
'- AES ключи 128/192/256 бит; AES block API не предоставляет режим/аутентификацию. GCM nonce 96 бит, tag 128 бит, ограничение plaintext 2^36−32 байта; никакой nonce allocator внутри API.',
'- ChaCha/XChaCha: 256-битные ключи, nonce 96/192 бит. XChaCha случайный nonce снижает вероятность коллизии, но НЕ разрешает повтор nonce под одним ключом. Для AEAD требуется уникальность; CAP_INPLACE не разрешает произвольный partial overlap.',
'- AEGIS ключ/nonce 256 бит, генерируется 256-битный tag, decrypt принимает {128,256} бит, не весь промежуток min..max (`README.md:190–197`). Ascon-AEAD128 ключ/nonce/tag по 128 бит.',
'- Hash collision strength не равна digest length: generic bound обычно половина выходных бит. BLAKE2 сокращённый digest и сокращённые MAC tags дополнительно ослабляют границу. У variable XOF стойкость зависит от capacity/длины выдачи, не только от выбранного числа байт.',
'- SipHash-2-4: 128-битный ключ, 64-битный tag. Poly1305: one-time 256-битный ключ, не reusable MAC key; descriptor nonce_size=0. HKDF не является password hashing; Argon2id отдельно, с caller-selected параметрами и верхними пределами.',
'- CRC/xxHash/rapidhash — не криптографическая аутентификация и не collision-resistant digest.',
'- Context lifetime принадлежит вызывающему; для xxh3 alignment=64, поэтому обычный byte-array/max_align_t не всегда достаточен. API не содержит version/size поля структуры для negotiation ABI.',
'', '## 6. Исключённые/отложенные позиции','',
'`sha512-224`, `sha512-256`, `aes-128-gcm-siv`, `aes-256-gcm-siv` — EXCLUDED по действующим RD-3/RD-4, не дефекты отсутствующего покрытия. `slh-dsa-shake-256f` — отложен/BLOCKED до решения R-1, в production registry не присутствует. HQC не входит в найденный состав; переименования других примитивов в HQC не обнаружены в реестре.',
'', '## 7. Граница результата фазы A','',
'Состав и значения дескрипторов установлены самостоятельно. Полнота provenance, корректность каждой операции, CT assurance и production readiness из этого инвентаря не следуют. Полная проверка фаз B–H продолжается.'])
(out/'01-ARCHITECTURE-INVENTORY.md').write_text('\n'.join(text)+'\n',encoding='utf-8')
print('inventory rows',len(source['entries']))
