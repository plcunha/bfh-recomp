#!/usr/bin/env python3
"""Probe: what speaks to 18567?  Listens UDP+TCP on 18567 and logs every packet."""
import socket, struct, time, select, sys, os

log = open('/tmp/probe18567.log', 'a', buffering=1)
t0 = time.time()
def L(*a):
    log.write("%7.3f %s\n" % (time.time() - t0, " ".join(str(x) for x in a)))

u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
u.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
u.bind(('0.0.0.0', 18567))
t = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
t.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
t.bind(('0.0.0.0', 18567))
t.listen(8)
L("listening udp+tcp 18567")
end = time.time() + float(sys.argv[1] if len(sys.argv) > 1 else 120)

while time.time() < end:
    r, _, _ = select.select([u, t], [], [], 1.0)
    for s in r:
        if s is u:
            d, a = u.recvfrom(4096)
            L("UDP", a, len(d), d[:64].hex())
        else:
            c, a = t.accept()
            L("TCP", a)
            c.settimeout(2)
            try:
                d = c.recv(4096)
                L("TCP", a, len(d), d[:64].hex())
            except Exception as e:
                L("TCP", a, "recv", e)
            c.close()
L("done")
