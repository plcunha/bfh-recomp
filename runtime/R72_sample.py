#!/usr/bin/env python3
"""R72: amostrador NAO intrusivo do eip de cada thread guest.

Le /proc/<pid>/mem: g_cpureg[] (nm) tem os CPU* das threads guest; dentro do
CPU, eip esta em +0x20 (r[8]=eax..edi em 0..0x1c, eip em 0x20).

Uso: R72_sample.py <pid> <segundos> [passo_ms]
Saida: uma linha por amostra com "idx:eip" das threads cujo eip cai no .text,
e no fim o histograma por eip (quantas amostras em cada).
"""
import sys, os, time, struct, collections

def _sym(name):
    """endereco de um simbolo do host (nm): o build muda os offsets"""
    import subprocess
    out = subprocess.check_output(["nm", "/tmp/bfh-crt"], text=True, errors="replace")
    for line in out.splitlines():
        f = line.split()
        if len(f) == 3 and f[2] == name:
            return int(f[0], 16)
    raise SystemExit("simbolo %s nao encontrado" % name)

G_CPUREG = _sym("g_cpureg")     # offset no binario host (PIE: soma-se a base)
TEXT_LO, TEXT_HI = 0x1000, 0xFFFFFFF0

pid = int(sys.argv[1]); secs = float(sys.argv[2]); step = float(sys.argv[3]) / 1000.0 if len(sys.argv) > 3 else 0.1

def pie_base(pid):
    """base de carga da PIE: o mapeamento de offset 0 do proprio executavel"""
    exe = os.path.realpath("/proc/%d/exe" % pid)
    for line in open("/proc/%d/maps" % pid):
        parts = line.split()
        if len(parts) < 6:
            continue
        lo, hi = [int(x, 16) for x in parts[0].split("-")]
        off = int(parts[2], 16)
        if off == 0 and os.path.realpath(parts[5]) == exe:
            return lo
    return None

BASE = pie_base(pid)
if BASE is None:
    print("sem base PIE"); sys.exit(1)
print("base PIE = 0x%x" % BASE, flush=True)
G_CPUREG = BASE + G_CPUREG
mem = open("/proc/%d/mem" % pid, "rb", 0)

def rd(addr, n):
    mem.seek(addr); return mem.read(n)

hist = collections.Counter()
seq = collections.defaultdict(list)
t0 = time.time()
samples = 0
while time.time() - t0 < secs:
    try:
        raw = rd(G_CPUREG, 8 * 64)
    except OSError:
        break
    ptrs = struct.unpack("<64Q", raw)
    row = []
    for i, p in enumerate(ptrs):
        if not p:
            continue
        try:
            cpu = rd(p, 0x40)
        except OSError:
            continue
        if len(cpu) < 0x24:
            continue
        eax, ecx, edx, ebx, esp, ebp, esi, edi, eip = struct.unpack("<9I", cpu[:36])
        if TEXT_LO <= eip < TEXT_HI:
            hist[eip] += 1
            seq[i].append(eip)
            row.append("%d:%08x/eax%08x/esp%08x" % (i, eip, eax, esp))
    samples += 1
    if row:
        print("%6.1fs %s" % (time.time() - t0, " ".join(row)), flush=True)
    time.sleep(step)

print("\n== amostras=%d  eips distintos=%d" % (samples, len(hist)))
for eip, n in hist.most_common(25):
    print("  %08x  %5d  (%.1f%%)" % (eip, n, 100.0 * n / max(samples, 1)))
print("\n== sequencias por thread:")
for i, s in sorted(seq.items()):
    print("  cpu#%d n=%d: %s%s" % (i, len(s), " ".join("%06x" % e for e in s[:40]), " ..." if len(s) > 40 else ""))
