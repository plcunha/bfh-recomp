#!/bin/bash
# card t_f9212d9d — MEDICAO C: o censo conta os quads do QuadDrawer como "ui"?
# Mesma receita do R_QD1 (join de cliente, VT6), unica diferenca:
#   DECL3D=0  -> desliga a heuristica decl_is3d() do [census] (com.c), que hoje
#                exclui de "ui" toda declaracao com NORMAL (usage 3) e/ou 2o
#                stream. O decl dos quads do QuadDrawer em 420 e' 0x30002a00 =
#                POSITION(0/0)+NORMAL(3/0)+TEXCOORD0(5/0) -> decl_is3d()=1.
# A/B: se ui sai de 0 com DECL3D=0 (e nada mais muda), o gate do censo esta
# nomeado; se continuar 0, o gate e' a magnitude (mm>1.5) e nao a declaracao.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-QD2}
export BIN=${BIN:-/tmp/bfh-qd1}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-0}
export CLIT=${CLIT:-220}
export GLDUMP=${GLDUMP:-420}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="DSPCHK=1 OYABI=${OYABI} EHLOG=${EHLOG} DECL3D=0 CENSUS=1 DRAWLOG=420 GLUIORTHO=1 FAULTLOG=1200 PRESSTOP=1 SCRLOADGAME=${SCRLOADGAME} ${EXTRAK:-}"
exec ./R_SCR21.sh
