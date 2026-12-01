#!/bin/bash
# Launcher durável: desacopla a rodada BFH do processo do worker (setsid + nohup),
# deixa o log em /tmp/<tag>_driver.log e imprime o pid.
# Uso: ./run_detached.sh <tag> <script-relativo-em-bfh-runtime>
set -u
TAG=$1
SCRIPT=$2
cd /root/bfh-work/bfh-runtime || exit 1
OUT=/tmp/${TAG}_driver.log
: > "$OUT"
setsid nohup bash -c "exec ./${SCRIPT}" >> "$OUT" 2>&1 < /dev/null &
PID=$!
echo "$PID" > /tmp/${TAG}.pid
echo "detached pid=$PID log=$OUT"
