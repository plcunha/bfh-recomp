#!/usr/bin/env python3
"""R73_run.py <tag> -- rodada completa: servidor com probes declarados, cliente
com NCDBG/NCSEND, e snapshots da memoria guest em tempos fixos.

env:
  PROBES=/tmp/R73_probes.json   (default)
  SCHED="6:t5,14:t7,24:t15"     delay(segundos depois do accept):chave do json
  SNAP="9,18,28"                tempos (s desde o start do cliente) dos snapshots
  DUR=55                        duracao do cliente (timeout)
  NCWAIT=0                      knob extra do runtime
"""
import json
import os
import re
import subprocess
import sys
import time

GAME = "/root/bfh-work/poc/game"
RT = "/root/bfh-work/bfh-runtime"
tag = sys.argv[1] if len(sys.argv) > 1 else "run1"
dur = int(os.environ.get("DUR", "55"))
probes_path = os.environ.get("PROBES", "/tmp/R73_probes.json")
sched_spec = os.environ.get("SCHED", "6:t5,14:t7,24:t15")
snaps = [float(x) for x in os.environ.get("SNAP", "9,18,28").split(",") if x.strip()]
extra_env = os.environ.get("EXTRA_ENV", "")

probes = json.load(open(probes_path))
sched = []
for item in sched_spec.split(","):
    if not item.strip():
        continue
    d, k = item.split(":", 1)
    sched.append("%s:%s" % (d, probes[k]))

log = "/tmp/R73_%s_client.log" % tag
cap = "/tmp/R73_%s.pcap" % tag
srvlog = "/tmp/R73_%s_server.log" % tag
state = "/tmp/R73_%s_state.txt" % tag

subprocess.run(["pkill", "-9", "-x", "exe"], check=False)
time.sleep(1)
for f in (log, cap, srvlog, state):
    try:
        os.unlink(f)
    except FileNotFoundError:
        pass

tcp = subprocess.Popen(["tcpdump", "-i", "lo", "-n", "-s0", "-w", cap, "udp port 18567"],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
srv = subprocess.Popen(["nice", "-n", "19", "python3", RT + "/R73_server.py", "18567", str(dur + 40),
                        "0x5A"] + sched, stdout=open(srvlog, "w"), stderr=subprocess.STDOUT)
time.sleep(2)

env = dict(os.environ)
env["BFH_CMDLINE"] = "bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero"
env["FORCEJOIN"] = "1"
env["FORCEJOIN_AT"] = "400"
env["NCDBG"] = "1"
env["NCSEND"] = "3"
if extra_env:
    for kv in extra_env.split():
        k, _, v = kv.partition("=")
        env[k] = v

t0 = time.time()
cli = subprocess.Popen(["nice", "-n", "19", "timeout", str(dur), "/tmp/bfh-crt", "./bfheroes.exe"],
                       cwd=GAME, env=env, stdout=open(log, "w"), stderr=subprocess.STDOUT)
time.sleep(3)
try:
    real = int(subprocess.check_output(["pgrep", "-P", str(cli.pid)]).split()[0])
except Exception:
    real = None


def grep_ptr(pat, txt):
    m = re.search(pat, txt)
    return int(m.group(1), 16) if m else None


def gread(addr, n):
    """bytes da memoria guest do processo vivo (via R73_guest.py)"""
    out = subprocess.run(["nice", "-n", "19", "python3", RT + "/R73_guest.py", str(real), hex(addr), str(n)],
                         capture_output=True, text=True).stdout
    data = bytearray()
    for line in out.splitlines():
        if not line.startswith("  +"):
            continue
        hexpart = line.split(":", 1)[1].split("|")[0].split()
        data += bytes(int(h, 16) for h in hexpart)
    return bytes(data)


def gread32(addr):
    b = gread(addr, 4)
    return int.from_bytes(b, "little") if len(b) == 4 else 0


def dump_state(why):
    try:
        txt = open(log, errors="replace").read()
    except FileNotFoundError:
        return
    nc = grep_ptr(r"\+0x1c agora=(0x[0-9a-f]+)", txt)
    adp = grep_ptr(r"#1 ENTRADA 0x82bfa5 self=(0x[0-9a-f]+)", txt)
    adp2 = grep_ptr(r"adapter=(0x[0-9a-f]+)", txt)
    adp = adp2 or adp
    with open(state, "a") as f:
        f.write("\n##### SNAPSHOT %s  t=+%.1fs  pid=%s nc=%s adapter=%s\n" %
                (why, time.time() - t0, real, hex(nc) if nc else None, hex(adp) if adp else None))
    if not (real and nc and adp):
        with open(state, "a") as f:
            f.write("(sem nc/adapter ainda)\n")
        return
    ranges = [
        ("NetClient+0x00", nc, 0x20),
        ("NetClient+0x0c0", nc + 0xc0, 0x20),
        ("NetClient+0x130", nc + 0x130, 0x20),
        ("NetClient+0x100", nc + 0x100, 0x24),
        ("adapter+0x40", adp + 0x40, 0x30),
        ("adapter+0x60", adp + 0x60, 0x20),
        ("adapter+0x90", adp + 0x90, 0x20),
        ("adapter+0xa0", adp + 0xa0, 0x20),
    ]
    # vtable do NetClient e o slot +0x38 (o "step" chamado pelo laco)
    vt = gread32(nc)
    if vt:
        ranges.append(("vtable+0x30", vt + 0x30, 0x10))
    # fila de eventos do adapter ([adapter+0x3c]) e o anel de entradas (0x18 B cada)
    q = gread32(adp + 0x3c)
    if q:
        ranges.append(("queue_hdr", q, 0x20))
        store = gread32(q + 0xc)
        if store:
            ranges.append(("queue_ring", store, 0x60))
    for name, a, n in ranges:
        out = subprocess.run(["nice", "-n", "19", "python3", RT + "/R73_guest.py", str(real), hex(a), str(n)],
                             capture_output=True, text=True)
        with open(state, "a") as f:
            f.write("--- %s (0x%x, %d B)\n%s\n" % (name, a, n, out.stdout.strip() or out.stderr.strip()))
    if os.environ.get("SAMPLE", "1") != "0":
        out = subprocess.run(["nice", "-n", "19", "python3", RT + "/R72_sample.py", str(real), "2", "100"],
                             capture_output=True, text=True)
        rg = subprocess.run(["nice", "-n", "19", "python3", RT + "/R73_regs.py", str(real), "1"],
                            capture_output=True, text=True)
        rows = [l for l in out.stdout.splitlines() if re.match(r"^\s*[0-9.]+s ", l)]
        tail = [l for l in out.stdout.strip().splitlines() if not re.match(r"^\s*[0-9.]+s ", l)][-6:]
        with open(state, "a") as f:
            f.write("--- eip (amostrador R72, 2s) rows=%d\n" % len(rows))
            if rows:
                f.write("    " + rows[0] + "\n    " + rows[-1] + "\n")
            f.write("\n".join(tail) + "\n")
            f.write("--- regs:\n" + rg.stdout.strip() + "\n")


for s in snaps:
    now = time.time() - t0
    if s > now:
        time.sleep(s - now)
    dump_state("t=%.0f" % s)

cli.wait()
with open(state, "a") as f:
    f.write("\n##### cliente saiu exit=%s\n" % cli.returncode)
subprocess.run(["pkill", "-9", "-x", "exe"], check=False)
time.sleep(1)
tcp.terminate()
srv.terminate()
try:
    tcp.wait(3)
    srv.wait(3)
except Exception:
    pass

print("== client log: %s\nexport ==" % log, cli.returncode)
txt = open(log, errors="replace").read()
print("RX entregues ao jogo: %d" % len(re.findall(r"\[nc\] RX", txt)))
print("SEND no fio: %d" % len(re.findall(r"\[nc\] BUFFERSEND|\[nc\] send buf=", txt)))
print("\n== linhas [nc] relevantes ==")
for line in txt.splitlines():
    if re.search(r"\[nc\] (RX|rx buf|SEND|send buf|  [0-9a-f]{4}:|BRIDGE|RECVPUMP)", line):
        print(line)
for pat in (r"connect ->", r"join ->", r"\[thread\]", r"\[missing\]"):
    hits = [l for l in txt.splitlines() if re.search(pat, l)]
    print("\n== %s (%d)" % (pat, len(hits)))
    for l in hits[:8]:
        print("  " + l)
print("\n== servidor (%s) ==" % srvlog)
print(open(srvlog, errors="replace").read())
print("\n== pcap ==")
print(subprocess.run(["tcpdump", "-r", cap, "-nn"], capture_output=True, text=True).stdout)
print("\n== state: %s" % state)
