#!/bin/bash
# R70: o servidor responde no dialeto do NetClient (tipo 2 = accept) e o
# connect (0x82c4db) deve sair do laco de retry (0x18/0x04 -> 0x00).
# NCSEND=3 = a ponte da HLE entrega ao recv do jogo o que o servidor mandar.
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R70_reply.log}
CAP=${CAP:-/tmp/R70_cap.pcap}
SRVLOG=${SRVLOG:-/tmp/R70_server.log}
SID=${SID:-0x5A}
HDR=${HDR:-1}
MODE=${MODE:-accept}
TS=${TS:-0}
FLAG=${FLAG:-0}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$CAP" "$SRVLOG" /tmp/R70_dgram_*.bin
tcpdump -i lo -n -s0 -w "$CAP" 'udp port 18567' >/tmp/R70_tcpdump.log 2>&1 &
TCPD=$!
nice -n 19 python3 /root/bfh-work/bfh-runtime/R70_server.py 18567 110 "$SID" "$MODE" "$TS" "$HDR" "$FLAG" > "$SRVLOG" 2>&1 &
LST=$!
sleep 2
echo "== $(date +%H:%M:%S) client FORCEJOIN NCSEND=3 server mode=$MODE sid=$SID hdr=$HDR"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=${FORCEJOIN_AT:-400} NCDBG=1 NCSEND=3 \
nice -n 19 timeout "${CLIT:-70}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
sleep 1; kill $TCPD 2>/dev/null; wait $TCPD 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null
echo "== servidor"; head -40 "$SRVLOG"
echo "== RX entregue ao jogo: $(grep -c '\[nc\] RX' "$LOG")"
grep -n '\[nc\] RX' "$LOG" | head -5
echo "== SAIDA do step (primeiras 6 / ultimas 3)"
grep 'SAIDA' "$LOG" | head -6
grep 'SAIDA' "$LOG" | tail -3
echo "== eax distintos do step"
grep -o 'SAIDA   0x82bfa5 eax=[0-9]*' "$LOG" | sort | uniq -c
echo "== SENDs do cliente (bridge)"; grep -n 'BRIDGE sendto' "$LOG" | head -10
echo "== connect/join"; grep -nE 'connect ->|join ->|\[forcejoin\] (join|conn)' "$LOG" | tail -10
echo "== pcap"; tcpdump -r "$CAP" -nn 2>/dev/null | head -12
