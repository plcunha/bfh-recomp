#!/bin/bash
# Card t_ce534133 — CE5: fecha a hipotese "o passe do scoreboard nao e BeginPassado".
#  D3DXFXLG=1 loga TODA chamada a interface de efeito (fx_call imprime antes de
#  despachar) e FXTRACE=402,403 delimita o frame (D BeginScene ... D EndScene),
#  entao qualquer [fx] dentro da janela do frame 402 aconteceu NAQUELE frame.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE5}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 DRAWLOG=402,404 FXTRACE=402,403 D3DXFXLG=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
