# recomp — pipeline de recompilação estática (x86 → C)

Núcleo do trabalho de recriação do *Battlefield Heroes* seguindo a mesma ideia do
[nfsu2.xyz](https://nfsu2.xyz/): **não** é emulador de CPU em tempo de execução — o
binário original é traduzido **antecipadamente**, função por função, para C; o C é
compilado nativamente e roda sobre um runtime HLE que fornece memória, Win32, CRT,
rede e D3D9.

```
bfheroes.exe (do cliente do usuário)
        │  lift/lift.py  (capstone + pefile; uma função C por função do Ghidra)
        ▼
gen-exe-C/*.c  (~1650 funções: fn_XXXXXXXX.c, dispatch, tabela de entradas)
        │  host/build_native.sh (clang -m32)
        ▼
host/bfh-host  ──►  runtime HLE (lift/runtime/rt.c, rt.h, rt_game.c, rt_host.c)
                    + host/host.c (Win32/CRT/HLE) + gaps.c (imports não liftados)
```

## Layout

| Caminho | O que é |
|---|---|
| `lift/lift.py` | O tradutor x86→C. Recebe o PE, a lista de funções do Ghidra e o diretório de saída. |
| `lift/runtime/` | Runtime escrito à mão que o código gerado chama (`rt.c`, `rt.h`, `rt_game.c`, `rt_host.c`). |
| `host/` | Host nativo: `host.c`, HLE de CRT/Win32/kernel32/user32, `gaps.c` (imports e stubs ainda não liftados), scripts de build. |
| `work/` | Inventários medidos: funções do EXE/DLLs, PEs, ponteiros faltantes, tabelas de rebase. |
| `difftest/` | Harness diferencial: executa uma função liftada ao lado do original e compara registradores/flags/memória. |
| `rea/` | Scripts de Ghidra (Java), dumps de assembly, vtables, strings, inventário de arquivos. |
| `ESTADO.md` | Estado medido do boot, com os experimentos que levaram a cada correção. |
| `RETOMAR.md` | Ponto de retomada: o que estava em andamento e como reproduzir. |

## Como reconstruir

```bash
# dependências do lifter
python3 -m venv venv && . venv/bin/activate
pip install capstone pefile

# 1) levantar as funções do binário (Ghidra; ver rea/*.java)
#    saída esperada: uma lista "endereço<TAB>nome<TAB>tamanho" por linha
# 2) lift
python lift/lift.py bfheroes.exe work/bfheroes.functions.txt lift/gen-exe-C \
    --seeds work/seeds.txt
# 3) compilar (clang-16, 32 bits; precisa de gcc-multilib)
JOBS=$(nproc) host/build_native.sh
# 4) rodar
./host/bfh-host
```

## O que **não** está neste repositório

- **O binário do jogo e seus assets** (`bfheroes.exe`, `.dll`, `.zip`, `.dds`, `.mesh`).
  São necessários para o lift e para rodar, mas não são redistribuídos aqui.
- **O C gerado** (`lift/gen-exe-*`, ~1,5 GB). É reprodutível pelo `lift.py` a partir do
  binário; mantê-lo versionado só engordaria o clone sem acrescentar informação.
- **Binários de build** (`host/bfh-host`, `*.wasm`, `obj*/`), `venv/` e `__pycache__`.
- **Projetos Ghidra** (`*.rep`) e a instalação do Ghidra — ferramenta externa, não fonte.

## Estado (ver `ESTADO.md` e `runtime/ESTADO.md` para o detalhe medido)

O pipeline já levou o cliente até o jogo rodando: boot completo, login FESL,
carregamento de nível, 27.775 presents e 66 draws. O bloqueio atual é o
compilador de shaders (o D3D9 HLE não compila HLSL/Cg), não o lift em si.
