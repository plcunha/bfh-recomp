#!/bin/bash
# card t_504589ee — A/B da VIEW do mundo (RenderView) pos-join.
# BIN mora aqui (pkill -9 -f "$BIN" do pair script mataria o shell que o citasse).
#   CAMSTEAL=0  -> so' MEDE (RVLOG nos presents listados)
#   CAMSTEAL=1  -> reescreve a pose da RenderView com a foto pre-join e marca as
#                  matrizes como sujas (A/B do MESMO binario, so' o knob muda).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CAM0}
export BIN=${BIN:-/tmp/bfh-cam1}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export CAMSTEAL=${CAMSTEAL:-0}
export CLIT=${CLIT:-400}
export GLDUMP=${GLDUMP:-400,401,402,404,406,410,420}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} RPROBE=1 RVLOG=396,398,399,400,401,402,403,404,406,410,420 CAMSTEAL=${CAMSTEAL} CAMSRC=${CAMSRC:-399} CAMAPPLY=${CAMAPPLY:-401} ${EXTRAK:-}"
exec ./R_SCR21.sh
