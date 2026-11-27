#!/usr/bin/env python3
"""R73 server: aceita o connect (tipo 1) -> manda accept (tipo 2) e depois injeta
uma sequencia DECLARADA de datagramas, sem responder a mais nada.

Motivo (card t_54f5d2d9): com o pump do NetClient liftado (R72), o switch de
0x82c55c trata tipo 5 -> 0x82c1e2, 7 -> 0x82b9e3, 8 -> 0x82c354, 15 -> 0x82baa1.
Aqui a gente injeta esses tipos com corpo montado a partir do DESMONTE e mede o
que o cliente faz (resposta no fio + estado do objeto).

Uso: R73_server.py <port> <secs> <sid> [delay:hex ...]
     hex = datagrama cru em hex ("a5..." = bytes ja montados por R73_build.py)
"""
import socket, sys, time

port = int(sys.argv[1]) if len(sys.argv) > 1 else 18567
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 100.0
sid = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x5A
probes = []
for spec in sys.argv[4:]:
    d, h = spec.split(":", 1)
    probes.append((float(d), bytes.fromhex(h.replace(" ", ""))))


def bits(payload, start, n):
    v = 0
    for i in range(n):
        v |= ((payload[(start + i) // 8] >> ((start + i) % 8)) & 1) << i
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
    return pack([(2, 4), (1, 8), (sid & 0xFF, 8), (0, 32), (0, 1)])


s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("0.0.0.0", port))
s.settimeout(0.2)
t0 = time.time()
n = 0
peer = None
sched = []
probes_done = False
print("listening udp/%d secs=%.0f sid=0x%02x probes=%d" % (port, secs, sid, len(probes)), flush=True)

while time.time() - t0 < secs:
    try:
        data, addr = s.recvfrom(4096)
    except socket.timeout:
        data = None
    if data is not None:
        n += 1
        print("RX #%d from %s:%d len=%d t=+%.1fs" % (n, addr[0], addr[1], len(data), time.time() - t0), flush=True)
        for i in range(0, len(data), 16):
            print("  %04x: %s" % (i, " ".join("%02x" % b for b in data[i:i + 16])), flush=True)
        with open("/tmp/R73_dgram_%d.bin" % n, "wb") as f:
            f.write(data)
        if len(data) >= 2 and bits(data, 0, 4) == 1:
            peer = addr
            a = accept(sid)
            s.sendto(a, addr)
            print("  -> accept type=2 %d bytes %s" % (len(a), a.hex(" ")), flush=True)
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
            print("  -> PROBE %d bytes %s to %s:%d t=+%.1fs" %
                  (len(h), h.hex(" "), peer[0], peer[1], time.time() - t0), flush=True)
print("total %d datagram(s)" % n, flush=True)
