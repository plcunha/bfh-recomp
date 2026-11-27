#!/bin/bash
# R120 (card t_718a8c90) -- par do gate com o SCRIPT GM completo e o conserto do
# eax do recv (o laco do "74 xx" era o retorno do tick lido como comprimento).
# Rodada com teto de log: o laco gerava >1 GB; aqui um watchdog mata o guest se
# /tmp/<TAG>_client.log passar de MAXLOG bytes.
set -u
TAG=${TAG:-R120A}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
export TAG CLIT=${CLIT:-150} SRVT=${SRVT:-175} FJAT=${FJAT:-400} FJQUIT=0 FJEXIT=0
export MATCH=${MATCH:-/tmp/match7}
export SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
export GLDUMP=${GLDUMP:-400,900,1400,2000,2600,3200,4000}
# (card t_718a8c90) nivel no CLIENTE: MAPADD enche a maplist do engine e
# FORCELEVEL chama Game::loadLevel no GameClient depois do roster ack.
export MAPADD=${MAPADD:-seaside_skirmish,gpm_tdm}
export FORCELEVEL=${FORCELEVEL:-1}
export FORCELEVEL_AT=${FORCELEVEL_AT:-}
MAXLOG=${MAXLOG:-350000000}
mkdir -p "$MATCH"
rm -f /tmp/${TAG}_client.log /tmp/${TAG}_server.log
( while :; do s=$(stat -c%s "/tmp/${TAG}_client.log" 2>/dev/null || echo 0)
    if [ "$s" -gt "$MAXLOG" ]; then echo "[watchdog] log $s > $MAXLOG: matando exe" >&2; pkill -9 -x exe; fi
    sleep 2; done ) &
WD=$!
trap 'kill $WD 2>/dev/null' EXIT
cd /root/bfh-work/bfh-runtime && ./R101_pair.sh
