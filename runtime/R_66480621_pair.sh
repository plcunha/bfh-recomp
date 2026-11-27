#!/bin/bash
# Gate card t_66480621 — quem popula ClientInterface+0x2c (muro de 0x4e3eab).
# Uso: TAG=CT1 BIN=/tmp/bfh-cicli ./R_66480621_pair.sh
# EXTRA default: CICLI=1 (mede ctor/add/refresh/select/cb/push) + WRFIELD=1 (0x4e3d86/0x6b4751)
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-CT1}
BIN=${BIN:-/tmp/bfh-cicli}
MATCH=${MATCH:-/tmp/match66480621}
CLIT=${CLIT:-280}
SRVT=${SRVT:-300}
FJAT=${FJAT:-900}
FJSRV=${FJSRV:-800}
EXTRA=${EXTRA:-CICLI=1 WRFIELD=1 ARCHDBG=1}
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
echo "server pid=$SRVPID tag=$TAG extra=$EXTRA fjsrv=$FJSRV" >&2

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_SRV_AT="$FJSRV" FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 \
OPSAVEREG=1 DTORGUARD=1 CGLSRV=1 CENSUS=1 \
GLDUMP=900,1400,2000 GLDUMPDIR="$MATCH" \
nice -n 19 env $EXTRA timeout "$CLIT" "$BIN" ./bfheroes.exe > "$LOGDIR/${TAG}_client.log" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID bin=$BIN" >&2

wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

L="$LOGDIR/${TAG}_client.log"
echo "=== [ci] ==="
grep -E '\[ci\]' "$L" | head -120
echo "=== [ci] contagem por assinatura ==="
grep -oE '\[ci\] [A-Za-z]+ ?[A-Za-z]*' "$L" | sort | uniq -c | sort -rn | head -20
echo "=== [wf] ==="
grep -E '\[wf\]' "$L" | head -20
echo "=== [arch] vt+0x40 ==="
grep -E '\[arch\] vt\+0x40' "$L" | head -10
echo "=== census ==="
grep -E '\[census\] present' "$L" | tail -3
echo "=== host faults ==="
grep -c 'host fault' "$L"
echo "=== md5 frames ==="
for f in "$MATCH"/frame_*.png; do [ -f "$f" ] && md5sum "$f"; done
echo "=== rc=$RC ==="
