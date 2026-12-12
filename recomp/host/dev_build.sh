#!/bin/bash
# Fast iteration build: recompiles the host files (with -g1 line tables) and re-links.
#   dev_build.sh            -> host files only
#   dev_build.sh fn_0085    -> also recompiles lift/gen-exe-*/<chunk>.c with -g1, for addr2line
set -e
RECOMP=/root/bfh-work/recomp
GEN=${GEN:-$RECOMP/lift/gen-exe-C}
RT=$RECOMP/lift/runtime
HOST=$RECOMP/host
OBJ=$HOST/obj32
CC=${CC:-clang-16}
FLAGS="-m32 -O0 -g1 -w -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -I$RT -I$HOST"

for f in "$RT/rt.c" "$HOST/host.c" "$HOST/hle_crt.c" "$HOST/hle_kernel32.c" "$HOST/hle_user32.c" "$HOST/hle_misc.c"; do
  $CC $FLAGS -c "$f" -o "$OBJ/$(basename $f .c).o"
done
for c in "$@"; do
  src="$GEN/$c.c"
  [ -f "$src" ] || { echo "missing $src"; exit 1; }
  $CC $FLAGS -c "$src" -o "$OBJ/$c.o"
done
$CC -m32 -no-pie -Wl,-Ttext-segment=0x50000000 -o "$HOST/bfh-host" "$OBJ"/*.o -lpthread -lm
echo "relinked $(basename $HOST)/bfh-host"
