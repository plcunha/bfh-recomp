#!/bin/bash
# R83 B: PAR de PROTOCOLO -- servidor R83_server.py (accept com hdr=8 -> wire 0x82,
# que o dispatch de sistema do jogo le como TYPE=2) + cliente do jogo com todos os
# knobs de rede. tcpdump no lo:18567; GLDUMP no cliente; snapshot da tabela de dispatch.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-B}
SRV_LOG=/tmp/R83_${TAG}_server.log
CLI_LOG=/tmp/R83_${TAG}_client.log
PCAP=/tmp/R83_${TAG}.pcap
MATCH=${MATCH:-/tmp/match_${TAG}}
CLIT=${CLIT:-100}
SRVT=${SRVT:-160}
FJAT=${FJAT:-400}   # (card t_ad424024) FORCEJOIN_AT: precisa ser >= o frame do ultimo GLDUMP
PROBES=${PROBES:-}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1
rm -f "$PCAP"

tcpdump -i lo -n -s0 -U 'udp port 18567' -w "$PCAP" > /tmp/R83_${TAG}_tcp.log 2>&1 &
TCPID=$!
sleep 1

TAG="$TAG" nice -n 19 python3 "$RT/R83_server.py" 18567 "$SRVT" 0x5A $PROBES \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 1
echo "proto server pid=$SRVPID (log $SRV_LOG)"

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT="${FJQUIT:-1}" FORCEJOIN_EXIT_SECS="${FJEXIT:-8}" NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=200,600,1200,1800 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" /tmp/bfh-crt ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID (log $CLI_LOG)"
sleep 2
REAL=$(pgrep -P "$CLIPID" | head -1)
echo "client real pid=$REAL"

sleep 20
if [ -n "${REAL:-}" ] && kill -0 "$REAL" 2>/dev/null; then
  CONN8=$(grep -o 'TRANSPORTE instalado: conn8=0x[0-9a-f]*' "$CLI_LOG" | tail -1 | cut -d= -f2)
  if [ -n "${CONN8:-}" ]; then
    BASE=$(printf '0x%x' $(( CONN8 + 0x268 )))
    echo "conn8=$CONN8 tabela_dispatch=$BASE"
    nice -n 19 python3 "$RT/R72_guest.py" "$REAL" "$BASE" 84 \
      > /tmp/R83_${TAG}_dispatch.txt 2>&1 || true
    nice -n 19 python3 "$RT/R72_guest.py" "$REAL" "$CONN8" 48 \
      > /tmp/R83_${TAG}_conn.txt 2>&1 || true
  fi
fi

wait "$CLIPID"; echo "client rc=$?"
kill -9 "$REAL" 2>/dev/null; pkill -9 -x exe 2>/dev/null
sleep 1
kill -INT "$TCPID" 2>/dev/null; wait "$TCPID" 2>/dev/null
kill -9 "$SRVPID" 2>/dev/null

echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"
tcpdump -nr "$PCAP" 2>/dev/null | head -40
echo "== pngs"; ls -la "$MATCH" 2>/dev/null
echo "== servidor"; cat "$SRV_LOG"
echo "== cliente: marcos"
grep -nE "\[tx\] (SEND|RX|TRANSPORTE|NETTX)|TYPE lido|DISPATCH|\[tid[0-9]+\]|\[nc\] SEND|\[nc\] rx|estado=|Levels/|client\.zip|archive\.md5|\[gl\] present" "$CLI_LOG" | head -60
