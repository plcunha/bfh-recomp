#!/bin/bash
# card t_8837ef94 — G4: PROVA da cadeia fov -> frustum -> gate 1.
# Escreve fov/zn/zf/asp do RenderView do passe (0x105ad690) + as marcas de
# sujeira (+0x420=3, +0x424=0xf, +0x428=1, +0x429=1) TODO FRAME (CAMSETF no
# sphook), sem tocar na view.  Se o frustum de culling (vt+0x74 =
# sub_700c126f, que so' reconstroi quando +0x429!=0) sair nao-degenerado, o
# gate 1 (sub_7020fab2) passa a aceitar as celulas e os draws sobem.
# FR mostra o RV e os 6 planos no mesmo run (FR_FROM=800).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G4
export BIN=${BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchG4
export CLIT=${CLIT:-560}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=800,900 TK_CAP=2 TKN=2 FR=1 FR_FROM=${FR_FROM:-800} FR_CAP=${FR_CAP:-2} CAMSETF=1 CAMZN=${CAMZN:-0.25} CAMASPECT=${CAMASPECT:-1.7777}"
exec nice -n 19 ./R_LR.sh
