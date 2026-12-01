#!/bin/bash
# Card t_c5596296 — qual alvo o composite do present 400 deve amostrar.
# Binario /tmp/bfh-t927 (= t926 + knob COMPSRC=<rt>, default = g_last_scn_rt).
#  A: default                        -> controle (esperado == t926)
#  B: COMPSRC=26                     -> composite amostra o alvo 26
#  C: COMPSRC=27                     -> explicito; tem que dar md5 == A
#  D: default + TEXLOG=400 FXTRACE=400 D3DXFXLG=1 -> quem o guest liga antes do composite
cd /root/bfh-work/bfh-runtime || exit 1
BASE="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 COMPDBG=1"
LOGS="DRAWLOG=400 RTDUMP=400 RTIMG=400 RTLOG=400 GATE=400 SCNWHO=400"
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t927 EXTRA="$BASE $LOGS $2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-270} SRVT=${SRVT:-260} GLDUMP=399,400,401,402
  echo "=== $TAG extra=$2"
  ./R_T7A97AC19_pair.sh
  echo "### $TAG rc=$?"
}
one TER76A ""
one TER76B "COMPSRC=26"
one TER76C "COMPSRC=27"
one TER76D "TEXLOG=400 FXTRACE=400 D3DXFXLG=1"
