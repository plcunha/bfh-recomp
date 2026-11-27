#!/bin/bash
# R69 phase 3: NCSEND=3 -- the echo server answers, the HLE hands the bytes to
# the engine's own recv path.  Does the client's netcode consume them?
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R69_rx.log}
CAP=${CAP:-/tmp/cap_rx.pcap}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$CAP" /tmp/R69_listen.log /tmp/R69_dgram_*.bin
tcpdump -i lo -n -s0 -w "$CAP" 'udp port 18567' >/tmp/R69_tcpdump.log 2>&1 &
TCPD=$!
nice -n 19 python3 /root/bfh-work/bfh-runtime/R69_listen.py 18567 110 echo > /tmp/R69_listen.log 2>&1 &
LST=$!
sleep 2
echo "== $(date +%H:%M:%S) client FORCEJOIN NCSEND=3 (echo)"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=${FORCEJOIN_AT:-400} NCDBG=1 NCSEND=3 \
nice -n 19 timeout "${CLIT:-70}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
sleep 1; kill $TCPD 2>/dev/null; wait $TCPD 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null
echo "== listener (head)"; head -20 /tmp/R69_listen.log
echo "== RX entregue ao jogo"; grep -n '\[nc\] RX' "$LOG" | head -10
echo "== RESULTADO DO CONNECT"; grep -n 'NetClient::connect ->\|join ->' "$LOG" | tail -3
echo "== SAIDA x (ultimas 4)"; grep 'SAIDA' "$LOG" | tail -4
echo "== pcap"; tcpdump -r "$CAP" -nn 2>/dev/null | head -12
