#!/bin/bash
# card t_c987ca72 — PC47: a view composta pelo JOGO a partir do PCO colocado,
# pelo ramo generico de 0x7515a0 (cam+0x84 fora de {6,7}):
#   base->vt[0x78]() = 0x92b8d3 = parent(cam+0x34 = PCO BUILT)->vt[0x78]() * local
# com local = identidade (base+0xf4 e' PONTEIRO, alocado pelo allocator do jogo).
# A/B de layout do PCO (0..3) e' impresso; PLMTX deixa o escolhido.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC47
export BIN=${BIN:-/tmp/bfh-pc47}
export MATCH=/tmp/matchPC47
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=${SPCAM:-7} SPCAMONLY=1 SPDBG=1 LRMODE2=${LRMODE2:-1} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=740,760 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=8 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
