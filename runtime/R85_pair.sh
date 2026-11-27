#!/bin/bash
# R85: PAR de protocolo GM -- cliente do jogo + R85_server.py (handshake depois do
# host hello: tipo 2 completo, tipo 8 "full mesh", tipo 9 "join complete").
# Gate do card t_b30e778d: mkdir -p no GLDUMPDIR; GLDUMP=200,600,1000,1500.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R85A}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
PCAP=/tmp/${TAG}.pcap
MATCH=${MATCH:-/tmp/match3}
CLIT=${CLIT:-200}
SRVT=${SRVT:-260}
FJAT=${FJAT:-700}
SCRIPT=${SCRIPT:-0.8:8:00000080,1.8:9:00000080}
ACCEPT=${ACCEPT:-hello}
ACCEPTROSTER=${ACCEPTROSTER:-1}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1
rm -f "$PCAP"

tcpdump -i lo -n -s0 -U 'udp port 18567' -w "$PCAP" > /tmp/${TAG}_tcp.log 2>&1 &
TCPID=$!
sleep 1

TAG="$TAG" ACCEPT="$ACCEPT" ACCEPTROSTER="$ACCEPTROSTER" SCRIPT="$SCRIPT" \
  nice -n 19 python3 "$RT/R85_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 1
echo "proto server pid=$SRVPID (log $SRV_LOG)"

# NETTX_C4 / NETTX_STATE entram só se o chamador exportar (default: ausentes)
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT="${FJQUIT:-1}" FORCEJOIN_EXIT_SECS="${FJEXIT:-8}" \
NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=200,600,1000,1500 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" /tmp/bfh-crt ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID (log $CLI_LOG) match=$MATCH"

sleep 20
REAL=$(pgrep -P "$CLIPID" | head -1)
echo "client real pid=${REAL:-}"

wait "$CLIPID"; echo "client rc=$?"
kill -9 "${REAL:-0}" 2>/dev/null; pkill -9 -x exe 2>/dev/null
sleep 1
kill -INT "$TCPID" 2>/dev/null; wait "$TCPID" 2>/dev/null
kill -9 "$SRVPID" 2>/dev/null

echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"
tcpdump -nr "$PCAP" 2>/dev/null | head -30
echo "== pngs"; ls -la "$MATCH" 2>/dev/null
echo "== servidor"; cat "$SRV_LOG"
echo "== cliente: marcos"
grep -nE "\[tx\] (SEND|RX|TRANSPORTE)|TYPE lido|DISPATCH|\[tid[0-9]+\]|\[nc\] SEND|\[nc\] rx|estado=|GM: |Levels/|client\.zip|\[gl\] present|\[fatal\]" "$CLI_LOG" | head -80
