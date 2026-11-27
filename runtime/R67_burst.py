#!/usr/bin/env python3
import socket, time
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.settimeout(0.5)
bits = "0000" + "0001" + "0000000000000001"      # HELLO class 0, flags 1, seq 1
bits += "0" * ((-len(bits)) % 8)
pkt = bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))
assert len(pkt) == 3, pkt
t0 = time.time()
n = 200
for i in range(n):
    s.sendto(pkt, ("127.0.0.1", 18567))
got = 0
uniq = set()
while True:
    try:
        d, a = s.recvfrom(2048)
        got += 1
        uniq.add(d.hex())
    except socket.timeout:
        break
dt = time.time() - t0
print("rajada: %d HELLO (%s) -> %d respostas (%d distintas) em %.2f s" % (n, pkt.hex(), got, len(uniq), dt))
