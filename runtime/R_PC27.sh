#!/bin/bash
# card t_f6fa51c0 — PC27: A/B do ALVO DO COMPOSITE.  Mesma config de PC19
# (66 draws / 66037 tris, camera do jogo NAO instalada — o nivel desenha com o
# passe de cena do runtime) e a UNICA diferenca e' COMPSRC=26: o composite passa
# a amostrar o PRIMEIRO alvo do present (rt26, so' terreno) em vez do ultimo que
# recebeu geometria (rt27, onde a esfera de ceu e' desenhada por cima).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC27
export BIN=${BIN:-/tmp/bfh-pc25}
export MATCH=/tmp/matchPC27
export CLIT=${CLIT:-520}
export GLDUMP=690,740,760,780
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 COMPSRC=${COMPSRC:-26} CENSUS=1 CW=1 CW_CAP=4 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
