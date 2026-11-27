#!/bin/bash
# t_dbeaa80c / R344A: POR QUE o .con aberto nao executa? GTRACE nos DOIS slots
# virtuais do objeto-entrada: vt+0x38 = 0x835f9b (tamanho, GetFileSize([ent+0x10]))
# e vt+0x10 = 0x836968 (leitura). Liga o `if v_arg1 == host` (CGLSRV=1).
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R344A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR344A \
FORCEJOIN_QUIT=0 \
CLIT=150 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 FILEDBG=1 CGLSRV=1 GTRACE=0x835f9b,0x836968 GTRACE_ARGS=0" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R344A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R344A_runner.log
