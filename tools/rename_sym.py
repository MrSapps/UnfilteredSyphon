#!/usr/bin/env python3
"""Rename symbols across the decomp (C sources, headers and the committed asm).

    tools/rename_sym.py [-m MODULE] OLD NEW [OLD NEW ...]
    tools/rename_sym.py [-m MODULE] -f renames.txt     # lines: OLD NEW [# comment]

Main-executable symbols (address below the overlay area) are renamed in every
file under src/, include/ and asm/. Overlay symbols are only renamed inside their
module (src/<module>/, asm/<module>/), because overlays share an address range and
the same func_/D_ name can be a different symbol in another overlay; give -m when
the module can't be inferred.

With RENAME_LOG=file set, every rename is appended to it; `--replay LOG FILES...`
re-applies such a log to files merged in from another branch.
"""
import argparse
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OVL_BASE = 0x801377E0
AUTO = re.compile(r"^(?:func|D|jtbl|jpt)_([0-9A-F]{8})$")
MODULES = sorted(p.name for p in (ROOT / "src").iterdir() if p.is_dir())


def word(name):
    return re.compile(r"(?<![\w$])" + re.escape(name) + r"(?![\w$])")


def files_for(module):
    if module == "main":
        roots = [ROOT / "src", ROOT / "include", ROOT / "asm"]
    else:
        roots = [ROOT / "src" / module, ROOT / "asm" / module]
    out = []
    for r in roots:
        if r.is_dir():
            out += [p for p in r.rglob("*") if p.suffix in (".c", ".h", ".inc", ".s") and p.is_file()]
    return out


def infer_module(old):
    m = AUTO.match(old)
    if m and int(m.group(1), 16) < OVL_BASE:
        return "main"
    hits = [mod for mod in MODULES if mod != "main"
            and any(word(old).search(p.read_text(errors="replace")) for p in files_for(mod))]
    if len(hits) == 1:
        return hits[0]
    if not hits:
        # static main symbol with a real name
        if any(word(old).search(p.read_text(errors="replace")) for p in files_for("main")):
            return "main"
    sys.exit(f"{old}: can't infer module (candidates {hits}); pass -m")


def rename(old, new, module, force=False):
    if not re.match(r"^[A-Za-z_]\w*$", new):
        sys.exit(f"bad name {new}")
    files = files_for(module)
    pat_new = word(new)
    for p in files:
        if not force and pat_new.search(p.read_text(errors="replace")):
            sys.exit(f"{new} already used in {p.relative_to(ROOT)}")
    pat = word(old)
    changed = 0
    for p in files:
        t = p.read_text(errors="replace")
        t2, n = pat.subn(new, t)
        if n:
            p.write_text(t2)
            changed += n
    print(f"{module}: {old} -> {new} ({changed} refs)")
    log = os.environ.get("RENAME_LOG")
    if log:
        with open(log, "a") as f:
            f.write(f"{old} {new} {module}\n")


def replay(logfile, paths):
    """Re-apply logged renames (OLD NEW MODULE lines) as plain word replacements to
    files merged in from another branch; main-module renames apply anywhere, overlay
    ones only to files under src/<module>/."""
    entries = [l.split() for l in Path(logfile).read_text().splitlines() if l.strip()]
    for path in paths:
        p = Path(path).resolve()
        t = p.read_text(errors="replace")
        t0 = t
        for old, new, mod in entries:
            if mod != "main" and f"/src/{mod}/" not in str(p):
                continue
            t = word(old).sub(new, t)
        if t != t0:
            p.write_text(t)
            print(f"replayed into {path}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-m", "--module")
    ap.add_argument("-f", "--file")
    ap.add_argument("--replay", metavar="LOG", help="re-apply a RENAME_LOG to the given files")
    ap.add_argument("--force", action="store_true",
                    help="merging: allow NEW to exist already (files taken from the renaming branch)")
    ap.add_argument("names", nargs="*")
    a = ap.parse_args()
    if a.replay:
        replay(a.replay, a.names)
        return
    pairs = []
    if a.file:
        for line in Path(a.file).read_text().splitlines():
            line = line.split("#", 1)[0].split()
            if len(line) >= 2:
                pairs.append((line[0], line[1]))
    if len(a.names) % 2:
        sys.exit("names come in OLD NEW pairs")
    pairs += list(zip(a.names[::2], a.names[1::2]))
    for old, new in pairs:
        rename(old, new, a.module or infer_module(old), a.force)


if __name__ == "__main__":
    main()
