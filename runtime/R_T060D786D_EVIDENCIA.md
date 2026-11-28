# t_060d786d — teardown do RendDX9: causa raiz e gate PASS

## Causa provada com watchpoint de hardware

Não era a lista nem o lift: era o **mapa de arenas do runtime**.

```
gbuf (buffers de Lock/textura do back end) subia 0x38000000..0x60000000
e o heap do guest colidia com ele
`rng_ok` só olhava as PONTAS do intervalo — buracos internos passavam
```

O watchpoint de hardware apontou a gravação exata; a checagem de intervalo
era insuficiente e deixava o mapa de arenas aceitar uma faixa inválida.

## Gate — binário `/tmp/bfh-fix2`

```
SCPOST_AT=420 · SCPOST_KEEP=1 · 470 s
presents   803 → 3014     (2211 presents em 210 s contínuos)
maior parada após 800: 8,0 s  (limite: 60 s)
ui=45 / frame
845 host faults
14 reposts de (10,3)
65 caminhadas de lista com 0 BAD, sem emulação (SCANEMU=0)
frames 0600 / 0800: md5 idêntico ao de referência
```

As duas paradas antigas **não reaparecem**:

```
sub_700017da  (present 602)
sub_70006578  (present 803)
```

## Estado

O teardown deixa de travar. `pool_scanprobe.c` continua default OFF.
