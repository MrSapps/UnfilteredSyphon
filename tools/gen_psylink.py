#!/usr/bin/env python3
"""Generate a psylink (Psy-Q 4.3 linker) command file for the whole game: the main
exe, every overlay and the embedded hogs, laid out as in orig/siphon.map.

    tools/gen_psylink.py [--out build/psyq] [--gnu-dir build/psyq/gnu] --obj TU=path.obj ...

Inputs:
  * config/link_order.txt: each module's objects in include order.  A .c is a ccpsx
    object given with --obj <tu>=<file>; a .s is the GNU-as object <gnu-dir>/<path>.o,
    converted with tools/elf2psyq.py into <out>/obj/<path>.obj.  Overlay objects get
    their sections renamed (.text -> menu.text, ...) because psylink assigns sections
    to groups by name and the original map has per-overlay section names.
  * the real Psy-Q library modules listed in config/psyq_libs.txt (extracted from the
    SDK into <out>/lib), which follow the game objects in the main exe.
  * orig/siphon.map, for the names and order of the commons (psylink lays out all
    commons itself; see docs/psyq_build.md).
Every name an object references has to be defined by some object or library module;
there are no equates.

Writes <out>/siphon.lnk; link with tools/psyq_link.sh.
"""
import argparse
import os
import re
import struct
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
sys.path.insert(0, TOOLS)
import elf2psyq  # noqa: E402
from psyq_obj import read_lib  # noqa: E402

OVERLAYS = ["tcache", "menu", "movie", "levspec", "baseext", "cave", "chopper", "subway",
            "subway2", "park", "park2", "museum", "whouse", "title", "init"]
# siphon.map: three overlay areas.  Each `over` group shares the address of the first
# group of its area; the next area starts after the largest of them.
AREAS = [["tcache", "menu", "movie"],
         ["levspec", "baseext", "cave", "chopper", "subway", "subway2", "park", "park2",
          "museum", "whouse", "title"],
         ["init"]]
SECTIONS = [".rodata", ".text", ".data", ".sdata", ".sbss", ".bss"]
SN = {".rodata": ".rdata"}


def elf_info(path):
    """(defined globals, undefined names, {section name: size}) of an ELF object."""
    secs, syms, rels, _ = elf2psyq.read_elf(open(path, "rb").read())
    used = elf2psyq.referenced(rels, secs)
    syms = [dict(y, shndx=-1) if y["shndx"] == 0 and i not in used else y for i, y in enumerate(syms)]
    sizes = {s.name: s.size for s in secs if s.flags & elf2psyq.SHF_ALLOC}
    defs = {y["name"] for y in syms if y["shndx"] not in (0, elf2psyq.SHN_ABS, elf2psyq.SHN_COMMON)
            and y["bind"] != elf2psyq.STB_LOCAL and y["name"]}
    undef = {y["name"] for y in syms if y["shndx"] == 0 and y["name"]}
    commons = {y["name"] for y in syms if y["shndx"] == elf2psyq.SHN_COMMON}
    return defs, undef | commons, sizes


LIBS_TXT = os.path.join(ROOT, "config/psyq_libs.txt")
SDK_LIB = "/home/snake/dev/psyq_sdk/psyq_4.3/lib"
LIB_PATHS = {"libcd": "/home/snake/dev/psyq_sdk/psyq_4.4/lib/patches/libcd.lib"}
# the commons, after all .sbss and all .bss (orig/siphon.map)
COMMONS = {".sbss": (0x80110230, 0x801104A0), ".bss": (0x80127C58, 0x801377DC)}


def lib_modules(outdir):
    """Extract the modules listed in config/psyq_libs.txt; [(lib, module, OBJ path)]."""
    want = []
    for l in open(LIBS_TXT):
        if l.strip() and not l.startswith("#"):
            lib, mod = l.split()[:2]
            want.append((lib, mod))
    out = []
    for lib, mod in want:
        dst = os.path.join(outdir, lib, mod + ".obj")
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, "wb").write(elf2psyq.commons_to_xrefs(lib_raw_modules_cache(lib)[mod]))
        out.append((lib, mod, os.path.relpath(dst, ROOT)))
    return out


def lib_raw_modules(b):
    """{module name: OBJ bytes} of an SN LIB archive."""
    out = {}
    p = 4
    while p + 20 <= len(b):
        name = b[p:p + 8].decode("latin-1").rstrip()
        _, hdr, size = struct.unpack_from("<III", b, p + 8)
        out[name] = b[p + hdr:p + size]
        p += size
    return out


_RAW = {}


def lib_raw_modules_cache(lib):
    if lib not in _RAW:
        path = LIB_PATHS.get(lib, os.path.join(SDK_LIB, lib + ".lib"))
        _RAW[lib] = lib_raw_modules(open(path, "rb").read())
    return _RAW[lib]


def read_lib_bytes(b):
    from psyq_obj import parse_obj
    return parse_obj(b)


def ovl_commons_obj(section, commons):
    """An OBJ defining the commons {name: size} in `section`, in siphon.map address
    order, each aligned by its size as psylink aligns commons."""
    addr = map_addresses()
    w = elf2psyq.Writer()
    w.section(1, section)
    off = 0
    defs = []
    for n in sorted(commons, key=lambda n: addr.get(n, 0)):
        size = commons[n]
        al = 8 if size >= 8 else 4 if size >= 4 else 2 if size >= 2 else 1
        off = (off + al - 1) & -al
        defs.append((n, off))
        off += size
    w.switch(1)
    w.zeroes(off)
    for i, (n, o) in enumerate(defs):
        w.xdef(i + 2, 1, o, n)  # numbers 1.. are shared with the section ids
    w.end()
    return bytes(w.out)


def map_addresses():
    """{name: address} of every symbol in orig/siphon.map."""
    out = {}
    for l in open(os.path.join(ROOT, "orig/siphon.map")):
        m = re.match(r"\s([0-9A-F]{8})\s\s(\w+)$", l)
        if m:
            out.setdefault(m.group(2), int(m.group(1), 16))
    return out


def common_names():
    """[(section, address, name)] of the commons in siphon.map, by address."""
    names = []
    for l in open(os.path.join(ROOT, "orig/siphon.map")):
        m = re.match(r"\s([0-9A-F]{8})\s\s(\w+)$", l)
        if m:
            names.append((int(m.group(1), 16), m.group(2)))
    out = []
    for sec, (lo, hi) in COMMONS.items():
        out += [(sec, a, n) for a, n in sorted(set(names)) if lo <= a < hi
                and not (n.startswith("_") and n.endswith(("_obj", "_org", "_objend", "_orgend")))]
    return out


def refs_obj(names):
    """An OBJ that only references `names`, to enter them into psylink's symbol table
    in a chosen order."""
    w = elf2psyq.Writer()
    for i, n in enumerate(names):
        w.xref(i + 1, n)
    w.end()
    return bytes(w.out)


def common_size(addr, gap):
    """Size of a common from the gap to the next one.  psylink aligns a common by its
    size (1, 2, 4, 8 and more: 8), so a gap that is padding can be told apart:
    a 3-byte gap after an odd address is a 1-byte common, and so on."""
    al = addr & -addr
    if gap >= 8 and al >= 8:
        return gap
    for n in (4, 2, 1):
        if n <= gap and n <= al:
            return n
    return gap


def all_commons(libsizes):
    """An OBJ declaring every common: each map name in the commons ranges, sized as
    the library declares it or else from the gap up to the next name."""
    names = common_names()
    w = elf2psyq.Writer()
    w.section(1, ".sbss")
    w.section(2, ".bss")
    num = 3
    for sid, (sec, (lo, hi)) in enumerate(COMMONS.items(), 1):
        inr = [(a, n) for s, a, n in names if s == sec]
        for i, (a, n) in enumerate(inr):
            nxt = next((b for b, _ in inr[i + 1:] if b > a), hi)
            w.common(num, sid, libsizes.get(n, common_size(a, nxt - a)), n)
            num += 1
    w.end()
    return bytes(w.out)


def obj_info(path):
    """(defined globals, referenced externals) of an SN OBJ."""
    from psyq_obj import read_lib
    o = read_lib(path)[0].obj
    return {x[3] for x in o.xdefs}, set(o.xrefs.values()) | {c[3] for c in o.commons}


def link_order():
    """[(module, source path)] from config/link_order.txt."""
    out, mod = [], None
    for line in open(os.path.join(ROOT, "config/link_order.txt")):
        line = line.split("#", 1)[0].strip()
        if line.startswith("["):
            mod = line.strip("[]")
        elif line:
            out.append((mod, line))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="build/psyq")
    ap.add_argument("--obj", action="append", default=[], metavar="TU=FILE",
                    help="the ccpsx OBJ of each C TU in config/link_order.txt")
    ap.add_argument("--gnu-dir", default="build/psyq/gnu", help="where the GNU-as objects <path>.o are")
    ap.add_argument("--commons-order", default="rev", choices=["none", "addr", "rev"],
                    help="enter the common names into psylink's symbol table first, in this "
                    "order (rev = reverse address order, which reproduces the original layout)")
    a = ap.parse_args()
    out = os.path.join(ROOT, a.out)
    os.makedirs(out, exist_ok=True)
    swap = dict(x.split("=", 1) for x in a.obj)
    swapped = set()
    ovl_commons = {}
    gnudir = os.path.join(ROOT, a.gnu_dir)
    libmods = lib_modules(os.path.join(ROOT, a.out, "lib"))

    plan = []                   # (module, ELF object or None, OBJ path, section renames)
    alldefs = {}
    refs = []                   # (module, name)
    for mod, src in link_order():
        ren = {}
        if mod != "main":
            for s in SECTIONS:
                ren[SN.get(s, s)] = "%s.%s" % (mod, SN.get(s, s).lstrip("."))
        if src.endswith(".c"):
            tu = os.path.basename(src)[:-2]
            if tu not in swap:
                raise SystemExit("gen_psylink: no --obj for %s" % src)
            dst = os.path.join(a.out, "obj", "swap", tu + ".obj")
            os.makedirs(os.path.join(ROOT, os.path.dirname(dst)), exist_ok=True)
            data = open(swap[tu], "rb").read()
            if mod != "main":
                # an overlay's commons are defined by ovl_commons_obj() below
                ovl_commons.setdefault(mod, {}).update(
                    {c[3]: c[2] for c in read_lib_bytes(data).commons})
                data = elf2psyq.commons_to_xrefs(data)
                data = elf2psyq.rename_obj(data, sections=ren)
            else:
                data = elf2psyq.commons_to_xrefs(data)
            open(os.path.join(ROOT, dst), "wb").write(data)
            swapped.add(dst)
            plan.append((mod, None, dst, ren))
            defs, undef = obj_info(os.path.join(ROOT, dst))
        else:
            o = os.path.join(gnudir, src + ".o")
            dst = os.path.join(a.out, "obj", src + ".obj")
            plan.append((mod, o, dst, ren))
            defs, undef, _ = elf_info(o)
        for d in defs:
            alldefs.setdefault(d, []).append((mod, dst))
        refs += [(mod, n) for n in undef]

    # In the original every overlay's commons sit at the end of its own .bss (after
    # the library .bss of movie.ovl, too), so they are part of the .ovl file.  Our
    # objects keep them as references; one generated object per overlay, linked
    # last in it, defines them in their siphon.map order.
    for mod, commons in ovl_commons.items():
        dst = os.path.join(a.out, "obj", "commons", mod + ".obj")
        os.makedirs(os.path.dirname(os.path.join(ROOT, dst)), exist_ok=True)
        open(os.path.join(ROOT, dst), "wb").write(ovl_commons_obj(mod + ".bss", commons))
        last = max(i for i, x in enumerate(plan) if x[0] == mod)
        plan.insert(last + 1, (mod, None, dst, {}))
        for n in commons:
            alldefs.setdefault(n, []).append((mod, dst))

    # psylink allocates a common right after the section contribution of the first
    # object that declares it.  In the original every common (game and library) sits
    # after all .sbss/.bss in one run, so here all common declarations are turned
    # into plain references and a generated object, included last, declares them all
    # (names/sizes from siphon.map); psylink then lays them out in its own (hash)
    # order, which matches the original.
    libsizes = {}
    for lib, mod, path in libmods:
        raw = lib_raw_modules_cache(lib)[mod]
        for c in read_lib_bytes(raw).commons:
            libsizes[c[3]] = max(libsizes.get(c[3], 0), c[2])
        d, u = obj_info(os.path.join(ROOT, path))
        for n in d:
            alldefs.setdefault(n, []).append(("main", path))
        refs += [("main", n) for n in u]
        plan.append(("main", None, path, {}))
    dst = os.path.join(a.out, "obj", "commons.obj")
    open(os.path.join(ROOT, dst), "wb").write(all_commons(libsizes))
    for n in obj_info(os.path.join(ROOT, dst))[1]:
        alldefs.setdefault(n, []).append(("main", dst))
    commons_plan = ("main", None, dst, {})

    # psylink has one global namespace, but overlays share addresses: a name defined
    # by more than one module is renamed to <ovl>_<name> inside each overlay that
    # defines it.
    clashes = {n for n, l in alldefs.items() if len({m for m, _ in l}) > 1}
    for n in sorted(clashes):
        if any(m == "main" for m, _ in alldefs[n]):
            print("warning: %s defined in main and an overlay" % n, file=sys.stderr)
    symren = {}                 # mod -> {old: new}
    for n in clashes:
        for m, _ in alldefs[n]:
            if m != "main":
                symren.setdefault(m, {})[n] = "%s_%s" % (m, n)

    # every reference must be defined somewhere: the main exe (or, for main, any
    # module), the referencing overlay, or exactly one other overlay (init.ovl's
    # tables of the level overlays' briefings and hooks); psylink defines the
    # group/section address symbols (_init_org, _init_size ...)
    modefs = {}
    for n, l in alldefs.items():
        for m, _ in l:
            modefs.setdefault(m, set()).add(n)
    missing = sorted("%s (%s)" % (n, mod) for mod, n in set(refs)
                     if not (n in modefs.get(mod, ()) or n in modefs.get("main", ())
                             or (mod == "main" and n in alldefs)
                             or re.match(r"_\w+_(org|obj|orgend|objend|size)$", n)
                             or (n in alldefs and n not in clashes)))
    if missing:
        raise SystemExit("gen_psylink: undefined: " + ", ".join(missing))

    # convert
    for mod, o, dst, ren in plan:
        absdst = os.path.join(ROOT, dst)
        if dst in swapped:
            if mod != "main" and symren.get(mod):
                data = elf2psyq.rename_obj(open(absdst, "rb").read(), symbols=symren[mod])
                open(absdst, "wb").write(data)
            continue
        if o is None:
            continue
        os.makedirs(os.path.dirname(absdst), exist_ok=True)
        data = elf2psyq.convert(open(o, "rb").read(), ren, symrename=symren.get(mod),
                                commons_as_xrefs=mod == "main")
        open(absdst, "wb").write(data)

    plan.append(commons_plan)
    if a.commons_order != "none":
        names = [n for _, _, n in common_names()]
        if a.commons_order == "rev":
            names.reverse()
        dst = os.path.join(a.out, "obj", "commons_refs.obj")
        open(os.path.join(ROOT, dst), "wb").write(refs_obj(names))
        plan.insert(0, ("main", None, dst, {}))

    lines = [";", "; generated by tools/gen_psylink.py - do not edit", ";"]
    lines.append("text\tgroup\torg($80010000)")
    lines.append("bss\tgroup\tbss")
    for area in AREAS:
        first = area[0]
        for g in area:
            attrs = []
            if g == "tcache":
                attrs.append("org($801377E0)")
            elif g != first:
                attrs.append("over(%s)" % first)
            attrs.append('file("%s.ovl")' % g)
            lines.append("%s\tgroup\t%s" % (g, ",".join(attrs)))
    lines.append("load\tgroup\torg($80150000)")
    lines.append("")
    # .ctors/.dtors are empty, but libsn SNMAIN refers to their start/end; the
    # original has them at the start of the text group (__ctors_org = $80010000)
    for s in [".ctors", ".dtors", ".rdata", ".text", ".data", ".sdata"]:
        lines.append("\tsection\t%s,text" % s)
    for s in [".sbss", ".bss"]:
        lines.append("\tsection\t%s,bss" % s)
    for g in OVERLAYS:
        if g != "init":
            lines.append("\tsection\t$%s,%s" % (g, g))
        # the original objects had all eight ccpsx sections renamed (siphon.map has
        # _<ovl>_sdata_org etc.); the empty ones only matter for the map
        for s in ["rdata", "text", "data", "sdata", "sbss", "bss", "ctors", "dtors"]:
            lines.append("\tsection\t%s.%s,%s" % (g, s, g))
    lines.append("\tsection\tINTRFACEHog,load")
    lines.append("\tsection\tSPFXHog,load")
    lines.append("")
    for mod, o, dst, ren in plan:
        rel = os.path.relpath(os.path.join(ROOT, dst), out)
        lines.append('\tinclude\t"%s"' % rel.replace("/", "\\"))
    lines.append("")
    lines.append("\tregs\tpc=__SN_ENTRY_POINT")
    lines.append("")
    open(os.path.join(out, "siphon.lnk"), "w").write("\r\n".join(lines) + "\r\n")
    print("wrote %s: %d objects, %d renamed overlay symbols" % (
        os.path.join(a.out, "siphon.lnk"), len(plan), len(clashes)))


if __name__ == "__main__":
    main()
