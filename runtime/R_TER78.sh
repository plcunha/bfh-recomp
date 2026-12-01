#!/bin/bash
# Card t_749cec8e — TER78: camera PERSPECTIVA para o objeto que contem a cena.
#  A t929 default (todos os knobs OFF)                  -> md5 igual ao t926/t925
#  B SCNPERSP=1                                        -> perspectiva no hero
#  C SCNPERSP=1 SCNOFF=0x30001b80                       -> contribuicao do backdrop
#  D SCNPERSP=2 SCNPERSPDECL=0x30001b80 SKIPDECL=0x3000f340 -> ceu sozinho (raster)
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
one TER78A /tmp/bfh-t929 ""
one TER78B /tmp/bfh-t929 "SCNPERSP=1"
one TER78C /tmp/bfh-t929 "SCNPERSP=1 SCNOFF=0x30001b80"
one TER78D /tmp/bfh-t929 "SCNPERSP=2 SCNPERSPDECL=0x30001b80 SKIPDECL=0x3000f340"
