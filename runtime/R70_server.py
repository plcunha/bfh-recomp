#!/usr/bin/env python3
"""R70 server: responde no dialeto do NetClient do BFH.

Framing medido (R70_EVIDENCIA.md) — bit stream LSB-first
(bit i do pacote = bit (i%8) do byte i/8):

  cabecalho (lido por 0x8492e9 em 0x82c14d):
    4 bits  tipo    (1 = cliente pede connect; 2 = servidor aceita; 3 = ?)
    8 bits  id      (do cabecalho; o cliente manda 1 no connect)
  corpo do tipo 2 (lido por 0x82bec6):
    8  bits -> [NetClient+0xa4] (id de sessao; e' o que o cliente devolve
                no tipo 4 que ele manda em 0x82b363)
    32 bits -> "timestamp" do servidor (ebx; vira delta de tempo do cliente)
    1  bit  -> flag (1 dispara 0x8a7071/0x8a7112)
  total do tipo 2 = 53 bits = 7 bytes.  Se o reader passar do fim do
  datagrama ele marca erro (+0x20) e o handler devolve 6 (0x82bf1b).
"""
import socket, sys, time

port = int(sys.argv[1]) if len(sys.argv) > 1 else 18567
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 100.0
sid  = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x5A
mode = sys.argv[4] if len(sys.argv) > 4 else "accept"
ts   = int(sys.argv[5], 0) if len(sys.argv) > 5 else 0
hdr  = int(sys.argv[6], 0) if len(sys.argv) > 6 else 1
flag = int(sys.argv[7], 0) if len(sys.argv) > 7 else 0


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
s.settimeout(1.0)
t0 = time.time()
n = 0
print("listening udp/%d mode=%s sid=0x%02x hdr=0x%02x ts=0x%x flag=%u"
      % (port, mode, sid & 0xFF, hdr & 0xFF, ts, flag), flush=True)
while time.time() - t0 < secs:
    try:
        data, addr = s.recvfrom(4096)
    except socket.timeout:
        continue
    n += 1
    print("RX #%d from %s:%d len=%d" % (n, addr[0], addr[1], len(data)), flush=True)
    for i in range(0, len(data), 16):
        print("  %04x: %s" % (i, " ".join("%02x" % b for b in data[i:i + 16])), flush=True)
    with open("/tmp/R70_dgram_%d.bin" % n, "wb") as f:
        f.write(data)
    r = reply_for(data)
    if r:
        s.sendto(r, addr)
        print("  -> sent %d bytes to %s:%d" % (len(r), addr[0], addr[1]), flush=True)
print("total %d datagram(s)" % n, flush=True)
