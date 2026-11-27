#!/bin/bash
# t_dbeaa80c / R341A: CGLSRV=1 -> startLevel le byte[cgl+0x51]=1 -> rotulo "host"
# (0x50edbe lido em 0x514d8b) -> v_arg1=="host" -> bloco Object.create do
# GamePlayObjects.con DEVE rodar. Mede HEAPSCAN das 6 vtables + census + .mesh.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R341A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR341A \
FORCEJOIN_QUIT=0 \
CLIT=175 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 CGLSRV=1 LVDBG=900 HEAPSCAN=dfb1f4,dfa5b4,df90a4,dee6ec,e06254,e1eb3c HEAPSCAN_AT=900 HEAPSCAN_EVERY=250" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R341A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R341A_runner.log
