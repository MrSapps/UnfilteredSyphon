#!/bin/sh
# Re-split (unless --no-split), build both toolchains and check SHA1s, in the
# 500 MB / CPU-capped syphon.slice; serialised with a lock so parallel worktrees
# never exceed the cap together.
cd "$(dirname "$0")/.."
SPLIT=""
[ "$1" = "--no-split" ] && SPLIT="--no-split"
mkdir -p build
exec flock /tmp/syphon-build.lock systemd-run --user --quiet --scope --slice=syphon.slice \
    bash -c "export PATH=$PWD/.venv/bin:\$PATH
python3 configure.py $SPLIT > build/configure.log 2>&1 || { tail -20 build/configure.log; exit 1; }
python3 configure.py --psyq --no-split >> build/configure.log 2>&1 || { tail -20 build/configure.log; exit 1; }
if ninja -k0 > build/gnu.log 2>&1 && sha1sum --quiet -c orig/SHA1SUMS.build; then echo 'GNU: OK'
else grep -E 'FAILED|error|undefined|SHA1' build/gnu.log | head -30; echo 'GNU: FAIL'; exit 1; fi
if ninja -k0 -f build_psyq.ninja > build/psyq.log 2>&1; then echo 'PSYQ: OK'
else grep -E 'FAILED|rror|FAIL|undefined' build/psyq.log | head -30; echo 'PSYQ: FAIL'; exit 1; fi"
