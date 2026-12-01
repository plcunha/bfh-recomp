#!/bin/bash
# card t_7caafd16 — PC18: camera do JOGO (olho/alvo nas linhas 3/4 da entidade
# colocada) + CAMREAL lendo o RenderView do JOGO, com a ordem V*P correta como
# DEFAULT (fix de codigo, nao knob).  CAMCOPY e CAMV2 ficam OFF/nao passados.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC18
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC18
export CLIT=${CLIT:-620}
export GLDUMP=402,690,700,720,760,900,1200
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CAMREAL=1 CAMDUMP=690,700,760 CW=1 CW_CAP=${CW_CAP:-4} CW_EVERY=300"
exec nice -n 19 ./R_LR.sh
