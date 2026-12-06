#!/bin/sh
# Set up the local toolchain without root: python venv (ninja; pycparser for m2c),
# mipsel binutils (GNU as for the asm/ files), m2c.
set -e
cd "$(dirname "$0")/.."

python3 -m venv .venv
.venv/bin/pip install -q --upgrade pip
.venv/bin/pip install -q ninja pycparser

if [ ! -x tools/binutils/usr/bin/mipsel-linux-gnu-as ]; then
    tmp=$(mktemp -d)
    (cd "$tmp" && apt-get download binutils-mipsel-linux-gnu)
    dpkg -x "$tmp"/*.deb tools/binutils
    rm -rf "$tmp"
fi

[ -d tools/m2c ] || git clone -q --depth 1 https://github.com/matt-kempster/m2c.git tools/m2c

echo "Copy the original files into orig/: scus_942.40, siphon.map, bin/*.ovl"
echo "Then: tools/check_all.sh   (or: . .venv/bin/activate && python3 configure.py && ninja)"
