#!/bin/bash
# card t_8837ef94 — G3/ARMW: quem grava fov(+0x24)/zf(+0x2c) no RenderView
# 0x105ad690 e quem reescreve os 6 planos do frustum de culling (+0x23c), por
# watchpoint de HARDWARE (gdb), armado no 1o frame com o RV mapeado.
# Mesma view finita do G2 (PLMTX=20 CAMREAL=1 CAMRV=0x105ad690).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G3
export BIN=${BIN:-/tmp/gwrap_rv.sh}
export GW_BIN=${GW_BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchG3
export CLIT=${CLIT:-560}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 ARMW=1 RVTGT=${CAMRV:-0x105ad690}"
exec nice -n 19 ./R_LR.sh
