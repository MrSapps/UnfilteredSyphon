"""Shared helpers for the gdb tracers on a debug (-g -O0) cc1 of gcc 2.7.2-psx.

Loaded by the tracer scripts (schedtrace.py, slottrace.py, ...) inside gdb; see README.md.
Environment:
  TRACE_FUNC   only report this function (default: all functions)
  GCC_SRC      gcc source dir (default /home/snake/dev/gcc272/gcc-2.7.2-psx), used to find
               breakpoint lines by their text so the scripts do not hard-code line numbers
"""
import os
import re

import gdb

GCC_SRC = os.environ.get("GCC_SRC", "/home/snake/dev/gcc272/gcc-2.7.2-psx")
TRACE_FUNC = os.environ.get("TRACE_FUNC") or None


def out(s=""):
    gdb.write(s + "\n")


def safe(cls):
    """Class decorator for gdb.Breakpoint subclasses: an exception in stop() is printed and
    execution continues (an uncaught one would stop the inferior and end a -batch run)."""
    orig = cls.stop

    def stop(self):
        try:
            return orig(self)
        except Exception as e:  # noqa: BLE001
            import traceback
            out("!! %s.stop: %s: %s" % (cls.__name__, type(e).__name__, e))
            out("".join(traceback.format_exc().splitlines(True)[-3:]))
            return False
    cls.stop = stop
    return cls


def ev(expr):
    return gdb.parse_and_eval(expr)


def static(file, name):
    """A file-static variable of cc1, e.g. static("sched.c", "insn_luid")."""
    return ev("'%s'::%s" % (file, name))


def src_line(file, pattern, start_after=None, nth=0):
    """Line number (1-based) of the nth line in GCC_SRC/file whose text contains pattern
    (a plain string, compared with surrounding whitespace stripped), optionally only after
    the first line containing start_after."""
    lines = open(os.path.join(GCC_SRC, file), errors="replace").read().split("\n")
    i0 = 0
    if start_after is not None:
        i0 = next(i for i, l in enumerate(lines) if start_after in l) + 1
    hits = [i + 1 for i in range(i0, len(lines)) if pattern in lines[i]]
    if len(hits) <= nth:
        raise gdb.GdbError("%s: no line %r" % (file, pattern))
    return hits[nth]


def cur_func():
    p = ev("current_function_name")
    return p.string() if int(p) else "?"


def want_func():
    return TRACE_FUNC is None or cur_func() == TRACE_FUNC


# ---- rtl access -------------------------------------------------------------------------

_names = {}


def _cstr_array(name, i):
    key = (name, i)
    if key not in _names:
        _names[key] = ev("%s[%d]" % (name, i)).string()
    return _names[key]


def code(x):
    return int(x["code"])


def rname(x):
    return _cstr_array("rtx_name", code(x))


def mode(x):
    return _cstr_array("mode_name", int(x["mode"]))


def fld(x, i):
    return x["fld"][i]


def xexp(x, i):
    return fld(x, i)["rtx"]


def xint(x, i):
    return int(fld(x, i)["rtint"])


def uid(insn):
    return xint(insn, 0)


def prev_insn(insn):
    return xexp(insn, 1)


def next_insn(insn):
    return xexp(insn, 2)


def pattern(insn):
    return xexp(insn, 3)


def log_links(insn):
    """[(producer insn, kind)]: LOG_LINKS, kind '' (data), 'anti' or 'out'."""
    res = []
    l = xexp(insn, 5)
    while int(l):
        k = int(l["mode"])
        res.append((xexp(l, 0), {0: "", 14: "anti", 15: "out"}.get(k, str(k))))
        l = xexp(l, 1)
    return res


def reg_notes(insn):
    res = []
    l = xexp(insn, 6)
    while int(l):
        res.append((_cstr_array("reg_note_name", int(l["mode"])), xexp(l, 0)))
        l = xexp(l, 1)
    return res


def is_insn(x):
    return rname(x) in ("insn", "jump_insn", "call_insn")


FIRST_PSEUDO = 68
_bin = {"plus": "+", "minus": "-", "mult": "*", "div": "/", "udiv": "/u", "mod": "%", "umod": "%u",
        "ashift": "<<", "ashiftrt": ">>", "lshiftrt": ">>u", "and": "&", "ior": "|", "xor": "^",
        "eq": "==", "ne": "!=", "lt": "<", "le": "<=", "gt": ">", "ge": ">=",
        "ltu": "<u", "leu": "<=u", "gtu": ">u", "geu": ">=u"}
_msz = {"QI": "b", "HI": "h", "SI": "w", "DI": "d", "SF": "f", "DF": "df", "BLK": "blk"}


def regstr(x):
    n = xint(x, 0)
    m = mode(x)
    s = ("$" + _cstr_array("reg_names", n).lstrip("$")) if n < FIRST_PSEUDO else "r%d" % n
    return s if m == "SI" else s + ":" + m


def rtx(x, depth=0):
    """Compact text for an rtx."""
    if not int(x):
        return "nil"
    if depth > 12:
        return "..."
    n = rname(x)
    if n == "reg":
        return regstr(x)
    if n == "const_int":
        v = int(fld(x, 0)["rtwint"])
        return str(v) if -4096 < v < 4096 else hex(v & 0xffffffff)
    if n == "symbol_ref":
        return fld(x, 0)["rtstr"].string()
    if n == "label_ref":
        return "L%d" % uid(xexp(x, 0))
    if n == "code_label":
        return "L%d:" % uid(x)
    if n == "const":
        return rtx(xexp(x, 0), depth + 1)
    if n == "mem":
        return "%s[%s]" % (_msz.get(mode(x), mode(x)), rtx(xexp(x, 0), depth + 1))
    if n == "set":
        return "%s = %s" % (rtx(xexp(x, 0), depth + 1), rtx(xexp(x, 1), depth + 1))
    if n in _bin:
        return "(%s %s %s)" % (rtx(xexp(x, 0), depth + 1), _bin[n], rtx(xexp(x, 1), depth + 1))
    if n in ("insn", "jump_insn", "call_insn"):
        return rtx(pattern(x), depth)
    if n == "parallel":
        vec = fld(x, 0)["rtvec"]
        return "{" + "; ".join(rtx(vec["elem"][i]["rtx"], depth + 1) for i in range(int(vec["num_elem"]))) + "}"
    if n == "pc":
        return "pc"
    fmt = _cstr_array("rtx_format", code(x))
    parts = []
    for i, f in enumerate(fmt):
        if f in "eu":
            parts.append(rtx(xexp(x, i), depth + 1) if f == "e" else "#%d" % uid(xexp(x, i)) if int(xexp(x, i)) else "nil")
        elif f == "i":
            parts.append(str(xint(x, i)))
        elif f == "w":
            parts.append(str(int(fld(x, i)["rtwint"])))
        elif f in "sS":
            p = fld(x, i)["rtstr"]
            parts.append('"%s"' % p.string() if int(p) else '""')
        elif f in "EV":
            vec = fld(x, i)["rtvec"]
            if int(vec):
                parts.append("[" + " ".join(rtx(vec["elem"][j]["rtx"], depth + 1)
                                            for j in range(int(vec["num_elem"]))) + "]")
    m = mode(x)
    return "(%s%s%s)" % (n, ":" + m if m != "VOID" else "", (" " + " ".join(parts)) if parts else "")


def insn_text(insn):
    s = rtx(pattern(insn))
    n = rname(insn)
    if n == "call_insn":
        s = "CALL " + s
    elif n == "jump_insn":
        s = "JUMP " + s
    return re.sub(r"\s+", " ", s)


# ---- trees: which user variable lives in which pseudo ---------------------------------------

def _decl_name(d):
    n = d["decl"]["name"]
    return n["identifier"]["pointer"].string() if int(n) else "?"


def pseudo_names():
    """{regno: variable name} for the current function's parameters and block-scope
    variables whose DECL_RTL is a REG (call before reload: alter_reg renumbers in place).
    Variables living in memory get the key 'mem:<address>'."""
    names = {}
    fn = ev("current_function_decl")

    def note(d):
        r = d["decl"]["rtl"]
        if not int(r):
            return
        if rname(r) == "reg":
            names.setdefault(xint(r, 0), _decl_name(d))
        elif rname(r) == "mem":
            names.setdefault("mem:" + rtx(xexp(r, 0)), _decl_name(d))

    a = fn["decl"]["arguments"]
    while int(a):
        note(a)
        a = a["common"]["chain"]

    def block(b, depth=0):
        while int(b) and depth < 64:
            v = b["block"]["vars"]
            while int(v):
                note(v)
                v = v["common"]["chain"]
            block(b["block"]["subblocks"], depth + 1)
            b = b["common"]["chain"]
    block(fn["decl"]["initial"])
    return names


def name_pseudos(text, names):
    """Append =name to every rN in text that is a named variable."""
    return re.sub(r"\br(\d+)\b", lambda m: m.group(0) + ("=" + names[int(m.group(1))]
                                                          if int(m.group(1)) in names else ""), text)


# ---- function gate ----------------------------------------------------------------------
# Breakpoints on hot functions (validate_change, free_temp_slots, ...) are slow when every
# hit runs Python, so tracers register them with gated(): they are enabled only from
# init_function_start(TRACE_FUNC) (start of its parse/expand) until init_function_start of
# the next function (its rest_of_compilation has run by then; 2.7.2 compiles each function
# right after parsing it, unless it is an inline that is deferred).

_gated = []
_gate = []


def gated(bp):
    if TRACE_FUNC is not None:
        bp.enabled = False
        _gated.append(bp)
        if not _gate:
            _gate.append(_Gate("init_function_start", internal=True))
    return bp


class _Gate(gdb.Breakpoint):
    def stop(self):
        try:
            d = gdb.selected_frame().read_var("subr")
            on = _decl_name(d) == TRACE_FUNC
        except Exception:  # noqa: BLE001
            on = False
        for b in _gated:
            b.enabled = on
        return False
