"""gdb script: log the replacements cse/cse2 make (cse.c canon_reg and recog.c validate_change).

Run through tools/nm/trace.py (`trace.py <tu> <func> cse`).  Inside cse_main (cse1, and cse2
after loop) it prints
    cse1 path insns 150..212: 150 152 ... (jump path: TAKEN / AROUND branches)
    cse1 insn 191: canon r110 -> r132    canon_reg replaced a register by the first
                                          (canonical) register of its equivalence class
    cse1 insn 45: w[x] -> r77             validate_change (expression replacements)
and "cancelled" when a tentative group is rejected.  Canonical-register rule (cse.c
make_regs_eqv): a register joining a class becomes its canonical (first) register only if it
lives beyond the current cse path (regno_last_uid after the path end, or regno_first_uid
before its start) and longer than the current first register; otherwise uses of it on the
path are rewritten to the older register, and a copy into it then dies and is deleted.  The
path (cse_end_of_basic_block) runs through conditional jumps around label-free blocks
(AROUND) and into blocks after a BARRIER (TAKEN); it stops at a CODE_LABEL and, in cse1, at
a loop end note.
"""
import os
import sys

import gdb

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "tools/nm")
from gccgdb import safe, gated, out, cur_func, want_func, rtx, rname, uid, insn_text, ev, src_line  # noqa: E402

state = {"func": None, "seen": set()}


def cse_pass():
    """'cse1'/'cse2' when a cse_main frame is on the stack, else None."""
    f = gdb.selected_frame()
    for _ in range(12):
        if f is None:
            return None
        if f.name() == "cse_main":
            return "cse2" if int(f.read_var("after_loop")) else "cse1"
        f = f.older()
    return None


def cur_insn():
    """The insn cse_insn is working on (walks up from canon_reg & co)."""
    f = gdb.selected_frame()
    for _ in range(12):
        if f is None:
            return None
        if f.name() in ("cse_insn", "cse_basic_block"):
            try:
                i = f.read_var("insn")
                return i if int(i) else None
            except (ValueError, gdb.error):
                return None
        f = f.older()
    return None


@safe
class CseMain(gdb.Breakpoint):
    def stop(self):
        if not want_func():
            return False
        if cur_func() != state["func"]:
            state["func"] = cur_func()
            out("\n######## %s ########" % cur_func())
        out("--- %s" % ("cse2" if int(gdb.selected_frame().read_var("after_loop")) else "cse1"))
        return False


@safe
class Path(gdb.Breakpoint):
    """cse_main: after cse_end_of_basic_block computed the next path."""

    def stop(self):
        p = cse_pass()
        if not p or not want_func():
            return False
        f = gdb.selected_frame()
        val = f.read_var("val")
        n = int(val["path_size"])
        br = []
        for i in range(n):
            e = val["path"][i]
            br.append("%d:%s" % (uid(e["branch"]), {0: "TAKEN", 1: "NOT_TAKEN", 2: "AROUND"}.get(int(e["status"]),
                                                                                         str(int(e["status"])))))
        ins = f.read_var("insn")
        out("%s path from insn %d to %s, cuid %d..%d%s" % (
            p, uid(ins), uid(val["last"]) if int(val["last"]) else "end", int(val["low_cuid"]),
            int(val["high_cuid"]), ("  branches " + " ".join(br)) if br else ""))
        return False


@safe
class Canon(gdb.Breakpoint):
    """canon_reg's REG case: x -> qty_first_reg of its class."""

    def stop(self):
        p = cse_pass()
        if not p:
            return False
        x = gdb.selected_frame().read_var("x")
        r = int(x["fld"][0]["rtint"])
        first = int(ev("qty_first_reg[reg_qty[%d]]" % r))
        if first == r:
            return False
        ins = cur_insn()
        u = uid(ins) if ins is not None else -1
        key = (p, u, r, first)
        if key in state["seen"]:
            return False
        state["seen"].add(key)
        out("%s insn %d: canon r%d -> r%d   (last use of r%d: insn %d, path end cuid %d)" % (
            p, u, r, first, r, int(ev("regno_last_uid[%d]" % r)), int(ev("'cse.c'::cse_basic_block_end"))))
        return False


@safe
class Change(gdb.Breakpoint):
    def stop(self):
        p = cse_pass()
        if not p:
            return False
        f = gdb.selected_frame()
        obj, loc, new = f.read_var("object"), f.read_var("loc"), f.read_var("new")
        is_insn = int(obj) and rname(obj) in ("insn", "jump_insn", "call_insn")
        where = ("insn %d" % uid(obj)) if is_insn else rtx(obj)
        old = loc.dereference()
        if int(old) == int(new):
            return False
        out("%s %s: %s -> %s%s" % (p, where, rtx(old), rtx(new), " (grp)" if int(f.read_var("in_group")) else ""))
        if is_insn:
            out("        in: %s" % insn_text(obj)[:150])
        return False


@safe
class Cancel(gdb.Breakpoint):
    def stop(self):
        n = int(gdb.parse_and_eval("'recog.c'::num_changes"))
        if n and cse_pass():
            out("%s   cancelled %d change(s)" % (cse_pass(), n))
        return False


gated(CseMain("cse_main", internal=True))
L_PATH = src_line("cse.c", "cse_end_of_basic_block (insn, &val, flag_cse_follow_jumps, after_loop,",
                  start_after="cse_main (f, nregs, after_loop, file)") + 2
gated(Path("cse.c:%d" % L_PATH, internal=True))
gated(Canon("cse.c:%d" % src_line("cse.c", "first = qty_first_reg[reg_qty[REGNO (x)]];"), internal=True))
gated(Change("validate_change", internal=True))
gated(Cancel("cancel_changes", internal=True))
