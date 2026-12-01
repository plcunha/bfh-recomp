#!/bin/bash
# card t_e04b4821 — E1: FOVFIX ligado, seguir o draw do terreno da fila ao raster.
# Mede, no MESMO present (850/880):
#   RTLOG/RTDUMP/RTIMG  -> quais targets recebem draws e o CONTEUDO de cada um
#   DRAWLOG=850         -> a fila completa (draws + ops) desse present
#   TRIDBG=850          -> area NDC por triangulo do present
#   BLITDBG=850,850,40  -> os draws do compositor (rt=0) e o texel que amostram
#   COMPDBG=1           -> [comp] presentes 390..402 (inertes aqui) + AFTERBLIT
#   MATLOG=1            -> a matriz WVP que chega no SetVertexShaderConstantF
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=E1
export BIN=${BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchE1
export CLIT=${CLIT:-900}
export GLDUMP=${GLDUMP:-820,850,880}
export GD=${GD:-/tmp/matchE1}
mkdir -p "$GD"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-850,880} RTDUMP=${RTDUMP:-850,880} RTIMG=${RTIMG:-850,880} DRAWLOG=${DRAWLOG:-850} TRIDBG=${TRIDBG:-850} BLITDBG=${BLITDBG:-850,850,40} COMPDBG=1 MATLOG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_e04b4821/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$GD"
exec nice -n 19 ./R_LR.sh
