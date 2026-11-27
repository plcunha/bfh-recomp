#!/bin/bash
# card t_0b473c21 gate run. BIN=/tmp/bfh-cam2 (setLocalPlayer chain traced).
# Extra knobs via EXTRA (e.g. EXTRA="CAMSPAWN=1").
set -u
BFLOCK=${BFLOCK:-/tmp/bfh_run.lock}
exec 9>"$BFLOCK"
if ! flock -w 900 9; then echo "!! outro worker rodando"; exit 75; fi
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-C21A}
BIN=${BIN:-/tmp/bfh-cam2}
MATCH=${MATCH:-/tmp/match44}
SRVT=${SRVT:-220}
CLIT=${CLIT:-230}
FORCEJOIN_AT=${FORCEJOIN_AT:-900}
EXTRA=${EXTRA:-}
GLDUMP=${GLDUMP:-900,1400,2000}
mkdir -p "$MATCH"
LOG="/tmp/${TAG}_client.log"
rm -f "$LOG" "/tmp/${TAG}_server.log"
pkill -9 -x exe 2>/dev/null; sleep 1
cd "$RT" || exit 1
TAG="$TAG" MAPA=4 MAPB=4 NETOPIMPL_TXN=9 nice -n 19 python3 R100_server.py 18567 "$SRVT" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
sleep 1
cd "$GAME" || { kill -9 "$SRV"; exit 1; }
env BFH_CMDLINE="${CMDLINE:-bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero}" \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FORCEJOIN_AT" FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CGLSRV=1 CAMPROBE=1 CAMCHAIN=1 CENSUS=1 \
HEAPSCAN=0xe1eb3c,0xe1e91c,0xd6bf38 \
GLDUMP="$GLDUMP" GLDUMPDIR="$MATCH" $EXTRA \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
echo "client pid=$CLI log=$LOG bin=$BIN extra=$EXTRA"
wait "$CLI"; echo "client rc=$?"
sleep 1
pkill -9 -x exe 2>/dev/null; kill -9 "$SRV" 2>/dev/null
echo "== faults: $(grep -c 'host fault' "$LOG")"
echo "== presents: $(grep -c '\[gl\] present=' "$LOG")"
echo "== [sl] setLocalPlayer calls:"; grep -c '\[sl\] setLocalPlayer' "$LOG"
echo "== [sl] createPlayer calls:"; grep -c '\[sl\] createPlayer' "$LOG"
echo "== [sl] PM_slot4 calls:"; grep -c '\[sl\] PM_slot4' "$LOG"
echo "== [sl] getLocalPlayer lines:"; grep -c '\[sl\] getLocalPlayer' "$LOG"
echo "== [pm] dumps:"; grep '\[pm\]' "$LOG" | tail -6
echo "== [sl] lines:"; grep '\[sl\]' "$LOG" | head -30
echo "== [spawn]:"; grep '\[spawn\]' "$LOG" | tail -8
echo "== [cam] factory/ctor/creator:"; grep -E '\[cam\] (factory|ctor|CREATOR)' "$LOG" | tail -10
echo "== census tail:"; grep '\[census\]' "$LOG" | tail -4
echo "== HEAPSCAN:"; grep -iE '\[scan\]|HEAPSCAN' "$LOG" | tail -12
echo "== PNGs:"; md5sum "$MATCH"/*.png 2>/dev/null
echo done
