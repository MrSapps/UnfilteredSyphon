#!/usr/bin/env python3
"""Merge a cleanup branch that owns some files and renamed symbols with tools/rename_sym.py.

    tools/merge_agent.py BRANCH RENAME_LOG OWNED [OWNED ...]

OWNED are paths or directory prefixes (src/menu/, src/main/npc.c, include/npc.h ...).
  * owned files changed on BRANCH are taken from BRANCH as they are;
  * config/symbols/*.txt are merged entry by entry (by address): entries BRANCH
    changed or added win, everything else stays as on the current tree;
  * BRANCH's rename log (a file in BRANCH's tree) is replayed over every source file
    here, and the renames merged earlier (build/merged_renames.log) are replayed over
    the files taken from BRANCH;
  * other files BRANCH changed are listed for review (they should only hold renames).
Nothing is committed; run tools/check_all.sh afterwards.
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MERGED = ROOT / "build/merged_renames.log"
SYMLINE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(.*)$")


def git(*a, ok=False):
    r = subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True)
    if r.returncode and not ok:
        sys.exit(f"git {' '.join(a)}: {r.stderr}")
    return r.stdout if r.returncode == 0 else None


def sym_entries(text):
    out = {}
    for line in (text or "").splitlines():
        m = SYMLINE.match(line)
        if m:
            out[int(m.group(2), 16)] = line
    return out


def merge_symbols(path, base, branch):
    b = sym_entries(git("show", f"{base}:{path}", ok=True))
    theirs_text = git("show", f"{branch}:{path}", ok=True)
    if theirs_text is None:
        return
    t = sym_entries(theirs_text)
    cur = (ROOT / path).read_text().splitlines() if (ROOT / path).exists() else []
    seen = set()
    out = []
    for line in cur:
        m = SYMLINE.match(line)
        if m:
            a = int(m.group(2), 16)
            seen.add(a)
            if a in t and t[a] != b.get(a):
                line = t[a]
            elif a in b and a not in t:
                continue  # removed on the branch
        out.append(line)
    for a, line in t.items():
        if a not in seen and line != b.get(a):
            out.append(line)
    (ROOT / path).write_text("\n".join(out) + "\n")


def replay(log_lines, paths):
    if not log_lines or not paths:
        return
    tmp = ROOT / "build/.replay.log"
    tmp.write_text("\n".join(log_lines) + "\n")
    subprocess.check_call([sys.executable, str(ROOT / "tools/rename_sym.py"), "--replay", str(tmp)]
                          + [str(p) for p in paths], cwd=ROOT)


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    branch, logname, owned = sys.argv[1], sys.argv[2], sys.argv[3:]
    base = git("merge-base", "HEAD", branch).strip()
    changed = [l.split("\t") for l in git("diff", "--name-status", base, branch).splitlines()]
    own = lambda p: any(p == o or p.startswith(o.rstrip("/") + "/") for o in owned)
    taken, review = [], []
    for st, *paths in changed:
        p = paths[-1]
        if p.startswith("config/symbols/") and p.endswith(".txt"):
            merge_symbols(p, base, branch)
        elif p == logname:
            pass
        elif own(p):
            if st.startswith("D"):
                git("rm", "-q", p)
            else:
                git("checkout", branch, "--", p)
                taken.append(ROOT / p)
        else:
            review.append(p)
    log = (git("show", f"{branch}:{logname}", ok=True) or "").splitlines()
    log = [l for l in log if l.strip()]
    sources = [p for d in ("src", "include") for p in (ROOT / d).rglob("*")
               if p.is_file() and p.suffix in (".c", ".h", ".inc")]
    sources += list((ROOT / "config").glob("*.syms.ld")) + list((ROOT / "config/syms.d").rglob("*.ld"))
    replay(log, [p for p in sources if p not in taken])
    if MERGED.exists():
        replay([l for l in MERGED.read_text().splitlines() if l.strip()], taken)
    with open(MERGED, "a") as f:
        for l in log:
            f.write(l + "\n")
    print(f"took {len(taken)} owned files, replayed {len(log)} renames")
    if review:
        print("changed outside ownership (check they are only renames):")
        for p in review:
            print("  ", p)


if __name__ == "__main__":
    main()
