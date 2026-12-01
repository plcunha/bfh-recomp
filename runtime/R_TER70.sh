#!/bin/bash
# Card t_97aa2d2d — TER70: A/B da MARGEM do fit (SCNMARG 1.15/1.0), do modo de
# camera (SCNUNION 1=uniao corrente, 0=por declaracao, 2=uniao do present
# anterior) no frame do nivel (present 400), no MESMO binario (/tmp/bfh-t923).
# Cada corrida grava: frame png (GLDUMP), rt26/rt27/backbuffer png (RTIMG=400),
# tinta por alvo (RTDUMP=400), ordem real do frame (DRAWLOG=400), bbox da camera
# por draw ([scnbb], TRIDBG=400).
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t923 EXTRAK="$2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-230} SRVT=${SRVT:-220} GLDUMP=399,400,401
  echo "=== $TAG extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER70A "COMPDBG=1 RTDUMP=400 RTIMG=400"
one TER70B "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNMARG=1.0"
one TER70C "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNUNION=0"
one TER70D "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNMARG=1.0 SCNUNION=0"
one TER70E "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNUNION=2"
one TER70F "COMPDBG=1 RTDUMP=400 RTIMG=400 SCNUNION=2 SCNMARG=1.0"
