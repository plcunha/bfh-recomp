#!/bin/bash
# R83: PAR COMPLETO -- servidor do PROPRIO JOGO (dedicated, NETLISTEN/NETPUMP/NETPROTO)
# + cliente do PROPRIO JOGO (FORCEJOIN + NETINIT/NETCONN/NETOPIMPL/NETTRANSPORT).
# tcpdump no lo:18567 durante tudo. GLDUMP no cliente (gate).
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-A}
SRV_LOG=/tmp/R83_${TAG}_server.log
CLI_LOG=/tmp/R83_${TAG}_client.log
PCAP=/tmp/R83_${TAG}.pcap
MATCH=/tmp/match_${TAG}
CLIT=${CLIT:-120}
SRVT=${SRVT:-200}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1

tcpdump -i lo -n -s0 -U 'udp port 18567' -w "$PCAP" > /tmp/R83_${TAG}_tcp.log 2>&1 &
TCPID=$!
sleep 1

# ---------------- servidor: caminho de HOST do jogo ----------------
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded \
MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPROTO=1 NETPROTO_LOG=128 NETPUMP_LOG=128 \
nice -n 19 timeout "$SRVT" /tmp/bfh-crt ./bfheroes.exe > "$SRV_LOG" 2>&1 &
SRVPID=$!
echo "server pid=$SRVPID  (log $SRV_LOG)"

# espera o listener UDP 18567 subir (GameServer::start)
UP=0
for i in $(seq 1 120); do
  if ss -uanp 2>/dev/null | grep -q ':18567 '; then UP=$i; break; fi
  if ! kill -0 "$SRVPID" 2>/dev/null; then echo "server morreu antes do listener"; break; fi
  sleep 1
done
echo "listener 18567 depois de ${UP}s"
ss -uanp 2>/dev/null | grep ':18567 ' || echo "SEM LISTENER"

# ---------------- cliente ----------------
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=200,600,1200,1800 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" /tmp/bfh-crt ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID  (log $CLI_LOG)"

sleep 2
REAL=$(pgrep -P "$CLIPID" | head -1)
echo "client real pid=$REAL"

# snapshot da tabela de dispatch do sistema: entry_t9 = conn8+0x2b0+9*0x10
# (no R82: conn8=0x10bb5a58 -> entry type 9 em 0x10bb5d98)
sleep 22
if [ -n "${REAL:-}" ] && kill -0 "$REAL" 2>/dev/null; then
  CONN8=$(grep -o 'TRANSPORTE instalado: conn8=0x[0-9a-f]*' "$CLI_LOG" | tail -1 | cut -d= -f2)
  if [ -n "${CONN8:-}" ]; then
    BASE=$(printf '0x%x' $(( CONN8 + 0x268 )))
    echo "conn8=$CONN8 tabela_dispatch=$BASE"
    nice -n 19 python3 "$RT/R72_guest.py" "$REAL" "$BASE" 84 \
      > /tmp/R83_${TAG}_dispatch.txt 2>&1 || true
  fi
  nice -n 19 python3 "$RT/R72_guest.py" "$REAL" "$CONN8" 16 \
    > /tmp/R83_${TAG}_conn.txt 2>&1 || true
fi

wait "$CLIPID"; CLI_RC=$?
echo "client rc=$CLI_RC"
kill -9 "$REAL" 2>/dev/null; pkill -9 -x exe 2>/dev/null
sleep 1
kill -INT "$TCPID" 2>/dev/null; wait "$TCPID" 2>/dev/null

echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"
tcpdump -nr "$PCAP" 2>/dev/null | head -40
echo "== pngs em $MATCH"
ls -la "$MATCH" 2>/dev/null
echo "== cliente: marcos"
grep -nE "\[forcejoin\] fase|\[nc\] SEND|\[tx\] (SEND|RX|TRANSPORTE)|Levels/|client.zip|archive\.md5|\[gl\] present|estado=" "$CLI_LOG" | head -40
echo "== servidor: netproto/netpump"
grep -nE "\[netproto\]|\[netpump\]|listening|GameServer|seaside" "$SRV_LOG" | head -40
