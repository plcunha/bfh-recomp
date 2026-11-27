#!/usr/bin/env python3
"""R71: prova programatica do card t_29368737 (MSVCR90!strncpy_s no win32.c).

Entradas:
  <log>        rodada do R70_reply.sh com NCMSG=1 STRNCPYDBG=1
  <dgram.bin>  os 78 B que o bridge mandou (gravados por ele)
  [selftest]   opcional: log da rodada com STRNCPYSELFTEST=1

Verifica, sem olhar no olho:
  1. o import e' MSVCR90.dll!strncpy_s idx=341, nargs=0 (__cdecl) -- medido no
     dispatcher, nao deduzido do nome;
  2. as TRES copias do montador 0x82b82f (0x82b867 / 0x82b888 / 0x82b8df)
     passam pelo handler novo e recebem o conteudo real das fontes;
  3. campo #1 (4 B, bits 77..108) e campo #2 (32 B, bits 109..364) comecam em
     00 (as duas fontes std::string medidas sao vazias), e campo #3 (32 B, bits
     365..620) carrega "mods/bfheroes" -- a string das settings que alimenta a
     terceira copia.  Nenhum dos tres e' mais lixo de pilha e1/e0/8c;
  4. os bytes de cada bloco no PACOTE sao byte-a-byte os do local do frame
     (bloco1 == campo #2, bloco2 == campo #3), i.e. o que foi copiado e' o que
     foi para o fio;
  5. framing intacto: tipo 1, hdr 1, magic 0x1002 em 12..43, 621 bits -> 78 B.
"""
import re
import sys


def bit(data, i):
    return (data[i // 8] >> (i % 8)) & 1


def ubits(data, start, n):
    v = 0
    for i in range(n):
        v |= bit(data, start + i) << i
    return v


def bbytes(data, start, n):
    """n bytes, cada um 8 bits LSB-first -- a ordem do writer 0x813f05."""
    return bytes(ubits(data, start + i * 8, 8) for i in range(n))


def hexs(b):
    return " ".join("%02x" % x for x in b)


def parse_block(log, tag, nbytes=32):
    """Os bytes do dump `[nc] <tag> buf=... len=N` das linhas 0000:/0010:."""
    lines = log.splitlines()
    for i, ln in enumerate(lines):
        if "[nc]" in ln and tag in ln and "buf=" in ln:
            out = bytearray()
            for ln2 in lines[i + 1:i + 8]:
                m = re.match(r"\[nc\]\s+([0-9a-f]{4}): ((?:[0-9a-f]{2} ?)+)", ln2)
                if not m:
                    break
                out += bytes(int(x, 16) for x in m.group(2).split())
                if len(out) >= nbytes:
                    return bytes(out[:nbytes])
    return None


CALL_RE = re.compile(
    r"\[strncpy_s\] import idx=(\d+) dst=0x([0-9a-f]{8}) dstsz=(\d+) src=0x([0-9a-f]{8})"
    r" count=(\d+) -> (\d+) dst:((?: [0-9a-f]{2})*)"
    r" \(from 0x([0-9a-f]{8})\)")


def main():
    logp, binp = sys.argv[1], sys.argv[2]
    selfp = sys.argv[3] if len(sys.argv) > 3 else None
    log = open(logp, errors="replace").read()
    data = open(binp, "rb").read()
    fails = []

    def check(name, ok, detail=""):
        print("  [%s] %s%s" % ("OK" if ok else "FAIL", name, ("  " + detail) if detail else ""))
        if not ok:
            fails.append(name)

    print("log %s / dgram %s (%d B)" % (logp, binp, len(data)))

    calls = [dict(zip(("idx", "dst", "dstsz", "src", "count", "ret", "dsthex", "site"),
                      m.groups())) for m in CALL_RE.finditer(log)]
    print("  chamadas do handler: %d" % len(calls))
    for c in calls:
        print("    idx=%s site=0x%s dst=0x%s dstsz=%s src=0x%s count=%s -> %s dst:%s"
              % (c["idx"], c["site"], c["dst"], c["dstsz"], c["src"],
                 c["count"], c["ret"], c["dsthex"]))

    # 1. identidade do import
    if selfp:
        st = open(selfp, errors="replace").read()
        m = re.search(r"\[strncpy_s\] import MSVCR90\.dll!strncpy_s idx=(\d+) nargs=(-?\d+)", st)
        check("dispatcher: MSVCR90.dll!strncpy_s idx=341 nargs=0",
              bool(m) and m.group(1) == "341" and m.group(2) == "0",
              m.group(0) if m else "linha ausente em %s" % selfp)
    check("as tres chamadas vem do import idx=341",
          bool(calls) and all(c["idx"] == "341" for c in calls),
          "ids=" + ",".join(c["idx"] for c in calls))

    # 2. as tres copias
    check("tres copias do montador 0x82b82f passam pelo handler", len(calls) == 3)
    check("sites das tres copias dentro do montador 0x82b82f..0x82b9ad e distintos",
          len(calls) == 3
          and len({c["site"] for c in calls}) == 3
          and all(0x0082b82f <= int(c["site"], 16) < 0x0082b9ad for c in calls),
          ",".join(c["site"] for c in calls))
    check("as tres retornam 0", bool(calls) and all(c["ret"] == "0" for c in calls))

    # 3. campos do datagrama
    magic = ubits(data, 12, 32)
    typ = ubits(data, 0, 4)
    hdr = ubits(data, 4, 8)
    f1 = bbytes(data, 77, 4)
    f2 = bbytes(data, 109, 32)
    f3 = bbytes(data, 365, 32)
    check("framing tipo 1 / hdr 1 / magic 0x1002 (12..43)",
          typ == 1 and hdr == 1 and magic == 0x1002,
          "tipo=%d hdr=%d magic=0x%08x" % (typ, hdr, magic))
    check("campo #1 (4 B) comeca em 00", f1[0] == 0, hexs(f1))
    check("campo #2 (32 B) comeca em 00", f2[0] == 0, hexs(f2[:8]) + " ...")
    check("campo #3 (32 B) = \"mods/bfheroes\"", f3.startswith(b"mods/bfheroes\x00"), hexs(f3[:16]))
    check("campo #1 nao e' mais o 02 do lixo", f1[0] != 0x02, hexs(f1))
    check("campo #2 nao tem mais cabecalho de pilha e0 ea fe 05",
          f2[:4] != bytes([0xE0, 0xEA, 0xFE, 0x05]), hexs(f2[:4]))
    check("campo #3 nao e' mais lixo 8c ec fe 05",
          f3[:4] != bytes([0x8C, 0xEC, 0xFE, 0x05]), hexs(f3[:4]))

    # 4. pacote == frame (a copia chegou ao fio)
    b1 = parse_block(log, "bloco1")
    b2 = parse_block(log, "bloco2")
    a3 = parse_block(log, "arg3dword", 4)
    check("bloco1(frame ebp-0x50) == campo #2 do pacote", b1 is not None and b1 == f2)
    check("bloco2(frame ebp-0x30) == campo #3 do pacote", b2 is not None and b2 == f3)
    check("arg3dword(frame ebp-0x58) == campo #1 do pacote", a3 is not None and a3 == f1)

    # 5. o destino da copia comeca com o conteudo da fonte
    by_dst = {c["dst"]: c for c in calls}
    c1 = by_dst.get("05feea9c")          # ebp-0x50 <- arg2 (string vazia)
    c2 = by_dst.get("05feea94")          # ebp-0x58 (4 B) <- arg3 (string vazia)
    c3 = by_dst.get("05feeabc")          # ebp-0x30 <- "mods/bfheroes"
    check("ebp-0x50 copiado com dst[0]=00", bool(c1) and c1["dsthex"].split()[0] == "00")
    check("ebp-0x58 copiado com dst[0]=00", bool(c2) and c2["dsthex"].split()[0] == "00")
    check("ebp-0x30 copiado comecando em 6d 6f (\"mo\")",
          bool(c3) and c3["dsthex"].split()[:2] == ["6d", "6f"])

    print("\nRESULTADO: %s (%d falhas)" % ("PASS" if not fails else "FAIL", len(fails)))
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main())
