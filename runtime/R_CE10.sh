#!/bin/bash
# Card t_ce534133 — CE10: QUAL logica roda por frame em 401+?
#  0x4c570c = MainMenuLogic::update   (vt 0x95a164 slot 9) -- toca o filme do front end
#  0x4c5b6c = BetweenRoundsLogic::update (vt 0x95ac4c slot 9)
#  0x4c4c55 = MainMenuLogic slot 6 (render/onFrame?)
#  GTRACE imprime entrada/saida com o present corrente no log, entao a contagem por era
#  (menu/level/401+) sai da intercalacao com as linhas [census].
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE10}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402,4100}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
