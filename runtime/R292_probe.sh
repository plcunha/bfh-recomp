#!/bin/bash
# R292 (card t_d4b723a2) -- sobe UMA rodada com quit=1 sem watchdog e deixa o
# processo PRESO vivo para sondagem com gdb.  Imprime o log e o pid; nao mata.
# Uso: TAG=R292A ./R292_probe.sh ; depois: gdb -p $(cat /tmp/R292A.pid) ...
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R292A}
BIN=${BIN:-/tmp/bfh-fault}
MATCH=${MATCH:-/tmp/match32}
SRVT=${SRVT:-235}
CLIT=${CLIT:-900}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
EXTRA=${EXTRA:-}
mkdir -p "$MATCH"
LOG="/tmp/${TAG}_client.log"
rm -f "$LOG" "/tmp/${TAG}_server.log" "/tmp/${TAG}.pid"
pkill -9 -x exe 2>/dev/null; sleep 1
cd "$RT" || exit 1
TAG="$TAG" MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=1 SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 R100_server.py 18567 "$SRVT" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
sleep 1
cd "$GAME" || { kill -9 "$SRV"; exit 1; }
env BFH_CMDLINE="bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero" \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=900 FORCEJOIN_QUIT=1 FORCEJOIN_EXIT_SECS=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CENSUS=1 FXVEC=1 COMWHO=1 BTAT=1400 \
GLDUMP=400 GLDUMPDIR="$MATCH" $EXTRA \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$LOG" 2>&1 &
echo "$!" > "/tmp/${TAG}.pid"
echo "server=$SRV client_wrapper=$(cat /tmp/${TAG}.pid) log=$LOG"
for i in $(seq 1 "$CLIT"); do
  grep -q "forcejoin\] quit:" "$LOG" 2>/dev/null && break
  sleep 1
done
sleep 8
P=$(pgrep -x exe | head -1)
echo "exe_pid=$P faults=$(grep -c 'host fault' "$LOG") presents=$(grep -cE '\[gl\] present=' "$LOG")"
echo "ultima linha do log:"; tail -2 "$LOG"
