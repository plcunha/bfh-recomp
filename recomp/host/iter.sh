#!/bin/bash
# Adds seed addresses to the gap lift, rebuilds and reruns the boot. Usage: iter.sh [addr ...]
# The seeds are the addresses the runtime reported as MISSINGCODE (a branch into code no lifted range covers).
set -e
R=/root/bfh-work/recomp
H=$R/host
SEEDS=$R/work/gap-seeds.txt
for a in "$@"; do
  a=$(echo "$a" | tr 'A-F' 'a-f')
  grep -qx "$a" "$SEEDS" || echo "$a" >> "$SEEDS"
done
sort -u "$SEEDS" -o "$SEEDS"
BFH_MAIN_TABLE=$R/lift/gen-exe-C/table.c $R/venv/bin/python $R/scripts/lift_gaps.py \
  /root/bfh-work/poc/game/bfheroes.exe $R/work/bfheroes.functions.txt $R/work/gaps-exe.txt $H/gaps.c "$SEEDS" | head -1
cd "$H"
clang-16 -m32 -O0 -w -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables \
  -I$R/lift/runtime -I. -c gaps.c -o obj32/gaps.o
./rebuild_host.sh > /dev/null
LOG=${LOG:-out/iter.log}
BFH_SOFT_MISSING=${BFH_SOFT_MISSING:-1} BFH_BOOT_LOG=$LOG timeout 300 ./bfh-host > "${LOG%.log}.out" 2>&1 || echo "exit=$?"
echo "--- missing:"; grep "MISSINGCODE" $LOG | sort -u | head -20
echo "--- milestones:"; grep "MILESTONE\|MessageBox\|CreateWindow\|initterm(\|BOOT-LOG-COMPLETE\|ASSERT" $LOG | tail -8
echo "--- tail:"; tail -4 $LOG
