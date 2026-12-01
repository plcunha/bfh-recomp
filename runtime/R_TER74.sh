#!/bin/bash
# Card t_017c1fc6 — TER74: matriz final.
#  A t925 controle antigo (menu 200/340 + nivel 400/401/403)  -> md5 de referencia
#  B t926 default (todos os knobs OFF)                        -> md5 igual ao A
#  C SCNDEPTH=1 GLRTDEPTH=1                                   -> depth com depth por alvo
#  D C + SCNEYE=1                                             -> olho dentro da esfera
#  E C + SCNOFF=0x30001b80                                    -> atribuicao do backdrop
cd /root/bfh-work/bfh-runtime || exit 1
BASE="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 COMPDBG=1"
LOGS="DRAWLOG=400,402 RTDUMP=400,402 TRIDBG=400,402 GATE=400,402 SCNWHO=400,402"
one(){ # tag bin extra
  export TAG="$1" BIN="$2" EXTRA="$BASE $LOGS $3" MATCH="/tmp/match$1"
  export CLIT=270 SRVT=260 GLDUMP=200,340,400,401,403
  echo "=== $TAG bin=$BIN extra=$3"
  ./R_T7A97AC19_pair.sh
  echo "### $TAG rc=$?"
}
one TER74A /tmp/bfh-t925 ""
one TER74B /tmp/bfh-t926 ""
one TER74C /tmp/bfh-t926 "SCNDEPTH=1 GLRTDEPTH=1"
one TER74D /tmp/bfh-t926 "SCNDEPTH=1 GLRTDEPTH=1 SCNEYE=1"
one TER74E /tmp/bfh-t926 "SCNDEPTH=1 GLRTDEPTH=1 SCNOFF=0x30001b80"
