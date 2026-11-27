#!/bin/bash
# t_dbeaa80c / R340A: mede a cadeia do .con do modo depois do fix do ultimo segmento.
# Nao edita fonte: usa so knobs existentes (GTRACE, FILEDBG, HEAPSCAN, CENSUS).
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R340A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR340A \
FORCEJOIN_QUIT=0 \
CLIT=175 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 GTRACE=0x81f407,0x81f01d,0x81effa GTRACE_ARGS=1 HEAPSCAN=dfb1f4,dfa5b4,df90a4,dee6ec,e06254,e1eb3c HEAPSCAN_AT=900 HEAPSCAN_EVERY=250" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R340A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R340A_runner.log
