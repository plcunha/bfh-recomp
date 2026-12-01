#!/bin/bash
# Card t_771745e0 — HC3: mesma rodada do HC2 (join 400 + (10,3) em 420) com
# HUDDBG=-1 (estado do BF2HudManager a cada 300 dispatches) + HUDCNT. Serve
# para medir a CADEIA do muro novo: existe objeto de HUD? vt==0xeaa28c? +428
# (ativo)? +0xb8 (view)? e se o driver por-frame (InputManager[13] 0x8121a2)
# volta a chamar o vt+8 depois da transicao.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-HC3}
export BIN=${BIN:-/tmp/bfh-hc1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export FJAT=${FJAT:-400}
export GLDUMP=${GLDUMP:-401,440}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 VIEWWATCH=1 SCPOST_AT=420 SCPOST_KEEP=1 HUDDBG=-1 HUDCNT=0x94cdfb,0x50fdd4 HUDCNT_EVERY=500 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
