#!/usr/bin/env python3
"""Copy the uncommitted bytes (game data, movie.ovl's library code) out of the
original files into build/assets/, as listed in config/blobs.txt.

    tools/extract.py            # run by configure.py

Each source file under orig/ is checked against orig/SHA1SUMS first.  An output
is only rewritten when its bytes change, so ninja doesn't rebuild for nothing.
"""
import hashlib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "config/blobs.txt"
OUT = ROOT / "build/assets"


def blobs():
    """[(output, source, offset, size)] from config/blobs.txt."""
    out = []
    for line in TABLE.read_text().splitlines():
        line = line.split("#", 1)[0].split()
        if line:
            name, src, off, size = line
            out.append((name, src, int(off, 0), int(size, 0)))
    return out


def sha1sums():
    """{path under orig/: sha1} from orig/SHA1SUMS."""
    out = {}
    for line in (ROOT / "orig/SHA1SUMS").read_text().splitlines():
        h, p = line.split()
        out[p[len("orig/"):]] = h
    return out


def main():
    sums = sha1sums()
    data = {}
    for name, src, off, size in blobs():
        if src not in data:
            path = ROOT / "orig" / src
            if not path.exists():
                sys.exit(f"extract: orig/{src} is missing (copy the original files into orig/)")
            b = path.read_bytes()
            if hashlib.sha1(b).hexdigest() != sums.get(src):
                sys.exit(f"extract: orig/{src} does not match orig/SHA1SUMS")
            data[src] = b
        b = data[src][off:off + size]
        if len(b) != size:
            sys.exit(f"extract: {name}: orig/{src} has no 0x{size:X} bytes at 0x{off:X}")
        dst = OUT / name
        if not dst.exists() or dst.read_bytes() != b:
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(b)


if __name__ == "__main__":
    main()
