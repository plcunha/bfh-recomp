#!/bin/bash
# Card t_0f2b6f29 — TER31: VBRANGE (mundo: os xz empacotados sao mundo ou chunk-local?),
# MATPROBE (matrizes do renderer) e D3DXFXLG (o mix de metodos do ID3DXEffect:
# SetRawValue/SetFloat nao sao contados pelo census e podem ser o caminho das
# constantes do mesh compilado).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER31
export BIN=/tmp/bfh-t906
export MATCH=/tmp/matchTER31
export CLIT=300
export SRVT=290
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 VBRANGE=1 MATPROBE=400 D3DXFXLG=1 RTLOG=1 RTDUMP=400 DRAWLOG=400"
exec ./R_T7A97AC19_pair.sh
