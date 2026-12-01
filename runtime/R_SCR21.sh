#!/bin/bash
# Card t_220eb6a4 — SCR: o predicado [0x116f628]->vt+0x23c.
#
# vt da imagem = 0xd721b4; slot +0x23c = 0x50412e = `mov al,[ecx+0x50]; ret`.
# O gate de sub_00472c98 (0x472ce3..0x472cef) so' renderiza se (al & 0x0d) != 0.
#
# Knobs do pool_screen_probe.c:
#   SCRF5TRACE=1 -> loga o byte [+0x50] do Game em toda mudanca (+ a cada 200 chamadas)
#   SCRFORCE=1   -> escreve 1 em [+0x50] antes do corpo (A/B pelo CAMPO)
#   SCRFORCE=2   -> troca o slot da vtable por uma cave -> stub `ret 1` (A/B pelo METODO)
# Control: SCRFORCE=0 (so' mede).
#
# Uso: SCRFORCE=1 ./R_SCR.sh          (TAG/BIN/CLIT sobrescreviveis no ambiente)
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-SCR5}
export BIN=${BIN:-/tmp/bfh-jp21}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-280}
export SRVT=${SRVT:-500}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,405,410,420,430,440,460,480,500,520}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
export SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403,405,410,420,430,440,460,480,500,520 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 JPROBE=1 CIGATE=1 VIEWPROBE=1 SCRTRACE=1 SCREENNEW=0 SCRF5TRACE=1 SCRFORCE=${SCRFORCE:-0} SCRLEVEL=${SCRLEVEL:-0} SCRRESTORE=${SCRRESTORE:-0} ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
