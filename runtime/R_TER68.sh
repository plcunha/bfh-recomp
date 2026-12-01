#!/bin/bash
# Card t_97aa2d2d — TER68: A/B do frame do nivel (present 400) com o COMPFIT
# corrigido (t922: um FLOAT4 com w E clip space; nao reescala -> sem tiling 2x2).
#  A: default                          (margem 1.15, camera = uniao por frame)
#  B: SCNMARG=1.0                      (sem a margem de 15%)
#  C: SCNUNION=0                       (camera por declaracao)
#  D: SCNMARG=1.0 SCNUNION=0           (os dois A/B juntos)
# Cada corrida grava rt26/rt27/backbuffer do present 400 (RTIMG) + pngs 399..401.
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t922 EXTRAK="$2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-250} SRVT=240 GLDUMP=399,400,401
  echo "=== $TAG extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER68A "COMPDBG=1 RTDUMP=400 RTIMG=400"
one TER68B "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNMARG=1.0"
one TER68C "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNUNION=0"
one TER68D "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNMARG=1.0 SCNUNION=0"
