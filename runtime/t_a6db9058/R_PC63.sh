#!/bin/bash
# card t_a6db9058 — PC63: A/B de POSE com a convencao do jogo (PLMTX=20).
# Mesma receita do PC62 com a camera DENTRO dos limites do nivel (0..512), a
# ~320 unidades acima do terreno e olhando na diagonal (200,150,200): e' a
# condicao em que o jogo de verdade renderiza o mundo (jogador em pe no mapa).
# Se aqui tambem sairem 66 draws/66037 tris com [camreal] ok=1, o gate nao
# depende da pose inventada do PC50 (o que faltava era a CONVENCAO da matriz).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC63
export BIN=${BIN:-/tmp/bfh-pc62}
export MATCH=/tmp/matchPC63
export CLIT=${CLIT:-520}
export GLDUMP=780,820,860,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-900} PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-256,320,430} PLAT=${PLAT:-200,150,200} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=900 RTDUMP=860,900 RTIMG=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1"
exec nice -n 19 ./R_LR.sh
