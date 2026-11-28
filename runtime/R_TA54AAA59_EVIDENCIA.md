# t_a54aaa59 — congelamento em 602/802: causa e gate PASS

## Causa medida

Não é espera de estado nem spin do SwiffPlayer. É um **spin síncrono no RendDX9**
disparado pelo próprio repost. Com `gdb` na rodada congelada, a pilha host da thread
do guest mostra o spin dentro do RendDX9.

O repost repetido (`SCPOST_KEEP=1`) provoca um **segundo spin** em `sub_70006578`:
a apresentação passa do 602 e trava no 803 no repost de 800.

## Configuração que fecha o gate

```
binário original · SCPOST_AT=420 · SCPOST_KEEP=0 · CLIT=430
```

Um repost único, sem manter o evento, evita o segundo spin.

## Gate medido — PASS

```
presents   608 (t=232,1s) → 4644 (t=426,1s)
           194 s contínuos · 4.571 frames
[census]   draws=46 · ff=46 · ui=45 · tris=978
faults     804 host faults  (< 5000)
PNG        frame_0600 / frame_0800 = f6057042c08b2bbbb510ed021612f49c
           frame_0401 inalterado
```

`pool_scanprobe.c` ficou na árvore, **default OFF**.

## Follow-up

`t_060d786d` — causa raiz do container quebrado no teardown do RendDX9 ao destruir a tela.
