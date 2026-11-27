#!/bin/bash
# t_dbeaa80c / R345A: usa o binario do card vizinho (bfh-n12, tem o print dos slots
# do objeto-entrada) para VER a vtable/slots do .con do nivel e medir de novo as
# entidades com o rotulo "host" ligado (CGLSRV=1).
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R345A \
BIN=/tmp/bfh-n12 \
MATCH=/tmp/matchR345A \
FORCEJOIN_QUIT=0 \
CLIT=150 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 FILEDBG=1 CGLSRV=1 HEAPSCAN=dfb1f4,dfa5b4,df90a4,dee6ec,e06254,e1eb3c HEAPSCAN_AT=900 HEAPSCAN_EVERY=250" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R345A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R345A_runner.log
