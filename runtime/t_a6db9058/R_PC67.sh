#!/bin/bash
# card t_a6db9058 — PC67: QUEM decide a visibilidade de cada objeto do passe.
# O wrapper do EXE 0x7bffd6 (chamado de dentro do RendDX9, 0x70120b7e) faz:
#     if (this->vt[0x9c](a,b) != 1) return 0;      <- PREDICADO
#     o = this->vt[0x4c](a,b); if (!o) return 0;
#     return o->vt[0x98](a,b);                     <- render (0x7d99ee/0x7dac08)
# GTRACE=0x7bffd6 loga, por objeto e por frame, ecx (this), os floats e o eax
# (visivel/nao).  Comparado entre "view NaN" (66 draws) e "view valida" (8 draws)
# isso diz se o predicado rejeita os chunks -- e o SPDUMP estendido mostra os
# campos que o caminho do JOGO preenche (cam+0x15c/+0x17c/+0x19c/+0xa0) e que o
# 0x751803 nao atualiza quando base+0x34 != 0.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC67
export BIN=${BIN:-/tmp/bfh-pc67}
export MATCH=/tmp/matchPC67
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 GTRACE=0x7bffd6 GTRACE_ARGS=1"
exec nice -n 19 ./R_LR.sh
