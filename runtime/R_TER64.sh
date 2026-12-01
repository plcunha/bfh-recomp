#!/bin/bash
# Card t_97aa2d2d — TER64: A/B do frame do nivel (present 400).
#  1) base            : RTIMG/RTDUMP (imagens de rt26/rt27/backbuffer)
#  2) BBCLEAR=1       : back buffer limpo antes do frame -> o que ESTE frame pinta
#  3) SCNMARG=1.0     : sem a margem de 15%
#  4) SCNMARG=1.0 SCNUNION=0 : margem + camera por declaracao
#  5) SCNUNION=0      : camera por declaracao com a margem atual
cd /root/bfh-work/bfh-runtime || exit 1
BIN=/tmp/bfh-t920
run(){ # tag extra
  TAG="$1"; EXTRAK="$2"
  export TAG BIN EXTRAK
  export MATCH=/tmp/match$TAG
  export CLIT=${CLIT:-130} SRVT=100
  export GLDUMP=399,400,401
  export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=40 CLRSPIN=1 CLRCAP=2000 SCENELOG=1 $EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
run TER64A "RTDUMP=400 RTIMG=400,401 RTLOG=400"
run TER64B "RTDUMP=400 RTIMG=400,401 BBCLEAR=1"
run TER64C "SCNMARG=1.0"
run TER64D "SCNMARG=1.0 SCNUNION=0"
run TER64E "SCNUNION=0"
