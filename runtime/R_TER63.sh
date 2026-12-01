#!/bin/bash
# Card t_97aa2d2d — TER63: ONDE estao os pixels pretos do frame 400 (nivel).
#  DRAWLOG=400  draw a draw com alvo/clears (ordem real do frame)
#  RTDUMP=400   conteudo do back buffer + de cada alvo escrito no frame
#  RTLOG=400    split de draws/tris por alvo
#  TRIDBG=400   [scnbb] bbox da camera + area NDC de cada triangulo (sum_px)
#  GLDUMP=399,400,401 pngs
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-TER63}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=399,400,401
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=400 RTDUMP=400 RTLOG=400 TRIDBG=400 GATE=400 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
