#!/bin/bash
# Gate card t_e006e96e — SetTransform caller + RPROBE watches + heap scan do render
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-4F2E}
BIN=${BIN:-/tmp/bfh-4f2e7683}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
MATCH=${MATCH:-/tmp/match4f2e}
CLIT=${CLIT:-260}
SRVT=${SRVT:-300}
FJAT=${FJAT:-900}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
# 1 writer
exec 9>/tmp/bfh_run.lock
flock -w 600 9 || { echo "lock busy"; exit 1; }

REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
ACCEPTROSTER=${ACCEPTROSTER:-2}
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=$ACCEPTROSTER SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 2
echo "server pid=$SRVPID script=$SCRIPT (log $SRV_LOG)" >&2

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT=0 NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CGLSRV=1 CENSUS=1 \
RPROBE=1 PCODBG=1 PCODBG_AT=1200 \
GLDUMP=900,1400,2000 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID bin=$BIN (log $CLI_LOG)" >&2

wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

echo "=== [rp] ==="
grep -E '\[rp\]' "$CLI_LOG" | head -80
echo "=== [ch] ==="
grep -E '\[ch\] scan' "$CLI_LOG" | tail -30
echo "=== census ==="
grep -E '\[census\] present' "$CLI_LOG" | tail -4
echo "=== host faults ==="
grep 'host faults\|faulttotal' "$CLI_LOG" | tail -3
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== rc=$RC ==="
