#!/bin/bash
# Card t_d624f20f — reproduz o congelamento em present 351 (RendDX9 sub_701bf22d)
# com a sonda de walk (RDXWALK/RDXGUARD) e o shim do card pai (WALSNAP).
# Uso: TAG=RDA BIN=/tmp/bfh-walk8 EXTRA="RDXWALK=30" CLIT=420 ./R_D624F20F_pair.sh
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-RDA}
BIN=${BIN:-/tmp/bfh-walk8}
MATCH=${MATCH:-/tmp/matchD624}
CLIT=${CLIT:-420}
SRVT=${SRVT:-380}
FJAT=${FJAT:-400}
FJSRV=${FJSRV:-350}
EXTRA=${EXTRA:-RDXWALK=30 RDXSUMMARY=1}
LOGDIR=${LOGDIR:-/tmp}
mkdir -p "$MATCH"

exec 9>/tmp/bfh_run.lock
if ! flock -w 3600 9; then echo "!! outro worker esta rodando" >&2; exit 75; fi

# outra rodada BFH de outro card pode estar viva mesmo com o lock (scripts antigos
# nao pegam o flock); espera ela sair antes de subir a nossa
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
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=$ACCEPTROSTER SCRIPT="$SCRIPT" NPPAUTO=0 \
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
echo "=== [rdxw] cfg + primeiras linhas ==="
grep -E '\[rdxw\]' "$L" | head -60
echo "=== [rdxw] BAD (unicas, contagem) ==="
grep -cE '\[rdxw\] (BAD!|GUARD)' "$L"
grep -E '\[rdxw\] (BAD!|GUARD)' "$L" | tail -20
echo "=== [rdxw] summary ==="
grep -E '\[rdxw\] summary' "$L" | tail -6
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
