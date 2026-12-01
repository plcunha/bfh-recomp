#!/bin/bash
# Card t_ce534133 — CE2: mesmos knobs do TER64 + FXTRACE nos frames do scoreboard.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE2}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,403 TRIDBG=402 GATE=402 ANAT=401,402,20 FXTRACE=402,403 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
