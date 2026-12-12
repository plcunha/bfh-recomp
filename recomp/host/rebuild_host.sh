#!/bin/bash
# Recompiles only the host's own C (host.c, hle_*.c, rt.c) and relinks, reusing the 239 generated objects.
# Use after editing anything under host/ or lift/runtime/.
set -e
RECOMP=/root/bfh-work/recomp
RT=$RECOMP/lift/runtime
HOST=$RECOMP/host
OBJ=$HOST/obj32
CC=${CC:-clang-16}
FLAGS="-m32 -O0 -w -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -I$RT -I$HOST"
# rt.h changed: the generated objects inline its helpers, so they have to be rebuilt too.
if [ -n "$(find "$RT/rt.h" -newer "$OBJ/fn_00400000.o")" ]; then echo "rt.h is newer than the generated objects: running the full build"; exec "$HOST/build_native.sh"; fi
for f in "$RT/rt.c" "$HOST/host.c" "$HOST/hle_crt.c" "$HOST/hle_kernel32.c" "$HOST/hle_user32.c" "$HOST/hle_misc.c" "$HOST/gaps.c"; do
  $CC $FLAGS -c "$f" -o "$OBJ/$(basename $f .c).o"
done
echo linking
$CC -m32 -no-pie -Wl,-Ttext-segment=0x50000000 -o "$HOST/bfh-host" "$OBJ"/*.o -lpthread -lm
ls -la "$HOST/bfh-host"
