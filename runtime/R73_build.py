#!/usr/bin/env python3
"""R73_build.py -- monta os datagramas de teste a partir do DESMONTE dos handlers
e imprime a tabela bit->campo de cada um (formato do R70/R72).

Handlers (guest 0x82xxxx, ver R73_EVIDENCIA.md secao 1):
  tipo 5  -> 0x82c1e2 : readBits(32) -> 0x59da6e (=readString: 16 bits len + len*8)
  tipo 7  -> 0x82b9e3 : 0x84931f (6+6+32) + readBits(1) + readBits(32)
  tipo 8  -> 0x82c354 : 0x84931f (6+6+32) + readBits(1) + readBits(32) + readBits(32)
  tipo 15 -> 0x82baa1 : 0x84931f (6+6+32) e o resto do datagrama vira payload
  header comum (0x8492e9): readBits(4)=tipo + readBits(8)=hdr
Tudo LSB-first, igual ao writer 0x813f05 / reader 0x58ece1 ja medidos no R70.

Uso: R73_build.py <seq15> [--json saida.json]
"""
import json
import sys


def pack(fields):
    out = bytearray()
    bit = 0
    tbl = []
    for name, val, n in fields:
        tbl.append((bit, n, name, val))
        for i in range(n):
            if bit % 8 == 0:
                out.append(0)
            out[-1] |= ((val >> i) & 1) << (bit % 8)
            bit += 1
    return bytes(out), bit, tbl


def dump(tag, fields):
    data, nbits, tbl = pack(fields)
    print("=== %s  (%d bits = %d bytes)" % (tag, nbits, len(data)))
    print("  %-8s %-5s %-26s %s" % ("bit", "n", "campo", "valor"))
    for bit, n, name, val in tbl:
        if name.startswith("text"):
            show = "'%s'" % val if isinstance(val, str) else "0x%x" % val
            v = val.encode() if isinstance(val, str) else b""
            print("  %-8s %-5d %-26s %s" % ("%d..%d" % (bit, bit + n - 1), n, name, show))
            for i, ch in enumerate(v):
                print("  %-8s %-5d %-26s '%s' = 0x%02x" % ("%d..%d" % (bit + i * 8, bit + i * 8 + 7), 8, "  char[%d]" % i, chr(ch), ch))
            continue
        print("  %-8s %-5d %-26s 0x%x" % ("%d..%d" % (bit, bit + n - 1), n, name, val))
    print("  hex: %s" % data.hex(" "))
    return data


def strfield(name, s, maxlen=0xFFFF):
    b = s.encode()
    return [(name + ".len", len(b), 16)] + [(name + "[%d]" % i, c, 8) for i, c in enumerate(b)]


seq15 = int(sys.argv[1], 0) if len(sys.argv) > 1 else 1
out = {}

# tipo 5: codigo 32 bits + string 16+len*8 ; sem resposta no fio (medido)
f5 = [("type", 5, 4), ("hdr", 1, 8), ("code", 0x0000002A, 32)] + strfield("text5", "R73-T5")
out["t5"] = dump("tipo 5 (status/reason)", f5).hex()

# tipo 7: header sequenciado + flag de ack + nonce 32 bits ; deve gerar tipo 8
f7 = [("type", 7, 4), ("hdr", 1, 8),
      ("ack6", 0, 6), ("seq6", 0, 6), ("bitmap32", 0, 32),
      ("ack_valid", 0, 1), ("nonce", 0x11223344, 32)]
out["t7"] = dump("tipo 7 (ping/ack)", f7).hex()

# tipo 7 com ack valido (flag=1) para medir o contador de ack (0x82b47a)
f7b = [("type", 7, 4), ("hdr", 1, 8),
       ("ack6", 1, 6), ("seq6", 0, 6), ("bitmap32", 0, 32),
       ("ack_valid", 1, 1), ("nonce", 0x55667788, 32)]
out["t7ack"] = dump("tipo 7 com ack_valid=1", f7b).hex()

# tipo 15: header sequenciado + payload byte-alinhado depois de 56 bits (=7 bytes)
f15 = [("type", 15, 4), ("hdr", 1, 8),
       ("seq6", seq15 & 0x3F, 6), ("ack6", 0, 6), ("bitmap32", 0, 32)]
d15, nb15, _ = pack(f15)
assert nb15 == 56, nb15
payload = b"R73-T15"
out["t15"] = (d15 + payload).hex()
print("=== tipo 15 (dado sequenciado)  (%d bits header + %d bytes payload = %d bytes)"
      % (nb15, len(payload), len(d15 + payload)))
print("  bit 0..3   type        0xf")
print("  bit 4..11  hdr         0x1")
print("  bit 12..17 seq6        0x%x   (comparado com [adapter+0x4c])" % (seq15 & 0x3F))
print("  bit 18..23 ack6        0x0")
print("  bit 24..55 bitmap32    0x0")
print("  bit 56..   payload     %r (offset de byte = 56/8 = 7 -> [nc+0xc4])" % payload)
print("  hex: %s" % (d15 + payload).hex(" "))

if "--json" in sys.argv:
    path = sys.argv[sys.argv.index("--json") + 1]
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    print("json -> %s" % path)
