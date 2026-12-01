#!/bin/bash
# Card t_017c1fc6 — TER73: depth real no passe de cena + A/B do backdrop.
# Binario: /tmp/bfh-t926 (t925 + SCNDEPTH/SCNOFF/SCNWHO/SCNEYE, todos default OFF).
# Rodadas: A controle, B depth, C eye-inside, D depth+camera unica, E SCNOFF do backdrop.
# Cada rodada grava: bb_0400/bb_0402 (o frame composto), rt26/rt27, [scnwho] por draw
# e no fim do present, [scnbb]/[tri], ordem real ([drawlog]).
cd /root/bfh-work/bfh-runtime || exit 1
BASE="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 COMPDBG=1"
LOGS="DRAWLOG=400,402 RTDUMP=400,402 RTIMG=400,402 TRIDBG=400,402 GATE=400,402 SCNWHO=400,402"
one(){ # tag extra
  export TAG="$1" BIN=${BIN:-/tmp/bfh-t926} EXTRA="$BASE $LOGS $2" MATCH="/tmp/match$1"
  export CLIT=270 SRVT=260 GLDUMP=400,401,403
  echo "=== $TAG extra=$2"
  ./R_T7A97AC19_pair.sh
  echo "### $TAG rc=$?"
}
one TER73A "SCNWHO=400,402"
one TER73B "SCNDEPTH=1"
one TER73C "SCNEYE=1"
one TER73D "SCNDEPTH=1 SCNUNION=2"
one TER73E "SCNOFF=0x30001b80"
