#!/bin/bash
# R68 gate attempt #1: server on 18567 + client that starts the match through
# the engine's own tutorialStart (KICK_TUTORIAL), capturing UDP 18567 on lo.
set -u
GAME=/root/bfh-work/poc/game
RUN=${RUN:-1}
SRVLOG=/tmp/R68_srv_$RUN.log
CLILOG=/tmp/R68_cli_$RUN.log
PCAP=/tmp/R68_cap_$RUN.pcap
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; pkill -9 tcpdump 2>/dev/null; sleep 1

echo "== $(date +%H:%M:%S) server"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPUMP_LOG=64 \
nice -n 19 timeout 300 /tmp/bfh-crt ./bfheroes.exe > "$SRVLOG" 2>&1 &
SRVPID=$!
for i in $(seq 1 90); do
  sleep 1
  if grep -q "\[netlisten\] vt+0x10" "$SRVLOG" 2>/dev/null; then echo "== listener up after ${i}s"; break; fi
done
ss -uanp 2>/dev/null | grep 18567
ss -uan | awk '/:18567/{print "   Recv-Q="$2}'

echo "== $(date +%H:%M:%S) tcpdump"
tcpdump -i lo -n -s0 'udp port 18567' -w "$PCAP" > /tmp/R68_tcpdump_$RUN.log 2>&1 &
TCPID=$!
sleep 2

echo "== $(date +%H:%M:%S) client (KICK_TUTORIAL)"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
KICK_TUTORIAL="${KICK_TUTORIAL:-}" SRVDBG=1 GTRACE="${GTRACE:-0x408d3b}" \
nice -n 19 timeout "${CLIT:-200}" /tmp/bfh-crt ./bfheroes.exe > "$CLILOG" 2>&1 &
CLIPID=$!

for i in $(seq 1 100); do
  sleep 2
  PK=$(grep -c '\[netpump\] rx #' "$SRVLOG" 2>/dev/null)
  echo "--- t=${i}x2s pump-rx=${PK:-0} pcap=$(stat -c%s "$PCAP" 2>/dev/null || echo 0)B"
  if [ "${PK:-0}" -gt 0 ]; then echo "    *** DATAGRAM SEEN ***"; break; fi
  if ! kill -0 $CLIPID 2>/dev/null; then echo "    client exited"; break; fi
done

sleep 3
kill -9 $CLIPID $TCPID 2>/dev/null
pkill -9 -x exe 2>/dev/null
sleep 1
echo "== pcap"; ls -l "$PCAP"; tcpdump -nr "$PCAP" 2>/dev/null | head -20
echo "== client: join/kick/map"
grep -nE "\[kick\]|\[srv\] 0x408d3b|\[gt\].*408d3b|GSJoin|18567|client.zip|Levels/|archive.md5|spawn|Loading" "$CLILOG" | head -40
echo "== server pump"; grep -n "netpump\|netproto\|rx #" "$SRVLOG" | head -20
