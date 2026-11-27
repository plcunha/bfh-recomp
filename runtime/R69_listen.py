#!/usr/bin/env python3
"""R69 listener with echo: hand the client's datagram back (same bytes) so the
engine's own recv path (0x82c110 -> addr->vt+0xc) is exercised with real data."""
import socket, sys, time

port = int(sys.argv[1]) if len(sys.argv) > 1 else 18567
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 100.0
echo = len(sys.argv) > 3 and sys.argv[3] == "echo"
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("0.0.0.0", port))
s.settimeout(1.0)
t0 = time.time()
n = 0
print("listening udp/%d echo=%s" % (port, echo), flush=True)
while time.time() - t0 < secs:
    try:
        data, addr = s.recvfrom(4096)
    except socket.timeout:
        continue
    n += 1
    print("RX #%d from %s:%d len=%d" % (n, addr[0], addr[1], len(data)), flush=True)
    for i in range(0, len(data), 16):
        print("  %04x: %s" % (i, " ".join("%02x" % b for b in data[i:i+16])), flush=True)
    with open("/tmp/R69_dgram_%d.bin" % n, "wb") as f:
        f.write(data)
    if echo:
        s.sendto(data, addr)
        print("  -> echoed %d bytes back" % len(data), flush=True)
print("total %d datagram(s)" % n, flush=True)
