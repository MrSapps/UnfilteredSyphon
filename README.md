# UnfilteredSyphon

Matching decompilation of the **Syphon Filter Nov 11 1998 prototype** (SCUS-94240):
the main executable `SCUS_942.40` and its overlays in `\BIN\*.OVL`.

Every byte is rebuilt with the game's original toolchain, Psy-Q 4.3, under wine:
ccpsx/cc1psx 2.7.2.SN32, aspsx 2.56 (the game TUs; egsdisp.c uses 4.3's 2.77),
psylink 2.73 and the real 4.3 libraries.

## Setup

```sh
tools/setup.sh                      # venv (splat, ninja, ...), mipsel binutils, m2c (no root)
# copy from the disc: scus_942.40, siphon.map -> orig/ ; bin/*.ovl -> orig/bin/
# Psy-Q SDK in /home/snake/dev/psyq_sdk, and wine
. .venv/bin/activate
python3 configure.py                # runs splat, writes build.ninja
ninja                               # builds build/psyq/scus_942.40 + build/psyq/bin/*.ovl, checks SHA1
```

`tools/check_all.sh [--no-split]` does both inside a memory-capped systemd slice.
See [docs/psyq_build.md](docs/psyq_build.md).

## Layout

- `src/`, `include/` - decompiled C and headers
- `config/scus_942.40.yaml`, `config/ovl/*.yaml` - splat configs (overlay ones from `tools/gen_ovl_yaml.py`)
- `config/symbols/<module>.txt` - symbols, seeded from the linker map by `tools/map2syms.py`;
  hand-maintained from then on (names, types, sizes). `overrides.txt` resolves symbols that
  are ambiguous between overlays sharing an address range.
- `asm/`, `assets/`, `build/` - generated, not committed

## Tools

- `tools/rename_sym.py OLD NEW` - rename a symbol across the sources and record it for splat
- `tools/psyq_check_tu.py <tu>` - compile one TU with ccpsx and compare its sections
- `tools/nonmatch.py` / `tools/unnonmatch.py` / `tools/put_c.py` - NON_MATCHING wrappers
- `tools/m2c.sh <tu> <function>` - m2c decompilation with the project's headers as context
- `tools/sym_widths.py <tu>` - load/store widths an asm TU uses per symbol (to pick C types)
- `tools/data_owner.py <tu>` - the data addresses a TU's code touches
- `tools/gen_ovl_yaml.py` - regenerate `config/ovl/*.yaml` from `orig/siphon.map`
