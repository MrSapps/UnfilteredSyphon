# Compiler-decision tracers for NON_MATCHING functions

gdb scripts that run a debug build of the same gcc 2.7.2 (psx) cc1 and print *why* it emitted
what it did: scheduler priorities and tie-breaks, register allocation order, stack slots, cse
replacements. Use them to find the decision behind a leftover diff, then derive the C from the
gcc source instead of trying variants blind.

## The debug cc1

`/home/snake/dev/gcc272/build-psx-dbg/cc1` (override with `GCC_DBG_CC1`): GNU 2.7.2 +
decompals psx patch (`/home/snake/dev/gcc272/gcc-2.7.2-psx`, `config/mips/psx.h`) built out of
tree, `-g -O0`, 32-bit:

    mkdir build-psx-dbg && cd build-psx-dbg
    ../gcc-2.7.2-psx/configure --srcdir=../gcc-2.7.2-psx --target=mips-sony-psx --prefix=/opt/cross \
        --with-endian-little --with-gnu-as --disable-gprof --disable-gdb --host=i386-pc-linux --build=i386-pc-linux
    systemd-run --user --quiet --scope --slice=syphon.slice make -j2 cc1 CC="gcc -m32" \
        CFLAGS="-g -O0 -std=gnu89 -fcommon -fno-strict-aliasing -w"

It is run with cc1psx's exact flags, `-quiet -O2 -G<gsize>` (ccpsx passes nothing else to
cc1psx; both default to `-mgas -msoft-float`, unsigned char), on the cpppsx output of the
Psy-Q build with CRs stripped. Checked 2026-12-07: egshmd, egsdisp, egssort, egssortgs with
`-DNON_MATCHING` give byte-identical .s to cc1psx (2.7.2.SN32) apart from the version
comment, including SortHMDs, EGSCameraCreate, SortEMDs and SortGs.

## Usage

    tools/nm/trace.py <tu> <func> [sched] [slot] [alloc] [cse] [-o FILE] [-D...] [--dumps SRlg]

e.g. `tools/nm/trace.py egshmd SortHMDs sched -o /tmp/x.txt`. `<tu>` is the object name in
build.ninja (its gsize/srcname/aspsx are used). The preprocessed input, the `-dp` asm (every
insn tagged `# <INSN_UID> <pattern>`, to map trace UIDs to code) and optional `-d` dumps go to
`build/nm/trace/<tu>/`. The .i is rebuilt (through `tools/psyq_cc.py`, under the build lock
and syphon.slice) when the source or a header is newer. To trace an experiment without
touching src/, edit a copy of `build/nm/trace/<tu>/<tu>.lf.i` and run gdb by hand:

    TRACE_FUNC=SortHMDs gdb -batch -nx -ex 'python import sys; sys.path.insert(0,"tools/nm")' \
        -ex 'python import schedtrace' -ex 'run -quiet -O2 -G8 /tmp/x.i -o /dev/null 2>/dev/null' \
        /home/snake/dev/gcc272/build-psx-dbg/cc1

A big function takes about a minute per tracer (SortHMDs: ~70 s for sched+slot).

## Tracers

- `schedtrace.py` (sched.c, sched1 and sched2). Per basic block: each insn's UID, LUID
  (position in the block), INSN_PRIORITY, LOG_LINKS; then every tick of the backward list
  scheduler: the sorted ready list `uid(priority,luid,class)`, the insn chosen and the rule that
  chose it, and as insns become ready, adjust_priority's birthing boost with the reason it
  applied or not; finally the block's new order. Sched1 names pseudos (`r108=n`).
  How 2.7.2 decides (sched.c rank_for_schedule / schedule_select):
  1. The block is filled from the end: the first insn chosen is placed last.
  2. Higher INSN_PRIORITY first. Priority = longest latency path from the block start
     (a load's users get +1). Sched1 only: when an insn becomes ready and it SETs a register
     that is live below it and has `reg_n_sets == 1` (a "birthing" insn: a once-set pseudo),
     its priority is raised to max_priority (top of the ready list / the insn just scheduled),
     which is usually TAIL. Stores and copies into multiply-set variables never get it.
  3. Then class (3 = not data dependent with latency > 1 on the insn scheduled just before).
  4. Then the higher LUID (so equal insns keep source order).
  5. schedule_select then (both passes) queues insns whose function unit is busy (a load or
     store right after a store: `blocked`) and, within the top priority group, takes the
     first insn with the largest potential_hazard: memory ops (store > load) before ALU ops.
- `slottrace.py` (function.c): assign_stack_temp/assign_stack_local with the variable or
  spilled pseudo each slot is for, temp-slot level push/pop/free.
- `alloctrace.py`: local-alloc qty order per block and the reg each got; global-alloc allocno
  order with priority (`floor_log2(refs)*refs/live_length*10000*size`), refs, live length and
  the hard reg chosen; reload's spill order, spilled hard regs and the pseudos kicked out.
- `csetrace.py`: replacements cse1/cse2 make through validate_change (and cancelled groups).
- `gccgdb.py`: shared helpers (rtx printer, pseudo->variable names, function gate).

Other passes that move insns are not traced; local-alloc's `optimize_reg_copy_1` is one to
remember (see below): after sched1, for a copy `d = s` where `s` is used again later in the
block and dies there, it rewrites that later use to `d`, making it data dependent on the copy.

## Example: SortHMDs (2026-12-07)

- **gHMDDLA store / `li 4096`** (sched2 block 2). The original order needs `li 4096` (insn 56)
  to have a higher LUID than `sra v1,v1,16` (61) in sched2's input: after the three stack
  stores are scheduled the two reload loads are blocked (memory unit) and 56 vs 61 (both
  priority 1) goes to the higher LUID; everything else (the store going right above `li`, the
  loads above `sra`) then follows from the hazard rules. In sched1 the fogFar chain is all
  once-set pseudos (boosted to TAIL); `gTerrainFog >> 16` (61) has LUID 5 > 4 of the subtract
  (58) and so is placed after it, and 58 after `4096` (56). Computing the shift into its own
  variable in an earlier statement (`sh = gTerrainFog >> 16; fogFar = fogNear + ((0x1000 -
  fogNear) >> sh);`) gives it a lower LUID; with that change the prologue matches.
- **`addiu v1,v0,1` vs `move a0,v0`** (image index, sched1 block 12). At T-4 the add
  `r132 = r131 + 1` (161, gImagePtr + 1, set once) is boosted to TAIL while the copy
  `r108 = r131` (165, `n`, set 4 times) stays at 2, so the add is placed after the copy.
  r131 (the loaded gImagePtr) then dies at the add, so local-alloc's optimize_reg_copy_1
  rewrites the add to `r132 = r108 + 1`: in sched2 the add reads $a0 and must follow the move.
  The original's order needs the add placed *before* the copy in sched1, i.e. the copy must
  rank at least equal at T-4: either both boosted (copy LUID 3 > add LUID 1 wins the tie) or
  neither (the add's destination not a once-set pseudo).
