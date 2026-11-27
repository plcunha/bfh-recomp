#!/bin/bash
# R72: com 0x82c2b9 liftado, achar ONDE a thread do NetClient para depois do
# accept.  SIGUSR1 (handler do runtime) despeja eip/esp/ebp de cada CPU de
# thread guest; WAITLOG=1 mostra kind/signal/waits dos handles.
set -u
GAME=/root/bfh-work/poc/game
LOG=${LOG:-/tmp/R72_probe.log}
CAP=${CAP:-/tmp/R72_probe.pcap}
SRVLOG=${SRVLOG:-/tmp/R72_probe_server.log}
SID=${SID:-0x5A}
DUMPAT=${DUMPAT:-"20 40 55"}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$CAP" "$SRVLOG" /tmp/R72_probe_dgram_*.bin
tcpdump -i lo -n -s0 -w "$CAP" 'udp port 18567' >/tmp/R72_probe_tcpdump.log 2>&1 &
TCPD=$!
nice -n 19 python3 /root/bfh-work/bfh-runtime/R70_server.py 18567 110 "$SID" accept 0 1 0 > "$SRVLOG" 2>&1 &
LST=$!
sleep 2
echo "== $(date +%H:%M:%S) client FORCEJOIN NCSEND=3 (WAITLOG)"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=${FORCEJOIN_AT:-400} NCDBG=1 NCSEND=3 WAITLOG=1 \
nice -n 19 timeout "${CLIT:-70}" /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
sleep 3
for t in $DUMPAT; do
  sleep "$t"
  if kill -0 $CLI 2>/dev/null; then
    echo "== $(date +%H:%M:%S) SIGUSR1 @${t}s (pid $CLI)" >> /tmp/R72_probe_marks.txt
    kill -USR1 $CLI 2>/dev/null
  fi
done
wait $CLI; echo "== exit=$? $(date +%H:%M:%S)"
sleep 1; kill $TCPD 2>/dev/null; wait $TCPD 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null
echo "== servidor"; head -30 "$SRVLOG"
echo "== dumps"; grep -n "\[dump\]" "$LOG" | head -40
echo "== thread"; grep -n "\[thread\]" "$LOG" | head
echo "== missing"; grep -n "\[missing\]" "$LOG" | head
echo "== RX entregue: $(grep -c '\[nc\] RX' "$LOG")"
