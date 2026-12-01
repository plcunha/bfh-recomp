# t_c722120a — contexto do default FAULTBATCH

`main.c.faultbatch-patch` é o main.c com o default 262144 (patch do owner).
`R_E11.sh` é a receita que rodou E11 (default, crash na árvore), E11B (FAULTBATCH=0,
mesmo crash) e E11C (bfh-e9 + FAULTBATCH=262144 → parou em [ms-badthis] bf_malloc this=0xc).

Conclusão das três: a árvore /tmp/bfhrt4 está contaminada. O crash E11/E11B com
addr=0x10102464c457f (magic ELF lido como ponteiro) acontece com e sem o default,
logo não é o default.

Trabalho pendente no card: build limpo + certificar.
