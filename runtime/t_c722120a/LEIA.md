# t_c722120a — build limpo + certificação do default FAULTBATCH=262144

O que tem aqui:

- `R_T_C722120A_EVIDENCIA.md` — a evidência completa (build limpo, objcopy dentro do
  script, rodadas sem env / com 262144 / com 0, e por que o md5 `71da44385f` do card é
  do build PRÉ-conserto multi-stream).
- `src/` — cópia dos arquivos desta árvore que o card tocou: `build_f3d.sh`,
  `rebuild_objs.sh`, `main.c` (default 262144), `R_CL_t_c722120a.sh` (gate) e
  `R_C722_seq.sh` (as três rodadas em série).
- `logs/` — log do build limpo, log do rebuild a partir de shards pristinos (prova do
  bloco `objcopy`), e o driver das rodadas.
- `excerpts/` — presents, milestones de `[faulttotal]`, rips silenciados e md5 dos dumps
  de cada rodada (CL2 default, CL3 262144, CL0B =0, CL4 variante pré-conserto).
- frames: `frame_0850_CL2_sem_env.png`, `frame_0850_CL3_batch262144.png`,
  `frame_0850_CL0B_batch0.png` (md5 `53a29ffa…`, multi-stream ON) e
  `frame_0850_CL4_variante_pre_conserto.png` (md5 `71da44385f…`).
- **FECHAMENTO (§9)**: `frame_0850_CL5_sem_env_71da44385f.png` (build limpo `/tmp/bfh-c730`,
  sem nenhuma env → md5 `71da44385f`, 18.398 cores, 673 faults, 0 crash) e
  `frame_0850_CL6_batch0.png` (mesmo build com `FAULTBATCH=0`, byte-idêntico, 31.000+ faults).
  `src/com.c` é o fonte exato do build (knob `DECLMS`, default OFF).

Binários (na VPS, fora do git): `/tmp/bfh-c722` (desta certificação),
`/tmp/bfh-c722b` (rebuild dos shards pristinos, mesmo md5), `/tmp/bfh-c722-noms`
(variante com `decl_pos_multistream()=0`, reproduz o `71da`).
