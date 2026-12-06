#!/usr/bin/env python3
"""Rename symbols across the decomp (C sources, headers and splat symbol files).

    tools/rename_sym.py [-m MODULE] OLD NEW [OLD NEW ...]
    tools/rename_sym.py [-m MODULE] -f renames.txt     # lines: OLD NEW [# comment]

Main-executable symbols (address below the overlay area) are renamed in every
file under src/ and include/. Overlay symbols are only renamed inside their
module (src/<module>/), because overlays share an address range and the same
func_/D_ name can be a different symbol in another overlay; give -m when the
module can't be inferred.

For func_XXXXXXXX / D_XXXXXXXX / jtbl_XXXXXXXX names (or names already in a
symbol file) the new name is also written to config/symbols/<module>.txt so the
asm splat generates uses it. Rerun `python3 configure.py` afterwards.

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
SYMLINE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(.*)$")
MODULES = sorted(p.name for p in (ROOT / "src").iterdir() if p.is_dir())


def word(name):
    return re.compile(r"(?<![\w$])" + re.escape(name) + r"(?![\w$])")


def files_for(module):
    if module == "main":
        roots = [ROOT / "src", ROOT / "include"]
    else:
        roots = [ROOT / "src" / module]
    out = []
    for r in roots:
        out += [p for p in r.rglob("*") if p.suffix in (".c", ".h", ".inc", ".s") and p.is_file()]
    if module == "main":
        out += list((ROOT / "config").glob("*.syms.ld"))
        out += list((ROOT / "config/syms.d").rglob("*.ld"))
    else:
        out += list((ROOT / "config").glob(f"{module}.syms.ld"))
        out += list((ROOT / "config/syms.d" / module).rglob("*.ld"))
    return out


def symfiles(module):
    return [ROOT / f"config/symbols/{module}.txt", ROOT / f"config/symbols/{module}.manual.txt"]


def find_in_symfiles(name, module):
    for f in symfiles(module):
        if not f.exists():
            continue
        for line in f.read_text().splitlines():
            m = SYMLINE.match(line)
            if m and m.group(1) == name:
                return f, int(m.group(2), 16)
    return None, None


def infer_module(old):
    m = AUTO.match(old)
    if m and int(m.group(1), 16) < OVL_BASE:
        return "main"
    if find_in_symfiles(old, "main")[0]:
        return "main"
    hits = [mod for mod in MODULES if mod != "main"
            and any(word(old).search(p.read_text(errors="replace")) for p in files_for(mod))]
    hits += [mod for mod in MODULES if mod != "main" and find_in_symfiles(old, mod)[0] and mod not in hits]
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
    # symbol files
    f, addr = find_in_symfiles(old, module)
    if f:
        lines = f.read_text().splitlines()
        for i, line in enumerate(lines):
            m = SYMLINE.match(line)
            if m and m.group(1) == old:
                lines[i] = line.replace(old, new, 1)
        f.write_text("\n".join(lines) + "\n")
    else:
        m = AUTO.match(old)
        if m and not find_in_symfiles(new, module)[0]:
            addr = int(m.group(1), 16)
            kind = " // type:func" if old.startswith("func_") else ""
            f = ROOT / f"config/symbols/{module}.txt"
            f.write_text(f.read_text().rstrip("\n") + f"\n{new} = 0x{addr:08X};{kind}\n")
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
