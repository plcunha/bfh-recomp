#!/bin/bash
# R72: le a memoria guest do processo vivo (sem parar): objeto NetClient,
# sua vtable e o alvo de cada slot -- para saber o que e' vt+0x38 (o "step" que
# a thread do pump chama em laco) e se ele deveria fazer recv/send.
set -u
cd /root/bfh-work/poc/game || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
nice -n 19 python3 /root/bfh-work/bfh-runtime/R70_server.py 18567 90 0x5A accept 0 1 0 > /tmp/R72_g_srv.log 2>&1 &
LST=$!
sleep 2
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
nice -n 19 timeout 60 /tmp/bfh-crt ./bfheroes.exe > /tmp/R72_g_client.log 2>&1 &
CLI=$!
sleep 2; REAL=$(pgrep -P $CLI | head -1); echo "real=$REAL"
sleep "${GD:-14}"
NC=$(grep -o 'agora=0x[0-9a-f]*' /tmp/R72_g_client.log | tail -1 | cut -d= -f2)
ADDR=$(grep -o 'createAddr obj=0x[0-9a-f]*' /tmp/R72_g_client.log | tail -1 | cut -d= -f2)
echo "nc=$NC adapter_obj=$ADDR"
G() { nice -n 19 python3 /root/bfh-work/bfh-runtime/R72_guest.py "$REAL" "$1" "$2"; }
echo "=== NetClient ($NC) 0x00..0x1f ==="; G "$NC" 8
echo "=== NetClient +0x100..0x124 ==="; G "0x$(printf %x $(( $NC + 0x100 )))" 10
echo "=== NetClient +0xd0..0xf0 ==="; G "0x$(printf %x $(( $NC + 0xd0 )))" 9
echo "=== adapter+0x80..0xa8 ==="; G "0x$(printf %x $(( $ADDR + 0x80 )))" 11
VT=$(G "$NC" 1 | sed -n 's/^  +0x00 = 0x\([0-9a-f]*\)$/\1/p')
echo "=== vtable $VT (24 slots) ==="; G "0x$VT" 24
echo "=== adapter obj ($ADDR) ==="; G "$ADDR" 8
AVT=$(G "$ADDR" 1 | sed -n 's/^  +0x00 = 0x\([0-9a-f]*\)$/\1/p')
echo "=== adapter vtable $AVT (16 slots) ==="; G "0x$AVT" 16
kill -9 $CLI "$REAL" 2>/dev/null; wait 2>/dev/null
kill $LST 2>/dev/null; pkill -9 -x exe 2>/dev/null
