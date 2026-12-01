#!/bin/bash
# card t_a6db9058 — PC71: quem PARA de chamar o desenho do terreno.
# A cadeia de submit dos 32 draws de terreno (medida no PC60 com GUESTBT) e':
#   DIP <- 0x701bf7a1 <- 0x701bf2e5 <- 0x7019451d <- 0x7dac08 <- ...
#   ... <- 0x7c0ead <- 0x7d99ee <- 0x7c002a <- 0x70120b7e <- 0x6e6961
# GTRACE nos 4 alvos do EXE/DLL dessa cadeia, com argumentos: se as chamadas de
# cima continuarem e as de baixo pararem, a decisao esta' ENTRE elas; se todas
# pararem, ela esta' acima de 0x6e6961.  Mesma receita do PC64 (layout 20 +f3,
# pose PC50) para comparar antes (66 draws, present 740) e depois (8 draws) do
# hook em 760.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC71
export BIN=${BIN:-/tmp/bfh-pc70}
export MATCH=/tmp/matchPC71
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 GTRACE=0x7dac08,0x7c0ead,0x7d99ee GTRACE_ARGS=1"
exec nice -n 19 ./R_LR.sh
