#!/bin/bash
# Card t_63791db4 — M1: quem submete os 4 draws de 401+ e o que muda vs 400.
#   DRAWLOG + GUESTBT nos presents 400/401/402 (pilha guest do 1o draw de cada)
#   GLDUMP 400/401/410 para comparar frames
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-M1}
export BIN=${BIN:-/tmp/bfh-lg1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-400,401,410}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=400,401,402 GUESTBT=400,401,402 SCENELOG=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
