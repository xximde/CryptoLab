"""Inventory of every output-scrub site and whether it precedes the transform.

IA-003 asks for one failure semantics: a rejection raised before the crypto
kernel touches the caller's buffers must write nothing, while a failure raised
after the kernel ran (authentication failure, RNG failure, internal error) keeps
its zeroization. The two classes are separated mechanically here: a scrub or
cf_fail() site is "pre" when no upstream kernel entry point is called between
the start of its enclosing function and the site itself.

Usage: python scrub_inventory.py
"""
import io
import re
import sys
from pathlib import Path

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
ROOTS = [REPO / "src" / "foundation" / "wrappers", REPO / "src" / "adapters"]

# Upstream entry points: what a scrub site must be compared against.
KERNEL = re.compile(
    r"\b(Hacl_[A-Za-z0-9_]+|XKCP_[A-Za-z0-9_]+|TurboSHAKE[A-Za-z0-9_]*|"
    r"Shake[A-Za-z0-9_]*|KMAC[A-Za-z0-9_]*|cShake[A-Za-z0-9_]*|"
    r"Blake3_[A-Za-z0-9_]+|blake2b_[A-Za-z0-9_]+|blake2s_[A-Za-z0-9_]+|"
    r"crypto_aead_[a-z0-9_]+|crypto_secretbox_[a-z0-9_]+|"
    r"BR_[A-Za-z0-9_]+|AES_[Gg]CM_[A-Za-z0-9_]+|Argon2_[A-Za-z0-9_]+|"
    r"XXH3?_?[A-Za-z0-9_]+|XXH64_[A-Za-z0-9_]+|CRC32[A-Za-z0-9_]*|"
    r"rapidhash[A-Za-z0-9_]*|siphash[A-Za-z0-9_]*|PQClean_[A-Za-z0-9_]+|"
    r"mlkem_[A-Za-z0-9_]+|mldsa_[A-Za-z0-9_]+|slhdsa256f[A-Za-z0-9_]*|"
    r"sntrup1277[A-Za-z0-9_]*|randombytes[A-Za-z0-9_]*)"
    r"\s*\("
)
SCRUB = re.compile(r"\b(cf_scrub|cf_fail|cf_zeroize)\s*\(")
FUNC = re.compile(
    r"^(?:static\s+)?(?:CFLIB\s+)?(?:int|void|size_t|uint\d+_t)\s+\**"
    r"([A-Za-z_][A-Za-z0-9_]*)\s*\(", re.M
)
STATUS = re.compile(r"CRYPTO_ERR_[A-Z_]+|CRYPTO_OK")


def match_brace(text, i):
    depth = 0
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(text)


def funcs_of(text):
    out = []
    for m in FUNC.finditer(text):
        popen = text.index("(", m.end() - 1)
        bopen = text.find("{", match_paren(text, popen))
        if bopen < 0:
            continue
        out.append((m.group(1), bopen, match_brace(text, bopen)))
    return out


def match_paren(text, i):
    depth = 0
    while i < len(text):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(text)


def line_of(text, idx):
    return text.count("\n", 0, idx) + 1


def main():
    rows = []
    for root in ROOTS:
        for path in sorted(root.rglob("*.c")):
            if "upstream" in path.parts:
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            fns = funcs_of(text)
            for hit in SCRUB.finditer(text):
                owner = next((f for f in fns if f[1] <= hit.start() < f[2]), None)
                body_start = owner[1] if owner else 0
                name = owner[0] if owner else "?"
                # first kernel call before this site, inside this function body
                prior = [m.group(1) for m in KERNEL.finditer(text, body_start, hit.start())]
                after = [m.group(1) for m in KERNEL.finditer(text, hit.start(),
                                                             owner[2] if owner else len(text))]
                tail = text[hit.start():hit.start() + 200]
                st = STATUS.search(tail)
                rows.append((path.relative_to(REPO).as_posix().replace("\\", "/"),
                             line_of(text, hit.start()), name,
                             "POST" if prior else ("PRE" if after else "NEVER"),
                             st.group(0) if st else "-",
                             (prior[-1] if prior else (after[0] if after else "-"))))
    for r in rows:
        print(f"{r[0]}:{r[1]}  {r[2]:<52} {r[3]:<6} {r[4]:<28} {r[5]}")
    total = len(rows)
    for cls in ("PRE", "POST", "NEVER"):
        n = sum(1 for r in rows if r[3] == cls)
        print(f"{cls}: {n}")
    print(f"total: {total}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
