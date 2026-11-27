# EVIDENCE r13 — BFH renderer: o descent de 17,8 M não era a árvore do cache

Binário do gate: `/tmp/bfh-crt` (= `/tmp/bfh-x` desta rodada).
Gate anterior preservado: `/tmp/bfh-crt-r12`. Log do gate: `/tmp/R18_gate.log`.
Build: `cd /root/bfh-work/bfh-runtime && OUT=/tmp/bfh-x ./build_f3d.sh`.
Rodada: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`

## A. A premissa do card ("nó em .rdata, árvore montada com ponteiros errados") está refutada

`heap.c`: `GH_BASE = 0x10000000` → `0x102c6710` é um nó do HEAP do guest, não `.rdata`.

Medido no processo girando (`gdb -p`, DSET=1):

```
[0x7043d064]              = 0x10226d50        TextureManager vivo
TM+0x1c (container)       = proxy 0, head 0x10226eb0, size 1 (mais tarde 11)
head 0x10226eb0           = L=P=R 0x102c6710, bytes +0x2c/+0x2d = 01 01  (_Isnil=1)
nó 0x102c6710             = L=P=R head, key +0xc size 0 res 15, +0x2d = 0 (_Isnil=0)
```

Layout (VC9 **debug**, nó 0x30 bytes, `_Myhead` em `[container+4]` por causa do `_Myproxy`):

```
+0x00 left   +0x04 parent  +0x08 right
+0x0c key (28 B: proxy + Bx[16] + size + res)
+0x28 value  +0x2c color  +0x2d _Isnil
```

Conclusão: a árvore do cache de texturas é consistente; o laço não nasce dela.

## B. Causa raiz do laço: resolução de `istringstream` por janela de 0x100 (side table do HLE)

Cadeia medida (gdb + `SSDBG=1` + `MSVCPDBG=1`):

```
sub_70006316   parser: while (istringstream externo.getline(buf,0x3ff))
                         trim de '\r' (erase(pos,npos)), istringstream da linha,
                         4 floats + nome, TextureManager::getTexture (0x70034f0a)
sub_70005f83   TextureManager::getTexture  -> map<string,...> em this+0x1c
sub_70006cee   map::operator[]  -> _Lbound (sub_70004e76) + ??$?M
```

`SSDBG=1`: **1.632.100 construtores** de `basic_istringstream`, quase todos no MESMO endereço de
stack (`0x05fee2b0`).  `g_ss` no gdb: o slot do stream **externo** liberado, dois slots do stream
**interno** (`obj=0x05fee0a4`) — e o externo em `0x05fee004`.

`msvcp_str.c` casava por `p >= obj && p < obj+0x100`.  Externo em `ebp-0x198`, interno em
`ebp-0xf8`: **0xa0** de distância ⇒ o interno casava com o slot do externo:

1. ctor do interno: `str_copy(st, linha)` + `pos=0` no slot do EXTERNO (texto/cursor do externo
   trocados pela linha);
2. dtor do interno: `ss_forget` libera o slot do EXTERNO;
3. `getline` do externo passa a não achar slot (`ix < 0`) ⇒ não escreve o iostate que o guest
   testa (`mov ecx,[eax]; mov ecx,[ecx+4]; test byte [ecx+eax+8],1`) ⇒ `while (getline(...))`
   nunca termina ⇒ `getTexture`/`_Lbound` com a mesma chave para sempre (17.825.792 `??$?M`).

Correção em `msvcp_str.c`:

* `ss_slot()`: exato primeiro; senão a entrada **mais próxima** com `obj <= p` (subobjeto base);
* `ss_register()`: reusa a entrada do mesmo endereço (stack reusado) e só zera texto/cursor;
* `ss_state_bit()`: espelha o bit também no objeto canônico do slot.

Prova da correção: `MSVCPDBG=1` — o contador `??$?M calls=` parou de crescer (antes ia a 79,7 M em
150 s); o boot avançou de 984 para ~1060 linhas e chegou a texturas, 18 `D3DXCreateEffect`, packs
de `Fonts` e DInput.

## C. Dois SIGSEGV por símbolo indefinido (slot VAZIO de `.plt.sec`)

`build_f3d.sh` usa `-Wl,--unresolved-symbols=ignore-all`: símbolo sem definição vira um slot de
16 bytes ZERADO em `.plt.sec`.  Executar o slot roda `add %al,(%rax)` com um ponteiro guest em
rax; o handler de SIGSEGV vê endereço fora do arena e chama `bfh_fatal` (`addr == ponteiro guest`,
`eip == return address`).

1. `enh_rt_size()` (enhance.h, chamada por `com.c` em todo `D3DUSAGE_RENDERTARGET`) não existe
   nesta árvore:

   ```
   SIGSEGV addr=0x700374ba  eip=0x700374ba
     com_call+40284: call 405ee0 <open@plt+0x20>   (slot zerado)
     args: edi = c->eip (0x700374ba), esi = g_bb_w, edx = g_bb_h, rcx/r8 = &mw/&mh
   ```
   → corrigido com os stubs de `enhance.h` no fim de `bfh_stubs.c` (ENH_NONE; sem MSAA/aniso).

2. `dikbd_created()` (camada de teclado/DirectInput ausente do build f3d), logo após
   `CreateDevice(GUID_SysKeyboard)`:

   ```
   SIGSEGV addr=0x30004ac0  (rax = 0x30004ac0, com_call -> slot zerado "<fopen@plt+0x20>")
   ```
   → corrigido com stubs no-op para `audio_*`, `dikbd_*`, `dipad_*`, `kbd_*`, `lifecycle_*`,
   `res_*`, `language_*`, `garage_profile_*`, `savegame_profile_*`, `features_hook` e a tabela
   vazia `g_srv_fn_*`.  Limitação declarada: sem som e sem eventos de input neste harness.

## D. Gate medido (DSET=1, `/tmp/bfh-crt`)

```
exit 124 (TIMEOUT, sem SIGSEGV), 1059 linhas, CANNOT OPEN = 2,
nullobj = 4, [setctor] = 0, 18x D3DXCreateEffect
```

* SIGSEGV = 0 (os dois slots vazios matavam o boot antes).
* `CANNOT OPEN = 2`: dois probes de `...\Decals\Textures\Atlas\DecalNormalMapAtlas.tai`
  (asset ausente no mod, não é código).
* `nullobj = 4`: inalterado, causa separada (rodada 12 § A).
* Regressões no binário final: `CRTSTEST=1` PASS (0 failures); `FILETEST=1` OK
  (1 open + 1 falha esperada — o binário antigo também dá 1).

## E. Muro seguinte (medido, não invadido)

Depois das fontes, `_Lbound` gira outra vez: 79,7 M `??$?M` em 150 s, `esp` constante,
`ret=0x70039e4a`.  Breakpoint em `_Lbound` filtrando container de stack:

```
container = 0x05fee704   (chamador esi=0x05fee6e8 + 0x1c; call site 0x70038654/0x70038663,
                          função sub_70037115)
[container+4] = 0x05fee804   -> NÃO é nó: "ted from code."
                                (0x20646574 0x6d6f7266 0x646f6320 0x05002e65)
```

Um `std::map` **local de stack** com `_Myhead` nunca inicializado (no +0x1c há vtable/restos de
stack).  O mapa do `TextureManager` continua sadio (head `0x10226eb0`, size 11) — é outro
container.  Próximo passo: achar o ctor (ou o offset) desse mapa local em `sub_70037115`.
Instrumento novo: `??$?M` imprime `??$?M stack:` (8 words) para nomear o container de qualquer
`_Lbound` novo.
