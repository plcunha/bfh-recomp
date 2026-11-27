#!/bin/bash
# R285 (card t_628e006d) -- RECEITA DO GATE VERBATIM (a que produziu 201.357 host faults).
# Servidor: MAPA=4 MAPB=4 NETOPIMPL_TXN=9 R100_server.py 18567 200 0x5A  (SEM SCRIPT/ACCEPT)
# Cliente : a linha do card, SEM NETOPIMPL_TXN (por isso o EGAM TID=9 e' descartado).
# Serve para (1) reproduzir o storm e (2) diagnostica-lo com FAULTSTOP=<n>.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R285A}
BIN=${BIN:-/tmp/bfh-sold}
MATCH=${MATCH:-/tmp/match31}
CLIT=${CLIT:-170}
GLDUMP=${GLDUMP:-400,900,1400,2000}
FAULTSTOP=${FAULTSTOP:-}
FAULTMARK=${FAULTMARK:-}
EXTRA=${EXTRA:-}
SRV2=${SRV2:-200}
mkdir -p "$MATCH"
rm -f "/tmp/${TAG}_client.log" "/tmp/${TAG}_server.log"
pkill -9 -x exe 2>/dev/null; sleep 1

cd "$RT" || exit 1
TAG="$TAG" MAPA=4 MAPB=4 NETOPIMPL_TXN=9 \
  nice -n 19 python3 R100_server.py 18567 "$SRV2" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
echo "server pid=$SRV (gate verbatim) bin=$BIN clit=$CLIT"
sleep 1

cd "$GAME" || { kill -9 "$SRV"; exit 1; }
env BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=900 NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 \
NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CENSUS=1 \
GLDUMP="$GLDUMP" GLDUMPDIR="$MATCH" \
FAULTSTOP="$FAULTSTOP" FAULTMARK="$FAULTMARK" $EXTRA \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "/tmp/${TAG}_client.log" 2>&1
echo "client rc=$?"
sleep 1
pkill -9 -x exe 2>/dev/null
kill -9 "$SRV" 2>/dev/null
echo "== faults: $(grep -c 'host fault' "/tmp/${TAG}_client.log")"
echo "== presents: $(grep -c '\[gl\] present=' "/tmp/${TAG}_client.log")"
grep "\[gl\] present [0-9]*:" "/tmp/${TAG}_client.log" | tail -5
echo "== PNGs"; md5sum "$MATCH"/*.png 2>/dev/null
echo done
