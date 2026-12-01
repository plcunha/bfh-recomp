#!/bin/bash
# Card t_392ed144 — G2b: caminho HOST (fase SERVIDOR do 0x408d3b, dispatch 350)
# com FJAT=6000 (sem join de cliente).  Mede se o GameClient/nivel do ramo host
# TEM player local / PCO / camera / views / hud -- consultas baratas (sem HEAPSCAN).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-G2B}
export BIN=${BIN:-/tmp/bfh-g3}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-310}
export FJAT=${FJAT:-6000}
export GLDUMP=${GLDUMP:-401,900}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,900 PLDBG=-1 BKWATCH=1 VIEWWATCH=1 COLLECTDBG=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
