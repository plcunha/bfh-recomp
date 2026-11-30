#!/bin/bash
# card t_558d87cd — PC33: a MESMA topologia da PC26 (PCOWORLD + PLPMODE=0 +
# CAMREAL=1) mas com a POSE do modo 6 acima do terreno:
#   PLMTX=12 (linha 3 = olho/direcao, linha 4 = alvo)
#   PLEYE=0,-1,0  -> olho = alvo + dist*(0,1,0)  (0x750da2: olho = alvo + dist*norm(-PLEYE))
#   PLAT=256,165,256 (centro do nivel, y=165 dentro de 113,9..217)
#   PLDIST=600     -> olho em (256,765,256), acima do terreno
#   CAMZFAR=4000   -> reconstroi so' a projecao (o RenderView do jogo tem zf=14,84
#                     de camera de hero e cortaria o nivel).  View/fov/zn = do JOGO.
# CAMCOPY/CAMLOOK seguem OFF.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC33
export BIN=${BIN:-/tmp/bfh-pc33}
export MATCH=/tmp/matchPC33
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLPMODE=0 PLMTX=12 PLEYE=${PLEYE:-0,-1,0} PLAT=${PLAT:-256,165,256} PLDIST=${PLDIST:-600} CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMREAL=1 CAMZFAR=${CAMZFAR:-4000} CAMDUMP=740,760 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=8 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
