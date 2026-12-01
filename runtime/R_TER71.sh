#!/bin/bash
# Card t_97aa2d2d — TER71: decompoe o frame 400 em OBJETOS (SKIPDECL) no binario
# /tmp/bfh-t924 (== t923 + SKIPDECL; nada mais muda).
#  G: sem o backdrop (decl 0x30001b80)          -> quanto do frame e terreno
#  H: sem o backdrop + SCNMARG=1.0              -> idem, sem a margem do fit
#  J: sem o terreno (decl 0x3000f340)           -> quanto o backdrop cobre/escurece
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t924 EXTRAK="$2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-230} SRVT=${SRVT:-220} GLDUMP=399,400,401
  echo "=== $TAG extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER71G "COMPDBG=1 RTDUMP=400 RTIMG=400 SKIPDECL=0x30001b80"
one TER71H "COMPDBG=1 RTDUMP=400 RTIMG=400 SKIPDECL=0x30001b80 SCNMARG=1.0"
one TER71J "COMPDBG=1 RTDUMP=400 RTIMG=400 SKIPDECL=0x3000f340"
