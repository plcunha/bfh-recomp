#!/bin/bash
# card t_a6db9058 — PC70: CENSO do predicado por patch do terreno (SPVT=1).
# GTRACE (PC67) mostrou que o objeto 0x10064d10 (heap, classe a medir) tem
# vt[0x6c] = 0x7bffd6, chamado 3x por frame: (60,60) de 0x7c004a, (60,60) do
# RendDX9 (0x70198f16) e (0,0).  Esse wrapper faz:
#     if (this->vt[0x9c](a,b) != 1) return 0;  o = this->vt[0x4c](a,b);
#     if (!o) return 0; return o->vt[0x98](a,b);   <- desenha (0x7dac08 -> DIPs)
# SPVT intercepta o wrapper, le vt[0x9c]/vt[0x4c]/vt[0x98] (e a CLASSE via RTTI)
# e conta as respostas "visivel" (=1), imprimindo a linha do tempo quando muda.
# E' o que diz se o predicado rejeita o terreno com a view finita.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC70
export BIN=${BIN:-/tmp/bfh-pc70}
export MATCH=/tmp/matchPC70
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SPVT=1 SPVT_N=8"
exec nice -n 19 ./R_LR.sh
