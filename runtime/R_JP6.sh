#!/bin/bash
# Card t_49b00e8a — JP6: dar TELA VIVA ao front end pos-join.
#
# Base R_JP4 (A/B que provou que [0x115cdc8] e' o gate do frame), agora com o
# A/B de CRIACAO: quando a tela volta a zero depois de ter existido, o probe
# (pool_screen_probe.c, SCREENNEW=N) executa o caminho de criacao de verdade:
#   1 = sub_004195e0(0xa, 9, 0, 0)  -> bloco 0x4196fb (vt+0x30 + vt+0x14)
#   2 = sub_004195e0(0xa, 3, 0, 0)  -> bloco 0x419824
#   3 = sub_004074b4(this, arg)     -> setScreen com o arg que criou a tela viva
# SCRTRACE=1 loga os dois caminhos (this/args/magic/dcdc8) para diagnosticar.
#
# Gate: presents cresce depois de 401 E [census] present 402+ com draws=66
# (66.037 tris) por >=10 frames, [0x116e390]!=0, faults<5000, state180=4 b17c=1.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-JP6}
export BIN=${BIN:-/tmp/bfh-jp6}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-280}
export SRVT=${SRVT:-500}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,405,410,420,430,440,460,480,500,520}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
export SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403,405,410,420,430,440,460,480,500,520 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 JPROBE=1 CIGATE=1 VIEWPROBE=1 SCRTRACE=1 SCREENNEW=${SCREENNEW:-1} ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
