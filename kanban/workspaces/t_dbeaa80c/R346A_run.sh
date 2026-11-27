#!/bin/bash
# t_dbeaa80c / R346A: a classe CERTA do objeto-entrada de um .con servido por MOUNT
# (o nivel) e' vt=0x00e70b14, nao 0xe6f4e4: tamanho = 0x840ce3, leitura = 0x840d30
# (medido no R345A). GTRACE nos dois + a sonda probe_exec (que faz `run NoSuchProbe`).
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R346A \
BIN=/tmp/bfh-n12 \
MATCH=/tmp/matchR346A \
FORCEJOIN_QUIT=0 \
CLIT=150 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 FILEDBG=1 CGLSRV=1 RUNCON=probe_exec_t_dbeaa80c.con RUNCON_USE=24 RUNCON_AT=1400 GTRACE=0x840ce3,0x840d30 GTRACE_ARGS=0" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R346A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R346A_runner.log
