#!/bin/bash
# card t_08405ee6 — GATE de TELA medido no caminho HOST (receita canônica de
# t_392ed144: FJSRV=350 cria o GameClient + nível + player local; FJAT=6000 não
# dispara a fase CLIENTE). Binário COM a correção da tabela de parâmetros de FX.
#   desejado: draws=66/66037 em 401+, presents > 600, faults < 5000, 0 crash,
#             md5 novo (o QuadDrawer de UI agora desenha de verdade).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-HOST6}
export BIN=${BIN:-/tmp/bfh-vt6}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-430}
export SRVT=${SRVT:-430}
export FJAT=${FJAT:-6000}
export FJSRV=${FJSRV:-350}
export GLDUMP=${GLDUMP:-401,420,900}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,900 PLDBG=-1 BKWATCH=1 VIEWWATCH=1 COLLECTDBG=1 OYCHAIN=0 QDINIT=1 QDICAP=2 FXPQ=0 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
