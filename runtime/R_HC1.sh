#!/bin/bash
# Card t_771745e0 — HC1: join em dispatch 400, SEM SCPOST, com HUDCNT em
# 0x94cdfb (ClientGameLogic::update) e 0x50fdd4. Mede se o corpo liftado de
# sub_missing.c executa sem travar (contador, nunca GTRACE).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-HC1}
export BIN=${BIN:-/tmp/bfh-hc1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export FJAT=${FJAT:-400}
export GLDUMP=${GLDUMP:-401,440,500}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 VIEWWATCH=1 HUDCNT=0x94cdfb,0x50fdd4 HUDCNT_EVERY=500 HUDCNT_ARGS=0x94cdfb ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
