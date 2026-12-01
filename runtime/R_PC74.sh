#!/bin/bash
# card t_a6db9058 — PC74: os MESMOS valores do PC73, mas com a view NaN
# (PLMTX=99: estado igual, produto 0x92b8d3 = NaN -> 68 draws).  Comparar o
# relatorio do SPTR nos dois runs separa "o par (+0x34/+0x38, t0) rejeitou" de
# "a faixa de celulas veio vazia": os campos das celulas e o "agora"
# ([0x1043ebe0]+0x724) aparecem lado a lado nos dois casos.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC74
export BIN=${BIN:-/tmp/bfh-pc73}
export MATCH=/tmp/matchPC74
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=99 PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SPTR=1 SPTRAT=780,900"
exec nice -n 19 ./R_LR.sh
