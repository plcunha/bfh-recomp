#!/bin/bash
# R87: pool de players do hello (NETMAXP) + NPP auto (CHALLENGE/ACCEPT) + sonda do
# vt[8] do serializador de player (BFHSITE=0x90a6d2).
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R87A}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
PCAP=/tmp/${TAG}.pcap
MATCH=${MATCH:-/tmp/match4}
CLIT=${CLIT:-240}
SRVT=${SRVT:-280}
FJAT=${FJAT:-700}
SCRIPT=${SCRIPT:-0.3:8:00000000,0.6:9:00000000,1.0:3:00000000}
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
  NPPSEND="${NPPSEND:-1}" NPPAUTO="${NPPAUTO:-1}" \
  NPPCHAL="${NPPCHAL:-}" NPPCHALC="${NPPCHALC:-2}" NPPCHALVER="${NPPCHALVER:-4}" NPPCHALT="${NPPCHALT:-0x01234567}" NPPNOACC="${NPPNOACC:-1}" NPPCHALS="${NPPCHALS:-}" NCPARSE="${NCPARSE:-1}" MAPA="${MAPA:-4}" MAPB="${MAPB:-4}" NPPTIMES="${NPPTIMES:-1.0,2.5,4.0,6.0}" \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 1
echo "proto server pid=$SRVPID (log $SRV_LOG)"

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT="${FJQUIT:-1}" FORCEJOIN_EXIT_SECS="${FJEXIT:-8}" \
NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NETTICKRECV="${NETTICKRECV:-1}" \
NETMAXP="${NETMAXP:-0}" \
GLDUMP=${GLDUMP:-200,600,1000,1500} GLDUMPDIR="$MATCH" \
BFHSITE=${BFHSITE:-0x90a6d2} MISSFILE=${MISSFILE:-/tmp/${TAG}_miss.txt} NCPARSE=${NCPARSE:-1} NPPH=${NPPH:-0} FJQUIT=${FJQUIT:-1} NCNOSEND=${NCNOSEND:-0} \
nice -n 19 timeout "$CLIT" /tmp/bfh-crt ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID (log $CLI_LOG) match=$MATCH NETMAXP=${NETMAXP:-8} BFHSITE=${BFHSITE:-0x90a6d2}"

sleep 20
REAL=$(pgrep -P "$CLIPID" | head -1)
echo "client real pid=${REAL:-}"

wait "$CLIPID"; echo "client rc=$?"
kill -9 "${REAL:-0}" 2>/dev/null; pkill -9 -x exe 2>/dev/null
sleep 1
kill -INT "$TCPID" 2>/dev/null; wait "$TCPID" 2>/dev/null
kill -9 "$SRVPID" 2>/dev/null

echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"
echo "== servidor"; cat "$SRV_LOG"
echo "== cliente: marcos"
grep -nE "\[tx\] (SEND|RX|TRANSPORTE)|TYPE lido|DISPATCH|\[site\]|\[missing\]|\[nc\] (SEND|RX|RECV|parser|#[0-9])|estado=|GM: |Levels/|client\.zip|\[gl\] present|\[fatal\]|\[reg\]" "$CLI_LOG" | head -200
