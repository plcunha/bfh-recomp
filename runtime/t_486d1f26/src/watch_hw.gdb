# card t_486d1f26 — watchpoint de HARDWARE no campo `last` do vetor de draw
# entries do viewport (cont+8 = obj+0x40).  O mprot da pagina nao ve' a escrita
# (card pai), entao o gdb arma um watchpoint de hardware no endereco host
# g_mem+guest, no instante exato em que o probe chama vpw_gdb_arm(cont+8).
# BP_WATCHPOINT: o gdb so' implementa `watch` com registrador de hardware.
set debuginfod enabled off
set pagination off
set confirm off
set breakpoint pending on
set print thread-events off
set height 0
set width 0
set can-use-hw-watchpoints 1
# o runtime usa SIGSEGV/SIGBUS para paginas de guest: deixar passar sem parar
handle SIGSEGV nostop noprint pass
handle SIGBUS nostop noprint pass
handle SIGPIPE nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
python
import gdb

HITS = [0]
WATCHED = []

class Watch(gdb.Breakpoint):
    def __init__(self, addr):
        super(Watch, self).__init__("*%#x" % addr, gdb.BP_WATCHPOINT, gdb.WP_WRITE)
        self.silent = True
        self.addr = addr
    def stop(self):
        try:
            HITS[0] += 1
            try:
                val = int(gdb.parse_and_eval("*(unsigned int*)%#x" % self.addr))
            except Exception:
                val = -1
            try:
                cpu = int(gdb.parse_and_eval("(unsigned long long)*(void**)&g_cur_cpu"))
                eip = int(gdb.parse_and_eval("*(unsigned int*)%#x" % (cpu + 32)))
            except Exception:
                eip = 0
            try:
                th = gdb.selected_thread()
                tid = th.ptid if th else "?"
            except Exception:
                tid = "?"
            try:
                first = int(gdb.parse_and_eval("*(unsigned int*)%#x" % (self.addr - 4)))
                cap = int(gdb.parse_and_eval("*(unsigned int*)%#x" % (self.addr + 4)))
                n = (val - first) // 4
            except Exception:
                first = cap = n = -1
            print("\n[GDB] WATCH #%d host=%#x valor=%#x first=%#x cap=%#x n=%d guest_eip=%#x thread=%s" %
                  (HITS[0], self.addr, val, first, cap, n, eip, tid))
            gdb.execute("bt 16")
            print("[GDB] ---- fim do hit #%d ----" % HITS[0])
            if HITS[0] >= 12:
                self.enabled = False
        except Exception as e:
            print("[GDB] erro no stop(): %s" % e)
        return False   # nao para: so' imprime e continua

class Arm(gdb.Breakpoint):
    def __init__(self):
        super(Arm, self).__init__("vpw_gdb_arm", gdb.BP_BREAKPOINT)
        self.silent = True
        self.done = False
    def stop(self):
        try:
            if self.done:
                return False
            self.done = True
            addr = int(gdb.parse_and_eval("(unsigned int)$edi")) & 0xffffffff
            gmem = int(gdb.parse_and_eval("(unsigned long long)*(void**)&g_mem"))
            target = gmem + addr
            print("\n[GDB] ARM guest=%#x  g_mem=%#x  host=%#x" % (addr, gmem, target))
            try:
                v = int(gdb.parse_and_eval("*(unsigned int*)%#x" % target))
                print("[GDB] valor inicial no alvo = %#x" % v)
            except Exception as e:
                print("[GDB] nao consegui ler o alvo: %s" % e)
            WATCHED.append(Watch(target))
            print("[GDB] watchpoint de hardware criado (%d)" % len(WATCHED))
            self.enabled = False
        except Exception as e:
            print("[GDB] erro no Arm.stop(): %s" % e)
        return False   # arma e continua

Arm()
end
run
echo \n[GDB] === fim do run ===\n
