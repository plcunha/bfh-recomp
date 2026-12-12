#!/bin/bash
# Builds bfh-host-rdx9: the verified host PLUS the recompiled RendDX9.dll plugin module (obj_rdx9).
# Separate binary so the default bfh-host stays untouched. Run with BFH_PLUGIN_RECOMP=1 to map the module.
set -e
RECOMP=/root/bfh-work/recomp
RT=$RECOMP/lift/runtime
HOST=$RECOMP/host
OBJ=$HOST/obj32
CC=${CC:-clang-16}
FLAGS="-m32 -O0 -w -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -I$RT -I$HOST -DBFH_WITH_RDX9"

if [ ! -d "$HOST/obj_rdx9" ] || [ -z "$(ls $HOST/obj_rdx9/*.o 2>/dev/null)" ]; then
  echo "obj_rdx9 missing — compile the module first (lift/gen-RendDX9-C-2M -> obj_rdx9)"; exit 1
fi
echo "compiling runtime + host with BFH_WITH_RDX9"
for f in "$RT/rt.c" "$HOST/host.c" "$HOST/hle_crt.c" "$HOST/hle_kernel32.c" "$HOST/hle_user32.c" "$HOST/hle_misc.c"; do
  $CC $FLAGS -c "$f" -o "$OBJ/$(basename $f .c).o"
done
echo "linking bfh-host-rdx9 (exe + host + RendDX9 module)"
$CC -m32 -no-pie -Wl,-Ttext-segment=0x50000000 -o "$HOST/bfh-host-rdx9" "$OBJ"/*.o "$HOST/obj_rdx9"/*.o -lpthread -lm
ls -la "$HOST/bfh-host-rdx9"
