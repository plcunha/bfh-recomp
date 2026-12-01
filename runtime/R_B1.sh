#!/bin/bash
# Card t_63791db4 — B1: (5,5) no barramento (BUSQ) + quem escreve a lista de views
# (VIEWWATCH/VIEWREGW) na transicao present 401->402 (FORCEJOIN em dispatch 400).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-B1}
export BIN=${BIN:-/tmp/bfh-bus1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export FJAT=${FJAT:-400}
export GLDUMP=${GLDUMP:-401,403,410}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403 SCENELOG=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
