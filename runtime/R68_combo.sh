#!/bin/bash
# R68 combo: the CLIENT process (a) starts its own local game through
# tutorialStart->hostServer (initializes the engine's network layer and the
# 18567 listener via NETLISTEN), then (b) is driven through the CLIENT branch
# of 0x408d3b (FORCEJOIN) so the game's own GameClient::join/NetClient::connect
# dials 127.0.0.1:18567 -- inside the same process, with the pump draining it.
set -u
GAME=/root/bfh-work/poc/game
RUN=${RUN:-20}
LOG=/tmp/R68_combo_$RUN.log
PCAP=/tmp/R68_combo_$RUN.pcap
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1
tcpdump -i lo -n -s0 'udp port 18567' -w "$PCAP" > /tmp/R68_combo_tcp_$RUN.log 2>&1 &
TCPID=$!
sleep 1
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPUMP_LOG=64 \
KICK_TUTORIAL="${KICK_TUTORIAL:-700}" \
FORCEJOIN="${FORCEJOIN:-1}" FORCEJOIN_AT="${FORCEJOIN_AT:-1400}" \
nice -n 19 timeout "${CLIT:-220}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
kill -9 $TCPID 2>/dev/null
echo "== pcap $(stat -c%s "$PCAP" 2>/dev/null || echo 0) B"; tcpdump -nr "$PCAP" 2>/dev/null | head -25
echo "== join/connect/net"
grep -nE "\[forcejoin\]|\[kick\]|\[netlisten\]|\[netpump\] (rx|hb)|NetClient|1[0-9]{3}ms rx|client.zip|Levels/|archive.md5" "$LOG" | head -60
