#!/bin/bash
# Build /tmp/bfh-rdxload: the loader test (rdxprobe.c) with the same guest
# image/dispatch/win32 HLE as the boot, minus main.o (rdxprobe.c brings main).
#   OUT=/tmp/bfh-rdxload ./build_probe.sh
set -e
cd /root/bfh-work/bfh-runtime
RT=/tmp/bfhrt4
OBJ=/tmp/bfhobj4
RDXOBJ=${RDXOBJ:-/tmp/rdxobj}     # the lifted RendDX9.dll bodies (sub_0700xxxx)
OUT=${OUT:-/tmp/bfh-rdxload}
for s in msvcp_str win32 win32_ext fileio genexec autotest debug dispatch mem modheap module overrides com d3dx_hle shard_crt shard_crt2 shard_extra bfh_stubs bfh_srvimp bfh_f2_stubs; do
  if [ ! -f "$RT/$s.o" ] || [ "$s.c" -nt "$RT/$s.o" ]; then
    echo "  cc $s.c"
    nice -n 19 gcc -O0 -w -I. -I/root/bfh-work/nfsu2-web-src/gen/all2 -c "$s.c" -o "$RT/$s.o"
  fi
done
PROBEOBJ=/tmp/bfh-rdxprobe.o        # NOT in $RT: build_f3d.sh links $RT/*.o (with main.o)
[ -f "$PROBEOBJ" ] && [ rdxprobe.c -nt "$PROBEOBJ" ] && rm -f "$PROBEOBJ"
[ -f "$PROBEOBJ" ] || nice -n 19 gcc -O0 -w -I. -I/root/bfh-work/nfsu2-web-src/gen/all2 -c rdxprobe.c -o "$PROBEOBJ"
# every runtime object except main.o (rdxprobe.c is this program's main)
RTOBJ=""; for o in $RT/*.o; do case "$(basename $o)" in main.o) ;; *) RTOBJ="$RTOBJ $o";; esac; done
nice -n 19 gcc -O0 $OBJ/*.o $RTOBJ $PROBEOBJ $RDXOBJ/*.o /tmp/rdxrt/rdx_fntab.o /tmp/rdxrt/rdx_impargs.o /tmp/rdxrt/rdx_modinfo.o \
    -o "$OUT" -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
echo "built $OUT $(stat -c %s "$OUT") bytes"
