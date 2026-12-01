#!/bin/bash
# card t_f9212d9d — MEDICAO A: caminho de JOIN DE CLIENTE, identico ao
# RUN_TS5K.sh do card pai (mesma receita: R_SCR21 com FJSRV=350 e FJAT=400),
# binario /tmp/bfh-qd1 (QuadDrawer::Draw + submessor de quad instrumentados).
#   QDRAW=1  -> [qdr] por Draw (count da lista, flags de early-out, quem chama)
#   QDADD=1  -> [qda] por submessor de quad (cantos, page, quem alimenta)
#   DRAWLOG  -> os draws REAIS dos quadros 401/402/404/420/840 (nv/decl/rt)
# desejado: nomear em que lado o caminho de UI morre, com endereco + cadeia.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-QD1}
export BIN=${BIN:-/tmp/bfh-qd1}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-0}
export CLIT=${CLIT:-430}
export GLDUMP=${GLDUMP:-400,402,404,420}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} OYCHAIN=1 OYCCAP=200 OYCPER=500 OYHDBG=1 OYHCAP=40 QDINIT=1 QDICAP=12 QDREFIX=0 FXPQ=1 FXDUMP=1 SCRLOADGAME=${SCRLOADGAME} QDRAW=1 QDADD=1 QDRAW_CAP=800 QDADD_CAP=800 DRAWLOG=400,401,402,404,420,840 ${EXTRAK:-}"
exec ./R_SCR21.sh
