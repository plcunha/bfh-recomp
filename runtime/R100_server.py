#!/usr/bin/env python3
"""R85 protocol server: conduz o handshake GM (system messages) depois do host hello.

Diferença em relação ao R83_server.py: o R83 mandava UM accept bit-packed de 7 B.
Aqui o framing é o medido nos handlers (R85, decodificado do lift):

  pacote  = [type+0x80] + corpo, TUDO byte-aligned (o leitor 0x8c23ca lê 1..8 BYTES)

  i8   0x8c2c8f -> lê 1 byte e soma 0x80     (wire = v+0x80)
  i16  0x8c27de -> lê 2 bytes e soma -0x8000 (wire = v+0x8000)
  u16  0x8c27b5 -> lê 2 bytes raw
  bool 0x8c2c6e -> lê 1 byte, ==1
  i32  0x8c2836 -> lê 4 bytes e soma 0x80000000 (wire = v-0x80000000; zeros => 0x80000000)
  u64  0x8c289f -> lê 8 bytes raw
  str  0x8c2c94 -> i32 len + len bytes
  blob 0x8c2ceb -> i32 len + len bytes (com limite)

Uso: R85_server.py <port> <secs> <sid> [delay:hex ...]
Env:
  ACCEPT=hello|old   (default hello) corpo do accept = host hello completo (tipo 2)
  ACCEPTROSTER=<n>   (default 1)     valor de conn+0x218 (nº de roster elements)
  SCRIPT="d:type:hex,..."            script GM extra DEPOIS do accept
  SENDACCEPT=<n>     (default 1)     quantas vezes mandar o accept
  REACCEPT=<n>       (default 0)     repete o accept em cada datagrama de tipo 1
  ACCEPTDELAY=<f>    (default 0)     atraso antes do 1º accept
  GMSTART="d,d,…"    (default off)  manda GM type=0x12 ("Game Start Received",
                                    wire 0x92, corpo vazio) nesses instantes
                                    depois do ACCEPT: tira o cliente do lobby
                                    e o poe na tela in-game (card t_4489ed5d)
"""
import os
import socket
import struct
import sys
import time

port = int(sys.argv[1]) if len(sys.argv) > 1 else 18567
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 100.0
sid = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x5A
probes = []
for spec in sys.argv[4:]:
    d, h = spec.split(":", 1)
    probes.append((float(d), bytes.fromhex(h.replace(" ", ""))))

accept_mode = os.environ.get("ACCEPT", "hello")
accept_roster = int(os.environ.get("ACCEPTROSTER", "1"), 0)
send_accept = int(os.environ.get("SENDACCEPT", "1"), 0)
reaccept = int(os.environ.get("REACCEPT", "0"), 0)
accept_delay = float(os.environ.get("ACCEPTDELAY", "0") or 0)
tag = os.environ.get("TAG", "R85")
script_env = os.environ.get("SCRIPT", "")
script = []
for spec in [s for s in script_env.split(",") if s.strip()]:
    d, t, h = spec.split(":", 2)
    script.append((float(d), int(t, 0), bytes.fromhex(h.replace(" ", ""))))

# NPP (o handshake do NetClient): o CHALLENGE de 9 B que o SERVIDOR DO PROPRIO JOGO
# mandou no R83_A2 (`11 00 00 9e 51 be 94 69 36`).  NPPSEND=1 manda esse datagrama
# para TODAS as portas de origem que nao sejam a do transporte (a do NetClient).
npp_chal = bytes.fromhex(os.environ.get("NPPCHAL", "").replace(" ", "")) if os.environ.get("NPPCHAL") else b""
npp_send = int(os.environ.get("NPPSEND", "0") or 0)
npp_times = [float(x) for x in (os.environ.get("NPPTIMES", "1.5,4.0,6.5").split(",")) if x.strip()]

# NPPAUTO=1: responde o handshake do NetClient (NPP) ao proprio jogo.
# Formato medido no parser do cliente (0x8492e9 le 4 bits de classe + 8 de
# flags; 0x82bec6 le 8+32+1 bits do CHALLENGE; 0x82b2d8 le 32+1 bits do ACCEPT):
#   classe 1 = CHALLENGE   -> o cliente responde com a classe 3 (RESPONSE)
#   classe 2 = ACCEPT      -> o connect completa
def _packbits(vals):
    """vals = [(nbits, value), ...] empacotados MSB-first (0x8139bb)."""
    acc = 0
    n = 0
    for nb, v in vals:
        acc = (acc << nb) | (int(v) & ((1 << nb) - 1))
        n += nb
    pad = (-n) % 8
    acc <<= pad
    n += pad
    return acc.to_bytes(n // 8, "big")


def _packbits_lsb(vals):
    """vals = [(nbits, value), ...] empacotados LSB-FIRST (leitor 0x8139bb).

    MEDIDO (R98): 0x8139bb le `(byte >> off) | (seguinte << (8-off))` mascarado
    com (1<<n)-1 -- os bits sao consumidos do MENOS significativo do 1o byte.
    Logo a CLASSE (4 bits) e' o NIBBLE BAIXO do primeiro byte: 0x2X -> classe 0,
    0x0X com X=2 -> classe 2.  O R86 tinha assumido MSB-first (0x2X -> 2) e por
    isso o CHALLENGE nunca era despachado.
    """
    acc = 0
    pos = 0
    for nb, v in vals:
        acc |= (int(v) & ((1 << nb) - 1)) << pos
        pos += nb
    return acc.to_bytes((pos + 7) // 8, "little")


def npp_challenge_lsb(cls=2, ver=4, timing=0x01234567, resetbit=0):
    """CHALLENGE com o MINIMO de bits do handler (medido): o classificador
    0x8492e9 ja' consome 4+8 bits e 0x82bec6 le 8+32+1 a partir do bit 12 ->
    53 bits no total.  _packbits_lsb fecha em byte (45 bits = 6 B) e o handler
    falha na ultima leitura e devolve 6 (medido na R98C: bits=48, ret=6).
    Entao o pacote tem de ter ATE 7 bytes (>=53 bits)."""
    pk = _packbits_lsb([(4, cls), (8, ver), (32, timing), (1, resetbit)])
    while len(pk) * 8 < 53:
        pk += b"\x00"
    return pk


def npp_accept_lsb(cls=3, value=0, key=None):
    if key is None:
        return _packbits_lsb([(4, cls), (32, value), (1, 0)])
    return _packbits_lsb([(4, cls), (32, value), (1, 1), (256, key)])


def npp_accept(value=0x12345678, key=None):
    bits = [(4, 2), (32, value), (1, 0)]
    if key is not None:
        bits = [(4, 2), (32, value), (1, 1), (256, key)]
    return _packbits(bits)


def npp_accept3(value=0x12345678):
    """ACCEPT do NPP: classe 3 (0x82b2d8).  Classe = NIBBLE BAIXO do 1o byte
    (leitor LSB-first 0x8139bb): 4 + 32 + 1 = 37 bits -> 5 B."""
    return npp_accept_lsb(3, value)


npp_st = {}
# (card t_51ab1fc5) R100: quem manda o 78 B do connect DUAS vezes sao dois
# sockets do mesmo cliente.  A ORDEM e' deterministica (medido R98D):
#   1o  = o socket do TRANSPORTE do conn8  -- e' por ele que o DISPATCH GM le;
#   2o  = a PONTE do NetClient (nc_send_hook) -- e' por ela que o recv do STEP le.
# Mandar o CHALLENGE para os DOIS punha uma copia na FILA GM, que o dispatch lia
# como "TYPE 0xc2" (0x42|0x80) e descartava -- atropelando o roteiro GM.
# Aqui: ACCEPT+SCRIPT para o 1o, CHALLENGE so' para o 2o (e para o 1o apenas se
# ele for o unico, com atraso, como fallback).
npp_ports = []


def npp_class(d):
    return d[0] & 0xF if d else -1


npp_chals = [bytes.fromhex(x.replace(" ", "")) for x in
             (os.environ.get("NPPCHALS", "").split(",") if os.environ.get("NPPCHALS") else []) if x.strip()]
npp_chal_i = 0
npp_auto = int(os.environ.get("NPPAUTO", "0") or 0)
npp_noacc = int(os.environ.get("NPPNOACC", "0") or 0)
# ACCEPT3=1 (default OFF): responde a classe 4 com o ACCEPT classe 3.  Medido
# (R110A/R111A/R114A): NAO para o laco do "74 xx", e como o 1o byte e' 0x83 o
# dispatch GM o le como TIPO 3 ("roster element") -- deixe OFF.
ACCEPT3 = int(os.environ.get("ACCEPT3", "0") or 0)
if os.environ.get("NPPCHALC"):
    npp_chal = npp_challenge_lsb(int(os.environ["NPPCHALC"], 0),
                                int(os.environ.get("NPPCHALVER", "4"), 0),
                                int(os.environ.get("NPPCHALT", "0x01234567"), 0),
                                int(os.environ.get("NPPCHALRESET", "0"), 0))
    print("[npp] CHALLENGE gerado LSB-first: cls=%s ver=%s -> %s"
          % (os.environ["NPPCHALC"], os.environ.get("NPPCHALVER", "4"),
             npp_chal.hex(" ")), flush=True)
npp_accept_val = int(os.environ.get("NPPACCEPTV", "0x12345678"), 0)



# ---------------------------------------------------------------- encoding ----
# MEDIDO (R85A): o leitor 0x8c23ca monta o valor com o 1o BYTE nos bits ALTOS
# (case 3 = byte0<<24, case 2 = byte1<<16, ...) => os campos multi-byte vao em
# BIG-ENDIAN. Prova: i32 00 00 00 80 leu 0x80000080 (log: "player -2147483520").
def i8(v):
    return bytes([(int(v) + 0x80) & 0xFF])


def i16(v):
    return struct.pack(">H", (int(v) + 0x8000) & 0xFFFF)


def u16(v):
    return struct.pack(">H", int(v) & 0xFFFF)


def i32(v):
    return struct.pack(">I", (int(v) - 0x80000000) & 0xFFFFFFFF)


def u64(v):
    return struct.pack(">Q", int(v) & 0xFFFFFFFFFFFFFFFF)


def gm(t, body=b""):
    return bytes([(t + 0x80) & 0xFF]) + body


MAPA = int(os.environ.get("MAPA", "0"), 0)
MAPB = int(os.environ.get("MAPB", "0"), 0)


def hello_body(roster=1, name=b""):
    """Corpo do tipo 2 (host hello) na ordem EXATA dos leitores de 0x8ec298:
       i16, str, i16, i8, i8, i8, u16, 4 bool, i8, bool, u64, u16 [bool [record]]"""
    b = b""
    b += i16(0)                     # [ebp-0x10] (ignorado pelo handler)
    b += i32(len(name)) + name      # conn+0x19  (nome do host, max 0x80)
    b += i16(0)                     # [ebp-0x14] (ignorado)
    b += i8(0)                      # conn+0xa0
    b += i8(0)                      # conn+0x220
    b += i8(0)                      # conn+0xa8
    b += u16(0)                     # conn+0xac
    b += bytes([0, 0, 0, 0])        # conn+0xb8/+0xb0/+0xb1/+0xb2 (bools)
    b += i8(0)                      # conn+0xb4
    b += bytes([0])                 # conn+0xb9 (bool)
    # 0x8e5690: 2x (u16 + bool) = bloco de mapa.  O handler do hello usa a SOMA
    # dos dois u16 como numero de jogadores: [ebp-0x18] = [conn+0x1f0]+[conn+0x1f4]
    # e so' com ela > 0 ele chama o pool_init 0x8ea462(conn+0x178, n, 0, 0) --
    # sem isso o pool de players fica com capacidade 0 e o tipo 3 escreve num
    # player NULO (medido no R86A/R87A).
    b += u16(MAPA) + bytes([0])
    b += u16(MAPB) + bytes([0])
    b += u64(0)                     # [ebp-0x24] (guid do host)
    b += u16(roster)                # conn+0x218 (nº de roster elements)
    b += bytes([0])                 # bool opcional: só lido se vt[0x1c]() > 0
    return b


def accept(sid_):
    if accept_mode == "old":
        # o accept provado do R83 (7 B): wire 0x82 A0 05 00 00 00 00
        return bytes([0x82, 0xA0, 0x05, 0x00, 0x00, 0x00, 0x00])
    # ACCEPTNAME=<str> (card t_66db0ab8): o campo string do tipo 2 vai para
    # conn+0x19 ("nome do host").  Testado com o nome do mapa para ver se e' por
    # ele que o cliente escolhe Levels/<nome>/client.zip.
    return gm(2, hello_body(accept_roster, os.environ.get("ACCEPTNAME", "").encode()))


def hx(data, n=48):
    return " ".join("%02x" % b for b in data[:n]) + (" ..." if len(data) > n else "")


# ------------------------------------------------------------------ server ----
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("0.0.0.0", port))
s.settimeout(0.2)
t0 = time.time()
n = 0
accepted = 0
peer = None
ports = set()
conn_socks = []      # (card t_66db0ab8) ordem dos sockets que mandaram o connect
sched = []
probes_done = False
acc = accept(sid)
print("listening udp/%d secs=%.0f sid=0x%02x accept=%s(%d B) script=%d probes=%d"
      % (port, secs, sid, accept_mode, len(acc), len(script), len(probes)), flush=True)
print("  ACCEPT %s" % hx(acc), flush=True)
for d, t, h in script:
    print("  SCRIPT +%.1fs type=%d %d B %s" % (d, t, len(h) + 1, hx(gm(t, h))), flush=True)

while time.time() - t0 < secs:
    try:
        data, addr = s.recvfrom(4096)
    except socket.timeout:
        data = None
    if data is not None:
        n += 1
        typ = data[0] & 0x0F if data else -1
        print("RX #%d from %s:%d len=%d low-nibble=%d t=+%.1fs | %s"
              % (n, addr[0], addr[1], len(data), typ, time.time() - t0, hx(data)), flush=True)
        # (card t_66db0ab8) teto de 200 arquivos: uma rodada com laco (750k
        # datagramas) encheu o /tmp de arquivos e o `rm` estourou o argv.
        if n <= 200:
            with open("/tmp/%s_dgram_%d.bin" % (tag, n), "wb") as f:
                f.write(data)
        if peer is None:
            peer = addr
        ports.add(addr)
        # (R98) A condicao antiga era `addr != peer`: o 78 B do connect sai do
        # socket da PONTE (g_nc_fd) e ele costuma ser justamente o `peer` (1o
        # datagrama da rodada), entao o CHALLENGE nunca era respondido ao port
        # certo.  Agora falamos NPP com QUALQUER port que mande datagrama com
        # cara de connect (len >= 70 ou classe 0/1).
        if npp_auto and peer is not None:
            c = npp_class(data)
            print("  [nppauto] datagrama do NetClient %s:%d len=%d classe=%d"
                  % (addr[0], addr[1], len(data), c), flush=True)
            # O parser do CLIENTE (0x82c162) trata 4 bits de classe assim:
            #   classe 2 -> 0x82bec6 (CHALLENGE)   classe 3 -> 0x82b2d8 (ACCEPT)
            # (a comparacao e' `dec eax; dec eax; je` = 2 e `dec; je` = 3).
            # Depois de mandar o CHALLENGE, o proximo datagrama daquele port
            # recebe o ACCEPT de classe 3.
            if len(data) >= 70:
                if addr not in npp_ports:
                    npp_ports.append(addr)
                    print("  [nppauto] porta de connect #%d = %s:%d"
                          % (len(npp_ports), addr[0], addr[1]), flush=True)
            idx = npp_ports.index(addr) if addr in npp_ports else -1
            if idx == 0:
                # 1o socket = transporte (GM).  Nada de NPP aqui.
                pass
            elif npp_noacc and npp_st.get(addr, 0) >= 1:
                print("  [nppauto] NPPNOACC: sem ACCEPT classe 3", flush=True)
            elif npp_st.get(addr, 0) >= 1:
                acc2 = npp_accept3(npp_accept_val)
                sched.append((time.time() + 0.05, acc2, "NPP ACCEPT3(auto)", addr))
                npp_st[addr] = 2
                print("  [nppauto] ACCEPT classe 3 %d B %s" % (len(acc2), hx(acc2)), flush=True)
            elif idx >= 1 and (c in (0, 1) or len(data) == 78):
                # NPPCHALS="hex,hex,...": rotaciona variantes de CHALLENGE para
                # descobrir a ordem de bits que o parser do cliente aceita.
                ch = npp_chal
                if npp_chals:
                    ch = npp_chals[npp_chal_i % len(npp_chals)]
                    npp_chal_i += 1
                sched.append((time.time() + 0.05, ch, "NPP CHALLENGE classe 2(auto)", addr))
                if os.environ.get("NPPPEER") and peer is not None:
                    # o HLE entrega o SEND do jogo e o RECV do NetClient pelo MESMO
                    # socket (g_nc_fd): o port de origem do datagrama de SEND e' o
                    # mesmo que o recv do step escuta.
                    sched.append((time.time() + 0.05, ch, "NPP CHALLENGE classe 2(peer)", peer))
                npp_st[addr] = 1
                print("  [nppauto] CHALLENGE classe 2 %d B %s" % (len(ch), hx(ch)), flush=True)
        # (card t_66db0ab8) HANDSHAKE POR SOCKET -- medido (R100A: 1 chamada de
        # connect, eax=0).  O cliente abre DOIS sockets e manda o MESMO connect
        # de 78 B nos dois:
        #   socket #1 = TRANSPORTE -- o dispatch GM le por ele e espera o ACCEPT
        #               (tipo 2, 37 B) -> "GM: Received host hello." (0x8ec298);
        #   socket #2 = PONTE do NetClient -- o step 0x82bfa5 faz o recv AQUI
        #               (a5=0x1388=5000 ms) e so' sai de eax=0x12 ("enviou e o
        #               recv estourou o tempo") quando chega o CHALLENGE de
        #               classe 2 (7 B): o parser 0x8492e9 le 4 bits de classe + 8
        #               de flags, ve class=2/flags=4, entra em 0x82bec6
        #               (CHALLENGE) -> respondedor 0x82b363 manda "74 26" (2 B)
        #               -> 0x82bfa5 devolve 0.
        # Responder so' o 1o socket (comportamento antigo) deixa o 2o mudo: o
        # connect repete o 78 B a cada ~3 s e termina em eax=4 (orçamento).
        if len(data) >= 70 and (data[0] & 0x0F) == 1 and addr not in conn_socks:
            conn_socks.append(addr)
            ksock = len(conn_socks)
            if ksock == 1 and send_accept > 0:
                accepted += 1
                sched.append((time.time() + accept_delay, acc, "ACCEPT(socket#1)", addr))
                print("  -> socket#1 (transporte/GM) %s:%d: ACCEPT %d B agendado (t=+%.1fs)"
                      % (addr[0], addr[1], len(acc), accept_delay), flush=True)
                for d, t, h in script:
                    sched.append((time.time() + d, gm(t, h), "GM type=%d" % t, addr))
                # (card t_4489ed5d) GMSTART="t1,t2,..." manda GM type=0x12
                # ("Game Start Received", handler 0x8e72a0 -> sub_008e54d9) nos
                # instantes dados (segundos depois do ACCEPT).  MEDIDO: o
                # cliente sai do lobby e entra em IN-GAME (opcoes/scoreboard
                # "Ingame/Scoreboard/Optionbar/*.tga") e responde com 1 byte
                # 0x81.  NAO carrega o mundo 3D por si so (draws ficam 16).
                if os.environ.get("GMSTART"):
                    for s in os.environ["GMSTART"].split(","):
                        if s.strip():
                            sched.append((time.time() + float(s), gm(0x12, b""),
                                          "GM GameStart(0x12)", addr))
                if npp_send and npp_chal:
                    # dst=None -> resolvido no envio: TODAS as portas != a do transporte
                    for d in npp_times:
                        sched.append((time.time() + d, npp_chal, "NPP CHALLENGE", None))
                    for kk in range(1, 4):
                        sched.append((time.time() + npp_times[0] + 2.5 * kk, npp_chal,
                                      "NPP CHALLENGE(retry)", None))
            else:
                ch = npp_chal
                if npp_chals:
                    ch = npp_chals[npp_chal_i % len(npp_chals)]
                    npp_chal_i += 1
                if not ch:
                    ch = npp_challenge_lsb(2, 4, 0x01234567, 0)
                sched.append((time.time() + 0.02, ch,
                              "NPP CHALLENGE classe 2(socket#%d)" % ksock, addr))
                print("  -> socket#%d (ponte/NetClient) %s:%d: CHALLENGE classe 2 %d B %s"
                      % (ksock, addr[0], addr[1], len(ch), hx(ch)), flush=True)
            npp_st[addr] = 1        # CHALLENGE agendado: espera a resposta classe 4
        # (card t_66db0ab8) RESPOSTA AO CHALLENGE -> ACCEPT de classe 3.
        # O cliente responde o CHALLENGE com 2 B de classe 4 ("74 xx"); o proximo
        # passo do NPP e' o ACCEPT (classe 3, 0x82b2d8).  Sem ele o cliente fica
        # num meio-estado em que o netcode geral re-parseia o CHALLENGE para
        # sempre (laco de ~7k datagramas/s).
        if ACCEPT3 and npp_st.get(addr, 0) == 1 and (data[0] & 0x0F) == 4:
            acc3 = npp_accept3(npp_accept_val)
            sched.append((time.time() + 0.02, acc3, "NPP ACCEPT3 classe 3(socket)", addr))
            npp_st[addr] = 2
            print("  -> %s:%d respondeu o CHALLENGE (classe 4): ACCEPT3 classe 3 %d B %s"
                  % (addr[0], addr[1], len(acc3), hx(acc3)), flush=True)
    now = time.time()
    for item in sorted(sched, key=lambda x: x[0]):
        when, h, what, dst = item
        if now >= when:
            sched.remove(item)
            if peer is None:
                continue
            alvos = [dst] if dst is not None else [pa for pa in ports if pa != peer]
            if not alvos and peer is not None and os.environ.get("NPPPEER"):
                alvos = [peer]        # o HLE entrega SEND e RECV do jogo pelo MESMO socket
            for pa in alvos:
                s.sendto(h, pa)
                print("  -> %s %d B -> %s:%d t=+%.1fs | %s"
                      % (what, len(h), pa[0], pa[1], time.time() - t0, hx(h)), flush=True)
print("total %d datagram(s), accept enviado %d" % (n, accepted), flush=True)
