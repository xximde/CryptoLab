"""Mechanical inventory of the buffer-overlap predicates in the wrappers.

Every cf_spans_overlap() site under src/foundation/wrappers and src/adapters is
attributed to the function whose body contains it, together with the pointer
parameters that function declares, so the remediation alias matrix is derived
from the source rather than from a description of it. Macro-generated entry
points (the wrappers define families with #define blocks) are reported as
"macro regions" instead of being dropped.

Usage: python alias_inventory.py [--json]
"""
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.dont_write_bytecode = True

ROOTS = [REPO / "src" / "foundation" / "wrappers", REPO / "src" / "adapters"]
IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
OVERLAP = re.compile(r"cf_spans_overlap\s*\(")
FUNC = re.compile(r"(?:^|\n)(?!#)[ \t]*(?:static[ \t]+)?(?:CFLIB[ \t]+)?"
                  r"(?:int|void)[ \t]+\**([A-Za-z_][A-Za-z0-9_]*)[ \t]*\(", re.M)
MACRO = re.compile(r"^#define[ \t]+([A-Za-z_][A-Za-z0-9_]*)", re.M)


def match_paren(text, open_index):
    depth, i = 0, open_index
    while i < len(text):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(text)


def match_brace(text, open_index):
    depth, i = 0, open_index
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(text)


def pointers_of(params):
    names = []
    depth, cur, parts = 0, "", []
    for ch in params:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    parts.append(cur)
    for chunk in parts:
        star = chunk.find("*")
        if star < 0:
            continue
        hit = IDENT.search(chunk[star + 1:])
        if hit:
            names.append(hit.group(1) if isinstance(hit, tuple) else hit.group(0))
    return names


def operands_of(call_text):
    """The pointer operands of one cf_spans_overlap(a, len, b, len) call."""
    start = call_text.index("(")
    end = match_paren(call_text, start)
    args, depth, cur = [], 0, ""
    for ch in call_text[start + 1:end]:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            args.append(cur)
            cur = ""
        else:
            cur += ch
    args.append(cur)
    out = []
    for pos, arg in enumerate(args):
        if pos % 2:
            continue
        stripped = re.sub(r"\(\s*(?:const\s+)?(?:unsigned\s+)?char\s*\*\s*\)", " ", arg)
        stripped = re.sub(r"\(\s*(?:const\s+)?struct\s+[A-Za-z_]\w*\s*\*\s*\)", " ", stripped)
        stripped = re.sub(r"\(\s*(?:const\s+)?void\s*\*\s*\)", " ", stripped)
        names = [n for n in IDENT.findall(stripped) if n not in
                 ("const", "unsigned", "char", "void", "struct", "sizeof",
                  "CF_XKCP_TURBOSHAKE_CTX_SIZE")]
        if names:
            out.append(names[0] if stripped.strip().startswith(names[0]) else names[-1])
        else:
            out.append("?")
    pair = [o for o in out]
    while len(pair) < 2:
        pair.append("?")
    return tuple(sorted(pair[:2]))


def scan(path):
    text = path.read_text(errors="replace")
    funcs = []
    for m in FUNC.finditer(text):
        popen = m.end() - 1
        pclose = match_paren(text, popen)
        bopen = text.index("{", pclose)
        bclose = match_brace(text, bopen)
        funcs.append({"name": m.group(1), "start": bopen, "end": bclose,
                      "line": text[:m.start()].count("\n") + 1,
                      "pointers": pointers_of(text[popen + 1:pclose]),
                      "checks": []})
    regions = []
    for m in MACRO.finditer(text):
        end = m.end()
        line_end = text.find("\n", end)
        while line_end + 1 < len(text) and text[line_end].rstrip().endswith("\\"):
            line_end = text.find("\n", line_end + 1)
        regions.append((m.group(1), end, line_end,
                        text[:m.start()].count("\n") + 1))
    unattributed = []
    for hit in OVERLAP.finditer(text):
        owner = None
        for fn in funcs:
            if fn["start"] <= hit.start() < fn["end"]:
                owner = fn
        if owner is None:
            reg = None
            for name, lo, hi, ln in regions:
                if lo <= hit.start() < hi:
                    reg = (name, ln)
            if reg:
                unattributed.append(("macro", reg[0], reg[1], hit.start()))
            else:
                unattributed.append(("file", "?", text[:hit.start()].count("\n") + 1,
                                     hit.start()))
            continue
        owner["checks"].append({"pair": list(operands_of(text[hit.start():hit.start() + 400])),
                               "line": text[:hit.start()].count("\n") + 1})
    return funcs, unattributed


def main():
    rows, sites, attributed = [], 0, 0
    for root in ROOTS:
        for path in sorted(root.rglob("*.c")):
            if "upstream" in path.parts:
                continue
            funcs, extra = scan(path)
            sites += sum(len(f["checks"]) for f in funcs) + len(extra)
            attributed += sum(len(f["checks"]) for f in funcs)
            kept = [{"name": f["name"], "line": f["line"], "pointers": f["pointers"],
                     "checks": [{"line": c["line"], "pair": c["pair"]} for c in f["checks"]]}
                    for f in funcs if f["pointers"] or f["checks"]]
            if kept or extra:
                rows.append({"file": str(path.relative_to(REPO)).replace("\\", "/"),
                             "functions": kept,
                             "macro_or_unattributed":
                                 [{"kind": k, "name": n, "line": l} for k, n, l, _ in extra]})
    print(f"files with pointers/checks: {len(rows)}  "
          f"overlap sites: {sites}  attributed to a function: {attributed}  "
          f"other: {sites - attributed}")
    for r in rows:
        print(f"\n## {r['file']}")
        for f in r["functions"]:
            checks = "; ".join("<->".join(c["pair"]) + f"@{c['line']}" for c in f["checks"]) or "-"
            print(f"  {f['name']}:{f['line']}  ptr[{', '.join(f['pointers']) or '-'}]"
                  f"  reject[{checks}]")
        for m in r["macro_or_unattributed"]:
            print(f"  !! {m['kind']} {m['name']}:{m['line']}")
    if "--json" in sys.argv:
        out = HERE / "alias-inventory.json"
        out.write_text(json.dumps(rows, indent=2, sort_keys=True) + "\n", newline="\n")
        print(f"\nwrote {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
