#!/bin/bash
# t_dbeaa80c / R343A: o console EXECUTA as linhas de um .con que eu mando rodar?
# Sonda: probe_exec_t_dbeaa80c.con contem `run NoSuchProbe_zzz.con`. Se o console
# executar a linha, aparece [script] vt+0x18 path="NoSuchProbe_zzz.con" -> 0x0.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R343A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR343A \
FORCEJOIN_QUIT=0 \
CLIT=150 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 CGLSRV=1 RUNCON=probe_exec_t_dbeaa80c.con RUNCON_USE=24 RUNCON_AT=1300" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R343A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R343A_runner.log
