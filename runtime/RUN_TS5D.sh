#!/bin/bash
# card t_504589ee — LG2: recarga REAL do nivel pos-join com tempo para completar.
# A rodada LG1 mostrou que Game::loadLevel(0x4e8f5f) no GameClient pos-join
# COMECA a carga de verdade (GameLogicInit.con -> Common/FreeCamera/Object.con)
# e segura os presents enquanto carrega (sincrono dentro do frame).  LG2 da' 900 s
# e dumpa os frames DEPOIS que os presents voltarem.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-LG2}
export BIN=${BIN:-/tmp/bfh-cam2}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-402}
export CLIT=${CLIT:-900}
export GLDUMP=${GLDUMP:-400,401,402,403,404,405,406,408,410,415,420,440,460,500,600}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} SCNLOG_AT=${SCNLOG_AT:-403,404,410,420} GUESTBT=${GUESTBT:-403,410} SCRLOADGAME=${SCRLOADGAME} SCRLOADGAME_NAME=${SCRLOADGAME_NAME:-seaside_skirmish} ${EXTRAK:-}"
exec ./R_SCR21.sh
