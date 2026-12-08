import hashlib
import hmac
import importlib
import importlib.metadata
import json
from pathlib import Path
import Crypto
from Crypto.Cipher import AES, ChaCha20, ChaCha20_Poly1305
from argon2.low_level import Type, hash_secret_raw, verify_secret

HERE = Path(__file__).resolve().parent
counts, skipped, failures = {}, {}, []


def message(n):
    return bytes((i * 29 + 7) & 255 for i in range(n))


def poly1305(key, data):
    r = int.from_bytes(key[:16], 'little') & 0x0ffffffc0ffffffc0ffffffc0fffffff
    s = int.from_bytes(key[16:], 'little')
    acc = 0
    for start in range(0, len(data), 16):
        acc = ((acc + int.from_bytes(data[start:start + 16] + b'\x01', 'little')) * r) % ((1 << 130) - 5)
    return ((acc + s) % (1 << 128)).to_bytes(16, 'little')


def compare(name, case, actual, expected):
    counts[name] = counts.get(name, 0) + 1
    if actual != expected:
        failures.append({'name': name, 'case': case, 'actual': actual.hex(), 'expected': expected.hex()})


def external_reference(name, data, nout):
    key = bytes(range(1, 65))
    nonce = bytes(range(65, 97))
    if name.startswith('aes-') and name.endswith('-gcm'):
        k = int(name.split('-')[1]) // 8
        cipher = AES.new(key[:k], AES.MODE_GCM, nonce=nonce[:12], mac_len=16)
        cipher.update(message(17))
        ct, tag = cipher.encrypt_and_digest(data)
        return ct + tag
    if name in ('chacha20-poly1305', 'xchacha20-poly1305'):
        cipher = ChaCha20_Poly1305.new(key=key[:32], nonce=nonce[:24 if name.startswith('x') else 12])
        cipher.update(message(17))
        ct, tag = cipher.encrypt_and_digest(data)
        return ct + tag
    if name in ('chacha20', 'xchacha20'):
        cipher = ChaCha20.new(key=key[:32], nonce=nonce[:24 if name.startswith('x') else 12])
        cipher.seek(64)
        return cipher.encrypt(data)
    if name in ('turboshake128', 'turboshake256'):
        mod = importlib.import_module('Crypto.Hash.TurboSHAKE' + name[-3:])
        return mod.new(data=data, domain=0x1f).read(nout)
    if name == 'kt128':
        return importlib.import_module('Crypto.Hash.KangarooTwelve').new(data=data, custom=b'').read(nout)
    if name in ('kmac128', 'kmac256'):
        mod = importlib.import_module('Crypto.Hash.KMAC' + name[-3:])
        return mod.new(key=key[:32], data=data, mac_len=nout, custom=b'').digest()
    if name == 'poly1305':
        return poly1305(key[:32], data)
    return None


assert poly1305(bytes.fromhex('85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b'), b'Cryptographic Forum Research Group').hex() == 'a8061dc1305136c6c22b8baf0c0127a9'
for line in (HERE / 'main-boundary-expanded.txt').read_text().splitlines():
    if not line.startswith('VALUE '):
        continue
    _, name, n, text = line.split(' ', 3)
    actual = bytes.fromhex(text)
    expected = external_reference(name, message(int(n)), len(actual))
    if expected is None:
        skipped[name] = skipped.get(name, 0) + 1
    else:
        compare(name, int(n), actual, expected)

for line in (HERE / 'main-kdf-block-results.txt').read_text().splitlines():
    if line.startswith('PHC '):
        _, name, j, encoded = line.split(' ', 3)
        ok = verify_secret(encoded.encode(), message(33) if int(j) else b'', Type.ID)
        compare(name + '-phc', int(j), bytes([ok]), b'\x01')
        continue
    if not line.startswith('VALUE '):
        continue
    _, name, jtext, text = line.split(' ', 3)
    j = int(jtext)
    actual = bytes.fromhex(text)
    if name.startswith('aes-'):
        k = int(name.split('-')[1]) // 8
        expected = AES.new(bytes(range(1, k + 1)), AES.MODE_ECB).encrypt(message(j + 16)[j:])
    elif name.startswith('hkdf-'):
        digest = name[5:]
        info = message(83)[64:] if j else b''
        prk = hmac.new(bytes(range(65, 82)) if j else b'', message(33) if j else b'', digest).digest()
        block, expected = b'', b''
        for i in range(1, (len(actual) + len(prk) - 1) // len(prk) + 1):
            block = hmac.new(prk, block + info + bytes([i]), digest).digest()
            expected += block
        expected = expected[:len(actual)]
    elif name == 'argon2id':
        expected = hash_secret_raw(message(33) if j else b'', bytes(range(65, 81)), time_cost=[1,2,3,2][j], memory_cost=[8,32,64,1024][j], parallelism=[1,2,4,2][j], hash_len=32, type=Type.ID, version=19)
    else:
        raise AssertionError(name)
    compare(name, j, actual, expected)

result = {
    'versions': {'Crypto': Crypto.__version__, 'argon2-cffi': importlib.metadata.version('argon2-cffi')},
    'modules': {'Crypto': Crypto.__file__, 'argon2': importlib.import_module('argon2').__file__},
    'checked': sum(counts.values()), 'counts': counts, 'not_checked_by_this_script': skipped, 'failures': failures,
    'limitations': ['Argon2 binding uses the same official implementation family, so it is external-package differential evidence, not independent algorithm design.', 'Keccak permutation lineage can overlap; external-package agreement is not a proof of independent core.', 'Poly1305 integer model self-checked against RFC 8439 example; HKDF built separately from stdlib HMAC.', 'No timing, memory safety or full input-space claim.']
}
(HERE / 'main-extended-reference-results.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
print(json.dumps(result, indent=2))
raise SystemExit(bool(failures))
