#!/bin/bash
# R291 (card t_d4b723a2) -- rodada UNICA com quit=1, sem watchdog, para amostrar
# o laco que trava com gdb (main thread + guest eip do CPU corrente).
# Uso: TAG=R291A ./R291_hang.sh
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R291A}
BIN=${BIN:-/tmp/bfh-fault}
MATCH=${MATCH:-/tmp/match32}
SRVT=${SRVT:-235}
CLIT=${CLIT:-240}
GLDUMP=${GLDUMP:-400}
NSAMP=${NSAMP:-3}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
EXTRA=${EXTRA:-}
mkdir -p "$MATCH"
LOG="/tmp/${TAG}_client.log"; GLOG="/tmp/${TAG}_gdb.txt"
rm -f "$LOG" "$GLOG" "/tmp/${TAG}_server.log"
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
MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
CENSUS=1 FXVEC=1 COMWHO=1 BTAT=1400 \
GLDUMP="$GLDUMP" GLDUMPDIR="$MATCH" $EXTRA \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
echo "client wrapper pid=$CLI log=$LOG"

for i in $(seq 1 "$CLIT"); do
  grep -q "forcejoin\] quit:" "$LOG" 2>/dev/null && break
  sleep 1
done
echo "== marca do quit em $(grep -c 'host fault' "$LOG") faults"
sleep 10
for k in $(seq 1 "$NSAMP"); do
  P=$(pgrep -x exe | head -1)
  {
    echo "===== SAMPLE $k pid=$P ====="
    [ -n "$P" ] && nice -n 19 gdb -p "$P" -batch \
      -ex "set pagination off" \
      -ex "set \$c = *(unsigned long*)&g_cur_cpu" \
      -ex "p/x \$c" -ex "x/10xw \$c" \
      -ex "thread 1" -ex "bt 30" 2>&1 | grep -vE "debuginfod|^$"
  } >> "$GLOG"
  echo "sample $k: $(grep -E '^#0|^#1' "$GLOG" | tail -2 | tr '\n' ' ')"
  sleep 2
done
pkill -9 -x exe 2>/dev/null
wait "$CLI" 2>/dev/null
kill -9 "$SRV" 2>/dev/null
echo "== faults: $(grep -c 'host fault' "$LOG")"
echo "== presents: $(grep -c '\[gl\] present=' "$LOG")"
grep -E "\[gl\] present=" "$LOG" | tail -3
echo "== gdb: $GLOG"
