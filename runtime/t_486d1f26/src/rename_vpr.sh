#!/bin/bash
# card t_486d1f26 — segunda medida (VPR): renomeia a DEFINICAO nos shards para
# os wrappers de pool_camwrite_probe.c ocuparem o simbolo.
#   shard_0007.o : sub_70195573 (metodo do viewport: reset + walk)
#   shard_0014.o : sub_70196825 (assign/clear do vetor do viewport)
# Idempotente: guarda .pristine antes de mexer.
set -e
RDXOBJ=${RDXOBJ:-/tmp/rdxobj_t533}
for pair in sub_70195573:shard_0007 sub_70196825:shard_0014; do
  sym=${pair%%:*}; shn=${pair##*:}; sh=$RDXOBJ/$shn.o
  [ -f "$sh" ] || { echo "!! $sh nao existe"; exit 1; }
  [ -f "$sh.pristine" ] || cp -p "$sh" "$sh.pristine"
  if nm "$sh" | grep -q " T $sym\$"; then
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted (vpr)"
  else
    echo "  $sh: $sym ja renomeado"
  fi
done
# teste de frustum (o que descarta): sub_7020fab2 em shard_0000.o
for pair in sub_7020fab2:shard_0000; do
  sym=${pair%%:*}; shn=${pair##*:}; sh=$RDXOBJ/$shn.o
  [ -f "$sh.pristine" ] || cp -p "$sh" "$sh.pristine"
  if nm "$sh" | grep -q " T $sym\$"; then
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted (vpv)"
  else
    echo "  $sh: $sym ja renomeado"
  fi
done
