"""gdb script: trace register allocation (local-alloc.c, global.c, reload1.c) for one function.

Run through tools/nm/trace.py (`trace.py <tu> <func> alloc`).  Prints
  * local-alloc, per basic block with block-local quantities: the qty order (qty_compare
    priority = floor_log2(refs)*refs*size / (death-birth) * 10000, higher first; ties keep
    qty number order only through qsort, i.e. not stably) and the hard reg each got;
  * global-alloc: pseudos already placed by local-alloc, then the allocno order (priority =
    floor_log2(refs)*refs / live_length * 10000 * size, ties by allocno number) with refs,
    live length, calls crossed and the hard reg chosen (or "spilled" = stack slot);
  * reload: order_regs_for_reload's potential_reload_regs, every spill_hard_reg (a hard reg
    taken for reloads: pseudos in it are kicked out and retried), and pseudos whose
    reg_renumber changed during reload.
Pseudos that are user variables are shown as rN=name.
"""
import math
import os
import sys

import gdb

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "tools/nm")
from gccgdb import safe, gated, out, ev, static, src_line, cur_func, want_func, pseudo_names, FIRST_PSEUDO, _cstr_array  # noqa: E402

state = {"names": {}, "func": None, "global": {}}


def active():
    if not want_func():
        return False
    f = cur_func()
    if f != state["func"]:
        state["func"] = f
        state["names"] = pseudo_names()
        out("\n######## %s ########" % f)
    return True


def regname(n):
    return "$" + _cstr_array("reg_names", n).lstrip("$") if n >= 0 else "spilled"


def pseudo(r):
    return "r%d%s" % (r, "=" + state["names"][r] if r in state["names"] else "")


def floor_log2(n):
    return n.bit_length() - 1 if n > 0 else -1


def cint(x):
    """C double -> int conversion (truncation toward zero)."""
    return int(math.trunc(x))


@safe
class LocalDone(gdb.Breakpoint):
    def stop(self):
        if not active():
            return False
        f = gdb.selected_frame()
        nq = int(static("local-alloc.c", "next_qty"))
        if nq == 0:
            return False
        order = f.read_var("qty_order")
        L = lambda n, q: int(static("local-alloc.c", n)[q])  # noqa: E731
        out("local-alloc block %d:" % int(f.read_var("b")))
        for i in range(nq):
            q = int(order[i])
            refs, b, d, sz = L("qty_n_refs", q), L("qty_birth", q), L("qty_death", q), L("qty_size", q)
            pri = cint(floor_log2(refs) * refs * sz / (d - b) * 10000) if d != b else 0
            regs = []
            r = L("qty_first_reg", q)
            while r >= 0 and len(regs) < 16:
                regs.append(pseudo(r))
                r = int(static("local-alloc.c", "reg_next_in_qty")[r])
            out("  q%-3d pri=%-7d refs=%-3d life=%d..%d  %-6s %s" % (q, pri, refs, b, d,
                                                                    regname(L("qty_phys_reg", q)), " ".join(regs)))
        return False


@safe
class GlobalOrder(gdb.Breakpoint):
    def stop(self):
        if not active():
            return False
        G = lambda n, a: int(static("global.c", n)[a])  # noqa: E731
        renum = ev("reg_renumber")
        maxr = int(ev("max_regno"))
        loc = [r for r in range(FIRST_PSEUDO, maxr) if int(renum[r]) >= 0]
        out("local-alloc placed: " + " ".join("%s:%s" % (pseudo(r), regname(int(renum[r]))) for r in loc))
        n = int(static("global.c", "max_allocno"))
        rows = []
        for i in range(n):
            a = G("allocno_order", i)
            refs, ll, sz = G("allocno_n_refs", a), G("allocno_live_length", a), G("allocno_size", a)
            pri = cint(floor_log2(refs) * refs / ll * 10000 * sz) if ll else 0
            r = G("allocno_reg", a)
            rows.append((a, r, pri, refs, ll, G("allocno_calls_crossed", a)))
        state["order"] = rows
        return False


@safe
class GlobalDone(gdb.Breakpoint):
    def stop(self):
        if not active() or "order" not in state:
            return False
        renum = ev("reg_renumber")
        out("global-alloc order (allocno, pseudo, priority, refs, live length, calls crossed -> reg):")
        state["global"] = {}
        for i, (a, r, pri, refs, ll, cc) in enumerate(state["order"]):
            hr = int(renum[r])
            state["global"][r] = hr
            out("  %3d. a%-3d %-22s pri=%-7d refs=%-3d live=%-4d calls=%d -> %s" % (i, a, pseudo(r), pri, refs, ll, cc,
                                                                                regname(hr)))
        del state["order"]
        return False


@safe
class Spill(gdb.Breakpoint):
    def stop(self):
        if active():
            out("reload: spill_hard_reg %s" % regname(int(gdb.selected_frame().read_var("regno"))))
        return False


@safe
class OrderFin(gdb.FinishBreakpoint):
    def stop(self):
        pr = static("reload1.c", "potential_reload_regs")
        out("reload: potential_reload_regs " + " ".join(regname(int(pr[i])) for i in range(FIRST_PSEUDO)
                                                         if int(pr[i]) >= 0))
        return False

    def out_of_scope(self):
        pass


@safe
class Order(gdb.Breakpoint):
    def stop(self):
        if active():
            OrderFin(gdb.selected_frame(), internal=True)
        return False


@safe
class ReloadFin(gdb.FinishBreakpoint):
    def stop(self):
        renum = ev("reg_renumber")
        ch = ["%s %s->%s" % (pseudo(r), regname(h), regname(int(renum[r])))
              for r, h in sorted(state["global"].items()) if int(renum[r]) != h]
        out("reload: reg_renumber changes: " + (" ".join(ch) if ch else "none"))
        return False

    def out_of_scope(self):
        pass


@safe
class Reload(gdb.Breakpoint):
    def stop(self):
        if active() and int(gdb.selected_frame().read_var("global")):
            ReloadFin(gdb.selected_frame(), internal=True)
        return False


gated(LocalDone("local-alloc.c:%d" % src_line("local-alloc.c", "for (q = 0; q < next_qty; q++)",
                                              start_after="Now propagate the register assignments"),
                internal=True))
gated(GlobalOrder("global.c:%d" % src_line("global.c", "prune_preferences ();", start_after="qsort (allocno_order"),
                  internal=True))
gated(GlobalDone("global.c:%d" % src_line("global.c", "return reload (get_insns (), 1, file);"), internal=True))
gated(Spill("spill_hard_reg", internal=True))
gated(Order("order_regs_for_reload", internal=True))
gated(Reload("reload", internal=True))
