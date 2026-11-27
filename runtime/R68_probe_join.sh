#!/bin/bash
# R68 probe: can the engine's own console command "joinServer" make the client
# dial 18567?  Client only (no server) so a dial shows up as ICMP/unreachable
# but the SRVDBG/game log tells us whether 0x408d3b ran and what it decided.
set -u
GAME=/root/bfh-work/poc/game
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
echo "== $(date +%H:%M:%S) client + RCEXEC joinServer"
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
AUTOHOST=2 SRVDBG=1 GTRACE=0x408d3b,0x4f0ee5,0x44ea9a \
RCEXEC='joinServer' RCEXEC_ARGS='127.0.0.1:18567' RCEXEC_AT="${RCEXEC_AT:-400}" \
nice -n 19 timeout "${CLIT:-110}" /tmp/bfh-crt ./bfheroes.exe > "${LOG:-/tmp/R68_cli_join.log}" 2>&1
echo "== exit=$? $(date +%H:%M:%S)"
grep -nE "\[rcexec\]|\[srv\]|\[gt\]|\[keeploop\]|joinServer|18567" "${LOG:-/tmp/R68_cli_join.log}" | head -60
echo "== sizes"; wc -l "${LOG:-/tmp/R68_cli_join.log}"
