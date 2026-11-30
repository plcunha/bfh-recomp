#!/bin/bash
# card t_a6db9058 — PC65: QUEM recebe e com que VALORES os campos de projecao do
# RenderView (fov +0x24, zn +0x28, zf +0x2c, aspect +0x30) e a basis (+0x3c).
# RPROBE=1 despeja, nos setters, o `this` (vt/modo/fov/zn/zf/aspect/basis/flags)
# e o ret (quem chamou); CPBT=1 despeja o argumento da basis e a cadeia EBP.
# Pose e layout do PC63 (convencao do jogo, olho dentro do mapa).  Serve para
# saber se o culling usa uma projecao degenerada (fov=0/zf=18) de um RenderView
# que o passe do mundo NAO configura.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC65
export BIN=${BIN:-/tmp/bfh-pc62}
export MATCH=/tmp/matchPC65
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-900} PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-256,320,430} PLAT=${PLAT:-200,150,200} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 CAMDUMP=780,900 RTSUM=1 GATE=900 DRAWLOG=900 CPSRC=1 RPROBE=1 CPBT=1 CPBTN=2 CPBTEVERY=500"
exec nice -n 19 ./R_LR.sh
