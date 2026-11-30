#!/bin/bash
# card t_f6fa51c0 — PC28: GATE com o fix no DEFAULT (sem COMPSRC).  Mesma config
# de PC27/PC19 (66 draws / 66037 tris, nenhuma matriz de camera injetada:
# CAMCOPY/CAMLOOK/CAMV2 OFF) e o composite passa a escolher sozinho o alvo do
# nivel (regra COMPBG em com.c: o ultimo alvo e' o do background -> usa o primeiro).
# RTDUMP/RTIMG: dumpa o CONTEUDO de cada alvo (rt26/rt27) e do back buffer no
# mesmo present, para comparar o que o composite amostra com o que ele pinta.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC28
export BIN=${BIN:-/tmp/bfh-pc26b}
export MATCH=/tmp/matchPC28
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CENSUS=1 COMPDBG=1 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=4 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
