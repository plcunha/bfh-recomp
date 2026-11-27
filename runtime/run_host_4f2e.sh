#!/bin/bash
# Card t_4f2e7683, tarefa 2: o mundo existe quando o script GM roda como "host"?
# FORCEHOST=1 (reescreve o arg v_arg1 dos .con de GameModes/ para "host", o que
# libera os 62 Object.create de GamePlayObjects.con) + CGLSRV=1 (byte[cgl+0x51]=1)
# + as guardas de cauda (DTORGUARD/OPSAVEREG/NOASSERT). Mede Terrain/Camera no heap
# e os draws do census. Tudo o mais igual ao gate.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-4F2E_HOST}
BIN=${BIN:-/tmp/bfh-4f2e7683}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
MATCH=${MATCH:-/tmp/match4f2e_host}
CLIT=${CLIT:-160}
SRVT=${SRVT:-200}
FJAT=${FJAT:-900}
mkdir -p "$MATCH"

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
exec 9>/tmp/bfh_run.lock
flock -w 900 9 || { echo "lock busy"; exit 1; }

REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=2 SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 2
echo "server pid=$SRVPID (log $SRV_LOG)" >&2

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT=0 NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
CGLSRV=1 FORCEHOST=1 NOASSERT=1 CENSUS=1 \
RPROBE=1 PCODBG=1 PCODBG_AT=200 \
GLDUMP=300,600,1000 GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID bin=$BIN (log $CLI_LOG)" >&2

wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

echo "=== heap (Terrain/Camera/PCO) ==="
grep -E '\[ch\] scan (Terrain|Camera|PCO|Player|RenderView|BF2Render) ' "$CLI_LOG" | tail -24
echo "=== census ==="
grep -E '\[census\] present' "$CLI_LOG" | tail -6
echo "=== host faults ==="
grep 'host faults\|faulttotal' "$CLI_LOG" | tail -3
echo "=== forcehost/level ==="
grep -iE 'forcehost|loadLevel|_compiled.mesh|level ' "$CLI_LOG" | tail -10
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== rc=$RC ==="
