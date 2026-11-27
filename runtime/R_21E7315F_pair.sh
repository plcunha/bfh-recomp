#!/bin/bash
# Gate card t_55f6fb55 — disparar EABackend vt[23]->refreshClients pelo caminho
# natural (estado 0x180 / ENTER vt[0x28] / codigos de login).
# Uso: TAG=GT1 BIN=/tmp/bfh-gate55 ./R_55F6FB55_pair.sh
# EXTRA default: CIGATE=1 (enter/wrapper/codigo/maquina/tick/CIvt) + CICLI=1
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-GT1}
BIN=${BIN:-/tmp/bfh-gate55}
MATCH=${MATCH:-/tmp/match55}
CLIT=${CLIT:-280}
SRVT=${SRVT:-300}
FJAT=${FJAT:-900}
FJSRV=${FJSRV:-800}
EXTRA=${EXTRA:-CIGATE=1 CICLI=1 WRFIELD=1 ARCHDBG=1}
LOGDIR=${LOGDIR:-/tmp}
mkdir -p "$MATCH"

exec 9>/tmp/bfh_run.lock
if ! flock -w 1800 9; then echo "!! outro worker esta rodando" >&2; exit 75; fi

cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1

REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
ACCEPTROSTER=${ACCEPTROSTER:-2}
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=$ACCEPTROSTER SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$LOGDIR/${TAG}_server.log" 2>&1 &
SRVPID=$!
sleep 2
echo "server pid=$SRVPID tag=$TAG extra=$EXTRA fjsrv=$FJSRV bin=$BIN" >&2

BFH_CMDLINE="${BFH_CMDLINE:-bfheroes.exe +sessionId=0 +autoLogin 1 +gameMode=1 +soldierName POCHero}" \
READNAMEFIX=1 FORCEJOIN=${FORCEJOIN:-0} FORCEJOIN_AT="$FJAT" FORCEJOIN_SRV_AT="$FJSRV" FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 \
OPSAVEREG=1 DTORGUARD=1 CGLSRV=1 CENSUS=1 \
GLDUMP=${GLDUMP:-900,1400,2000} GLDUMPDIR="$MATCH" \
nice -n 19 env $EXTRA timeout "$CLIT" "$BIN" ./bfheroes.exe > "$LOGDIR/${TAG}_client.log" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID" >&2

wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

L="$LOGDIR/${TAG}_client.log"
echo "=== [gt] primeiras 80 ==="
grep -E '\[gt\]' "$L" | head -80
echo "=== [gt] contagem por assinatura ==="
grep -oE '\[gt\] [A-Za-z]+ ?[A-Za-z0-9+./]*' "$L" | sort | uniq -c | sort -rn | head -25
echo "=== [gt] ultimas 15 ==="
grep -E '\[gt\]' "$L" | tail -15
echo "=== [ci] ==="
grep -E '\[ci\]' "$L" | head -40
echo "=== [wf] ==="
grep -E '\[wf\]' "$L" | head -12
echo "=== census ==="
grep -E '\[census\] present' "$L" | tail -3
echo "=== host faults ==="
grep -c 'host fault' "$L"
grep -E '\[faulttotal\]|\[faultsum\]|\[faultstop\]' "$L" | tail -6
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== rc=$RC ==="
