#!/bin/bash
# R200 gate: server first, then client, with the census instrumentation.
set -u
BIN=${BIN:-/tmp/bfh-r200}
TAG=${TAG:-R200A}
DIR=${DIR:-/tmp/match21}
SECS=${SECS:-220}
CLIT=${CLIT:-200}
mkdir -p "$DIR"
cd /root/bfh-work/bfh-runtime
pkill -9 -x exe 2>/dev/null; sleep 1

MAPA=4 MAPB=4 nice -n 19 python3 R100_server.py 18567 "$SECS" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
echo "server pid=$SRV"
sleep 1

cd /root/bfh-work/poc/game
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 \
CENSUS=1 FXVEC=1 COMWHO=1 \
DRAWSEQ=1400 GLDUMP=400,900,1400,2000 GLDUMPDIR="$DIR" \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "/tmp/${TAG}_client.log" 2>&1
echo "client rc=$?"
wait $SRV 2>/dev/null
pkill -9 -x exe 2>/dev/null
echo done
