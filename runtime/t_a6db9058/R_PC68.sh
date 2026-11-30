#!/bin/bash
# card t_a6db9058 — PC68: CENSO DE VISIBILIDADE por objeto (SPVT=1).
# Intercepta o wrapper 0x7bffd6 do EXE (chamado por objeto, de dentro do
# RendDX9) e o predicado vt[0x9c] de cada objeto: conta, por objeto, quantas
# vezes ele responde "visivel" (=1) no present do dump.  E' o instrumento que
# diz se os 16 chunks do terreno estao sendo REJEITADOS pelo predicado (e qual
# e' a classe/endereco do predicado, para o disasm seguinte).
# Pose do PC63 (convencao do jogo, olho dentro do mapa) — a que "deveria" ver
# o nivel inteiro.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC68
export BIN=${BIN:-/tmp/bfh-pc68}
export MATCH=/tmp/matchPC68
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-256,320,430} PLAT=${PLAT:-200,150,200} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SPVT=1 SPVT_N=40"
exec nice -n 19 ./R_LR.sh
