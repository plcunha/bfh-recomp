#!/bin/bash
# R69 phase 2: with NCSEND=2 the HLE bridges the client's datagram out to a real
# UDP socket -> 127.0.0.1:18567.  Prove it with a listener + tcpdump.
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R69_bridge.log}
CAP=${CAP:-/tmp/cap.pcap}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$CAP" /tmp/R69_listen.log /tmp/R69_dgram_*.bin
tcpdump -i lo -n -s0 -w "$CAP" 'udp port 18567' >/tmp/R69_tcpdump.log 2>&1 &
TCPD=$!
nice -n 19 python3 /root/bfh-work/bfh-runtime/R69_listen.py 18567 110 > /tmp/R69_listen.log 2>&1 &
LST=$!
sleep 2
echo "== $(date +%H:%M:%S) client FORCEJOIN NCSEND=2"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=${FORCEJOIN_AT:-400} NCDBG=1 NCSEND=2 \
nice -n 19 timeout "${CLIT:-70}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
sleep 1; kill $TCPD 2>/dev/null; wait $TCPD 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null
echo "== listener"; cat /tmp/R69_listen.log
echo "== [nc] bridge/send/rx"; grep -nE '\[nc\] (SEND|BRIDGE|bridge|RX|#1 |#2 |#3 )' "$LOG" | head -40
echo "== [nc] SAIDA (primeiras 5)"; grep -n 'SAIDA' "$LOG" | head -5
echo "== [net] count: $(grep -c '\[net\]' "$LOG")"
echo "== pcap $(stat -c %s "$CAP") bytes"
tcpdump -r "$CAP" -nn 2>/dev/null | head -10
