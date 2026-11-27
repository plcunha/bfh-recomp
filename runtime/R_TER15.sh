#!/bin/bash
# Card t_7a97ac19 — TER15: um nivel abaixo.  T9IN=1 envolve os callees de
# sub_009ce773 (2 diretos + 4 slots de vtable lidos do objeto vivo) e loga
# quem devolve ebx/esi/edi/ebp trocados; ESPTRACE cobre os imports do range.
# SEHFIX3 OFF (o LIFO medido no TER14 nao casa 1:1 e quebra o early boot).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER15
export BIN=/tmp/bfh-ter15
export MATCH=/tmp/matchTER15
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9IN=1 ESPTRACE=0x9ce773,0x9ce840"
exec ./R_T7A97AC19_pair.sh
