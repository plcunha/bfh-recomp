#!/bin/bash
# Card t_ea9737f1 — EA2: quem cria/destroi a logica de tela, com que id, em que present.
#   0x406c35 = Module::leaveLogic  (chama dtor da logica ativa + zera 0x115cdc8 + zera this+0x84)
#   0x4074b4 = Module::setScreen   (cria a logica nova via registry 0x11df160->vt[0x30])
#   0x4195e0 = Module vt[18]       (mensagens: 10/3=cria, 10/4=update, 10/5=destroi, 10/9=troca)
#   LOGICGL=1 -> present exato em que o global da logica ativa fica NULL
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-EA2}
export BIN=${BIN:-/tmp/bfh-lg1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-}
export EXTRA="PRESSTOP=1 CENSUS=1 LOGICGL=1 GTRACE=0x406c35,0x4074b4,0x4195e0 GTRACE_ARGS=1 GTRACE_REGS=0 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
