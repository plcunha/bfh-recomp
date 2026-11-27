#!/bin/bash
# R73: depois do tipo 5 o pump para de receber e o eip fica em 0x82c324.
# Este script prende o gdb em dispatch_indirect com alvo FORA do .text
# (addr < 0x401000 ou 0xd1e9af..0xe0000000) para nomear o alvo podre.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
LOG=/tmp/R73_bad_client.log
SRVLOG=/tmp/R73_bad_server.log
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
HEX=$(python3 -c 'import json;print(json.load(open("/tmp/R73_probes.json"))["t5"])')
nice -n 19 python3 "$RT/R73_server.py" 18567 120 0x5A "10:$HEX" > "$SRVLOG" 2>&1 &
LST=$!
sleep 2
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
nice -n 19 timeout 110 /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
sleep 2; REAL=$(pgrep -P $CLI | head -1); echo "== real pid=$REAL"
sleep "${AT:-30}"
echo "== gdb bad-dispatch @ $(date +%H:%M:%S)"
timeout 25 gdb -p "$REAL" -batch -x /tmp/r73bad.gdb > /tmp/R73_bad.out 2>&1
echo "== bt sample"
gdb -p "$REAL" -batch -ex "set pagination off" -ex "thread apply all bt 6" > /tmp/R73_bad_bt.out 2>&1
kill -9 $CLI "$REAL" 2>/dev/null; wait $CLI 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null; pkill -9 -x exe 2>/dev/null
echo "== bad dispatch hits: $(grep -c 'DIND-BAD' /tmp/R73_bad.out)"
grep -A 7 "DIND-BAD" /tmp/R73_bad.out | head -40
echo "== step hits: $(grep -c 'STEP#' /tmp/R73_bad.out)"
awk '/^Thread/{t=$0; buf=""; c=1; next} c{buf=buf"\n"$0} /^$/{if(c && buf ~ /sub_0082/) print t buf; c=0}' /tmp/R73_bad_bt.out | head -30
