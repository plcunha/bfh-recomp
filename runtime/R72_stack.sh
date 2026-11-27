#!/bin/bash
# R72: onde a thread do NetClient (0x82c2b9) PARA depois do accept?
# gdb attach em dois instantes e backtrace de TODAS as threads host (= guest).
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R72_stack.log}
SRVLOG=${SRVLOG:-/tmp/R72_stack_server.log}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$SRVLOG"
nice -n 19 python3 /root/bfh-work/bfh-runtime/R70_server.py 18567 120 0x5A accept 0 1 0 > "$SRVLOG" 2>&1 &
LST=$!
sleep 2
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
nice -n 19 timeout 100 /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
sleep 2; REAL=$(pgrep -P $CLI | head -1); echo "== real pid=$REAL (wrapper $CLI)"; sleep "${BT1:-22}"
echo "== bt1 @ $(date +%H:%M:%S)"
gdb -p ${REAL:-$CLI} -batch -ex "set pagination off" -ex "thread apply all bt 14" > /tmp/R72_bt1.txt 2>&1
sleep "${BT2GAP:-15}"
echo "== bt2 @ $(date +%H:%M:%S)"
gdb -p ${REAL:-$CLI} -batch -ex "set pagination off" -ex "thread apply all bt 14" > /tmp/R72_bt2.txt 2>&1
kill -9 $CLI 2>/dev/null; wait $CLI 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null; pkill -9 -x exe 2>/dev/null
echo "== thread lines"; grep -n "\[thread\]" "$LOG" | head
echo "== bt1 threads: $(grep -c '^Thread' /tmp/R72_bt1.txt)  bt2: $(grep -c '^Thread' /tmp/R72_bt2.txt)"
