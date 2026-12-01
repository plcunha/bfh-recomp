#!/bin/bash
# Card t_97aa2d2d — TER67: o frame 400 e montagem, fit ou falta de ceu?
#  A: base t922 (log de CULLMODE por draw)          -> calibracao
#  B: GLCULL=1 (o guest manda CULLMODE; com culling real a cupula aparece
#     pelo lado de dentro e o depth a joga para tras do terreno)
#  C: GLCULL=1 + SCNMARG=1.0 + SCNUNION=0 (fit por declaracao, sem margem)
#  D: SCNMARG=1.0 + SCNUNION=0 (sem culling)        -> A/B da margem/uniao
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag extra
  export TAG="$1" BIN=/tmp/bfh-t922 EXTRAK="$2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-280} SRVT=270
  echo "=== $TAG extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER67A ""
one TER67B "GLCULL=1"
one TER67C "GLCULL=1 SCNMARG=1.0 SCNUNION=0 COMPDBG=1"
one TER67D "SCNMARG=1.0 SCNUNION=0 COMPDBG=1"
