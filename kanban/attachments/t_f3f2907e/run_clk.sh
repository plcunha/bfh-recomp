#!/bin/bash
# card t_f3f2907e: conserto do relogio do guest (vclock_tick no swap chain +
# host_us sem tick).  Base: /tmp/run_ivx.sh (t_7b321ef6).
# Knob extra: DTTRACE (dt medio), VCLKDBG (passo do relogio virtual).
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-CLK1}
BIN=${BIN:-/tmp/bfh-clk}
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
DTTRACE=1 VCLKDBG="${VCLKDBG:-1}" \
SWFTICK=1 SWFFRM=1 SWFIV=1 SWFINT=1 SWFNAT4=1 SWFIVX=1 \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$CLI_LOG" 2>&1 &
CLIPID=$!
echo "client pid=$CLIPID bin=$BIN dtfix=${DTFIX:-off} (log $CLI_LOG)" >&2
wait "$CLIPID"; RC=$?; echo "client rc=$RC" >&2
sleep 1; kill -9 "$SRVPID" 2>/dev/null
pkill -9 -x exe 2>/dev/null

echo "=== vclktick (primeiros) ==="; grep '^\[vclktick\]' "$CLI_LOG" | head -6
echo "=== dttrace (amostras) ==="; grep -E '^\[dttrace\] (#1 |#500 |#1000 |#1500 |#2000 |#2500 |#3000 |sum|vclock)' "$CLI_LOG" | head -30
echo "=== ivsvc resumo ==="; grep '^\[ivsvc\] resumo' "$CLI_LOG" | head -30
echo "=== ivsvc fogos ==="; grep -c 'FOGO' "$CLI_LOG"
echo "=== fluxo ==="; grep -E 'flowstate|TEXT IS Done|CharacterSelection|checkAutoLogin' "$CLI_LOG" | tail -20
echo "=== swfiv ==="; grep '^\[swfiv\]' "$CLI_LOG" | tail -8
echo "=== pp ==="; grep '^\[pp\] frame' "$CLI_LOG" | tail -4
echo "=== presents ==="; grep -c 'IDirect3DSwapChain9::Present' "$CLI_LOG"; grep -c 'IDirect3DDevice9::Present' "$CLI_LOG"
echo "=== host faults ==="; grep 'host faults\|faulttotal' "$CLI_LOG" | tail -3
echo "=== rc=$RC ==="
