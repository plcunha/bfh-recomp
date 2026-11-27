#!/usr/bin/env python3
"""R73_decode.py <kind> <hex> -- decodifica um datagrama do netcode do BFH
(bit stream LSB-first) na tabela bit->campo, a partir do DESMONTE dos handlers.

kinds: t1 t2 t4 t5 t7 t8 t15
"""
import sys

LAYOUT = {
    "t1":  [("type", 4), ("hdr", 8)],
    "t2":  [("type", 4), ("hdr", 8), ("sid", 8), ("ts", 32), ("flag", 1)],
    "t4":  [("type", 4), ("sid", 8)],
    "t5":  [("type", 4), ("hdr", 8), ("code", 32), ("strlen", 16)],
    "t7":  [("type", 4), ("hdr", 8), ("ack6", 6), ("seq6", 6), ("bitmap32", 32),
            ("ack_valid", 1), ("nonce", 32)],
    "t8":  [("type", 4), ("sid", 8), ("ack6", 6), ("seq6", 6), ("bitmap32", 32),
            ("flag", 1), ("echo", 32), ("now", 32)],
    "t15": [("type", 4), ("hdr", 8), ("seq6", 6), ("ack6", 6), ("bitmap32", 32)],
}

kind = sys.argv[1]
data = bytes.fromhex(sys.argv[2].replace(" ", ""))
bit = 0
print("== %s  %d bytes  %s" % (kind, len(data), data.hex(" ")))
print("  %-10s %-4s %s" % ("bits", "n", "campo = valor"))
for name, n in LAYOUT[kind]:
    v = 0
    for i in range(n):
        if bit + i >= len(data) * 8:
            v = None
            break
        v |= ((data[(bit + i) // 8] >> ((bit + i) % 8)) & 1) << i
    print("  %-10s %-4d %s = %s" % ("%d..%d" % (bit, bit + n - 1), n, name,
                                    ("0x%x (%d)" % (v, v)) if v is not None else "TRUNCADO"))
    bit += n
    if name == "strlen" and kind == "t5":
        ln = v or 0
        chars = bytearray()
        for i in range(ln):
            b = 0
            for k in range(8):
                if bit + i * 8 + k < len(data) * 8:
                    b |= ((data[(bit + i * 8 + k) // 8] >> ((bit + i * 8 + k) % 8)) & 1) << k
            chars.append(b)
        print("  %-10s %-4d text = %r" % ("%d..%d" % (bit, bit + ln * 8 - 1), ln * 8, bytes(chars)))
        bit += ln * 8
if kind == "t15":
    off = bit // 8
    print("  %-10s %-4d payload = %r  (offset de byte %d = %d bits/8)" %
          ("%d.." % bit, (len(data) - off) * 8, data[off:], off, bit))
print("  bits usados: %d de %d" % (bit, len(data) * 8))
