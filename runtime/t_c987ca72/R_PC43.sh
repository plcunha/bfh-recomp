#!/bin/bash
# card t_c987ca72 — PC43: o caminho 0x7501fe (jogador no PlayerManager + flag).
#  SPW/SPREG: spawn do Backend emulado + registro do Player no PM (mapa +0x54,
#             chave [player+0x140]).
#  SPCAM=2:   flag [player+0x15d]=1 (o bool que 0x7501fe testa via vt[0x7c]),
#             key em base+0x230 (== cam+0x9c), modo 6, e o PCO COLOCADO como
#             parent da camera com local identidade -> base+0xb0 finito.
#  SPCAMONLY=1: nao roda o resto do LRSET (isolamento do A/B).
#  CAMREAL=1:  o passe de cena usa o produto do RenderView DO JOGO (sem
#             CAMSNAP/CAMGAME): o gate e' [camreal] ok=1 + [census] draws=66.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC43
export BIN=${BIN:-/tmp/bfh-pc43}
export MATCH=/tmp/matchPC43
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=${SPCAM:-3} SPCAMONLY=1 SPDBG=1 SPHANDLER=${SPHANDLER:-0} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-0,420,0} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=740,760 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=6 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
