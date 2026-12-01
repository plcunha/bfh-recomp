#!/bin/bash
# Card t_63791db4 — SC1: reposta (10,3) (criar logica de tela pelo registry) em
# dispatch 600 e a cada 200 depois (SCPOST_KEEP=1), medindo se [0x115cdc8] volta
# e se o laco de frame (0x406eca) volta a tickar/draw UI.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-SC1}
export BIN=${BIN:-/tmp/bfh-sc1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export FJAT=${FJAT:-400}
export GLDUMP=${GLDUMP:-401,650,900,1200}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 VIEWWATCH=1 VIEWDUMP=1 SCPOST_AT=600 SCPOST_KEEP=1 DRAWLOG=650,700 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
