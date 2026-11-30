#!/bin/bash
# card t_7caafd16 — PC20: PC19 (PLACE + PLMTX=12 = 66 draws) menos o BACKDROP
# que e' desenhado DEPOIS do composite e cobre a tela (decl 0x300029c0,
# bbox -780..780 = a esfera de ceu).  A/B do composite de rt26/27.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC20
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC20
export CLIT=${CLIT:-560}
export GLDUMP=402,690,700,720,760,900,1200
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 SKIPDECL=${SKIPDECL:-0x300029c0} CW=1 CW_CAP=4 CW_EVERY=300"
exec nice -n 19 ./R_LR.sh
