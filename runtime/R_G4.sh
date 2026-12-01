#!/bin/bash
# Card t_392ed144 — G4: caminho HOST com o probe tag=3 (lista DEPOIS do push da
# view do player).  FJAT=6000 (sem join de cliente).  Responde: com Player +
# OverheadCamera + id(0x91cb47)!=0, o 0x4882de empurra a view?
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-G4}
export BIN=${BIN:-/tmp/bfh-g4}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-420}
export SRVT=${SRVT:-430}
export FJAT=${FJAT:-6000}
export GLDUMP=${GLDUMP:-401,900}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,900 PLDBG=-1 BKWATCH=1 VIEWWATCH=1 COLLECTDBG=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
