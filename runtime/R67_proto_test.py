#!/usr/bin/env python3
"""R67 protocol client: speaks NPP/1 to the BFH engine transport on 18567.

NPP/1 frame (MSB-first bit stream):
    4 bits class | 4 bits flags | 16 bits seq      (HELLO/RESPONSE/DATA/...)
  HELLO    -> CHALLENGE: 4b class=1, 4b flags=1, 32b challenge, 16b session
  RESPONSE -> (32b challenge, 32b client key) -> ACK: 4b class=4, 4b flags=0, 16b session
  DATA     -> flags bit0=1 -> ACK: 4b class=4, 4b flags=0, 16b seq
Everything else is expected to get no answer.
"""
import socket, sys, time, struct

HOST, PORT = "127.0.0.1", 18567
OUT = []

def log(s):
    OUT.append(s)
    print(s, flush=True)

def bits_pack(fields):
    bits = ""
    for n, v in fields:
        bits += format(v & ((1 << n) - 1), "0%db" % n)
    bits += "0" * ((-len(bits)) % 8)
    return bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))

def bits_read(data, fields):
    bits = "".join(format(b, "08b") for b in data)
    out, pos = [], 0
    for n in fields:
        if pos + n > len(bits):
            raise ValueError("short")
        out.append(int(bits[pos:pos + n], 2))
        pos += n
    return out

def hello(seq=1):      return bits_pack([(4, 0), (4, 1), (16, seq)])
def response(ch, key, seq=2): return bits_pack([(4, 2), (4, 1), (16, seq), (32, ch), (32, key)])
def data(seq, flags=1): return bits_pack([(4, 3), (4, flags), (16, seq)])
def bye(seq=9):        return bits_pack([(4, 5), (4, 0), (16, seq)])

def new_sock():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(3.0)
    return s

def recv(s):
    d, a = s.recvfrom(2048)
    return d, a

def parse_hdr(d):
    cls, flags, seq = bits_read(d, [4, 4, 16])
    return cls, flags, seq

def case(name, ok, detail=""):
    log(("PASS " if ok else "FAIL ") + name + ("  " + detail if detail else ""))
    return ok

def main():
    results = []
    t0 = time.time()

    # ---- 1. HELLO -> CHALLENGE
    s = new_sock()
    s.sendto(hello(1), (HOST, PORT))
    d, a = recv(s)
    cls, flags, seq = parse_hdr(d)
    ch = sess = None
    if cls == 1 and len(d) >= 8:
        ch, sess = bits_read(d, [4, 4, 16, 32, 16])[3:5]
    results.append(case("1 HELLO -> CHALLENGE", cls == 1 and flags == 1 and len(d) == 9,
                        "reply=%s cls=%d flags=%d challenge=0x%08x sess=%d" %
                        (d.hex(), cls, flags, ch or 0, sess or 0)))

    # ---- 2. RESPONSE with that challenge -> ACK(session)
    s.sendto(response(ch, 0x11223344, 2), (HOST, PORT))
    d, _ = recv(s)
    cls, flags, seq, v = bits_read(d, [4, 4, 16, 16])
    results.append(case("2 RESPONSE -> ACK(sess)", cls == 4 and v == sess,
                        "reply=%s cls=%d val=0x%04x (sess 0x%04x)" % (d.hex(), cls, v, sess or 0)))

    # ---- 3. DATA after established -> ACK(seq)
    s.sendto(data(0x0042, 1), (HOST, PORT))
    d, _ = recv(s)
    cls, flags, seq, v = bits_read(d, [4, 4, 16, 16])
    results.append(case("3 DATA -> ACK(seq)", cls == 4 and v == 0x42, "reply=%s val=0x%04x" % (d.hex(), v)))

    # ---- 4. duplicate HELLO from a NEW peer keeps the same session/challenge
    s4 = new_sock()
    s4.sendto(hello(1), (HOST, PORT))
    d1, _ = recv(s4)
    f1 = bits_read(d1, [4, 4, 16, 32, 16])
    s4.sendto(hello(2), (HOST, PORT))
    d2, _ = recv(s4)
    f2 = bits_read(d2, [4, 4, 16, 32, 16])
    results.append(case("4 HELLO repetido (peer novo) = mesma sessao/challenge",
                        f1[3] == f2[3] and f1[4] == f2[4],
                        "challenge %08x/%08x sess %d/%d" % (f1[3], f2[3], f1[4], f2[4])))

    # ---- 5. RESPONSE with a wrong challenge on a fresh peer -> silence
    s2 = new_sock()
    s2.settimeout(2.0)
    s2.sendto(hello(1), (HOST, PORT))
    d, _ = recv(s2)
    ch2 = bits_read(d, [4, 4, 16, 32, 16])[3]
    s2.sendto(response(ch2 ^ 0xDEADBEEF, 1, 2), (HOST, PORT))
    try:
        extra = s2.recvfrom(2048)
        results.append(case("5 challenge errado -> sem resposta", False, "recebeu %r" % (extra[0].hex(),)))
    except socket.timeout:
        results.append(case("5 challenge errado -> sem resposta", True, "timeout (silencio)"))

    # ---- 6. garbage shorter than the header -> silence, server alive
    s3 = new_sock(); s3.settimeout(2.0)
    s3.sendto(b"\x7f", (HOST, PORT))
    try:
        extra = s3.recvfrom(2048)
        results.append(case("6 datagrama curto -> sem resposta", False, "recebeu %r" % (extra[0].hex(),)))
    except socket.timeout:
        results.append(case("6 datagrama curto -> sem resposta", True, "timeout (silencio)"))

    # ---- 7. unknown class -> silence
    s3.sendto(bits_pack([(4, 9), (4, 1), (16, 3)]), (HOST, PORT))
    try:
        extra = s3.recvfrom(2048)
        results.append(case("7 classe desconhecida -> sem resposta", False, "recebeu %r" % (extra[0].hex(),)))
    except socket.timeout:
        results.append(case("7 classe desconhecida -> sem resposta", True, "timeout (silencio)"))

    # ---- 8. three peers: independent sessions, right destination
    peers = []
    for i in range(3):
        p = new_sock()
        p.sendto(hello(0x100 + i), (HOST, PORT))
        d, _ = recv(p)
        peers.append((p, bits_read(d, [4, 4, 16, 32, 16])[4], d))
    sess_ids = [x[1] for x in peers]
    results.append(case("8 tres peers, sessoes distintas", len(set(sess_ids)) == 3,
                        "sessoes=%s" % sess_ids))
    # each peer responds with its own challenge -> its own ACK
    ok8 = True
    for p, sid, dch in peers:
        chp = bits_read(dch, [4, 4, 16, 32, 16])[3]
        p.sendto(response(chp, 0x55, 3), (HOST, PORT))
        da, _ = recv(p)
        clsa, _, _, va = bits_read(da, [4, 4, 16, 16])
        ok8 = ok8 and clsa == 4 and va == sid
    results.append(case("8b ACK na porta certa para cada peer", ok8))

    # ---- 9. BYE closes the peer: a following DATA gets no ACK
    s.sendto(bye(9), (HOST, PORT))
    time.sleep(0.2)
    s.settimeout(2.0)
    s.sendto(data(0x51, 1), (HOST, PORT))
    try:
        extra = s.recvfrom(2048)
        results.append(case("9 BYE fecha o peer (DATA sem ACK)", False, "recebeu %r" % (extra[0].hex(),)))
    except socket.timeout:
        results.append(case("9 BYE fecha o peer (DATA sem ACK)", True, "timeout (silencio)"))

    dt = time.time() - t0
    log("RESUMO: %d/%d PASS em %.2f s" % (sum(1 for r in results if r), len(results), dt))
    log("VEREDITO: " + ("PROTOCOLO OK" if all(results) else "PROTOCOLO FALHOU"))
    return 0 if all(results) else 1

if __name__ == "__main__":
    try:
        sys.exit(main())
    finally:
        open("/tmp/R67_proto_test.txt", "w").write("\n".join(OUT) + "\n")
