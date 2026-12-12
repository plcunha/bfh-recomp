#!/bin/bash
# Boot the recompiled client under gdb and stop at the first fatal signal, printing where it came from.
#   run_gdb.sh <logfile>
set -e
HOST=/root/bfh-work/recomp/host
LOG=${1:-$HOST/out/gdb.log}
cd "$HOST"
BFH_NORAND=1 timeout 900 gdb -batch -nx \
  -ex "set pagination off" -ex "set confirm off" \
  -ex "handle SIGSEGV stop nopass print" -ex "handle SIGBUS stop nopass print" \
  -ex "handle SIGFPE stop nopass print" -ex "handle SIGILL stop nopass print" \
  -ex "run" \
  -ex "echo \n=== FAULT ===\n" -ex "bt 14" -ex "info registers eax ecx edx ebx esp ebp esi edi eip" -ex "x/6i \$pc" \
  --args ./bfh-host > "$LOG" 2>&1 || true
grep -n "SIGNAL\|Program received signal" "$LOG" | head -5
sed -n '/=== FAULT ===/,$p' "$LOG" | head -40
