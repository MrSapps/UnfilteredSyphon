# Building with the original Psy-Q toolchain

The game is built only with the original **Psy-Q 4.3** toolchain, under wine: every C TU
with ccpsx (cpppsx + cc1psx `2.7.2.SN32.3.7`) and **aspsx 2.56** (the assembler the game
was built with, see below), the link with **psylink
2.73** and the real 4.3 libraries (libcd from the 4.3.1 patch), the PS-X EXE with
**cpe2exe**. The exe and all 15 overlays come out identical to `orig/`.

## One command

```
python3 configure.py               # tools/extract.py, then writes build.ninja
ninja                              # -> build/psyq/scus_942.40, build/psyq/bin/*.ovl, SHA1 check
tools/check_all.sh                 # both, in the 500 MB systemd slice, under a lock
```

Everything the build reads is committed, except the original files in `orig/`:

| input | what it is |
|---|---|
| `src/`, `include/` | the C TUs and headers |
| `asm/` | the hand-written game asm (`asm/main/losgte.s`, `egsgte.s`, `egstmdgte.s`, `egshmdgte.s`, `egsemda.s`, with the words they keep in `.text`), the 10 INCLUDE_ASM'd functions and one INCLUDE_RODATA jump table (`asm/main/nonmatchings/<tu>/`), and the `.s` files that `.incbin` the extracted bytes (`pchan_hog.s`, `hogs.s`, `asm/movie/psyq_libs.s`) |
| `include/macro.inc`, `labels.inc`, `gte_macros.inc` | the asm macros (`glabel`, `dlabel`, GTE ops) |
| `config/link_order.txt` | each module's objects in psylink include order |
| `config/blobs.txt` | the bytes `tools/extract.py` copies out of `orig/` into `build/assets/` |
| `config/psyq_libs.txt` | the Psy-Q library modules of the main exe, in link order |
| `config/sections.txt` | where each object's sections are in the original (for `psyq_check_tu.py`, `data_owner.py`; not read by the build) |

`tools/extract.py` checks each source file against `orig/SHA1SUMS` and writes only
outputs whose bytes changed. What it extracts is game data (gPCHan, a 0x27700-byte hog in
`.text`; INTRFACEHog and SPFXHog in the `load` group) and movie.ovl's Psy-Q library code
and data (libpress, libmcrd, libcard: Sony code, never committed). The overlay is loaded at
a fixed address, so those bytes need no relocations; `asm/movie/psyq_libs.s` only names
the entry points the game calls. The main exe's library code and data come from the real
4.3 libraries.

What `build.ninja` does:

| step | rule | output |
|---|---|---|
| every C TU (53 main, 15 overlays): `tools/psyq_cc.py -O2 -G8` (main) / `-G0` (overlays) `--aspsx 2.56`, compiled as `s/<tu>.c` | `psyqcc` | `build/psyq/cc/<tu>.obj` |
| every `.s` in `config/link_order.txt`: GNU as | `as` | `build/psyq/gnu/<path>.o` |
| `tools/gen_psylink.py --gnu-dir build/psyq/gnu --obj <tu>=build/psyq/cc/<tu>.obj ...`: converts the GNU-as objects with `elf2psyq.py`, extracts the library modules, writes the command file | `psylnk` | `build/psyq/siphon.lnk`, `build/psyq/obj/`, `build/psyq/lib/` |
| `tools/psyq_link.sh --no-compare`: psylink + `cpe2exe -CJ` | `psylink` | `build/psyq/scus_942.40`, `build/psyq/bin/*.ovl`, `siphon.map/.cpe/.sym` |
| `sha1sum -c build/psyq/SHA1SUMS` (written by configure from `orig/SHA1SUMS`) | `sha1` | `build/psyq/.sha1ok` |

ninja keeps its `.ninja_log`/`.ninja_deps` in `build/psyq` (`builddir`). ccpsx compiles get
depfiles (from cpppsx's line markers) plus the INCLUDE_ASM'd `.s` files; a `.s` depends on
the asm macros and the files it `.incbin`s.

**aspsx 2.56.** The game TUs were assembled with aspsx 2.56, not 4.3's 2.77: 2.56
word-aligns every `.lcomm`, so plain C statics declared in address order reproduce the
original `.bss`/`.sbss` layout (2.77 aligns by size). 2.56 has no `%hi`/`%lo`;
`psyq_cc.py --aspsx 2.56` folds `lui`/`%lo` pairs back into macro instructions or
`(sym+0x8000)>>16` style expressions. 2.56 gp-converts any symbol defined earlier in the
file (or `.extern`'d), and has no directive to turn that off, so which small data a
function reaches with `lui`/`lw` tells which TU it was in (SortGs reaches egsdisp.c's
data that way: it is egssortgs.c).

**What it still depends on.**

* `orig/`: `scus_942.40` and `bin/movie.ovl` for the extracted bytes, `siphon.map` for
  the names, sizes and order of the commons (`commons.obj` and the overlay commons
  objects, see below).
* GNU binutils (`tools/bin/mipsel-linux-gnu-as`) for the `.s` files.
* The SDK at `/home/snake/dev/psyq_sdk` (`psyq_4.3` bin/lib, `psyq_4.4/lib/patches/libcd.lib`;
  `PSYQ_SDK` overrides the 4.3 dir for the tools) and `wine`.

There are no equates: every name an object references is defined by a game object, a
library module, or psylink itself (`_<group>_org` ...); `gen_psylink.py` stops with the
list of undefined names otherwise. A name exactly one other module defines (main calling
`MenuExecute` in menu.ovl, a level overlay calling init.ovl's `LevelCreateGOBJ`, egsdev.c
calling movie.ovl's `MemCardInit`) is linked by name, as in the original.

**Wine.** `tools/psyq_wine.sh` uses a private prefix, `build/wineprefix` (or
`PSYQ_WINEPREFIX`). It is created on first use under a lock (`build/wineprefix.lock`,
`flock`), so parallel jobs that start together wait for one `wineboot`; `psyq.ini` is
replaced atomically. ccpsx itself is *not* safe in parallel: `ccpsx -S` preprocesses into a
fixed temp file (`C:/users/<user>/Temp/PQ2` in the prefix; wine ignores TMP/TEMP), so two
compiles at once can swap sources (seen: main.obj built from cas.c). `psyq_cc.py`
therefore runs `ccpsx -E -o <file>` and `cc1psx -quiet <flags>` itself, exactly as ccpsx
calls them, with `TMPDIR` set to a private work dir for cc1psx's own temp files. The objects
are identical to those of `ccpsx -S`, and ninja can run the compiles at full `-j`. psylink
and cpe2exe write fixed names in `build/psyq` and run in a depth-1 pool. To stop this
prefix's server: `WINEPREFIX=$PWD/build/wineprefix wineserver -k` (never a bare
`wineserver -k`, which may hit other wine sessions).

## Running the steps by hand

```
python3 configure.py && ninja                 # GNU-as objects in build/psyq/gnu
tools/psyq_check_tu.py --keep build/psyqtu main system ...    # ccpsx objects, checked per TU
tools/gen_psylink.py --obj TU=build/psyqtu/TU.obj ...   # (every TU) build/psyq/siphon.lnk
tools/psyq_link.sh                            # psylink + cpe2exe + compare -> 16x OK
tools/psyq_mapdiff.py                         # optional: our map vs orig/siphon.map
```

`gen_psylink.py` reads the GNU-as objects from `--gnu-dir` (default `build/psyq/gnu`,
where `build.ninja` builds them) and the ccpsx objects from `--obj TU=file.obj`, in
`config/link_order.txt`'s order. An overlay object's sections are renamed to
`<ovl>.text` etc. and its clashing symbols to `<ovl>_<name>`.
`tools/psyq_objeq.py A.obj B.obj` compares two SN objects ignoring the source path record
(aspsx writes the absolute path of the source it assembled).

The tools run under wine through `tools/psyq_wine.sh`. Set `PSYQ_WINEPREFIX` to use your own prefix.

## Tools

| tool | what it does |
|---|---|
| `tools/psyq_cc.py` | `ccpsx -c` replacement: `ccpsx -E`, cc1psx, then `psyq_asm.py` (expands INCLUDE_ASM for aspsx), then aspsx. Parallel-safe; `--srcname s/x.c`, `--depfile`. |
| `tools/elf2psyq.py` | Converts an ELF `.o` to an SN `.OBJ`. It handles sections (`.rodata`→`.rdata`, `--rename`), XDEF/XREF/XBSS and relocations, and also offers `--truncate SEC=SIZE` and `--symrename`. |
| `tools/gen_psylink.py` | Writes the psylink command file and converts every object into `build/psyq/obj/`. |
| `tools/psyq_liborder.py` | Writes `config/psyq_libs.txt`: the library modules in the order psylink placed them. |
| `tools/psyq_link.sh` | Runs psylink and `cpe2exe -CJ`, writes `scus_942.40` and `bin/*.ovl`, then compares them (`--no-compare` skips that). |
| `tools/psyq_mapdiff.py` | Lists the sections and symbols whose addresses differ between two psylink maps. |
| `tools/psyq_objeq.py` | Compares SN objects, ignoring the source file record. |
| `tools/cpe.py` | Lists the records of a CPE file, or flattens an address range from one. |

## Compiling TUs that still contain asm functions

`INCLUDE_ASM` works under ccpsx too, so a TU does not need to be fully C to be built with
the original compiler and assembler:

```
tools/psyq_cc.py -O2 -G8 -Iinclude -Isrc --srcname s/foo.c -c src/main/foo.c -ofoo.obj   # like ccpsx -c
tools/psyq_check_tu.py --keep build/psyqtu egsmem save ...      # uses psyq_cc.py
```

`psyq_cc.py` runs the same steps as `ccpsx -c` (`ccpsx -v` shows them), with one filter
added:

1. `ccpsx -E` runs cpppsx, then cc1psx compiles (what `ccpsx -S` does, without its
   shared temp file).
2. `tools/psyq_asm.py` expands the INCLUDE_ASM markers.
3. `aspsx -q -G<n>` assembles the result.

If a file has no markers, the filter changes nothing, and the object is the same as
plain `ccpsx -c` gives.

How it works:

* **Markers in source order.** Under `_PSYQ`, `include/common.h` makes
  `INCLUDE_ASM(dir, NAME)` emit `.psyq_include 1 "dir/NAME.s"` at file scope and
  `.psyq_include 2 ...` inside a dummy function `__psyq_include_asm_NAME`. cc1 2.7.2
  writes data straight out but buffers function bodies (with their jump tables and
  deferred constants) until the end of the file, so part 1 (the `.if INC_PART == 1`
  block of the `.s`: data-stream rodata) and part 2 (code, jump tables) land where the
  original function's pieces were.
* **What the filter does.** `psyq_asm.py` replaces each marker with the matching
  INC_PART block, rewritten for aspsx. It removes the dummy function: its `.globl`, the
  `.ent`/`.frame`/`.end` lines, and cc1's `j $31`. After a part-1 block, it restores the
  section cc1 was in.
* **aspsx syntax.** These were first worked out by experiment with aspsx 2.77 (4.3's
  assembler); the build uses 2.56 (`--aspsx 2.56`, every game TU). Both versions:
  * Input must have CRLF line endings, and aspsx needs absolute paths under wine.
  * Only numeric registers are accepted (`$v0` is rejected).
  * There is no `%gp_rel`. Instead, `lw $2, sym` is gp-relative (0x64) when aspsx
    knows `sym` is small data (2.77: `.sdata`/`.sbss`/`.comm`/`.lcomm` *in this file*;
    2.56: also a symbol `.extern`'d, see **aspsx 2.56** above). Otherwise it expands
    to `lui`+`lw` through `$at`, which fails under `.set noat`, so a wrong guess
    cannot slip through.
  * Inside `.set noreorder`, aspsx assembles raw instructions as written.

  Only 2.77 has `%hi(sym+off)` and `%lo(sym+off)` (relocations 0x52/0x54). For 2.56,
  `psyq_cc.py --aspsx 2.56` folds `lui`/`%lo` pairs back into macro instructions
  (`lw r, sym`, `la r, sym`) and writes any other `%hi`/`%lo` as an expression
  (`((sym+0x8000)>>16)`, which psylink evaluates).
  * Sections are `.rdata`, `.text`, `.data` and `.sdata`. `.L` labels stay local.
    `.word label` in `.rdata` (jump tables) gets section-relative relocations.
* **What the filter emits.**
  * An instruction without a relocation is written as `.word <encoding>`, taken from
    the `/* offset vram encoding */` comment, so aspsx's parser and macros never see it.
  * The rest stay symbolic: `%hi`/`%lo`, `%gp_rel` (as the macro form above), and
    `j`/`jal` to a label.
  * aspsx ignores `.word` when it tracks delay slots. So the instruction after a
    symbolic `j`/`jal` is also written symbolically. Otherwise the next symbolic jump
    is rejected with "not allowed in a delay slot".
  * `.asciz` and `.short` become `.byte`. `glabel`/`dlabel` become `.globl`+label, as
    in include/macro.inc. `jlabel` becomes a local label.

* **aspsx doesn't auto-align `.word`** (GNU as does). An INCLUDE_RODATA blob after
  data of odd size (a `__FILE__` string) lands unaligned; define it in C instead.

## SN OBJ facts used by the converter

* Relocation types: `0x10` word32, `0x4A` jal/j 26, `0x52` hi16, `0x54` lo16, `0x64` gprel16.
  The field is left zero and the whole value goes in the expression.
  * Expressions: `0x02 n` is an external symbol and `0x04 n` a section base. `0x2C a b`
    is a+b, `0x2E a b` is b−a, and `0x00 v` is a constant.
  * HI16 and LO16 both carry the full value of their pair; psylink does the carry.
* GNU REL addends move into the expression. A hi16 gets the combined addend of its pair.
* `R_MIPS_PC16` has no SN form. It only occurs as a branch to a global label in the same
  section, so the converter resolves it.
* The SECTION record's alignment byte works as a code, not as a number: 8 (the value ccpsx
  writes) gives 4-byte packing, 2 and 4 give no alignment, and anything else gives 256.
  The converter always writes 8.

## psylink behaviour (worked out by experiment)

* **Groups.** `name group org($addr)`, `name group bss`, and `name group over(other),file("x.ovl")`.
  * An `over` group gets the address of `other`. The next group without an org starts
    after the largest group of that overlay set. That is how levspec..title land at
    0x80140FE0 (after tcache), and init lands after park2.
  * A group with `file()` is written to its own file, bss sections included as zeros.
* **Sections.** psylink assigns sections to groups by name. siphon.map has per-overlay
  names (`menu.text`, ...), so the converter renames an overlay object's sections. The
  original evidently had all eight ccpsx sections renamed: the map has
  `_menu_sdata_org` and `_menu_ctors_org`. The command file declares all of them.
  `.ctors`/`.dtors` must be declared in the `text` group, because libsn SNMAIN uses
  their start and end.
* **Commons (XBSS).** A common is allocated right after the section contribution of the
  *first object that declares it*. Within one object, commons are laid out in
  symbol-table order:
  * Each common is aligned by its size: 1, 2, 4, and 8 for 8 bytes or more.
  * A contribution that holds commons starts 8-aligned. Once a section has any commons
    at all (main `.sbss`/`.bss` always do), *every* object's contribution to it starts
    8-aligned. So in the original, no TU's `.sbss`/`.bss` can start at an address
    ending in 4: such a gap is the previous TU's padding. A C object's bss that would
    have to start unaligned means a wrong TU boundary; `psyq_check_tu.py` and the SHA1
    check catch it.
  * Some commons can fall after `__sbss_orgend`, as in the original.

  In the original main exe, every common (game and library alike) sits after all
  `.sbss`/`.bss` in one run. To reproduce this, `gen_psylink.py` turns every common
  declaration into a plain XREF and declares all main commons in one generated object
  (`obj/commons.obj`) that is included after the library modules:
  * Sizes come from the library or from the gap in siphon.map (`common_size`).
  * The table order is set by an object included first (`obj/commons_refs.obj`) that
    only references the names, in reverse address order (`--commons-order rev`).

  In an overlay, the commons sit at the end of the overlay's own `.bss`, so they are
  part of the `.ovl` file. `gen_psylink.py` writes one object per overlay
  (`obj/commons/<ovl>.obj`), included right after that overlay's last object, that
  defines them in `<ovl>.bss` in siphon.map order, each aligned by its size.

  The result matches the original exactly. How the original build got this layout is
  still unknown.
* **Map symbols.** psylink defines `_<sec>_org/_size/...` for every section. In
  siphon.map, the `_size` values are the pre-padding sums. They give a TU-independent
  check of each section's raw size.
* **Overlay id sections.** Each overlay but init.ovl starts with its id word in a
  section `$<ovl>`, declared first in the overlay's group. The C file defines it with
  `__attribute__((section("$<ovl>")))`.
* The 4 bytes at tcache.ovl+4 (`efefefe4`) are uninitialised padding that psylink wrote in
  1998. `src/tcache/tcache.c` supplies them as a `const` word (`mLinkGarbage`, in
  `tcache.rdata`) after the id word, and the texture cache area as a 0x97F8-byte static
  (`tcache.bss`).

## Libraries

* The main exe uses 317 modules: the 4.3 libs, with libcd taken from
  `psyq_4.4/lib/patches` (4.3.1). Its data (BIOS) only matches the patch version.
* Modules are placed by their exported map symbols. The duplicates (libc/libc2 MEMMOVE,
  libapi/libcard C112) are resolved in stdlib search order.
* The code-less table modules (SNDEF, GLOBAL, SINCOS, SQRTBL, CSTBL, S_M, ZEROBUF, S_RMP0,
  S_RMP2) are slotted in by their `.data` address.
* `config/psyq_libs.txt` is generated. The modules are included explicitly, in that order,
  after all game objects.
* Library data starts at:

  | section | address | what is there |
  |---|---|---|
  | `.data` | 0x80107BA4 | SNMAIN |
  | `.sbss` | 0x80110228 | SNMAIN, right after egsanim |
  | `.bss`  | 0x80125278 | 0x29E0 bytes of library bss |

  Every game byte before these is C or committed asm, so nothing has to be cut.

## Remaining work

* The ranges of the main commons are hard-coded in `gen_psylink.py` (`COMMONS`), and
  the common names, sizes and order are read from `orig/siphon.map`.
* The 12 INCLUDE_ASM'd functions in `asm/main/nonmatchings/` have no matching C yet
  (most have a `NON_MATCHING` C version next to the INCLUDE_ASM), and the GTE/sort
  routines are hand-written asm (`asm/main/*gte.s`, `egsemda.s`).
* movie.ovl's libpress/libmcrd/libcard code and data are extracted bytes. They are 4.3
  library modules except DecDCTvlcSize2/DecDCTvlc2 (0x390 bytes at 0x801392F0, which
  match no SDK module); linking the real modules into the overlay would make all but
  those two come from the SDK.
