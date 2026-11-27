# Rodada 12 — evidência (BFH renderer pós-d3dx)

Gate: /tmp/bfh-crt (= /tmp/bfh-x desta rodada); rodada 11 em /tmp/bfh-crt-r11.
exit 124 (sem SIGSEGV), 984 linhas, CANNOT OPEN=0, nullobj=4, setctor=0, 7 D3DXCreateEffect.
CRTSTEST=1 PASS, FILETEST=1 OK.

## A) 4 nullobj = ctor do StaticMeshRenderer antes de o LightManager existir
- GeomModule::listaDeComponentes = renddx9 sub_701006e1 (vtable 0x102f44e8 slot 5, instância 0x10216440,
  RTTI .?AVGeomModule@geom@hfe@dice@@). Registra 13 registros {string nome; void* slot; u32 a; u32 b; u32 tipo}.
- Consumidor no EXE: sub_008609a0 (slot 6 da vtable do ClassManager 0x1003ed30) → vf0x40 = sub_008606df
  → create = sub_00860092 → *slot = vf0x30(0,a,b) (sub_00860386 → lookup sub_0086012c → factory).
- Medido (break sub_7015787e, o ctor do StaticMeshRenderer):
  `ctor StaticMeshRenderer: ecx(this)=10256660 LM[44c0c]=00000000 bec=10256540 bf0=00000000`
  → o slot do LightManager ainda é NULL quando o ctor do StaticMeshRenderer o usa (4 nullobj:
  0x70157cbc/0x70157cca/0x70157e96/0x70157ea4).
- Tabela de classes do ClassManager cresce 258→267 entradas durante a passagem; a 1a consulta da
  chave 0xd01c1 (classe do LightManager) erra; cada create repete a consulta 3x (retry do jogo) e o
  slot depois É preenchido (watchpoint: sub_00860092 escreve 0x1025d050 em 0x70444c0c).

## B) O descent do ??$?M é laço, e a causa é a arena de string escrevendo no DLL
- MSVCPDBG=1 200 s: 182.452.224 chamadas de ??$?M; esp constante (0x05fedecc) e a=0 → laço fechado.
- Local: renddx9 sub_70039e30 (_Lbound) ← sub_70004cdc ← sub_70005f83 = TextureManager::getTexture
  (RTTI .?AVTextureManager@dx9rend@hfe@dice@@, this global [0x7043d064]), com ecx = this+0x1c.
- gdb attach no processo girando: esi=0 e edi=0 → [this+0x1c+4] = 0 (head NULL) → desce no nó 0
  para sempre ([0+0x2d] nunca é o flag de nil).
- Watchpoint em [0x7043d064]: #1 = 0x10226d50 (criador sub_700032b5 + ctor sub_70003986),
  #2 = 0 dentro de str_init_el ← ss_register ← msvcp90_call → a ARENA DE STRING do HLE escreveu
  por cima do global do engine.
- Arena antiga: 0x6E000000..0x70000000; o boot consumiu 201.326.592 B (bump-only) e passou de
  0x70000000, entrando na imagem do RendDX9.dll (0x7043d064 = TextureManager, 0x70444c0c = LightManager).

## Correções
- msvcp_str.c: arena 0x71000000..0xD0000000, cursor uint64_t, str_arena_full() (log em vez de escrever
  fora), guard em ss_register, free-list no dtor/?_Tidy + reuso nos 3 caminhos de crescimento.
- module.c: ?npos@?$basic_string (imports de DADOS do módulo) → endereço de célula com 0xFFFFFFFF
  (antes ia IMP_MAGIC|idx; o guest faz `mov ecx,[iat]; cmp eax,[ecx]`).
- Diagnóstico: o ??$?M inválido imprime ret= e backtrace do guest; o contador do MSVCPDBG=1 imprime esp/ret/a/b.

## Muro seguinte (medido)
- O operando inválido 0x0000000c desapareceu (agora a=102c671c, b=05fedfb0) e o singleton do
  TextureManager não é mais zerado, mas o descent continua (17,8 M comparações em 150 s) e os nós
  visitados parecem .rdata do DLL (node+0xc = 0x102c671c): a árvore do cache de texturas ainda é
  montada com ponteiros errados → investigar o _Tree::insert do renderer.

## Receitas de medição (gdb)
- watchpoint: `handle SIGSEGV nostop noprint pass`; armar DEPOIS do primeiro create (em mem_init se perde);
  `set $gm = *(unsigned long*)&g_mem; watch *(unsigned int*)($gm+ADDR)`.
- CPU do guest: `(char*)&cpu` (main.c: `static CPU cpu`), offsets r[0..7] = eax,ecx,edx,ebx,esp,ebp,esi,edi;
  eip em +32.
- log do gate: /tmp/R17_gate.log; laço: /tmp/B36.log (MSVCPDBG); regressões: /tmp/B37_reg.log.
