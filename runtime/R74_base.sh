#!/bin/bash
# R74: baseline (TODOS os knobs OFF) -- o binario /tmp/bfh-crt tem de continuar
# com o perfil do R72: exit 0, 32 "host fault", 0 "[missing]", 35 "SettingsManager.",
# 367 "vsprintf_s".  Nada foi recompilado neste card: e' o MESMO binario do R72.
set -u
GAME=/root/bfh-work/poc/game
OUT=${1:-/tmp/R74_base1.log}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
nice -n 19 timeout 70 /tmp/bfh-crt ./bfheroes.exe > "$OUT" 2>&1
echo "exit=$?"
sleep 1
pkill -9 -x exe 2>/dev/null
echo "host fault = $(grep -c 'host fault' "$OUT")"
echo "missing    = $(grep -c '\[missing\]' "$OUT")"
echo "settings   = $(grep -c 'SettingsManager\.' "$OUT")"
echo "vsprintf_s = $(grep -c 'vsprintf_s' "$OUT")"
echo "nc/ncwait  = $(grep -c '\[nc\]' "$OUT") / $(grep -c '\[ncwait\]' "$OUT")"
echo "forcejoin  = $(grep -c '\[forcejoin\]' "$OUT")"
md5sum /tmp/bfh-crt
md5sum /root/bfh-work/poc/python/bf2/__init__.py 2>/dev/null || md5sum $(find /root/bfh-work -path '*/python/bf2/__init__.py' | head -1)
