#!/bin/bash
# card t_7caafd16 — PC17: mesma camera do jogo (alvo/olho nas linhas 3/4 da
# entidade colocada) + CAMREAL com a escolha de RenderView por ESCORE (basis
# nao-identidade/fov em radianos), para o passe inerte usar a pose do JOGO.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC17
export BIN=/tmp/bfh-pc17
export MATCH=/tmp/matchPC17
export CLIT=${CLIT:-600}
export GLDUMP=402,690,700,720,760,900,1200
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CAMREAL=${CAMREAL:-1} CAMDUMP=690,700,760 CAMPOSE=1 CW=1 CW_CAP=${CW_CAP:-4} CW_EVERY=300"
exec nice -n 19 ./R_LR.sh
