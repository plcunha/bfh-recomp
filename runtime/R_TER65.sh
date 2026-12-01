#!/bin/bash
# Card t_97aa2d2d — TER65: o frame do nivel e MONTAGEM?  (BBCLEAR=1 limpa o back
# buffer antes dos draws do frame; RTIMG grava rt26/rt27/backbuffer como PNG para
# comparacao pixel a pixel).  Segunda rodada valida o A/B da margem (SCNMARG=1.0).
cd /root/bfh-work/bfh-runtime || exit 1
BIN=/tmp/bfh-t920
run(){ # tag extra
  TAG="$1"; EXTRAK="$2"
  export TAG BIN EXTRAK
  export MATCH=/tmp/match$TAG
  export CLIT=${CLIT:-350} SRVT=100
  export GLDUMP=398,399,400,401
  export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=40 CLRSPIN=1 CLRCAP=2000 SCENELOG=1 $EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
run TER65A "RTLOG=400 RTDUMP=398,400 RTIMG=398,399,400,401 BBCLEAR=1"
run TER65B "RTDUMP=400 RTIMG=400 SCNMARG=1.0"
