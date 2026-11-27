import gdb
inf = gdb.selected_inferior()
def rd(a): return int.from_bytes(bytes(inf.read_memory(a,4)),'little')
def off(rtx):
    try:
        a=rd(rtx+4)
        code=rd(a)&0xffff
        # reg: code? just try plus
        b=rd(a+8)
        c=rd(b+4)
        # sanity
        return c
    except Exception as e:
        return None
lvl_addr=0x82ca968
fo_addr=0x82ca964
class Fin(gdb.FinishBreakpoint):
    def __init__(self,size,keep,lvl):
        super().__init__(gdb.newest_frame(), internal=True)
        self.size=size; self.keep=keep; self.lvl=lvl
    def stop(self):
        r=int(gdb.parse_and_eval("$eax"))&0xffffffff
        print("ALLOC size=%d keep=%d lvl=%d off=%s fo=%d"%(self.size,self.keep,self.lvl,off(r),rd(fo_addr)))
        return False
    def out_of_scope(self): pass
class A(gdb.Breakpoint):
    def stop(self):
        esp=int(gdb.parse_and_eval("$esp"))
        size=int.from_bytes(bytes(inf.read_memory(esp+8,4)),'little',signed=True)
        keep=rd(esp+12)
        Fin(size,keep,rd(lvl_addr))
        return False
class P(gdb.Breakpoint):
    def stop(self):
        print("POP lvl=%d"%rd(lvl_addr)); return False
class Pu(gdb.Breakpoint):
    def stop(self):
        print("PUSH lvl=%d"%rd(lvl_addr)); return False
A("*assign_stack_temp",internal=True)
P("*pop_temp_slots",internal=True)
Pu("*push_temp_slots",internal=True)
gdb.execute("run")
