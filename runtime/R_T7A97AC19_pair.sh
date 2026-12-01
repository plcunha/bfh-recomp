#!/bin/bash
# Card t_7dd7c259 — reproduz o congelamento em 0x70041cb3 (descida std::map do
# RendDX9) com o wrapper pool_mapwrap.c (sub_70004f93).
# Uso: TAG=MAP1 BIN=/tmp/bfh-map1 EXTRA="MAPDBG=6 MAPSUMMARY=1" CLIT=420 ./R_T7DD7C259_pair.sh
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-MAP1}
BIN=${BIN:-/tmp/bfh-map1}
MATCH=${MATCH:-/tmp/matchMAP1}
CLIT=${CLIT:-420}
SRVT=${SRVT:-380}
FJAT=${FJAT:-400}
FJSRV=${FJSRV:-350}
EXTRA=${EXTRA:-WALSNAP=1 WALK=1 RDXFIXREG=1 MAPDBG=6 MAPSUMMARY=1 MAPBT=1 MAPEMU=0}
LOGDIR=${LOGDIR:-/tmp}
mkdir -p "$MATCH"

exec 9>/tmp/bfh_run.lock
if ! flock -w 3600 9; then echo "!! outro worker esta rodando" >&2; exit 75; fi

for i in $(seq 1 120); do
  n=$(ps -eo comm= | grep -cE '^(exe|bfh-.*)$')
  [ "$n" -eq 0 ] && break
  echo "aguardando $n processo(s) BFH de outro worker (${i})" >&2
  sleep 5
done

cd "$GAME" || exit 1
pkill -9 -f "$BIN" 2>/dev/null; sleep 1

REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
ACCEPTROSTER=${ACCEPTROSTER:-2}
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=$ACCEPTROSTER SCRIPT="$SCRIPT" NPPAUTO=${NPPAUTO:-0} \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$LOGDIR/${TAG}_server.log" 2>&1 &
SRVPID=$!
sleep 2
echo "server pid=$SRVPID tag=$TAG extra=$EXTRA fjsrv=$FJSRV clit=$CLIT bin=$BIN" >&2

( ulimit -s unlimited 2>/dev/null
  BFH_CMDLINE="${BFH_CMDLINE:-bfheroes.exe +sessionId=0 +autoLogin 1 +gameMode=1 +soldierName POCHero}" \
  READNAMEFIX=1 FORCEJOIN=${FORCEJOIN:-1} FORCEJOIN_AT="$FJAT" FORCEJOIN_SRV_AT="$FJSRV" FORCEJOIN_QUIT=0 \
  CENSUS=1 GLDUMP=${GLDUMP:-200,340,400} GLDUMPDIR="$MATCH" \
  exec nice -n 19 env $EXTRA BFH_BIGSTACK=1 timeout "$CLIT" "$BIN" ./bfheroes.exe
) > "$LOGDIR/${TAG}_client.log" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID" >&2

wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -f "$BIN" 2>/dev/null

L="$LOGDIR/${TAG}_client.log"
echo "=== [map] cfg + primeiras linhas ==="
grep -E '\[map\]' "$L" | head -40
echo "=== [map] TRANSICAO/summary ==="
grep -E '\[map\] (TRANSICAO|summary|  mapa=)' "$L" | tail -30
echo "=== [rdxw] cfg ==="
grep -E '\[rdxw\] cfg' "$L" | head -5
echo "=== [pp] HB ==="
grep -E '\[pp\] HB' "$L" | tail -6
echo "=== census ==="
grep -E '\[census\] present' "$L" | tail -4
echo "=== host faults ==="
grep -c 'host fault' "$L"
grep -E '\[faulttotal\]|\[faultsum\]|\[faultstop\]' "$L" | tail -6
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== rc=$RC ==="
