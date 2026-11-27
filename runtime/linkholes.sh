#!/bin/bash
# linkholes.sh — nomeia o que o LINK deixou indefinido.
#
# Por que isto existe: o link usa -Wl,--unresolved-symbols=ignore-all (os shards
# liftados referenciam features que não entram neste build), e o `ld` SILENCIA
# a referência: o `call` vai para um slot .plt.sec ZERADO.  Executar zeros é
# `add %al,(%rax)` em sequência até cair no próximo stub .plt.sec — foi assim
# que `vs_compile` (vsemu.c fora do build) virou uma chamada a
# `pthread_create@plt` com attr=2 e o boot morreu com SIGSEGV addr=0x22
# (rodada 15).  A assinatura em gdb é sempre a mesma: o `call` de um sítio
# correto cai dentro de uma função de libc que não tem nada a ver com ele.
#
# Uso:  ./linkholes.sh /tmp/bfh-x
# Saída: contagem + símbolos de MÓDULO (os que deveriam existir nesta árvore)
#        em destaque, lista completa em "$BIN.holes".
set -u
BIN=${1:-/tmp/bfh-x}
OBJ=/tmp/bfhobj4
RT=/tmp/bfhrt4
RDXOBJ=${RDXOBJ:-/tmp/rdxobj}
RTD=/tmp/rdxrt

tmp=$(mktemp -d)
nm -u --format=posix $OBJ/*.o $RT/*.o $RDXOBJ/*.o $RTD/*.o 2>/dev/null \
    | awk '{print $1}' | sort -u > "$tmp/undef"
{ nm --defined-only --format=posix $OBJ/*.o $RT/*.o $RDXOBJ/*.o $RTD/*.o 2>/dev/null | awk '{print $1}'
  nm --defined-only --format=posix "$BIN" 2>/dev/null | awk '{print $1}' | sed 's/@.*//'
  nm -D -u --format=posix "$BIN" 2>/dev/null | awk '{print $1}' | sed 's/@.*//'; } | sort -u > "$tmp/def"
comm -23 "$tmp/undef" "$tmp/def" | grep -v '^_GLOBAL_OFFSET_TABLE_$' > "$BIN.holes"
n=$(wc -l < "$BIN.holes")
echo "[linkholes] $BIN: $n símbolos indefinidos (chamada neles = slot .plt.sec zerado)"
# Os que NÃO são função liftada (sub_XXXXXXX / sub_XXXXXXX_orig) são de módulos
# desta árvore: se faltam, é porque um .c saiu do build (foi o caso do vsemu.c).
grep -v -E '^sub_[0-9a-f]+(_orig)?$' "$BIN.holes" > "$BIN.holes.module"
m=$(wc -l < "$BIN.holes.module")
if [ "$m" -gt 0 ]; then
    echo "[linkholes] ATENÇÃO: $m símbolos de MÓDULO indefinidos (arquivo .c fora do build?):"
    sed 's/^/  - /' "$BIN.holes.module"
fi
rm -rf "$tmp"
