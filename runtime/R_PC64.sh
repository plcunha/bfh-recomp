# card t_a6db9058 — PC64: repeticao do PC62 (mesma pose 700,500,700 -> 256,165,256,
# PLMTX=20) com o binario CORRIGIDO: eixo "f3" (para onde olha) na linha 2, igual
# ao builder do jogo 0x850ef1. O PC62 rodou o build anterior, com -f3 (olhando
# para o lado oposto) — serve de CONTROLE: mesma pose, so o sentido da view muda.
#!/bin/bash
# card t_a6db9058 — PC62: a MESMA pose do PC50 (700,500,700)->(256,165,256), mas
# com a matriz do PCO na CONVENCAO DO JOGO (PLMTX=20, derivada do builder 0x850ef1
# medido nos logs PC33): linhas (R,U,-f3) com R=norm(up x f3), U=f3 x R, linha 3
# = olho.  O PC50 usa o layout 0, que e' a TRANSPOSTA disto -> "right" com +y e
# "up" para baixo (camera deitada), e o culling do passe do mundo descarta o
# terreno: 66 -> 8 draws.  Se aqui voltarem os 66 draws com [camreal] ok=1, a
# causa NAO e' falta de "transform por chunk": e' a convencao da view.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC64
export BIN=${BIN:-/tmp/bfh-pc62}
export MATCH=/tmp/matchPC64
export CLIT=${CLIT:-520}
export GLDUMP=740,780,820,860,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-900} PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=900 RTDUMP=860,900 RTIMG=900 RTSUM=1 CW=1 CW_CAP=6 CW_EVERY=0 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SPDBG=1"
exec nice -n 19 ./R_LR.sh
