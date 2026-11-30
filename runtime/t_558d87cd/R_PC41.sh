#!/bin/bash
# card t_558d87cd — PC41: GATE candidato.
#  CAMSNAP=2: a pose vem do PCO (PLAT=centro do nivel, PLEYE=direcao do olho,
#  PLDIST=raio); a view e' montada com a MESMA convencao do 0x850ef1 do jogo
#  (r=norm(f x up), u=f x r, t=-eye.axis).  CAMGAME=1 entrega ESSA unica view
#  ao passe de cena para todos os draws inertes (fim do fit por chunk/bandas).
#  CAMZFAR=4000: a projecao usa fov do jogo e um far que contem o nivel (o
#  RenderView de hero tem zf=14,84).  CAMCOPY/CAMLOOK seguem OFF.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC41
export BIN=${BIN:-/tmp/bfh-pc41}
export MATCH=/tmp/matchPC41
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 CAMSNAP=2 PLEYE=${PLEYE:-1,-0.6,1} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} PLDIST=${PLDIST:-350} CAMGAME=1 CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMREAL=0 CAMDUMP=740,760 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=6 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
