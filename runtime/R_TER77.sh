#!/bin/bash
# Card t_c5596296 — TER77: dumps literais dos alvos (RTIMG consertado) + quem o
# guest liga no present 400 (TEXLOG). Binario /tmp/bfh-t928 = t927 + fix do RTIMG.
#  E: default, RTIMG=400 RTDUMP=400 DRAWLOG=400 TEXLOG=400,401
#     -> tem que dar md5(frame_0400) == 3347628418a7adff918408bf50ac919f (t926/t927)
cd /root/bfh-work/bfh-runtime || exit 1
BASE="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 COMPDBG=1"
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t928 EXTRA="$BASE $2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-270} SRVT=${SRVT:-260} GLDUMP=399,400,401,402
  echo "=== $TAG extra=$2"
  ./R_T7A97AC19_pair.sh
  echo "### $TAG rc=$?"
}
one TER77E "DRAWLOG=400 RTDUMP=400 RTIMG=400 RTLOG=400 TEXLOG=400,401 GATE=400"
