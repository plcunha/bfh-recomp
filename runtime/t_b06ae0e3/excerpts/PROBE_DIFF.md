# Probe diff aplicado em /root/bfh-work/bfh-runtime (card t_b06ae0e3)

Binario resultante: /tmp/bfh-f3
sha256 d1b3048a0f3ef49a8f5147378a0d10c9764b492a9e6d96e2afffc19f605be1f7

## main.c
1. `FAULTPERIOD=0` desliga o dump `[fmap]` periódico (era ele que derrubava a rodada
   dentro do handler de SIGSEGV no 1000o fault). O `[fmap+]` por bucket continua.
2. `FAULTBATCH` agora recorta o bloco também nas arenas do bump allocator
   (`heap_arena_bounds`) e não só nas regiões do VA manager (`heap_va_bounds`).
3. `[fmap+]` diz em qual arena do bump o bucket caiu (arena1 0x10000000..0x2F000000 /
   arena2 0x50000000..0x6D000000).
4. `[boot] guest arena (g_mem) em 0x...` no start: sem isso não dá para converter
   `addr=` do host em endereço guest.

## bfh_stubs.c
5. novo `int heap_arena_bounds(uint32_t a, uint32_t *lo, uint32_t *hi)` (leitura pura,
   retorna 1/2 = arena).

Nada muda o comportamento do guest com FAULTPERIOD=1 e FAULTBATCH=0.
