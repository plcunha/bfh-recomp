#!/usr/bin/env python3
"""R74_probe.py <tag> -- roda o cliente (FORCEJOIN) contra o servidor e le, na
memoria guest viva, os globais do subsistema de rede em tempos fixos:
    0x11fc820..0x11fc844  (flags + driver 0x250 + canal + transporte)
    0x11fcce0            (o singleton do transporte que 0x8b0ef5 devolve)

Uso: R74_probe.py <tag> [--snaps 8,16,26] [--dur 32] [--env K=V ...]
"""
import os
import re
import subprocess
import sys
import time

RT = "/root/bfh-work/bfh-runtime"
GAME = "/root/bfh-work/poc/game"
BIN = "/tmp/bfh-crt"

tag = sys.argv[1] if len(sys.argv) > 1 else "g1"
args = sys.argv[2:]
snaps = [8.0, 16.0, 26.0]
dur = 32
extra = {}
i = 0
while i < len(args):
    if args[i] == "--snaps":
        snaps = [float(x) for x in args[i + 1].split(",") if x.strip()]
        i += 2
    elif args[i] == "--dur":
        dur = int(args[i + 1]); i += 2
    elif args[i] == "--env":
        k, _, v = args[i + 1].partition("=")
        extra[k] = v
        i += 2
    else:
        i += 1

LOG = "/tmp/R74_%s_client.log" % tag
SRV = "/tmp/R74_%s_server.log" % tag
OUT = "/tmp/R74_%s_state.txt" % tag
for f in (LOG, SRV, OUT):
    open(f, "w").close()

CAP = "/tmp/R74_%s.pcap" % tag
subprocess.run(["pkill", "-9", "-x", "exe"], check=False)
time.sleep(1)
tcp = subprocess.Popen(["tcpdump", "-i", "lo", "-n", "-s0", "-w", CAP, "udp port 18567"],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
srv = subprocess.Popen(["nice", "-n", "19", "python3", RT + "/R73_server.py",
                        "18567", str(dur + 30), "0x5A"],
                       stdout=open(SRV, "w"), stderr=subprocess.STDOUT)
time.sleep(2)

env = dict(os.environ)
env["BFH_CMDLINE"] = env.get("BFH_CMDLINE",
                            "bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero")
env["FORCEJOIN"] = env.get("FORCEJOIN", "1")
env["FORCEJOIN_AT"] = env.get("FORCEJOIN_AT", "400")
env["NCDBG"] = env.get("NCDBG", "0")
env.update(extra)
t0 = time.time()
cli = subprocess.Popen(["nice", "-n", "19", "timeout", str(dur), BIN, "./bfheroes.exe"],
                       cwd=GAME, env=env, stdout=open(LOG, "w"), stderr=subprocess.STDOUT)
time.sleep(3)
try:
    real = int(subprocess.check_output(["pgrep", "-P", str(cli.pid)]).split()[0])
except Exception:
    real = None


def gread(addr, n=4):
    out = subprocess.run(["nice", "-n", "19", "python3", RT + "/R73_guest.py",
                          str(real), hex(addr), str(n)],
                         capture_output=True, text=True).stdout
    data = bytearray()
    for line in out.splitlines():
        if not line.startswith("  +"):
            continue
        hexpart = line.split(":", 1)[1].split("|")[0].split()
        data += bytes(int(h, 16) for h in hexpart)
    return bytes(data)


def snap(label):
    lines = ["##### %s t=+%.1f pid=%s" % (label, time.time() - t0, real)]
    for a in (0x11fc820, 0x11fc824, 0x11fc828, 0x11fc82c, 0x11fc830,
              0x11fc834, 0x11fcce0, 0x11fcce4, 0x11fcce8, 0x11fccec):
        b = gread(a, 4)
        lines.append("  [0x%08x] = %s" % (a, b[::-1].hex() if len(b) == 4 else "?"))
    # vtable do transporte (se existir) e os 8 primeiros slots
    tr = gread(0x11fcce0, 4)
    if len(tr) == 4:
        p = int.from_bytes(tr, "little")
        lines.append("  transporte = 0x%08x" % p)
        if p:
            vt = gread(p, 4)
            v = int.from_bytes(vt, "little") if len(vt) == 4 else 0
            lines.append("  vt = 0x%08x" % v)
            if v:
                slots = gread(v, 0x40)
                lines.append("  vt[0..0x3c] = " + " ".join(slots[x:x + 4][::-1].hex()
                                                           for x in range(0, len(slots), 4)))
            obj = gread(p, 0x754)
            lines.append("  == transporte: dwords que parecem ponteiro ==")
            for off in range(0, len(obj) - 3, 4):
                v2 = int.from_bytes(obj[off:off + 4], "little")
                if 0x10000000 <= v2 < 0x20000000 or 0xe00000 <= v2 < 0xef0000:
                    lines.append("    transporte+%03x = 0x%08x" % (off, v2))
    ch = gread(0x11fc824, 4)
    if len(ch) == 4:
        q = int.from_bytes(ch, "little")
        lines.append("  canal = 0x%08x" % q)
        if q:
            cvt = gread(q, 4)
            cv = int.from_bytes(cvt, "little") if len(cvt) == 4 else 0
            lines.append("  canal vt = 0x%08x" % cv)
            cob = gread(q, 0x40)
            lines.append("  canal+000: " + " ".join(cob[x:x + 4][::-1].hex()
                                                    for x in range(0, len(cob), 4)))
    # tabelas de servico do ServiceHub (A em +0x6c x17, B em +0xb0 x7) e o
    # objeto de B[2] (= +0xb8), que e' quem o send do cliente (0x787765) usa
    trp = gread(0x11fcce0, 4)
    if len(trp) == 4:
        tp = int.from_bytes(trp, "little")
        if tp:
            tab = gread(tp + 0x6c, 0x60)
            if len(tab) == 0x60:
                lines.append("  A[0..16] = " + " ".join(tab[x:x + 4][::-1].hex()
                                                        for x in range(0, 0x44, 4)))
                lines.append("  B[0..6]  = " + " ".join(tab[0x44 + x:0x48 + x][::-1].hex()
                                                        for x in range(0, 0x1c, 4)))
                b2 = int.from_bytes(tab[0x44 + 8:0x44 + 12], "little")
                lines.append("  B[2] = 0x%08x" % b2)
                if 0x10000000 <= b2 < 0x20000000:
                    o = gread(b2, 0x80)
                    vt2 = int.from_bytes(o[0:4], "little")
                    lines.append("  B[2] vt = 0x%08x" % vt2)
                    for off in range(0, len(o), 0x10):
                        chunk = o[off:off + 0x10]
                        lines.append("  B[2]+%03x: %s" % (
                            off, " ".join(chunk[x:x + 4][::-1].hex()
                                          for x in range(0, len(chunk), 4))))
                    if 0xe00000 <= vt2 < 0xef0000:
                        vts = gread(vt2, 0x60)
                        lines.append("  B[2] vt[0..0x5c] = " + " ".join(
                            vts[x:x + 4][::-1].hex() for x in range(0, len(vts), 4)))
    txt = "\n".join(lines)
    print(txt)
    with open(OUT, "a") as f:
        f.write(txt + "\n")


for s in snaps:
    now = time.time() - t0
    if s > now:
        time.sleep(s - now)
    snap("t=%.0f" % s)
cli.wait()
with open(OUT, "a") as f:
    f.write("cliente saiu exit=%s\n" % cli.returncode)
subprocess.run(["pkill", "-9", "-x", "exe"], check=False)
time.sleep(1)
srv.terminate()
time.sleep(1)
tcp.terminate()
try:
    tcp.wait(3)
except Exception:
    pass
print("== pcap ==")
print(subprocess.run(["tcpdump", "-r", CAP, "-nn"], capture_output=True, text=True).stdout)
print("== server ==")
print(open(SRV, errors="replace").read())
txt = open(LOG, errors="replace").read()
print("== [nc] no cliente: %d linhas, [forcejoin]: %d, [netinit]: %d, [net]: %d"
      % (len(re.findall(r"\[nc\]", txt)), len(re.findall(r"\[forcejoin\]", txt)),
         len(re.findall(r"\[netinit\]", txt)), len(re.findall(r"\[net\]", txt))))
for line in txt.splitlines():
    if re.search(r"\[netinit\]|\[net\]", line):
        print("   " + line)
for pat in (r"\[nc\] #1 ENTRADA", r"\[nc\] #1 SAIDA", r"\[thread\] start", r"\[nc\] SEND",
            r"\[nc\] RX", r"\[missing\]"):
    hits = [l for l in txt.splitlines() if re.search(pat, l)]
    print("-- %s (%d)" % (pat, len(hits)))
    for l in hits[:3]:
        print("   " + l)
