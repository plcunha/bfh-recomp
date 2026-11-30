#!/bin/bash
# card t_a6db9058 — PC73: os VALORES do descarte por celula do terreno.
# O descarte NAO e' um teste de frustum: em 0x10120a01 (RendDX9, dentro do
# render do hfe::geom::Terrain 0x10120737) cada celula e' filtrada por
#     if (celula->+0x34 + agora >= t0) skip;   agora=[0x1043ebe0]+0x724  t0=obj->vt[0x60]()
#     if (celula->+0x38 + agora >= t0) skip;
#     call 0x101bd13d     (submit)   /   incl +0x3a8(terreno) (contador)
# SPTR=1 le, no MESMO run, antes (740) e depois (780/900) do hook: o `this` do
# terreno, a grade (+0x40 colunas, +0x14/+0x1c/+0x38), o array de celulas (+0x310)
# e os campos das 4 primeiras celulas.  Se os campos forem 0 nos dois estados, o
# descarte vem da faixa calculada antes do laco; se mudarem, vem do par
# (campos, t0).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC73
export BIN=${BIN:-/tmp/bfh-pc73}
export MATCH=/tmp/matchPC73
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SPTR=1 SPTRAT=740,780,900"
exec nice -n 19 ./R_LR.sh
