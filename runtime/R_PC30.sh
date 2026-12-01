#!/bin/bash
# card t_f6fa51c0 — PC30: PC29 (Fix 1 composite + Fix 2 depth, defaults) +
# SCNUNION=2: UMA camera para o present inteiro (uniao do present anterior) em
# vez de um fit por draw.  Medido em PC29: com o fit por draw os 16 chunks saem
# com 16 cameras diferentes (20,4% de tinta em bandas).  SCNUNION=2 e' o knob
# que ja existia para exatamente isso e NAO injeta matriz de camera do jogo.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC30
export BIN=${BIN:-/tmp/bfh-pc28b}
export MATCH=/tmp/matchPC30
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CENSUS=1 COMPDBG=1 SCNUNION=2 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=4 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
