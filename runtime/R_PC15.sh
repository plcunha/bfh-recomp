#!/bin/bash
# card t_7caafd16 — PC15: PCO colocado carrega (olho, alvo) nas linhas 3/4 da
# matriz (a convencao que 0x75163f/0x750da2 realmente consomem) e o JOGO compoe
# camera+0x11c.  CHUNKOFF=1 para o mapa 512x512 (bbox medida 0..512).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC15
export BIN=/tmp/bfh-pc15
export MATCH=/tmp/matchPC15
export CLIT=${CLIT:-520}
export GLDUMP=402,690,700,720,760
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CW=1 CW_CAP=${CW_CAP:-6} CW_EVERY=${CW_EVERY:-100}"
exec nice -n 19 ./R_LR.sh
