#!/bin/bash
# t_dbeaa80c / R338A: o EXECUTOR REAL do console (0x80d9e1) resolve
# "ObjectTemplate.create ObjectSpawner"?  Se sim (template no HEAPSCAN), a
# cadeia do .con so' pode estar parando ANTES do exec; se nao, o registro de
# comandos do Console esta vazio e e' esse o muro.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
export RCREAL='ObjectTemplate.create ObjectSpawner R338_TESTX'
export RCREAL_AT=1300
TAG=R338A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR338A \
FORCEJOIN_QUIT=0 \
CLIT=155 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 SCRDBG=1 HEAPSCAN=df9354,dfb694,df90a4,e9d6ec,ea061c HEAPSCAN_AT=1400 HEAPSCAN_EVERY=120 GTRACE=0080d9e1 GTRACE_ARGS=1" \
  nice -n 19 ./R290_pair.sh > /tmp/R338A_runner.log 2>&1
echo "EXIT=$?" >> /tmp/R338A_runner.log
