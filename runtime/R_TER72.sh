#!/bin/bash
# Card t_97aa2d2d — TER72: verificacao do default novo (SCNMARG=1.02) no binario
# /tmp/bfh-t925 (== t924 + SCNMARG default 1.02; nada mais muda).
#  A: default (1.02)          -> frame do nivel (400) e do scoreboard (401/402)
#  B: SCNMARG=1.0             -> limite inferior do A/B no MESMO binario
#  C: SCNMARG=1.15            -> enquadramento antigo (regressao medivel)
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t925 EXTRAK="$2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-230} SRVT=${SRVT:-220} GLDUMP=399,400,401,402
  echo "=== $TAG extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER72A "COMPDBG=1 RTDUMP=400 RTIMG=400"
one TER72B "COMPDBG=1 RTDUMP=400 SCNMARG=1.0"
one TER72C "COMPDBG=1 RTDUMP=400 SCNMARG=1.15"
