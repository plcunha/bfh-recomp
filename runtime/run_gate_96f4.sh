#!/bin/bash
# Gate card t_96f4a766 — a cadeia DEPOIS de setLocalPlayer
# (CreatePlayerEvent::process 0x591a50: player->vt[0x1a8]/vt[0x64],
#  Game->vt[0xc](0x1d4c2)->vt[0x20]->vt[0x18](player), ... ).
# Binario: /tmp/bfh-chain (build_f3d.sh + FPCHAIN/FPPROC em pool_local_probe.c).
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-CHAIN}
BIN=${BIN:-/tmp/bfh-chain}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
MATCH=${MATCH:-/tmp/match47}
CLIT=${CLIT:-260}
SRVT=${SRVT:-300}
FJAT=${FJAT:-900}
FPAT=${FPAT:-1600}
FORCEPLAYER=${FORCEPLAYER:-1}
FPCHAIN=${FPCHAIN:-1}
FPPROC=${FPPROC:-1}
FPCAM=${FPCAM:-1}
FPPOST=${FPPOST:-1}
FPCTOR=${FPCTOR:-1}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1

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
FORCEPLAYER="$FORCEPLAYER" FPAT="$FPAT" FPCHAIN="$FPCHAIN" FPPROC="$FPPROC" FPCAM="$FPCAM" FPPOST="$FPPOST" FPCTOR="$FPCTOR" \
GLDUMP=900,1400,2000 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID bin=$BIN (log $CLI_LOG)" >&2

wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

echo "=== [ch] cadeia ==="
grep -E '\[ch\]|\[cm\]|\[ps\]|\[ct\]' "$CLI_LOG" | head -130
echo "=== [fp] ==="
grep -E '\[fp\]' "$CLI_LOG" | head -10
echo "=== setLocalPlayer ==="
grep -E 'setLocalPlayer' "$CLI_LOG" | head -12
echo "=== census/frames ==="
grep -E '\[census\] present' "$CLI_LOG" | tail -3
echo "=== host faults ==="
grep 'host faults\|faulttotal' "$CLI_LOG" | tail -3
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== rc=$RC ==="
