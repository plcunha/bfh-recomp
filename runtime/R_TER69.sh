#!/bin/bash
# Card t_97aa2d2d — TER69: os 64 draws do frame 400 sao a MESMA geometria em dois
# alvos (rt26 #1..#32, rt27 #33..#64) ou dois pedacos distintos do mundo?
#  ANAT=400,400,70   por draw: site do guest, alvo, decl elemento a elemento,
#                    faixa de posicao do stream inteiro + dwords crus dos vertices
#  DRAWLOG=400       ordem real (SetRenderTarget/Clear/draw)
#  GATE=400          por que o caminho de cena pegou/nao pegou cada draw
#  TRIDBG=400        [scnbb] bbox da camera + area NDC por triangulo
cd /root/bfh-work/bfh-runtime || exit 1
one(){ # tag extra
  export TAG="$1" BIN=${BIN:-/tmp/bfh-t922} EXTRAK="$2" MATCH="/tmp/match$1"
  export CLIT=${CLIT:-260} SRVT=250 GLDUMP=400
  echo "=== $TAG extra=$EXTRAK"
  ./R_TER63.sh
  echo "### $TAG rc=$?"
}
one TER69A "ANAT=400,400,70 DRAWLOG=400 GATE=400 TRIDBG=400 RTDUMP=400 RTIMG=400"
