#!/bin/bash
# card t_7caafd16 — PC19: caminho PLACE (sem PCOWORLD: NAO forca cam+0x9c=-1 nem
# player+0xac=6), com a entidade carregando olho/alvo nas linhas 3/4.  Objetivo:
# manter os 66 draws do nivel E ter o alvo escrito pelo setMode.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC19
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC19
export CLIT=${CLIT:-560}
export GLDUMP=402,690,700,720,760,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CW=1 CW_CAP=4 CW_EVERY=200"
exec nice -n 19 ./R_LR.sh
