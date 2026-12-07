# How the C sources reproduce the original data layout

Every game TU defines its own `.rdata/.data/.sdata/.sbss/.bss`. The definitions are in
address order, so ccpsx and psylink lay them out exactly as in `orig/siphon.map`. This
page lists the rules that layout depends on. They come from cc1psx 2.7.2.SN32 at
`-O2 -G8` (overlays: `-G0`), aspsx 2.56 and psylink 2.73. Read it
before you add, move or retype a file-scope variable.

`tools/psyq_check_tu.py <tu>` compiles one TU and compares each of its sections with
the original's bytes and symbol addresses. `tools/data_owner.py <tu>` lists every data
address a TU's code touches; `tools/data_owner.py --section .sdata` lists a whole
section by user.

## Where cc1 puts a definition (`-G8`)

| C definition                                     | section | order |
|--------------------------------------------------|---------|-------|
| initialised, size <= 8 (`= 0`/`NULL` included)    | `.sdata` | definition order |
| initialised, size > 8                            | `.data` (`.rdata` if `const`) | definition order |
| string literal, size <= 8                        | `.sdata` (!) | first use, while that function is compiled |
| string literal, size > 8                         | `.rdata` | first use |
| `static`, uninitialised, size <= 8               | `.sbss` (`.lcomm`) | first-declaration order |
| `static`, uninitialised, size > 8                | `.bss` (`.lcomm`) | first-declaration order |
| global, uninitialised                            | common | not in the TU at all, see *Commons* |

* cc1 2.7.2 does not move zero-initialised variables to bss: `static s32 x = 0;` is
  `.sdata`, `static s32 x;` is `.sbss`. A zero-filled `.data` array needs `= { 0 }`.
* Variables come out where they are defined. A function's literals come out while that
  function is compiled. So variables defined above the first function precede every
  literal, and a variable defined after a function follows that function's literals.
* Unreferenced statics are still emitted. Gaps that nothing reads are written as
  unreferenced statics (`mCASUnusedHead`, `mSndDrvUnusedHead`, ...). When the owner can't
  be told from the code, the comment says which neighbour was picked.
* A name in `orig/siphon.map` is a global; anything else is `static`.
* `.lcomm` order is the order names were *first declared*, and an `extern` in an
  included header counts as a declaration (system.c follows system.h's order).

### Literal order

* A pointer array's initialiser literals come out in reverse element order:
  `gLevelNames`, sprite's texture tables. So two `.sdata` pointers whose strings appear
  reversed are one 2-element array.
* A struct table's literals come out in element order (`gWeaponInfo`).
* For a scalar pointer, the literal comes out before the pointer (`char *p = "health";`).
* Identical literals are shared within a file. If a table points at an earlier literal,
  that literal needs to be a named array.
* `ASSERT` bakes `__LINE__` into `.text`, and `__FILE__` (`"s/<tu>.c"`) into the data.
  Adding or removing lines above an ASSERT changes the build.

### aspsx 2.56

* It word-aligns every `.lcomm` and pads its size to 4. Two `u8` statics are therefore
  4 bytes apart. Packed small items in the original are struct members or arrays.
* It reaches small data through `$gp` only when the symbol is defined, or given a
  tentative definition, in the same file. A TU that reads a small common through `$gp`
  gives it a tentative definition (`void *gHogHeader;`). Commons the original reached
  with `lui`/`addiu` stay `extern`.
* It has no `%hi/%lo` operators for `sym+off`. A struct member or array element at a
  non-zero offset is reached absolutely (`lui`/`lw sym+off`), while offset 0 goes through
  `$gp` (egsdisp.c's `gOutPacket[1]`, `gGabeCache.entries`).
* So a function that reaches a TU's small data with `lui`/`lw` was not in that TU:
  BillboardAnimate..SortGs (egssortgs.c) follow egsdisp.c, then egstmdgte.s and egshmd.c.
* The same rule finds C inside the hand-written asm: SortDamage..SortEMDs (egssort.c,
  cc1 prologues and temps) reach gSectorOffset, mSortOddFrame and the commons
  gSubdivideCount/gGabeInCamera through `$gp`, so the 8 bytes of `.sdata` after egshmd.c
  are theirs, and the asm on either side (egshmdgte.s, egsemda.s) has none.

## psylink

* Each object's `.sbss`/`.bss` contribution starts 8-aligned. `.sdata` and `.data`
  contributions are only 4-aligned. If a TU's `.bss` seems to start at a 4-aligned
  address, the TU boundary is usually wrong.
* **Commons.** In the main executable, every common (game and library) sits after all
  objects' `.sbss` and `.bss`, in psylink's own hash order. That is why the tails of
  `.sbss` (0x80110230..) and `.bss` (0x80127C58..) look shuffled.
  `tools/gen_psylink.py` turns the objects' common declarations into references and
  links a generated object, last, that declares them all (names and sizes from
  `siphon.map`).
  In an overlay, the commons sit at the end of the overlay's own `.bss`, and so they
  are inside the `.ovl` file. A generated object per overlay defines them there, in map
  order.
* The 1998 link left garbage bytes in section padding (subway2's `.rdata` ends in
  "ram", chopper's `.data` in "lisio"). They are 1-byte statics after the last item.
  An overlay's last `.bss` must have the map's exact size, because the file ends there.

## Per-TU conventions

* Game TUs (not the egs* engine files, nor main/physics/path/sprite/los/collision/gtegeo/
  text/friendly/snddrv) start their `.rdata` with `{1, 1, 1, 0}`. That is
  `include/onevector.h`'s `static const VECTOR mOneVector`, which cc1 emits in every TU
  that includes it. Include it right after `common.h` in exactly those TUs.
* Overlays start `.rdata` with `""`. They define `static const char mEmptyString[] = "";`
  before including `onevector.h`. movie starts with `"bin/movie.c"` instead and does not
  include `onevector.h`; menu's asserts also use `"bin/menu.c"` (the overlay sources
  lived in `bin/`). tcache.ovl has no `.rdata` of its own beyond a padding word.
* `-G0` overlays have no small data. Initialised variables go to `.data` (`const` to
  `.rdata`), every literal goes to `.rdata`, and uninitialised statics go to `.bss`.
* A struct base used in a loop can be hoisted into a register by loop.c. A user
  variable set under a condition is not (movement.c reads gravity through
  `VECTOR *g = &gPhysicsGravityAcceleration;` inside its `if`).
* Each overlay but init.ovl starts with its id word in a section psylink names
  `$<ovl>`: `static const s32 mOverlayId __attribute__((section("$<ovl>")))` at the
  end of the overlay's C file (tcache.ovl has only that, a padding word and its bss:
  `src/tcache/tcache.c`). egsdisp.c's `gEmergencyRA` is a word in `.text` the same way.

## What is still not from C

Every game data section is C. What is not:

* the hand-written assembly, committed under `asm/main/`: the GTE/sort routines
  (`losgte.s`, `egsgte.s`, `egstmdgte.s`, `egshmdgte.s`, `egsemda.s`) with the words they keep in
  `.text` (gLOSFace, gSortInfo, lowColor, gAmbientLight, ...). Every function in them
  was checked for cc1 shape (spimdisasm's "handwritten" marks every COP2 op, so they say
  nothing) and none is: trapping `add`/`addi`/`sub`/`neg`, `$at` as a temp (`slt $at`,
  `beq r, -1`), prologues that save from `0($sp)` upwards, odd frame sizes or `$ra`
  mid-frame, `$t0`.. temps in leaves where cc1 takes `$v0`/`$v1` (EGSMath_VectorAdd,
  EGSMiscWordCopy, LOSMathFIX_*), unfilled delay slots, register-convention helpers
  (`$t5` inputs, `bal`), libgte clones (EGSRotMatYXZ, EGSCompMatrixLV, GTEMath_VectorNormal).
  LOSMathFIX_ValueMultiply and EGSDisplaySetGTEAmbient could be cc1 + inline asm, but no
  variant tried reproduces ValueMultiply's registers, and both sit inside asm objects
  with no data of their own;
* the `INCLUDE_ASM` functions that have no matching C yet, committed under
  `asm/main/nonmatchings/<tu>/` (most have a `NON_MATCHING` C version next to them);
* bytes copied out of `orig/` at build time (`config/blobs.txt`, `tools/extract.py`):
  gPCHan, the INTRFACEHog/SPFXHog hogs, and movie.ovl's library code and data;
* the main exe's library code and data, linked from the real Psy-Q 4.3 libraries
  (`config/psyq_libs.txt`).

`config/sections.txt` lists where every object's sections are in the original.
