#!/bin/bash
# R67: does the real client (same exe, non-dedicated) send a datagram to 18567
# when told to join directly?  Server runs with the engine transport pump.
set -u
GAME=/root/bfh-work/poc/game
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1

echo "== $(date +%H:%M:%S) start server"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPUMP_LOG=200 NPBURST=32 \
nice -n 19 timeout 210 /tmp/bfh-crt ./bfheroes.exe > /tmp/R67_srv_join.log 2>&1 &
SRVPID=$!

for i in $(seq 1 60); do
  sleep 1
  if grep -q "\[netlisten\] listener no 18567\|\[netlisten\] vt+0x10" /tmp/R67_srv_join.log 2>/dev/null; then
    echo "== $(date +%H:%M:%S) listener up after ${i}s"; break
  fi
done
ss -uanp | grep 18567

echo "== $(date +%H:%M:%S) start client with +joinServer"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +joinServer 127.0.0.1:18567' \
nice -n 19 timeout 120 /tmp/bfh-crt ./bfheroes.exe > /tmp/R67_cli_join.log 2>&1 &
CLIPID=$!

for i in $(seq 1 40); do
  sleep 2
  echo "--- t=${i}x2s  client-sockets:"
  ss -uanp 2>/dev/null | grep -E "exe|18567" | sed 's/^/    /'
  RQ=$(ss -uan 2>/dev/null | awk '/:18567/{print $2}' | head -1)
  echo "    Recv-Q(18567)=${RQ:-none}  pump-rx=$(grep -c 'rx #' /tmp/R67_srv_join.log 2>/dev/null)"
  if grep -q 'rx #' /tmp/R67_srv_join.log 2>/dev/null; then echo "    *** DATAGRAM SEEN ***"; break; fi
done

echo "== $(date +%H:%M:%S) killing"
kill -9 $CLIPID 2>/dev/null
pkill -9 -x exe 2>/dev/null
sleep 1
echo "== client log: 18567/join/connect mentions"
grep -inE "18567|joinServer|join address|GSJoinAddress|connects|Connected to server" /tmp/R67_cli_join.log | head -20
echo "== server log: pump"
grep -n "netpump\|netlisten" /tmp/R67_srv_join.log | head -20
echo "== sizes"; wc -l /tmp/R67_cli_join.log /tmp/R67_srv_join.log
