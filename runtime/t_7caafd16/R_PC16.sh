#!/bin/bash
# card t_7caafd16 — PC16: alvo (olho/alvo nas linhas 3/4 da entidade colocada),
# mais o CAMREAL (view*proj do RenderView do proprio jogo) dirigindo o passe
# inerte, para separar "camera do jogo" de "camera sintetica da sonda".
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC16
export BIN=/tmp/bfh-pc15
export MATCH=/tmp/matchPC16
export CLIT=${CLIT:-560}
export GLDUMP=402,690,700,720,760,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CAMREAL=${CAMREAL:-1} CAMDUMP=690,700,760 CW=1 CW_CAP=${CW_CAP:-4} CW_EVERY=200 FXMATALL=690,700"
exec nice -n 19 ./R_LR.sh
