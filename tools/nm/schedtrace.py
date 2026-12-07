"""gdb script: trace gcc 2.7.2 list scheduling (sched.c schedule_block) for one function.

Run through tools/nm/trace.py (`trace.py <tu> <func> sched`), or by hand:
    TRACE_FUNC=SortHMDs gdb -batch -x tools/nm/schedtrace.py -ex run --args cc1 -quiet -O2 -G8 in.i -o out.s

For sched1 (before reload, pseudos rN) and sched2 (after reload, hard regs $N) it prints per
basic block:
  * a table of the block's insns in their current order: UID, LUID (original position; on a
    tie the HIGHER LUID is chosen first, i.e. placed later, since the scheduler works
    backwards from the block end), INSN_PRIORITY (longest latency path from the block
    start: max over producers of their priority + cost - 1, so a load (cost 2) adds 1; the
    jump/call tail gets TAIL; higher priority is chosen earlier, i.e. placed later), ref count, cost, LOG_LINKS (deps: uid, or
    uid/anti, uid/out) and the insn;
  * every tick (`T-n`; the scheduler fills the block from the end): the sorted ready list as
    uid(priority,luid,class) and the insn chosen, with the rank_for_schedule tie-break that
    decided it against the runner-up (insns blocked by a busy function unit are queued
    first; within the top priority group schedule_select prefers the largest
    potential_hazard, e.g. a store/load (memory unit) over an ALU op): `prio` (higher
    INSN_PRIORITY), `class` (3 = independent of the insn scheduled just before (= just after
    it in the final order), 1 = data dependent with latency > 1) or `luid` (higher LUID);
  * when an insn becomes ready (all its users scheduled): its priority and adjust_priority's
    effect. sched1 only: an insn whose SET dest is a pseudo that is live after it and set
    exactly once (reg_n_sets == 1) is a "birthing" insn and is raised to max_priority (=
    max(priority of ready[0], priority of the insn just scheduled)); the reason it did or did
    not qualify is printed;
  * the final order of the block.
"""
import os
import sys

import gdb

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "tools/nm")
from gccgdb import (safe, gated, out, ev, static, src_line, cur_func, want_func, uid, next_insn, pattern,  # noqa: E402
                    log_links, reg_notes, rname, xexp, xint, FIRST_PSEUDO, pseudo_names, name_pseudos)
from gccgdb import insn_text as _insn_text  # noqa: E402

S = "sched.c"
state = {"active": False, "pass": "", "chosen": [], "last": None, "sorted": [], "names": {}}


def insn_text(i):
    t = _insn_text(i)
    return name_pseudos(t, state["names"]) if state["pass"] == "sched1" else t


def arr(name):
    return static(S, name)


def luid(i):
    return int(arr("insn_luid")[uid(i)])


def prio(i):
    return int(arr("insn_priority")[uid(i)])


def refc(i):
    return int(arr("insn_ref_count")[uid(i)])


def cost(i):
    return int(arr("insn_costs")[uid(i)])


def pstr(p):
    return "TAIL" if p >= 0x7f000000 else str(p)


def klass(tmp, last):
    """rank_for_schedule's class of tmp against last_scheduled_insn."""
    if last is None:
        return 3
    l = xexp(last, 5)
    while int(l):
        if int(xexp(l, 0)) == int(tmp):
            break
        l = xexp(l, 1)
    if not int(l):
        return 3
    kind = int(l["mode"])
    if kind != 0 or int(l["call"]):  # anti/output deps cost 1 on MIPS (ADJUST_COST); LINK_COST_FREE
        return 3
    c = cost(tmp)
    return 3 if c <= 1 else 1


def frame_var(n):
    return gdb.selected_frame().read_var(n)


def ready_list(n):
    r = frame_var("ready")
    return [r[i] for i in range(n)]


def birthing(insn):
    """(is_birthing, reason) following sched.c birthing_insn_p."""
    if int(ev("reload_completed")):
        return False, "after reload"
    pat = pattern(insn)

    def one(p):
        if rname(p) == "set" and rname(xexp(p, 0)) == "reg":
            r = xint(xexp(p, 0), 0)
            bits = int(ev("sizeof(*'sched.c'::bb_live_regs)")) * 8
            live = (int(arr("bb_live_regs")[r // bits]) >> (r % bits)) & 1
            ns = int(ev("reg_n_sets[%d]" % r))
            name = ("r%d" % r) if r >= FIRST_PSEUDO else ("$%d" % r)
            if not live:
                return False, "dest %s not live below" % name
            if ns != 1:
                return False, "dest %s set %d times" % (name, ns)
            return True, "dest %s set once" % name
        if rname(p) == "parallel":
            vec = p["fld"][0]["rtvec"]
            for j in range(int(vec["num_elem"])):
                b, why = one(vec["elem"][j]["rtx"])
                if b:
                    return b, why
            return False, "parallel without birthing set"
        return False, "not a set of a reg"
    return one(pat)


@safe
class OnFunc(gdb.Breakpoint):
    def stop(self):
        state["active"] = want_func()
        state["pass"] = "sched2" if int(ev("reload_completed")) else "sched1"
        if state["active"]:
            out("\n######## %s %s ########" % (cur_func(), state["pass"]))
            if state["pass"] == "sched1":
                state["names"] = pseudo_names()
                out("variables: " + " ".join("%s=%s" % ("r%d" % k if isinstance(k, int) else k, v)
                                              for k, v in sorted(state["names"].items(), key=str)))
        return False


@safe
class OnInit(gdb.Breakpoint):
    """After the initial SCHED_SORT: insn table."""

    def stop(self):
        if not state["active"]:
            return False
        f = gdb.selected_frame()
        b = int(f.read_var("b"))
        head, nt = f.read_var("head"), f.read_var("next_tail")
        n_ready = int(f.read_var("n_ready"))
        state["chosen"], state["last"], state["block"] = [], None, b
        out("\n=== %s %s block %d ===" % (cur_func(), state["pass"], b))
        out("  %5s %5s %5s %3s %4s  %-60s %s" % ("uid", "luid", "prio", "ref", "cost", "insn", "deps (LOG_LINKS)"))
        i = head
        while int(i) != int(nt):
            if rname(i) in ("insn", "jump_insn", "call_insn"):
                deps = " ".join("%d%s" % (uid(p), "/" + k if k else "") for p, k in log_links(i))
                out("  %5d %5d %5s %3d %4d  %-60s %s" % (uid(i), luid(i), pstr(prio(i)), refc(i), cost(i),
                                                       insn_text(i)[:200], deps))
            i = next_insn(i)
        out("  initial ready: " + " ".join("%d(%s)" % (uid(x), pstr(prio(x))) for x in ready_list(n_ready)))
        return False


@safe
class OnAdjust(gdb.Breakpoint):
    """adjust_priority(prev): an insn just became ready."""

    def stop(self):
        if not state["active"]:
            return False
        prev = frame_var("prev")
        p = prio(prev)
        if int(ev("reload_completed")):
            state["adj"] = (uid(prev), p, "")
            return False
        nd = sum(1 for k, _ in reg_notes(prev) if k == "REG_DEAD")
        maxp = int(static(S, "max_priority"))
        if nd:
            why = "%d REG_DEAD notes: priority >>= %d" % (nd, {1: 1, 2: 1, 3: 2}.get(nd, 3))
        else:
            bt, why = birthing(prev)
            if bt:
                why = "birthing (%s): max_priority %s%s" % (why, pstr(maxp), "" if maxp > p else " (no gain)")
            else:
                why = "no boost (%s)" % why
        state["adj"] = (uid(prev), p, why)
        return False


@safe
class OnLaunch(gdb.Breakpoint):
    def __init__(self, spec, queued):
        super().__init__(spec, internal=True)
        self.queued = queued

    def stop(self):
        if not state["active"]:
            return False
        prev = frame_var("prev")
        u, p0, why = state.get("adj", (None, None, ""))
        p = prio(prev)
        s = "    ready  %d: prio %s" % (uid(prev), pstr(p0) if p0 != p and u == uid(prev) else pstr(p))
        if u == uid(prev) and p0 != p:
            s += " -> %s" % pstr(p)
        if why:
            s += "  [%s]" % why
        if self.queued:
            s += "  queued for %d cycles" % int(frame_var("cost"))
        out(s + "   " + insn_text(prev)[:90])
        return False


@safe
class OnSorted(gdb.Breakpoint):
    """After SCHED_SORT in the main loop (before schedule_select)."""

    def stop(self):
        if not state["active"]:
            return False
        f = gdb.selected_frame()
        n = int(f.read_var("new_ready"))
        last = state["last"]
        rl = ready_list(n)
        state["sorted"] = [(int(x), uid(x), prio(x), luid(x), klass(x, last)) for x in rl]
        state["clock"] = int(f.read_var("clock"))
        state["hz"] = []
        return False


@safe
class HazardFinish(gdb.FinishBreakpoint):
    def __init__(self, frame, kind, u):
        super().__init__(frame, internal=True)
        self.kind, self.u = kind, u

    def stop(self):
        state["hz"].append((self.kind, self.u, int(self.return_value)))
        return False

    def out_of_scope(self):
        pass


@safe
class OnHazard(gdb.Breakpoint):
    """actual_hazard / potential_hazard called by schedule_select (function-unit model)."""

    def __init__(self, fn):
        super().__init__(fn, internal=True)
        self.fn = fn

    def stop(self):
        if not state["active"]:
            return False
        f = gdb.selected_frame()
        if f.older() is None or f.older().name() != "schedule_select":
            return False
        HazardFinish(f, "blocked" if self.fn == "actual_hazard" else "potential", uid(f.read_var("insn")))
        return False


def tie(me, o):
    if me[2] != o[2]:
        return "prio %s > %s of %d" % (pstr(me[2]), pstr(o[2]), o[1])
    if me[4] != o[4]:
        return "class %d > %d of %d" % (me[4], o[4], o[1])
    return "luid %d > %d of %d" % (me[3], o[3], o[1])


@safe
class OnChosen(gdb.Breakpoint):
    """After schedule_select: ready[0] is scheduled (placed before everything chosen so far)."""

    def stop(self):
        if not state["active"]:
            return False
        f = gdb.selected_frame()
        ch = ready_list(int(f.read_var("new_ready")))[0]
        srt = state["sorted"]
        hz = state.get("hz", [])
        blocked = {u: c for k, u, c in hz if k == "blocked" and c}
        pot = {u: c for k, u, c in hz if k == "potential"}
        lst = " ".join("%d(%s,l%d,c%d)" % (u, pstr(p), l, c) for _, u, p, l, c in srt)
        me = next(e for e in srt if e[0] == int(ch))
        free = [e for e in srt if e[1] not in blocked]
        rest = [e for e in free if e is not me]
        if not rest:
            why = "only" if len(srt) == 1 else "only unblocked"
        elif free[0] is not me:
            why = "schedule_select: potential_hazard %d > %d of %d (same priority group)" % (
                pot.get(me[1], -1), pot.get(free[0][1], -1), free[0][1])
        else:
            why = tie(me, rest[0])
        if blocked:
            why += "; blocked by unit hazard: " + " ".join("%d(%d)" % (u, c) for u, c in blocked.items())
        if len(pot) > 1:
            why += "; potential_hazard " + " ".join("%d:%d" % (u, c) for u, c in pot.items())
        out("  T-%-3d ready: %s\n         -> %d  [%s]   %s" % (state["clock"], lst, uid(ch), why, insn_text(ch)[:90]))
        state["last"] = ch
        state["chosen"].append(uid(ch))
        return False


@safe
class OnDone(gdb.Breakpoint):
    def stop(self):
        if not state["active"]:
            return False
        f = gdb.selected_frame()
        b = int(f.read_var("b"))
        h = ev("basic_block_head[%d]" % b)
        e = ev("basic_block_end[%d]" % b)
        order = []
        i = h
        while int(i):
            if rname(i) in ("insn", "jump_insn", "call_insn"):
                order.append(i)
            if int(i) == int(e):
                break
            i = next_insn(i)
        out("  final order (block %d):" % b)
        for i in order:
            out("    %5d  %s" % (uid(i), insn_text(i)[:120]))
        return False


def setup():
    gated(OnFunc("schedule_insns", internal=True))
    gated(OnInit("%s:%d" % (S, src_line(S, "if (file)", start_after="SCHED_SORT (ready, n_ready, 1);")), internal=True))
    gated(OnAdjust("adjust_priority", internal=True))
    loop = "SCHED_SORT (ready, new_ready, n_ready);"
    gated(OnSorted("%s:%d" % (S, src_line(S, "if (MAX_BLOCKAGE > 1)", start_after=loop)), internal=True))
    gated(OnChosen("%s:%d" % (S, src_line(S, "n_ready = new_ready;", start_after=loop)), internal=True))
    gated(OnHazard("actual_hazard"))
    gated(OnHazard("potential_hazard"))
    gated(OnLaunch("%s:%d" % (S, src_line(S, "ready[new_ready++] = prev;")), False))
    gated(OnLaunch("%s:%d" % (S, src_line(S, "queue_insn (prev, cost);")), True))
    gated(OnDone("%s:%d" % (S, src_line(S, "free_pending_lists ();", start_after="Yow! We're done!")), internal=True))


setup()
