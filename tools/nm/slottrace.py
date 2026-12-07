"""gdb script: trace stack-slot allocation (gcc 2.7.2 function.c) for one function.

Run through tools/nm/trace.py (`trace.py <tu> <func> slot`).  Prints, in order:
  TEMP  assign_stack_temp(mode, size, keep) at temp_slot_level -> the slot's address
  LOCAL assign_stack_local(mode, size) -> address, with the caller (expand_decl: a memory
        variable, put_var_into_stack: a scalar made addressable, alter_reg: a spilled pseudo
        in reload, assign_parms ...) and the variable / pseudo it is for
  PUSH/POP of temp-slot levels (level before the call; POP lists the slots it frees),
  FREE (end of statement, only when it frees slots), PRESERVE (slots kept for a value)
Addresses are virtual-stack-vars (rN before reload) or $fp + offset (reload; $fp is then
eliminated to $sp + offset; with outgoing args the sp offset is the same here, e.g. $fp+56 is
the `sw $a0,56($sp)` home).  Spill slots go upward in pseudo-number order.
"""
import os
import sys

import gdb

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "tools/nm")
from gccgdb import safe, gated, out, ev, want_func, cur_func, rtx, _cstr_array, pseudo_names  # noqa: E402

state = {"func": None}


def active():
    f = cur_func()
    if f != state["func"]:
        state["func"] = f
        if want_func():
            out("\n######## %s ########" % f)
    return want_func()


def decl_name(d):
    n = d["decl"]["name"]
    return n["identifier"]["pointer"].string() if int(n) else "?"


def context(frame):
    """(caller name, what) for an assign_stack_local call."""
    f = frame.older()
    who = f.name() if f else "?"
    what = ""
    g = f
    for _ in range(4):
        if g is None:
            break
        for var in ("decl", "parm"):
            try:
                d = g.read_var(var)
                if int(d):
                    return who, decl_name(d)
            except (ValueError, gdb.error):
                pass
        if g.name() == "alter_reg":
            if state.get("names_for") != state["func"]:
                # first spill of this function: names before alter_reg renumbers DECL_RTLs
                state["names"], state["names_for"] = pseudo_names(), state["func"]
            r = int(g.read_var("i"))
            return who, "pseudo r%d%s" % (r, "=" + state["names"][r] if r in state["names"] else "")
        g = g.older()
    return who, what


@safe
class Fin(gdb.FinishBreakpoint):
    def __init__(self, frame, text):
        super().__init__(frame, internal=True)
        self.text = text

    def stop(self):
        r = self.return_value
        out("%s -> %s  (frame_offset %d)" % (self.text, rtx(r) if r is not None and int(r) else "?",
                                             int(ev("frame_offset"))))
        return False

    def out_of_scope(self):
        pass


@safe
class Temp(gdb.Breakpoint):
    def stop(self):
        if not active():
            return False
        f = gdb.selected_frame()
        m = _cstr_array("mode_name", int(f.read_var("mode")))
        Fin(f, "TEMP  %-4s size=%-4d keep=%d lvl=%d" % (m, int(f.read_var("size")), int(f.read_var("keep")),
                                                       int(ev("temp_slot_level"))))
        return False


@safe
class Local(gdb.Breakpoint):
    def stop(self):
        if not active():
            return False
        f = gdb.selected_frame()
        m = _cstr_array("mode_name", int(f.read_var("mode")))
        who, what = context(f)
        if who == "assign_stack_temp":  # shown as TEMP
            return False
        Fin(f, "LOCAL %-4s size=%-4d for %s (%s)" % (m, int(f.read_var("size")), what or "-", who))
        return False


def slots(pred):
    res = []
    p = ev("temp_slots")
    while int(p):
        if pred(p):
            res.append("%s(%d%s)" % (rtx(p["slot"]), int(p["size"]), ",addr" if int(p["addr_taken"]) else ""))
        p = p["next"]
    return res


@safe
class Level(gdb.Breakpoint):
    def __init__(self, fn, tag):
        super().__init__(fn, internal=True)
        self.tag = tag

    def stop(self):
        if not active():
            return False
        lvl = int(ev("temp_slot_level"))
        if self.tag == "FREE":
            # free_temp_slots runs after every statement: only report when it frees something
            freed = slots(lambda p: int(p["in_use"]) and int(p["level"]) == lvl and not int(p["keep"])
                          and not int(p["rtl_expr"]))
            if freed:
                out("FREE  lvl=%d: %s" % (lvl, " ".join(freed)))
        elif self.tag == "POP":
            freed = slots(lambda p: int(p["in_use"]) and int(p["level"]) == lvl)
            out("POP   lvl=%d%s" % (lvl, (": frees " + " ".join(freed)) if freed else ""))
        elif self.tag == "PRESERVE":
            x = gdb.selected_frame().read_var("x")
            if int(x):
                out("PRESERVE lvl=%d %s" % (lvl, rtx(x)[:80]))
        else:
            out("%-5s lvl=%d" % (self.tag, lvl))
        return False


gated(Temp("assign_stack_temp", internal=True))
gated(Local("assign_stack_local", internal=True))
gated(Level("push_temp_slots", "PUSH"))
gated(Level("pop_temp_slots", "POP"))
gated(Level("free_temp_slots", "FREE"))
gated(Level("preserve_temp_slots", "PRESERVE"))
