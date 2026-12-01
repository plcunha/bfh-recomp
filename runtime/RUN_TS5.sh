#!/bin/bash
# card t_504589ee — gate de TELA pos-join (draws=66 em 402+ com o esp ja corrigido).
# BIN mora AQUI (nunca no cmdline do shell que chama o pair script: o pkill -9 -f "$BIN"
# do R_T7A97AC19_pair.sh mataria o proprio shell).
# A/B: OYABI=0 controle x OYABI=1 fix, MESMO EXTRA (so' o knob muda).
#   D1_* = diagnostico do que difere entre o frame 401 (66 draws) e 402 (16 draws):
#          DRAWLOG/SCENELOG nos dois frames + PRESSTOP (nomes de loadLevel).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-TS5}
export BIN=${BIN:-/tmp/bfh-oy2}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export CLIT=${CLIT:-340}
export GLDUMP=${GLDUMP:-400,401,402,404,406}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 GENENTRYBAD=1 DSPCHK=1 CSALL=1 CSALL_MAX=80 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} DRAWLOG=${DRAWLOG:-400,401,402,404,406} SCENELOG=1 PRESSTOP=1 LOGICGL=10 INGBT=402 ${EXTRAK:-}"
exec ./R_SCR21.sh
