#!/bin/bash
# Gate: card t_bfc645f2 — probe + test
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-FC45A}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
MATCH=/tmp/match45
CLIT=${CLIT:-240}
SRVT=${SRVT:-280}
FJAT=${FJAT:-900}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1

REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
ACCEPTROSTER=${ACCEPTROSTER:-2}
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=$ACCEPTROSTER TAG=FC45A SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 2
echo "server pid=$SRVPID script=$SCRIPT (log $SRV_LOG)" >&2

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT=0 NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CGLSRV=1 CENSUS=1 \
GLDUMP=900,1400,2000 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" /tmp/bfh-crt ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID (log $CLI_LOG)" >&2

wait "$CLIPID"; echo "client rc=$?" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

echo "=== PROBE lines ==="
grep -E '\[lp\]' "$CLI_LOG" | head -60
echo "=== getLocalPlayer ==="
grep -E '\[lp\] getLocalPlayer' "$CLI_LOG" | head -10
echo "=== setLocalPlayer ==="
grep -E '\[sl\] setLocalPlayer|\[forceview\] setLocalPlayer' "$CLI_LOG" | head -5
echo "=== presents ==="
grep -E '\[census\] present' "$CLI_LOG" | tail -5
echo "=== host faults ==="
grep 'host faults' "$CLI_LOG" | tail -3
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== census ==="
grep -E '\[census\]' "$CLI_LOG" | tail -3
echo "=== GL dump ==="
ls -la "$MATCH"/