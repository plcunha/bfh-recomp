#!/bin/bash
# card t_7bded549 — v3: leave/pop/push guard + RDX_ENTER + tail call logging
# + rdx_probe da cadeia [ecx+0x5e8]->vt->[vt+0x1c] em sub_7000a353.
set -u
SRC=/root/bfh-work/nfsu2-web-src/gen/rdx
OUT=${OUT:-/tmp/rdxchk3}
OBJ=$OUT/obj
mkdir -p "$OBJ"
cp -f /tmp/rdxobj/shard_*.o "$OBJ"/ 2>/dev/null
python3 - "$SRC/shard_0015.c" "$OUT/shard_0015.c" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
s = open(src).read()
s = s.replace('c->esp = c->ebp;', 'ESP_SET_FROM_EBP();')
for fn in ('sub_70006fb4', 'sub_7000a353'):
    s = s.replace('void %s(CPU *restrict c) {' % fn,
                  'void %s(CPU *restrict c) { RDX_ENTER();' % fn)
old = """    c->eax = (uint32_t)((c->ecx+0x5e8u));
    { uint32_t _a=MR32(c->eax),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_7004c3b7;
    goto L_7004c3ae;
L_7004c3ae:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->eax));
    c->edx = (uint32_t)(MR32(c->eax));
    c->ecx = (uint32_t)(c->eax);
    DISPATCH_TAIL(c, MR32(c->edx+0x1cu));   /* indirect tail call */"""
new = """    c->eax = (uint32_t)((c->ecx+0x5e8u));
    { uint32_t _a=MR32(c->eax),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_7004c3b7;
    goto L_7004c3ae;
L_7004c3ae:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->eax));
    c->edx = (uint32_t)(MR32(c->eax));
    c->ecx = (uint32_t)(c->eax);
    if (g_rdxesp_on) rdx_probe("a353", c);
    DISPATCH_TAIL(c, MR32(c->edx+0x1cu));   /* indirect tail call */"""
assert s.count(old) == 1, s.count(old)
s = s.replace(old, new)
open(dst, 'w').write(s)
print('shard_0015 instrumented')
PY
for sh in 0015 0008 0001 0000; do
  cp -f "$OUT/shard_$sh.c" "$OUT/shard_$sh.c" 2>/dev/null
done
# 0008/0001/0000: so' leave + entrada das funcoes (sem probe)
for sh in 0008 0001 0000; do
  sed -e 's/c->esp = c->ebp;/ESP_SET_FROM_EBP();/g' \
      -e 's|^void sub_70001442(CPU \*restrict c) {|void sub_70001442(CPU *restrict c) { RDX_ENTER();|' \
      -e 's|^void sub_70004e21(CPU \*restrict c) {|void sub_70004e21(CPU *restrict c) { RDX_ENTER();|' \
      -e 's|^void sub_70001b22(CPU \*restrict c) {|void sub_70001b22(CPU *restrict c) { RDX_ENTER();|' \
      "$SRC/shard_$sh.c" > "$OUT/shard_$sh.c"
done
ls "$OUT"/shard_00*.c | xargs -P 4 -I{} sh -c '
  b=$(basename {} .c)
  if gcc -O0 -w -DNFSU2_ESPCHK -I/root/bfh-work/bfh-runtime -I'"$SRC"' \
        -I/root/bfh-work/nfsu2-web-src/gen/all2 -c {} -o '"$OBJ"'/$b.o 2> '"$OUT"'/$b.err; then
    echo "ok $b $(stat -c %s '"$OBJ"'/$b.o)"
  else
    echo "FAIL $b"; tail -5 '"$OUT"'/$b.err
  fi
'
