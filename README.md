# UnfilteredSyphon

Matching decompilation of the **Syphon Filter Nov 11 1998 prototype** (SCUS-94240):
the main executable `SCUS_942.40` and its overlays in `\BIN\*.OVL`.

Every byte is rebuilt with the game's original toolchain, Psy-Q 4.3, under wine:
ccpsx/cc1psx 2.7.2.SN32, aspsx 2.56 (every game TU),
psylink 2.73 and the real 4.3 libraries.

## Setup

```sh
tools/setup.sh                      # venv (ninja, pycparser), mipsel binutils, m2c (no root)
# copy from the disc: scus_942.40, siphon.map -> orig/ ; bin/*.ovl -> orig/bin/
# Psy-Q SDK in /home/snake/dev/psyq_sdk (4.3, aspsx/2.56/aspsx.exe), and wine
tools/check_all.sh                  # configure + build in a memory-capped slice: PSYQ: OK
```

or by hand: `. .venv/bin/activate && python3 configure.py && ninja`. `configure.py` runs
`tools/extract.py`, which copies the game data and library bytes that are not committed
out of `orig/` (checked against `orig/SHA1SUMS`) into `build/assets/`, then writes
`build.ninja`; `ninja` builds `build/psyq/scus_942.40` + `build/psyq/bin/*.ovl` and checks
their SHA1s. See [docs/psyq_build.md](docs/psyq_build.md) for the build,
[docs/data_layout.md](docs/data_layout.md) for the rules the C data layout depends on, and
[docs/formats.md](docs/formats.md) for the game's file formats.

## Layout

- `src/`, `include/` - decompiled C and headers
- `asm/` - the hand-written game asm, the INCLUDE_ASM'd functions without matching C
  (`asm/main/nonmatchings/`), and the `.s` files that `.incbin` the extracted bytes
- `config/link_order.txt` - each module's objects in link order
- `config/blobs.txt` - what `tools/extract.py` copies out of `orig/`
- `config/psyq_libs.txt` - the Psy-Q library modules of the main exe
- `config/sections.txt` - where each object's sections are in the original files
- `docs/` - the build, the data layout rules, the file formats
- `orig/` - the original files (only `SHA1SUMS` is committed); `build/` - generated

## Tools

- `tools/rename_sym.py OLD NEW` - rename a symbol across src/, include/ and asm/
- `tools/psyq_check_tu.py <tu>` - compile one TU with ccpsx and compare its sections
- `tools/unnonmatch.py` / `tools/put_c.py` - drop a NON_MATCHING wrapper / replace an INCLUDE_ASM with C
- `tools/m2c.sh <tu> <function>` - m2c decompilation of an INCLUDE_ASM'd function with the project's headers as context
- `tools/sym_widths.py <tu>` - load/store widths a TU's INCLUDE_ASM'd functions use per symbol (to pick C types)
- `tools/data_owner.py <tu>` - the data addresses a TU's code touches
