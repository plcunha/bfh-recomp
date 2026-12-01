#!/bin/bash
# Card t_ce534133 — CE7: em QUE estado o guest esta no frame de 401+ (4 draws)?
#  PRESENTBT=402   backtrace guest do laco de frame no present 402 (quem chama Present)
#  FLOWLOG=1       nomeia as logicas ativas (globais 0x86549c/0x864f88)  todo 500 frames
#  GTRACE=0x94cdfb slot de vtable do BF2HudManager (update do HUD): conta chamadas no ingame
#  CENSUS=1 GLDUMP=402,4100  census por frame + PNG do frame de 4 draws
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE7}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402,4100}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 TREE1=1 TREE_CAP=2500 CENSUS=1 FLOWLOG=1 PRESENTBT=402 GTRACE=0x94cdfb GTRACE_ARGS=0 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
