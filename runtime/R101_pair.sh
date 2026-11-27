#!/bin/bash
# R101 (card t_66db0ab8): par servidor+cliente do gate com o HANDSHAKE POR SOCKET
# (ACCEPT no socket #1 = transporte/GM, CHALLENGE classe 2 no socket #2 = ponte
# do NetClient).  Mede: retorno do connect (eax), tipos no fio, duracao, PNGs.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R101A}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
PCAP=/tmp/${TAG}.pcap
MATCH=${MATCH:-/tmp/match6}
CLIT=${CLIT:-200}
SRVT=${SRVT:-220}
FJAT=${FJAT:-400}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1
rm -f "$PCAP"; rm -f /tmp/${TAG}_dgram_*.bin

tcpdump -i lo -n -s0 -U 'udp port 18567' -w "$PCAP" > /tmp/${TAG}_tcp.log 2>&1 &
TCPID=$!
sleep 1

TAG="$TAG" MAPA="${MAPA:-4}" MAPB="${MAPB:-4}" ACCEPT="${ACCEPT:-hello}" \
  ACCEPTROSTER="${ACCEPTROSTER:-1}" SCRIPT="${SCRIPT:-}" NPPAUTO=0 \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 1
echo "proto server pid=$SRVPID (log $SRV_LOG)"

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" \
FORCEJOIN_QUIT="${FJQUIT:-0}" FORCEJOIN_EXIT_SECS="${FJEXIT:-0}" \
NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=${GLDUMP:-400,900,1400,2000} GLDUMPDIR="$MATCH" \
NCPARSE=1 MISSFILE=/tmp/${TAG}_miss.txt \
GTRACE="${GTRACE:-}" GTRACE_ARGS=1 \
BTONPRINT="${BTONPRINT:-}" \
CRT="${CRT:-/tmp/bfh-crt}" \
nice -n 19 timeout "$CLIT" "$CRT" ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID log=$CLI_LOG match=$MATCH FJAT=$FJAT GTRACE=${GTRACE:-}"

wait "$CLIPID"; echo "client rc=$?"
pkill -9 -x exe 2>/dev/null
sleep 1
kill -INT "$TCPID" 2>/dev/null; wait "$TCPID" 2>/dev/null
kill -9 "$SRVPID" 2>/dev/null

echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"
echo "== servidor"; cat "$SRV_LOG"
echo "== cliente: marcos"
grep -naE '\[gt\]|NetClient::connect|join ->|fatal|conn broken|GM: |Levels/|client\.zip|\[gl\] present|\[nc\] RX|npp\]|\[forcejoin\]' "$CLI_LOG" | head -120
echo "== PNGs"
ls -la "$MATCH"; md5sum "$MATCH"/*.png 2>/dev/null
