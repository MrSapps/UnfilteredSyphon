# How the C sources reproduce the original data layout

Every game TU defines its own `.rdata/.data/.sdata/.sbss/.bss`. The definitions are in
address order, so ccpsx and psylink lay them out exactly as in `orig/siphon.map`. This
page lists the rules that layout depends on. They come from cc1psx 2.7.2.SN32 at
`-O2 -G8` (overlays: `-G0`), aspsx 2.56 (egsdisp.c: 2.77) and psylink 2.73. Read it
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
* It has no `%hi/%lo` operators for `sym+off`. A struct member at a non-zero offset is
  reached absolutely (`lui`/`lw sym+off`), while offset 0 goes through `$gp`. That is
  why a few interior addresses of small symbols are psylink equates
  (`build/psyq/equates.txt`; each one has a comment where it is used).
* egsdisp.c alone needs 2.77 (`configure.py`'s `ASPSX_VERSION`), whose `.lcomm`
  alignment is size rounded up to a power of two, at most 16.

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

* Game TUs (not the egs* engine files, nor main/path/sprite/los/collision/gtegeo/text/
  friendly/snddrv) start their `.rdata` with `{1, 1, 1, 0}`. That is
  `include/onevector.h`'s `static const VECTOR mOneVector`, which cc1 emits in every TU
  that includes it. Include it right after `common.h` in exactly those TUs.
* Overlays start `.rdata` with `""`. They define `static const char mEmptyString[] = "";`
  before including `onevector.h`. movie and menu start with `"bin/<ovl>.c"` instead
  (the overlay sources lived in `bin/`).
* `-G0` overlays have no small data. Initialised variables go to `.data` (`const` to
  `.rdata`), every literal goes to `.rdata`, and uninitialised statics go to `.bss`.
* Don't retype an extern to reach into another TU's struct if doing so changes
  codegen. For example, movement.c reads gravity's y/z as scalars, because cc1 hoists a
  struct base into a register.

## What is still not from C

`config/scus_942.40.yaml` and `config/ovl/*.yaml` still have splat blobs for:

* the library parts of `.rodata/.data/.sbss/.bss` (gen_psylink cuts them at
  `LIB_DATA`; the real Psy-Q libraries supply them) and movie's library data;
* the hand-written assembly: the GTE/sort routines (egsgte, egshmdgte, egssort*, losgte)
  and the `INCLUDE_ASM` functions that have no matching C yet (most have a
  `NON_MATCHING` C version next to them);
* the embedded hogs and assets.
