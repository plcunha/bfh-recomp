#!/bin/bash
# R201: census + guest backtrace at the dialog frame + scripted input to
# dismiss the modal dialog (Enter / Space / click on OK).
set -u
BIN=${BIN:-/tmp/bfh-r201}
TAG=${TAG:-R201A}
DIR=${DIR:-/tmp/match22}
SECS=${SECS:-230}
CLIT=${CLIT:-210}
mkdir -p "$DIR"
cd /root/bfh-work/bfh-runtime
pkill -9 -x exe 2>/dev/null; sleep 1
MAPA=4 MAPB=4 nice -n 19 python3 R100_server.py 18567 "$SECS" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
sleep 1
cd /root/bfh-work/poc/game
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 \
CENSUS=1 FXVEC=1 COMWHO=1 BTAT=${BTAT:-900} \
BFH_KEYS="${BFH_KEYS:-960:down:28,962:up:28,1000:down:57,1002:up:57,1060:down:28,1062:up:28}" \
BFH_MOUSE="${BFH_MOUSE:-}" \
DRAWSEQ=1400 GLDUMP=${GLDUMP:-400,900,1400,2000} GLDUMPDIR="$DIR" \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "/tmp/${TAG}_client.log" 2>&1
echo "client rc=$?"
wait $SRV 2>/dev/null
pkill -9 -x exe 2>/dev/null
echo done
