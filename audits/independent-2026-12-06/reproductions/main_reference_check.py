import hashlib
import hmac
import json
from pathlib import Path
import zlib

HERE = Path(__file__).resolve().parent
registry = {}
for line in (HERE / 'main-registry-gcc-static.tsv').read_text().splitlines():
    fields = line.split('\t')
    registry[fields[0]] = dict(s.split('=', 1) for s in fields[2:] if '=' in s)


def crc_bitwise(data, width, polynomial):
    mask = (1 << width) - 1
    value = mask
    for byte in data:
        value ^= byte
        for _ in range(8):
            value = (value >> 1) ^ (polynomial if value & 1 else 0)
    return ((value ^ mask) & mask).to_bytes(width // 8, 'little')


def reference(name, message, length):
    plain = {'sha224', 'sha256', 'sha384', 'sha512', 'sha3-224', 'sha3-256', 'sha3-384', 'sha3-512', 'blake2b', 'blake2s'}
    if name in plain:
        return hashlib.new(name.replace('-', '_'), message).digest()
    if name.startswith('hmac-'):
        key = bytes(range(1, int(registry[name]['key_size']) + 1))
        return hmac.new(key, message, name[5:].replace('-', '_')).digest()
    if name in ('blake2b-keyed', 'blake2s-keyed'):
        key = bytes(range(1, int(registry[name]['key_size']) + 1))
        return getattr(hashlib, name.split('-')[0])(message, key=key).digest()
    if name in ('shake128', 'cshake128', 'shake256', 'cshake256'):
        bits = '128' if name.endswith('128') else '256'
        return getattr(hashlib, 'shake_' + bits)(message).digest(length)
    if name == 'crc32':
        return zlib.crc32(message).to_bytes(4, 'little')
    if name == 'crc32c':
        return crc_bitwise(message, 32, 0x82f63b78)
    if name == 'crc64-xz':
        return crc_bitwise(message, 64, 0xc96c5795d7870f42)
    return None


assert crc_bitwise(b'123456789', 32, 0x82f63b78).hex() == '839206e3'
assert crc_bitwise(b'123456789', 64, 0xc96c5795d7870f42).hex() == 'fa3919dfbbc95d99'
counts, skipped, failures = {}, {}, []
for line in (HERE / 'main-boundary-results.txt').read_text().splitlines():
    if not line.startswith('VALUE '):
        continue
    _, name, text_n, text_value = line.split()
    n = int(text_n)
    got = bytes.fromhex(text_value)
    data = bytes((i * 29 + 7) & 255 for i in range(n))
    expected = reference(name, data, len(got))
    if expected is None:
        skipped[name] = skipped.get(name, 0) + 1
        continue
    counts[name] = counts.get(name, 0) + 1
    if got != expected:
        failures.append({'name': name, 'length': n, 'expected': expected.hex(), 'actual': got.hex()})
result = {'reference': 'Python stdlib hashlib/hmac/zlib; independent reflected bitwise CRC32C/CRC64-XZ', 'checked': sum(counts.values()), 'algorithms': counts, 'unavailable': skipped, 'failures': failures, 'limitation': 'cSHAKE default empty N/S only; no claim for unavailable families or CT'}
(HERE / 'main-reference-results.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
print(json.dumps(result, indent=2))
raise SystemExit(bool(failures))
