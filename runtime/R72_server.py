#!/usr/bin/env python3
"""R72 server: R70_server + injecao POSTERIOR ao accept.

Por que existe (card t_f2ad6cc9): com a thread do NetClient (entry 0x82c2b9)
liftada, o pump do cliente faz recv no slot vt+0x10 do objeto de endereco
(0x787a10, flag=0) -- um ponto de entrada DIFERENTE do recv do step do connect
(0x787a22, flag=1).  Sem dado novo, o step devolve 8 ("sem dados") e o laco
dorme 3 s.  Este servidor manda um datagrama DEPOIS do accept, para medir o que
o pump faz quando o dado chega: o tipo e' lido do bit stream em [nc+0xc0] e o
switch do step (0x82c55c, em 0x82c71a) trata 2 -> 0x82bec6, 5 -> 0x82c1e2,
7 -> 0x82b9e3, 8 -> 0x82c354.

Uso: R72_server.py [port] [secs] [sid] [mode] [ts] [hdr] [flag]
                   [postdelay] [posthex] [postgap] [postn]

posthex e' o datagrama cru em hex ("12a00500000000" = accept de novo).
Vazio = sem injecao (comportamento do R70).
"""
import socket, sys, time

port = int(sys.argv[1]) if len(sys.argv) > 1 else 18567
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 100.0
sid = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x5A
mode = sys.argv[4] if len(sys.argv) > 4 else "accept"
ts = int(sys.argv[5], 0) if len(sys.argv) > 5 else 0
hdr = int(sys.argv[6], 0) if len(sys.argv) > 6 else 1
flag = int(sys.argv[7], 0) if len(sys.argv) > 7 else 0
postdelay = float(sys.argv[8]) if len(sys.argv) > 8 else 0.0
posthex = sys.argv[9] if len(sys.argv) > 9 else ""
postgap = float(sys.argv[10]) if len(sys.argv) > 10 else 5.0
postn = int(sys.argv[11]) if len(sys.argv) > 11 else 1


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


def reply_for(data):
    if len(data) < 2:
        print("  short datagram, no reply", flush=True)
        return None
    typ = bits(data, 0, 4)
    hid = bits(data, 4, 8)
    print("  parsed: type=%d hdr_id=0x%02x len=%d" % (typ, hid, len(data)), flush=True)
    if typ == 1 and mode == "accept":
        p = pack([(2, 4), (hdr & 0xFF, 8), (sid & 0xFF, 8),
                  (ts & 0xFFFFFFFF, 32), (flag & 1, 1)])
        print("  -> accept: type=2 hdr=0x%02x sid=0x%02x ts=0x%x flag=%u (%d bytes) %s"
              % (hdr & 0xFF, sid & 0xFF, ts, flag & 1, len(p), p.hex(" ")), flush=True)
        return p
    if typ == 1:
        p = pack([(3, 4), (hdr & 0xFF, 8)])
        print("  -> reject type=3 (%s) %s" % (mode, p.hex(" ")), flush=True)
        return p
    return None


s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("0.0.0.0", port))
s.settimeout(0.2)
t0 = time.time()
n = 0
peer = None
sched = []
print("listening udp/%d mode=%s sid=0x%02x hdr=0x%02x ts=0x%x flag=%u post=%s/%s"
      % (port, mode, sid & 0xFF, hdr & 0xFF, ts, flag,
         (posthex or "-"), ("%.1fs x%d gap %.1fs" % (postdelay, postn, postgap))), flush=True)
while time.time() - t0 < secs:
    try:
        data, addr = s.recvfrom(4096)
    except socket.timeout:
        data = None
    if data is not None:
        n += 1
        print("RX #%d from %s:%d len=%d" % (n, addr[0], addr[1], len(data)), flush=True)
        for i in range(0, len(data), 16):
            print("  %04x: %s" % (i, " ".join("%02x" % b for b in data[i:i + 16])), flush=True)
        with open("/tmp/R72_dgram_%d.bin" % n, "wb") as f:
            f.write(data)
        r = reply_for(data)
        if r:
            s.sendto(r, addr)
            print("  -> sent %d bytes to %s:%d" % (len(r), addr[0], addr[1]), flush=True)
            if peer is None and posthex:
                peer = addr
                for k in range(postn):
                    sched.append((time.time() + postdelay + k * postgap, k + 1))
    now = time.time()
    for item in sorted(sched):
        when, k = item
        if now >= when:
            sched.remove(item)
            p = bytes.fromhex(posthex.replace(" ", ""))
            s.sendto(p, peer)
            print("  -> POST #%d %d bytes %s to %s:%d" % (k, len(p), p.hex(" "), peer[0], peer[1]), flush=True)
print("total %d datagram(s)" % n, flush=True)
