"""gdb script: log the rtx replacements cse/cse2 make (cse.c via recog.c validate_change).

Run through tools/nm/trace.py (`trace.py <tu> <func> cse`).  Inside cse_main (cse1, and cse2
after loop) every validate_change(object, loc, new, in_group) prints
    cse1 insn 45: r80 -> r77            (or "(grp)" for a tentative group change)
and cancel_changes prints "cancelled" (the group was rejected).  A replacement that is
accepted shows up in the -dsS dumps (trace.py --dumps st); this answers *which* register
cse picked as the canonical copy (cse prefers the oldest register of an equivalence class,
see cse.c make_regs_eqv/canon_reg), and where a later use was rewritten to it.
"""
import os
import sys

import gdb

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "tools/nm")
from gccgdb import safe, gated, out, cur_func, want_func, rtx, rname, uid, insn_text  # noqa: E402

state = {"pass": None, "func": None}


@safe
class CseEnd(gdb.FinishBreakpoint):
    def stop(self):
        state["pass"] = None
        return False

    def out_of_scope(self):
        state["pass"] = None


@safe
class CseMain(gdb.Breakpoint):
    def stop(self):
        if not want_func():
            return False
        f = gdb.selected_frame()
        state["pass"] = "cse2" if int(f.read_var("after_loop")) else "cse1"
        if cur_func() != state["func"]:
            state["func"] = cur_func()
            out("\n######## %s ########" % cur_func())
        out("--- %s" % state["pass"])
        CseEnd(f, internal=True)
        return False


@safe
class Change(gdb.Breakpoint):
    def stop(self):
        if not state["pass"]:
            return False
        f = gdb.selected_frame()
        obj, loc, new = f.read_var("object"), f.read_var("loc"), f.read_var("new")
        is_insn = int(obj) and rname(obj) in ("insn", "jump_insn", "call_insn")
        where = ("insn %d" % uid(obj)) if is_insn else rtx(obj)
        old = loc.dereference()
        if int(old) == int(new):
            return False
        out("%s %s: %s -> %s%s" % (state["pass"], where, rtx(old), rtx(new),
                                   " (grp)" if int(f.read_var("in_group")) else ""))
        if is_insn:
            out("        in: %s" % insn_text(obj)[:150])
        return False


@safe
class Cancel(gdb.Breakpoint):
    def stop(self):
        if state["pass"] and int(gdb.parse_and_eval("'recog.c'::num_changes")):
            out("%s   cancelled %d change(s)" % (state["pass"], int(gdb.parse_and_eval("'recog.c'::num_changes"))))
        return False


gated(CseMain("cse_main", internal=True))
gated(Change("validate_change", internal=True))
gated(Cancel("cancel_changes", internal=True))
