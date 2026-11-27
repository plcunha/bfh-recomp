#!/bin/bash
# t_dbeaa80c / R342A: Object.create FUNCIONA neste processo? Roda um .con de sonda
# (sem `if v_arg1 == host`) pelo MESMO executor do console (RUNCON_USE=24) e mede
# HEAPSCAN das vtables ObjectSpawner (df90a4) / ControlPoint (dfb1f4) depois.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R342A \
BIN=/tmp/bfh-r334 \
MATCH=/tmp/matchR342A \
FORCEJOIN_QUIT=0 \
CLIT=175 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 FILEDBG=1 CGLSRV=1 RUNCON=probe_osm_t_dbeaa80c.con RUNCON_USE=24 RUNCON_AT=1400 HEAPSCAN=dfb1f4,dfa5b4,df90a4,dee6ec,e06254,e1eb3c HEAPSCAN_AT=1600 HEAPSCAN_EVERY=200" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R342A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R342A_runner.log
