#!/bin/bash
# card t_c987ca72 — PC50 (medida final): a view do passe vem do RenderView do
# JOGO composto pela cadeia 0x7515a0 (modo 1) -> 0x92b8d3 -> 0x8500ca a partir do
# PCO COLOCADO (parent) com local = identidade; SPHOOK reaplica por frame.
# com.c: ok recomputado depois do CAMZFAR (o fov do RenderView do mundo e' 0 e
# deixava ok=0 com a proj = inf, mesmo com a view finita).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC50
export BIN=${BIN:-/tmp/bfh-pc50}
export MATCH=/tmp/matchPC50
export CLIT=${CLIT:-520}
export GLDUMP=402,760,820,860,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-900} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=820,860,900 RTDUMP=860,900 RTIMG=860,900 CW=1 CW_CAP=8 CW_EVERY=0 GATE=900 TRIDBG=900 DRAWLOG=860,900"
exec nice -n 19 ./R_LR.sh
