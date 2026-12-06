#!/bin/sh
# Split (unless --no-split), build with the original Psy-Q toolchain and check the
# SHA1s, in the 500 MB / CPU-capped syphon.slice; serialised with a lock so parallel
# worktrees never exceed the cap together.
cd "$(dirname "$0")/.."
SPLIT=""
[ "$1" = "--no-split" ] && SPLIT="--no-split"
mkdir -p build
exec flock /tmp/syphon-build.lock systemd-run --user --quiet --scope --slice=syphon.slice \
    bash -c "export PATH=$PWD/.venv/bin:\$PATH
python3 configure.py --psyq $SPLIT > build/configure.log 2>&1 || { tail -20 build/configure.log; exit 1; }
if ninja -k0 -f build_psyq.ninja > build/psyq.log 2>&1; then echo 'PSYQ: OK'
else grep -E 'FAILED|rror|FAIL|undefined|mismatch|: [A-Z]' build/psyq.log | head -40; echo 'PSYQ: FAIL'; exit 1; fi"
