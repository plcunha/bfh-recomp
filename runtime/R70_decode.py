#!/usr/bin/env python3
"""R70: decodifica um datagrama do NetClient do BFH no framing MEDIDO.

Bit stream LSB-first: bit i do pacote = bit (i%8) do byte i/8.

Cabecalho (12 bits, lido por 0x8492e9 em 0x82c14d):
    4  bits  tipo   (1 = connect request do cliente; 2 = accept; 3 = reject)
    8  bits  id     (do cabecalho; o cliente manda 1 no connect)
Tipo 1 (connect request, 78 bytes, montado em 0x82b82f):
    32 bits  magic 0x00001002
    32 bits  [NetClient+0xa8]
    1  bit   arg1 (booleano; medido 1)
    32 bits  strncpy_s #1  (dst=ebp-0x58, 4 bytes)  -> lixo no HLE atual
    256 bits strncpy_s #2  (dst=ebp-0x50, 32 bytes) -> lixo no HLE atual
    256 bits strncpy_s #3  (dst=ebp-0x30, 32 bytes) -> lixo no HLE atual
Tipo 2 (accept, 53 bits = 7 bytes, lido em 0x82bec6):
    8  bits  id de sessao   -> [NetClient+0xa4] (o cliente devolve no tipo 4)
    32 bits  timestamp
    1  bit   flag
Tipo 3 (reject): so o cabecalho.
Tipo 4 (o cliente manda depois do accept, 12 bits = 2 bytes, 0x82b363):
    4 bits tipo=4 + 8 bits id de sessao (o mesmo que o servidor mandou).
"""
import sys

p = open(sys.argv[1], "rb").read() if len(sys.argv) > 1 else bytes.fromhex(
    "11 20 00 01 00 00 60 18 a5 51 00 00 e9 10 5c dd bf 00 d6 0a 17 82 63 dd bf a0 03 5c 11 00 f4 da "
    "0c 00 00 00 00 00 20 60 e0 01 70 36 16 82 91 dd bf 00 d6 0a 17 42 00 00 e9 f0 0f 00 20 00 00 00 "
    "00 00 00 00 00 00 00 00 00 e0 4d 62 50 07".replace(" ", ""))


def val(start, n):
    v = 0
    for i in range(n):
        v |= ((p[(start + i) // 8] >> ((start + i) % 8)) & 1) << i
    return v


def raw(start, n):
    out = bytearray()
    for k in range(0, n, 8):
        out.append(val(start + k, min(8, n - k)))
    return bytes(out)


print("datagrama: %d bytes (%d bits)" % (len(p), len(p) * 8))
typ = val(0, 4)
print("tipo = %d   hdr_id = %d" % (typ, val(4, 8)))
if typ != 1:
    print("(nao e' connect request; so o cabecalho de 12 bits)")
    sys.exit(0)
fields = [("magic", 12, 32), ("[NetClient+0xa8]", 44, 32), ("arg1 bit", 76, 1),
          ("strncpy_s #1 (4 B)", 77, 32), ("strncpy_s #2 (32 B)", 109, 256),
          ("strncpy_s #3 (32 B)", 365, 256)]
for name, off, n in fields:
    v = val(off, n)
    print("%-22s bits %3d..%3d" % (name, off, off + n - 1), end="")
    if n <= 32:
        print("  = 0x%0*x (%d)" % (n // 4, v, v))
    else:
        print("  = %s" % raw(off, n).hex(" "))
print("bits usados = 621 -> %d bytes" % ((621 + 7) // 8))
