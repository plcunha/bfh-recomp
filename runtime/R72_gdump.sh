#!/bin/bash
# R72: guest backtrace (o walker do PRÓPRIO runtime) das threads presas.
# gdb chama guest_cpu_dump() no processo parado -> sai no stderr do cliente.
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R72_gdump.log}
SRVLOG=${SRVLOG:-/tmp/R72_gdump_server.log}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$SRVLOG"
nice -n 19 python3 /root/bfh-work/bfh-runtime/R70_server.py 18567 140 0x5A accept 0 1 0 > "$SRVLOG" 2>&1 &
LST=$!
sleep 2
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
nice -n 19 timeout 120 /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
sleep 2; REAL=$(pgrep -P $CLI | head -1); echo "== real pid=$REAL"
sleep "${GD:-20}"
echo "== gdb guest_cpu_dump @ $(date +%H:%M:%S)"
gdb -p "$REAL" -batch -ex "set pagination off" -ex "call (void)guest_cpu_dump()" -ex "detach" > /tmp/R72_gdb.out 2>&1
sleep "${GD2:-18}"
echo "== gdb #2 @ $(date +%H:%M:%S)"
gdb -p "$REAL" -batch -ex "set pagination off" -ex "call (void)guest_cpu_dump()" -ex "detach" > /tmp/R72_gdb2.out 2>&1
kill -9 $CLI "$REAL" 2>/dev/null; wait $CLI 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null; pkill -9 -x exe 2>/dev/null
echo "== dumps no log"; grep -c "\[dump\]" "$LOG"
