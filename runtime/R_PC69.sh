#!/bin/bash
# card t_a6db9058 — PC69: CONTROLE decisivo.  Mesmo ESTADO de camera do PC64
# (parent=PCO colocado em base+0x34, chave em cam+0x9c, cam+0x84=1,
# player+0x15d=1, base+0x14 com 0x80000) e MESMA pose, mas a matriz LOCAL
# alocada e' NaN (PLMTX=99) -> 0x92b8d3 = parent x NaN = NaN -> cam+0x11c volta
# a ser a view degenerada do PC50.
#   * 66 draws  => quem derruba os chunks e' a VIEW (o culling do passe deixa de
#                  ser no-op), nao o estado da camera;
#   * 8  draws  => o estado da camera (parent/chave/flag/modo) muda o caminho de
#                  render, e a tese do culling cai.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC69
export BIN=${BIN:-/tmp/bfh-pc69}
export MATCH=/tmp/matchPC69
export CLIT=${CLIT:-520}
export GLDUMP=740,780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=99 PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=740,900 CPSRC=1"
exec nice -n 19 ./R_LR.sh
