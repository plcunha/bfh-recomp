#!/usr/bin/env python3
"""R83 protocol server: o par do NetClient (dialeto bit-packed) do BFH.

Diferenca em relacao ao R73_server.py: o accept vai com hdr=8, entao o
PRIMEIRO byte e' 0x82 -- o dispatch de pacote de sistema do jogo (0x8e9365)
le o TYPE como byte-0x80 = 2 (o R73 mandava 0x12, que vira 0x92 e e' dropado
como "invalid packet type").

Uso: R83_server.py <port> <secs> <sid> [delay:hex ...]
  ACCEPTHDR=8   (default) -- hdr do accept; 1 = comportamento do R73
  ACCEPTON=1    -- manda accept no 1o datagrama com nibble de tipo 1
  REACCEPT=0    -- nao repete o accept em datagramas de tipo 1 seguintes
"""
import os
import socket
import sys
import time

port = int(sys.argv[1]) if len(sys.argv) > 1 else 18567
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 100.0
sid = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x5A
probes = []
for spec in sys.argv[4:]:
    d, h = spec.split(":", 1)
    probes.append((float(d), bytes.fromhex(h.replace(" ", ""))))

accept_hdr = int(os.environ.get("ACCEPTHDR", "8"), 0)
accept_on = int(os.environ.get("ACCEPTON", "1"), 0)
reaccept = int(os.environ.get("REACCEPT", "0"), 0)
tag = os.environ.get("TAG", "B")


def bits(payload, start, n):
    v = 0
    for i in range(n):
        j = start + i
        if j // 8 >= len(payload):
            return v
        v |= ((payload[j // 8] >> (j % 8)) & 1) << i
    return v


def pack(fields):
    out = bytearray()
    bit = 0
    for val, n in fields:
        for i in range(n):
            if bit % 8 == 0:
                out.append(0)
            out[-1] |= ((val >> i) & 1) << (bit % 8)
            bit += 1
    return bytes(out)


def accept(sid):
    """accept/host-hello (tipo 2).  ACCEPTLEN=<n> completa o corpo com 0x80,
    que os leitores 0x8c2c8f decodificam como 0 (eles somam 0x80 ao byte)."""
    a = bytearray(pack([(2, 4), (accept_hdr & 0xFF, 8), (sid & 0xFF, 8), (0, 32), (0, 1)]))
    want = int(os.environ.get("ACCEPTLEN", "0") or 0)
    while want > 0 and len(a) < want:
        a.append(0x80)
    return bytes(a)


def hx(data, n=32):
    return " ".join("%02x" % b for b in data[:n]) + (" ..." if len(data) > n else "")


s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("0.0.0.0", port))
s.settimeout(0.2)
t0 = time.time()
n = 0
peer = None
sched = []
probes_done = False
print("listening udp/%d secs=%.0f sid=0x%02x hdr=0x%02x probes=%d"
      % (port, secs, sid, accept_hdr, len(probes)), flush=True)

while time.time() - t0 < secs:
    try:
        data, addr = s.recvfrom(4096)
    except socket.timeout:
        data = None
    if data is not None:
        n += 1
        typ = bits(data, 0, 4)
        print("RX #%d from %s:%d len=%d type=%d t=+%.1fs | %s"
              % (n, addr[0], addr[1], len(data), typ, time.time() - t0, hx(data)), flush=True)
        with open("/tmp/R83%s_dgram_%d.bin" % (tag, n), "wb") as f:
            f.write(data)
        if typ == 1 and accept_on and (reaccept or not probes_done):
            peer = addr
            a = accept(sid)
            s.sendto(a, addr)
            print("  -> ACCEPT type=2 (wire 0x%02x) %d bytes %s" % (a[0], len(a), hx(a)), flush=True)
            if not probes_done:
                probes_done = True
                for delay, h in probes:
                    sched.append((time.time() + delay, h))
    now = time.time()
    for item in sorted(sched):
        when, h = item
        if now >= when:
            sched.remove(item)
            if peer is None:
                continue
            s.sendto(h, peer)
            print("  -> PROBE %d bytes %s to %s:%d t=+%.1fs"
                  % (len(h), hx(h), peer[0], peer[1], time.time() - t0), flush=True)
print("total %d datagram(s)" % n, flush=True)
