#!/bin/bash
# Card t_ce534133 — CE8: estado do guest em 401+ SEM GTRACE (o 0x94cdfb nao tem corpo
# liftado e o GTRACE o engole, travando em 351).
#  FLOWLOG=1     nomeia as logicas ativas (globais 0x86549c/0x864f88) a cada 500 frames
#  PRESENTBT=402 backtrace guest do laco de frame no present 402
#  CENSUS=1 GLDUMP=402,4100
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE8}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402,4100}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 FLOWLOG=1 PRESENTBT=402 PRESENTBT_N=3 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
