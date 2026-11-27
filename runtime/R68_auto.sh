#!/bin/bash
# R68: AUTOHOST=3 (startTutorial in a guest thread, frame loop kept alive) so
# the engine's own server start initializes the network layer, then FORCEJOIN
# drives the CLIENT branch of 0x408d3b -> GameClient -> NetClient::connect
# -> datagram to 127.0.0.1:18567 (this same process's listener).
set -u
GAME=/root/bfh-work/poc/game
RUN=${RUN:-30}
LOG=/tmp/R68_auto_$RUN.log
PCAP=/tmp/R68_auto_$RUN.pcap
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1
tcpdump -i lo -n -s0 'udp port 18567' -w "$PCAP" > /tmp/R68_auto_tcp_$RUN.log 2>&1 &
TCPID=$!
sleep 1
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPUMP_LOG=64 \
AUTOHOST="${AUTOHOST:-3}" FORCEJOIN=1 FORCEJOIN_HOLD=1 \
FORCEJOIN_AT="${FORCEJOIN_AT:-2500}" \
nice -n 19 timeout "${CLIT:-240}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
kill -9 $TCPID 2>/dev/null
echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"
tcpdump -nr "$PCAP" 2>/dev/null | head -20
grep -nE "\[forcejoin\]|\[keepstart\]|\[netlisten\]|\[netpump\] (rx|hb)|client.zip|Levels/|archive.md5" "$LOG" | head -50
