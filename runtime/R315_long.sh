#!/bin/bash
# R315 (card t_d4b723a2) -- quit ADIADO sem watchdog: o teardown tem tempo para
# mostrar se o 4o laco (file I/O do 0x40ab4a) termina sozinho ou e' infinito.
set -u
GAME=/root/bfh-work/poc/game; RT=/root/bfh-work/bfh-runtime
TAG=R315B; MATCH=/tmp/match35; mkdir -p "$MATCH"
LOG="/tmp/${TAG}_client.log"; rm -f "$LOG" "/tmp/${TAG}_server.log"
pkill -9 -x exe 2>/dev/null; sleep 1
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
cd "$RT" || exit 1
TAG="$TAG" MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=1 NPPAUTO=0 \
  SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000" \
  nice -n 19 python3 R100_server.py 18567 235 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
sleep 1
cd "$GAME" || exit 1
env BFH_CMDLINE="bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero" \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=900 FORCEJOIN_QUIT=1 FORCEJOIN_QUIT_AT=1400 \
FORCEJOIN_EXIT_SECS=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CENSUS=1 FXVEC=1 COMWHO=1 BTAT=1400 \
GLDUMP=400 GLDUMPDIR="$MATCH" \
nice -n 19 timeout 900 /tmp/bfh-quit3 ./bfheroes.exe > "$LOG" 2>&1 &
echo "wrapper=$! server=$SRV log=$LOG"
