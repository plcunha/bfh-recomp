#!/usr/bin/env python3
"""R67 fuzz/robustness: random datagrams on 18567, then the protocol must still work."""
import os, random, socket, time

HOST, PORT = "127.0.0.1", 18567
random.seed(0x67)
out = []

def log(s):
    out.append(s); print(s, flush=True)

def bits_pack(fields):
    bits = "".join(format(v & ((1 << n) - 1), "0%db" % n) for n, v in fields)
    bits += "0" * ((-len(bits)) % 8)
    return bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))

def hello(seq=1): return bits_pack([(4, 0), (4, 1), (16, seq)])

socks = []
for i in range(5):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(2.0); s.setblocking(False)
    socks.append(s)

sent = 0
t0 = time.time()
for i in range(600):
    s = socks[i % len(socks)]
    n = random.choice([0, 1, 2, 3, 4, 7, 8, 16, 32, 64])
    # half pure garbage, half with a plausible header and random tail
    if i % 2:
        payload = bytes(random.getrandbits(8) for _ in range(n))
    else:
        payload = bits_pack([(4, random.randrange(16)), (4, random.randrange(16)),
                             (16, random.randrange(65536))]) + bytes(random.getrandbits(8) for _ in range(n))
    try:
        s.sendto(payload, (HOST, PORT)); sent += 1
    except OSError as e:
        log("send falhou: %s" % e); break
time.sleep(1.0)
dt = time.time() - t0
log("fuzz: %d datagramas aleatorios em %.2f s" % (sent, dt))

# drain whatever came back so the next assert is clean
back = 0
for s in socks:
    while True:
        try:
            s.recvfrom(2048); back += 1
        except BlockingIOError:
            break
        except OSError:
            break
log("fuzz: %d respostas (algumas classes aleatorias batem em HELLO/RESPONSE)" % back)

# the server must still answer a valid HELLO
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(5.0)
ok = False
for attempt in range(3):
    s.sendto(hello(0x777), (HOST, PORT))
    try:
        d, a = s.recvfrom(2048)
        bits = "".join(format(b, "08b") for b in d)
        cls = int(bits[0:4], 2); flags = int(bits[4:8], 2)
        ok = (cls == 1 and flags == 1 and len(d) == 9)
        log("pos-fuzz HELLO #%d -> %s cls=%d flags=%d" % (attempt + 1, d.hex(), cls, flags))
        if ok: break
    except socket.timeout:
        log("pos-fuzz HELLO #%d -> timeout" % (attempt + 1))
        time.sleep(1.0)
log("VEREDITO: " + ("VIVO E RESPONDENDO" if ok else "SEM RESPOSTA"))
open("/tmp/R67_fuzz.txt", "w").write("\n".join(out) + "\n")
raise SystemExit(0 if ok else 1)
