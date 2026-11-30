# card t_8837ef94 — watchpoints de HARDWARE no RenderView 0x105ad690:
#   +0x24 (fov), +0x2c (zf), +0x23c (1o float do frustum de culling) e +0x0 (vptr).
# O probe (pool_camwrite_probe.c) preenche g_armw[]/g_armw_n e chama
# vpw_gdb_armw() no primeiro frame em que o RV esta' mapeado (hook do frame
# sub_006b3c0b); este script le os enderecos e arma um watch por campo.  Cada hit
# imprime o valor novo, o eip guest e a PILHA HOST (que nomeia a funcao liftada
# que escreveu).
#  SEM debuginfo no binario: os globais precisam de cast explicito.
set debuginfod enabled off
set pagination off
set confirm off
set breakpoint pending on
set print thread-events off
set height 0
set width 0
set can-use-hw-watchpoints 1
handle SIGSEGV nostop noprint pass
handle SIGBUS nostop noprint pass
handle SIGPIPE nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
python
import gdb

HITS = {}
WATCHED = []

def rd32(addr):
    try:
        return int(gdb.parse_and_eval("*(unsigned int*)%#x" % addr))
    except Exception:
        return -1

class Watch(gdb.Breakpoint):
    def __init__(self, host, guest, tag):
        super(Watch, self).__init__("*%#x" % host, gdb.BP_WATCHPOINT, gdb.WP_WRITE)
        self.silent = True
        self.host = host
        self.guest = guest
        self.tag = tag
        self.n = 0
    def stop(self):
        try:
            self.n += 1
            HITS[self.tag] = HITS.get(self.tag, 0) + 1
            try:
                cpu = int(gdb.parse_and_eval("(unsigned long long)*(void**)&g_cur_cpu"))
                eip = int(gdb.parse_and_eval("*(unsigned int*)%#x" % (cpu + 32)))
            except Exception:
                eip = 0
            print("\n[GDB] WATCH %s guest=%#x valor=%#x (%d.o hit) guest_eip=%#x" %
                  (self.tag, self.guest, rd32(self.host), self.n, eip))
            gdb.execute("bt 10")
            if self.n >= 40:
                self.enabled = False
        except Exception as e:
            print("[GDB] erro: %s" % e)
        return False

class Arm(gdb.Breakpoint):
    def __init__(self):
        super(Arm, self).__init__("vpw_gdb_armw", gdb.BP_BREAKPOINT)
        self.silent = True
        self.done = False
    def stop(self):
        try:
            if self.done:
                return False
            self.done = True
            gmem = int(gdb.parse_and_eval("(unsigned long long)*(void**)&g_mem"))
            n = int(gdb.parse_and_eval("*(int*)(void*)&g_armw_n"))
            print("\n[GDB] ARMW n=%d g_mem=%#x" % (n, gmem))
            tags = ["fov+24", "zf+2c", "frustum+23c", "vptr"]
            for i in range(n):
                abase = int(gdb.parse_and_eval("(unsigned long long)(void*)&g_armw"))
                a = int(gdb.parse_and_eval("*(unsigned int*)%#x" % (abase + 4*i))) & 0xffffffff
                t = gmem + a
                tag = tags[i] if i < len(tags) else ("slot%d" % i)
                print("[GDB]  arm %-12s guest=%#x host=%#x valor=%#x" % (tag, a, t, rd32(t)))
                WATCHED.append(Watch(t, a, tag))
            print("[GDB] %d watchpoints de hardware criados" % len(WATCHED))
            self.enabled = False
        except Exception as e:
            print("[GDB] erro no Arm: %s" % e)
        return False

Arm()
end
run
python
print("\n[GDB] === fim do run; hits: %s ===" % HITS)
end
