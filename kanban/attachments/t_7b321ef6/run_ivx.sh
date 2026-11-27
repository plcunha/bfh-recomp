#!/bin/bash
# card t_7b321ef6: servico de intervalos do AVM1 (0x7059887a) + deref (0x705980bd)
# + caminho de disparo (0x70569008 ret 0x7059898b) + log do player (0x70587526/59).
# Knob: SWFIVX=1.  Base: /tmp/run_swffrm.sh (t_8cfebf32 / t_2d4474e4).
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-IVX1}
BIN=${BIN:-/tmp/bfh-ivx}
SRV_LOG=/tmp/${TAG}_server.log
CLI_LOG=/tmp/${TAG}_client.log
CLIT=${CLIT:-200}
SRVT=${SRVT:-240}
FJAT=${FJAT:-900}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
exec 9>/tmp/bfh_run.lock
flock -w 900 9 || { echo "lock busy"; exit 1; }

REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=2 SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 "$RT/R100_server.py" 18567 "$SRVT" 0x5A \
  > "$SRV_LOG" 2>&1 &
SRVPID=$!
sleep 2
echo "server pid=$SRVPID (log $SRV_LOG)" >&2

BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FJAT" FORCEJOIN_QUIT=0 NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CGLSRV=1 CENSUS=1 \
DTFIX="${DTFIX:-}" \
SWFTICK=1 SWFFRM=1 SWFIV=1 SWFINT=1 SWFNAT4=1 SWFIVX=1 \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID bin=$BIN dtfix=${DTFIX:-off} (log $CLI_LOG)" >&2
wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

echo "=== ivx instalacao ==="; grep -E '^\[ivx\]|^\[ivsvc\] #1 |^\[swfint\]' "$CLI_LOG" | head -8
echo "=== ivsvc/ivd (primeiros 60) ==="; grep -E '^\[ivsvc\]|^\[ivd\]|^\[aslog\]' "$CLI_LOG" | head -60
echo "=== ivd ultimos ==="; grep -E '^\[ivd\]|^\[ivsvc\] resumo' "$CLI_LOG" | tail -12
echo "=== swfnat4 ==="; grep 'swfnat4\]' "$CLI_LOG" | head -20
echo "=== contagem ==="; grep -c '^\[ivsvc\]' "$CLI_LOG"; grep -c '^\[ivd\]' "$CLI_LOG"; grep -c '^\[aslog\]' "$CLI_LOG"
echo "=== host faults ==="; grep 'host faults\|faulttotal' "$CLI_LOG" | tail -3
echo "=== rc=$RC ==="
