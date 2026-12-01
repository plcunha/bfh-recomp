#!/bin/bash
# Card t_63791db4 — B3: contraprova do join. FORCEJOIN so' em dispatch 6000:
# o nivel deve continuar a 66 draws em 401+ (o corte 66->4 e' do join, nao do render).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-B3}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export FJAT=${FJAT:-6000}
export GLDUMP=${GLDUMP:-401,1000,2000}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 DRAWLOG=401,1000 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
