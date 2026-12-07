#!/usr/bin/env python3
"""Run the debug native cc1 under gdb with compiler-decision tracers for one function.

    tools/nm/trace.py <tu> <func> [sched] [slot] [alloc] [cse] [options]

<tu> is the build.ninja object name (egshmd, egsdisp, ...) or a src/**/X.c path; <func> the
function to report.  Tracers (default: sched):
    sched   tools/nm/schedtrace.py  sched1/sched2 list scheduling: priorities, birthing
            boosts, ready list per tick, chosen insn and tie-break
    slot    tools/nm/slottrace.py   stack slots: assign_stack_temp/local, temp-slot levels,
            spill slots (alter_reg)
    alloc   tools/nm/alloctrace.py  local-alloc results, global-alloc allocno order/priority
            and hard reg chosen, reload spills
    cse     tools/nm/csetrace.py    rtx replacements made by cse/cse2 (validate_change)
Options:
    -o FILE      write the trace to FILE (default stdout)
    --pp         rebuild the preprocessed input even if it is newer than the source
    --no-nm      do not define NON_MATCHING
    -D...        extra preprocessor defines
    --dumps LET  also write cc1 -d dumps (e.g. --dumps SRlg) next to the input
    --cc1 PATH   cc1 to run (default $GCC_DBG_CC1 or /home/snake/dev/gcc272/build-psx-dbg/cc1)

The input is what the Psy-Q build compiles: tools/psyq_cc.py runs cpppsx (ccpsx -E) with the
TU's build.ninja flags plus -DNON_MATCHING and keeps the .i in build/nm/trace/<tu>/ (CRs
stripped for the native cc1, which reads the same bytes as cc1psx otherwise).  cc1 runs with
cc1psx's flags (`-quiet -O2 -G<gsize>`: ccpsx passes nothing else, and both builds default to
-mgas -msoft-float with unsigned char).  build/nm/trace/<tu>/<tu>.dp.s is the native cc1's asm
with `-dp` (each insn annotated with its INSN_UID), to map trace UIDs to the final code.
"""
import os
import re
import subprocess
import sys

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(TOOLS)
NM = os.path.join(TOOLS, "nm")
CC1 = os.environ.get("GCC_DBG_CC1", "/home/snake/dev/gcc272/build-psx-dbg/cc1")
TRACERS = {"sched": "schedtrace.py", "slot": "slottrace.py", "alloc": "alloctrace.py", "cse": "csetrace.py"}
SLICE = ["systemd-run", "--user", "--quiet", "--scope", "--slice=syphon.slice"]


def ninja_tu(tu):
    """(source, {var: value}) of the psyqcc build statement for tu."""
    text = open(os.path.join(ROOT, "build.ninja")).read().replace("$\n", "")
    base = os.path.splitext(os.path.basename(tu))[0]
    m = re.search(r"^build build/psyq/cc/%s\.obj: psyqcc (\S+).*\n((?:  .*\n)*)" % re.escape(base), text, re.M)
    if not m:
        sys.exit("trace.py: no psyqcc build statement for %s in build.ninja" % base)
    var = dict(re.findall(r"^\s+(\w+) = (.*)$", m.group(2), re.M))
    return base, m.group(1), var


def main():
    args = sys.argv[1:]
    tracers, opts, defs, pos = [], {}, [], []
    i = 0
    while i < len(args):
        a = args[i]
        if a in ("-o", "--dumps", "--cc1"):
            opts[a] = args[i + 1]
            i += 2
            continue
        if a in ("--pp", "--no-nm"):
            opts[a] = True
        elif a.startswith("-D"):
            defs.append(a)
        elif a in TRACERS:
            tracers.append(a)
        else:
            pos.append(a)
        i += 1
    if len(pos) != 2:
        sys.exit(__doc__)
    tu, func = pos
    tracers = tracers or ["sched"]
    cc1 = opts.get("--cc1", CC1)
    base, src, var = ninja_tu(tu)
    g = var.get("gsize", "8")
    work = os.path.join(ROOT, "build", "nm", "trace", base)
    os.makedirs(work, exist_ok=True)
    ii = os.path.join(work, base + ".i")
    lf = os.path.join(work, base + ".lf.i")
    stamp = os.path.join(work, "flags")
    flags = ["-O2", "-G" + g, "-Iinclude", "-Isrc"] + ([] if "--no-nm" in opts else ["-DNON_MATCHING"]) + defs
    old = open(stamp).read() if os.path.exists(stamp) else ""
    if ("--pp" in opts or not os.path.exists(lf) or old != " ".join(flags)
            or os.path.getmtime(lf) < max(os.path.getmtime(os.path.join(ROOT, src)), newest_header(ii))):
        cmd = ["flock", "/tmp/syphon-build.lock"] + SLICE + [
            os.path.join(ROOT, ".venv", "bin", "python3"), os.path.join(TOOLS, "psyq_cc.py")] + flags + [
            "--srcname", var.get("srcname", "s/%s.c" % base)] + (var.get("aspsx", "").split()) + [
            "--keep-s", work, "-c", src, "-o" + os.path.join(work, base + ".obj")]
        r = subprocess.run(cmd, cwd=ROOT)
        if r.returncode or not os.path.exists(ii):
            sys.exit("trace.py: psyq_cc.py failed")
        with open(ii, "rb") as f, open(lf, "wb") as o:
            o.write(f.read().replace(b"\r", b""))
        open(stamp, "w").write(" ".join(flags))
    cc1_args = ["-quiet", "-O2", "-G" + g]
    # asm with insn UIDs (and optional dumps), for mapping the trace to the code
    dumps = ["-d" + opts["--dumps"]] if "--dumps" in opts else []
    subprocess.run(SLICE + [cc1] + cc1_args + ["-dp"] + dumps + [lf, "-o", os.path.join(work, base + ".dp.s")],
                   cwd=work, stderr=subprocess.DEVNULL)
    gdb = ["gdb", "-batch", "-nx", "-ex", "set pagination off", "-ex", "set confirm off",
           "-ex", "python import sys; sys.path.insert(0, %r)" % NM]
    for t in tracers:  # imported as modules so their globals stay apart
        gdb += ["-ex", "python import %s" % TRACERS[t][:-3]]
    # cc1's own warnings go to /dev/null; `run ARGS` replaces the program arguments
    gdb += ["-ex", "run %s %s -o /dev/null 2>/dev/null" % (" ".join(cc1_args), lf), cc1]
    env = dict(os.environ, TRACE_FUNC=func)
    outf = open(opts["-o"], "w") if "-o" in opts else sys.stdout
    p = subprocess.Popen(SLICE + gdb, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, errors="replace")
    noise = re.compile(r"^\[(Thread debugging|Inferior \d+)|^Using host libthread_db")
    for line in p.stdout:
        if not noise.match(line):
            outf.write(line)
    p.wait()
    if outf is not sys.stdout:
        outf.close()
    return p.returncode


def newest_header(ii):
    """mtime of the newest file the last preprocessing read (from its line markers)."""
    if not os.path.exists(ii):
        return float("inf")
    t = 0
    for l in open(ii, errors="replace"):
        m = re.match(r'# \d+ "([^"]+)"', l)
        if m:
            f = m.group(1).replace("\\", "/")
            if re.match(r"[A-Za-z]:", f):
                f = f[2:]
            f = os.path.join(os.path.dirname(ii), f)
            if os.path.exists(f):
                t = max(t, os.path.getmtime(f))
    return t


if __name__ == "__main__":
    sys.exit(main())
