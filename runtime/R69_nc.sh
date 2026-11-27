#!/bin/bash
# R69: which `push 4` in 0x82bfa5 fires, and does the packet builder send?
# Client only; tcpdump on loopback catches the datagram if it ever leaves.
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R69_nc.log}
CAP=${CAP:-/tmp/R69_cap.pcap}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$CAP"
tcpdump -i lo -n -s0 -w "$CAP" 'udp port 18567' >/tmp/R69_tcpdump.log 2>&1 &
TCPD=$!
sleep 1
echo "== $(date +%H:%M:%S) client FORCEJOIN NCDBG NCSEND"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=${FORCEJOIN_AT:-400} NCDBG=1 NCSEND=1 \
nice -n 19 timeout "${CLIT:-80}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
sleep 1
kill $TCPD 2>/dev/null; wait $TCPD 2>/dev/null
echo "== [nc] lines"
grep -n '\[nc\]' "$LOG" | head -80
echo "== [forcejoin] lines"
grep -n '\[forcejoin\]' "$LOG" | head -30
echo "== [net] lines: $(grep -c '\[net\]' "$LOG")"
grep -n '\[net\]' "$LOG" | head -10
echo "== pcap"
ls -la "$CAP"
tcpdump -r "$CAP" -nn -X 2>/dev/null | head -60
