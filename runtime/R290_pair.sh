#!/bin/bash
# R290 (card t_d4b723a2) -- par do gate AT=900 com FORCEJOIN_QUIT configuravel.
# Igual ao R284_pair.sh, mas:
#   * FORCEJOIN_QUIT passa a ser knob (default 1 = caminho do teardown);
#   * GDBAT=<n>: se >0, poe um vigia que espera a marca do quit no log e tira
#     <n> backtraces de TODAS as threads com gdb (amostra do laco que trava).
# Mede: presents depois do 900 e o estado do main thread no teardown.
set -u
# (card t_49baaf1c) SERIALIZACAO ENTRE WORKERS: mais de um card do board roda este
# script ao mesmo tempo no MESMO binario, no MESMO diretorio de jogo e no MESMO
# /tmp/${TAG}_client.log -- e cada um faz `pkill -9 -x exe` no inicio e no fim, de
# modo que a rodada do segundo mata a do primeiro (medido: log de 36 KB, "grep: log:
# No such file" por causa do `rm -f` do outro).  O flock abaixo faz as rodadas
# ENFILEIRAREM em vez de se matarem: quem nao pega o lock espera (ate BFLOCK_WAIT
# segundos, default 900) e so entao roda.  Nao muda nada do que cada rodada mede.
BFLOCK=${BFLOCK:-/tmp/bfh_run.lock}
BFLOCK_WAIT=${BFLOCK_WAIT:-900}
exec 9>"$BFLOCK"
if ! flock -w "$BFLOCK_WAIT" 9; then
  echo "!! outro worker ainda esta rodando (lock $BFLOCK): desisto sem rodar" >&2
  exit 75
fi
echo "== lock $BFLOCK adquirido (TAG=${TAG:-R290A}) $(date +%H:%M:%S)"
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R290A}
BIN=${BIN:-/tmp/bfh-fault}
MATCH=${MATCH:-/tmp/match32}
SRVT=${SRVT:-235}
CLIT=${CLIT:-200}
FORCEJOIN_QUIT=${FORCEJOIN_QUIT:-1}
FORCEJOIN_QUIT_AT=${FORCEJOIN_QUIT_AT:-0}
EXIT_SECS=${EXIT_SECS:-8}
GDBAT=${GDBAT:-0}
GDBWAIT=${GDBWAIT:-3}
GDBGAP=${GDBGAP:-3}
GDBMARK=${GDBMARK:-"quit: \[BF2Engine"}
GLDUMP=${GLDUMP:-400,900,1400,2000}
BTAT=${BTAT:-1400}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
FAULTSTOP=${FAULTSTOP:-}
FAULTMARK=${FAULTMARK:-}
FATALBT=${FATALBT:-}
SWFAPI=${SWFAPI:-}
TXTT=${TXTT:-}
BKWATCH=${BKWATCH:-}
NETOPIMPL_TXN=${NETOPIMPL_TXN:-9}
FORCEJOIN_AT=${FORCEJOIN_AT:-900}
EXTRA=${EXTRA:-}
mkdir -p "$MATCH"
LOG="/tmp/${TAG}_client.log"
rm -f "$LOG" "/tmp/${TAG}_server.log"
pkill -9 -x exe 2>/dev/null; sleep 1

cd "$RT" || exit 1
TAG="$TAG" MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=1 SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 R100_server.py 18567 "$SRVT" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
echo "server pid=$SRV script=$SCRIPT at=$FORCEJOIN_AT bin=$BIN quit=$FORCEJOIN_QUIT quit_at=$FORCEJOIN_QUIT_AT"
sleep 1

cd "$GAME" || { kill -9 "$SRV"; exit 1; }
env BFH_CMDLINE="${CMDLINE:-bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero}" \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT="$FORCEJOIN_AT" FORCEJOIN_QUIT="$FORCEJOIN_QUIT" \
FORCEJOIN_QUIT_AT="$FORCEJOIN_QUIT_AT" \
FORCEJOIN_EXIT_SECS="$EXIT_SECS" \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=${NETOPIMPL:-9} NETOPIMPL_TXN="$NETOPIMPL_TXN" NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
CENSUS=1 FXVEC=1 COMWHO=1 BTAT="$BTAT" \
DRAWSEQ=1400 GLDUMP="$GLDUMP" GLDUMPDIR="$MATCH" \
FAULTSTOP="$FAULTSTOP" FAULTMARK="$FAULTMARK" FATALBT="$FATALBT" \
SWFAPI="$SWFAPI" TXTT="$TXTT" BKWATCH="$BKWATCH" $EXTRA \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
echo "client pid=$CLI log=$LOG"

if [ "$GDBAT" -gt 0 ]; then
  for i in $(seq 1 "$CLIT"); do
    grep -q "$GDBMARK" "$LOG" 2>/dev/null && break
    sleep 1
  done
  sleep "$GDBWAIT"
  for k in $(seq 1 "$GDBAT"); do
    P=$(pgrep -x exe | head -1)
    echo "=== gdb sample $k (exe pid $P) ==="
    [ -n "$P" ] && nice -n 19 gdb -p "$P" -batch -ex "set pagination off" \
        -ex "info threads" -ex "thread apply all bt 25" 2>&1 | grep -vE "debuginfod|^$" | sed -n '1,150p'
    grep -E "\[gl\] present=" "$LOG" | tail -2
    sleep "$GDBGAP"
  done
  if [ "${KILLAFTER:-0}" -gt 0 ]; then echo "== killing exe after sampling"; pkill -9 -x exe; fi
fi

wait "$CLI"; echo "client rc=$?"
sleep 1
pkill -9 -x exe 2>/dev/null
kill -9 "$SRV" 2>/dev/null
echo "== faults: $(grep -c 'host fault' "$LOG")"
echo "== faulttotal:"; grep -E "\[faulttotal\]" "$LOG" | tail -3
echo "== presents: $(grep -c '\[gl\] present=' "$LOG")"
grep -oE "\[gl\] present=[0-9]+" "$LOG" | sed "s/.*=//" | tr "\n" " "; echo
echo "== quit/teardown:"; grep -nE "forcejoin|Goodbye|WinHttpCloseHandle|teardown" "$LOG" | tail -12
echo "== PNGs"; md5sum "$MATCH"/*.png 2>/dev/null
echo done
