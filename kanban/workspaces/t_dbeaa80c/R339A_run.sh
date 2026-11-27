#!/bin/bash
# t_dbeaa80c / R339A: o lookup de comando do Console (0x80a45a) durante a
# execucao do GamePlayObjects.con.  Mede quantas linhas chegam ao lookup e
# QUAL e' o retorno (0 = executou / 1 = nao achou / 2 = alias?).  Se todas
# voltarem != 0, o muro e' o registro de comandos, nao o .con nem o caminho.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R339A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR339A \
FORCEJOIN_QUIT=0 \
CLIT=150 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 SCRDBG=1 GTRACE=0080a45a,004ca2c8,004cacc5 HEAPSCAN=df9354,dfb694,df90a4,e9d6ec HEAPSCAN_AT=1400 HEAPSCAN_EVERY=300" \
  nice -n 19 ./R290_pair.sh > /tmp/R339A_runner.log 2>&1
echo "EXIT=$?" >> /tmp/R339A_runner.log
