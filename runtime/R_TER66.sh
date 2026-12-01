#!/bin/bash
# Card t_97aa2d2d — TER66: binario com o COMPFIT corrigido (clip space nao e
# reescalado) e A/B da margem do fit, no MESMO binario.
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag bin extra
  export TAG="$1" BIN="$2" EXTRAK="$3" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-350} SRVT=100 GLDUMP=399,400,401,402
  echo "=== $TAG bin=$BIN extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER66A /tmp/bfh-t921 "COMPDBG=1 RTRUNION=0 RTIMG=400 RTDUMP=400"
one TER66B /tmp/bfh-t921 "COMPDBG=1 SCNMARG=1.0 GLDUMP=399,400,401"
