# t_94032453 — quem instala o alvo da câmera (camera+0x34 / camera+0x198) e quem move a pose do controlador

Continuação de `t_5af57d9d`. Regra do card mantida: **nenhuma matriz sintética**;
o caminho tem de ser o do jogo.

Binário desta rodada: `/tmp/bfh-cb1` (build de `build_f3d.sh` com a sonda
`pool_camwrite_probe.c` instrumentada — ver §4). Binários anteriores
(`/tmp/bfh-cp1..cp5`, `/tmp/bfh-cw1..cw8`, `/tmp/bfh-cam1..cam11`) intactos.

Imagem medida: `/root/bfh-work/poc/game/bfheroes.exe` (PE32, base 0x400000,
.text 0x401000..0xd1e9af). Todo o desmonte citado é `objdump -d -Mintel` do
arquivo inteiro (4,3 M linhas).

---

## 1. Layout medido (para não recomeçar do zero)

Objeto completo **FreeCamera** = base do heap; o ponteiro que o jogo chama de
câmera é `base+0x194`.

| campo | endereço relativo | quem inicializa |
|---|---|---|
| vptr interface UICameraObject | camera+0 = base+0x194 | ctor 0x751bb5 @0x751bf2 (`0xe20024`) |
| vptr interface UIEntryPointObject | camera+4 = base+0x198 | @0x751c0a (`0xe1fe30`) |
| vptr interface UIPlayerControlObject | camera+8 = base+0x19c | @0x751c10 (`0xe1fc5c`) |
| refcount do objeto | base+0x1a0 | @0x751c1f |
| **alvo da câmera (ponteiro de entidade)** | **camera+0x34** | **nenhum escritor no lift (§2)** |
| cache da view do controlador | base+0xb0 = camera −0xe4 | 0x92b8d3 (vt[0x78] do controlador) |
| matriz view | camera+0x11c = base+0x2b0 | 0x750da2 → 0x7517d0 |
| **alvo refcounted instalado** | **camera+0x198** = base+0x32c | ctor 0x751d88 (=0) e **0x751716 / 0x758630** |
| pose do controlador (posição) | base+0x2f0 = **camera+0x15c** | ctor (0x751d26..) e **0x7517b1** |
| pose do controlador (eixo A) | base+0x300 = camera+0x16c | ctor 0x751d52 |
| pose do controlador (eixo B) | base+0x310 = **camera+0x17c** | ctor 0x751d68 e **0x75179b** |

`Player::tickCamera` = 0x6b3c0b; chama `camera->vt[0x18]` (0x75163f, setMode) em
0x6b3d4d com o modo pedido em `[player+0xac]`. `camera->vt[0x1c]` = 0x752204 é o
getMode.

---

## 2. Quem instala `camera+0x34` — resultado: **ninguém, no lift**

Varredura **exaustiva** do corpo inteiro da classe (`0x74c000..0x753200`,
FreeCamera + Camera + helpers de matriz): **0 (zero) stores** para
`[reg+0x34]`. Todas as 21 referências a `+0x34` na região são **leituras**:

```
00750a8c  cmp DWORD PTR [esi+0x34],0x0      ; update por frame
00750bb8  call 0x74f388                     ; usa vt[0xe4] ou vt[0x78]
00750c11  cmp DWORD PTR [esi+0x34],ebx
0074f371  cmp DWORD PTR [ecx+0x34],0x0 ; je -> vt[0x78] ; else vt[0xe4] ; add eax,0x10
0074f388  idem                                        ; add eax,0x20
0074f39f  idem (devolve a matriz crua)
00758eab  mov eax,[esi+0x34]      ; o update por frame guarda o alvo
00758ebb  call 0x758630           ; = updateTarget
```

`camera+0x34` é o **ponteiro da entidade que a câmera segue**. Nunca é escrito
pelo próprio FreeCamera; o ctor (0x751bb5) nem o toca. No runtime medido fica 0
do primeiro ao último frame (§4/§5).

**Consequência dura:** o único jeito de o alvo entrar no objeto-câmera pelo
caminho do jogo é um sistema EXTERNO (dono do objeto) gravar
`camera+0x34 = entidade` — o mesmo sistema que, no BF2/BFH, roda no *possess*
do PCO. Dentro do que este `.exe` executa no cliente, esse store não existe.

## 3. Quem instala `camera+0x198` e quem move a pose do controlador

Duas fontes, ambas medidas no corpo do jogo:

### (a) `FreeCamera::setMode` modo 6 — 0x75163f, corpo 0x7516f1..0x7517d0

```
7516f5  call [eax+0x78]        ; edi = alvo ; vt[0x78] = matriz do alvo
7516ff  call 0x478dfc          ; camera+0xa0 = matriz do alvo
75170c  call [eax+0x18]        ; refcounted handle do alvo
751716  call 0x4a4436          ; *** camera+0x198 = handle ***   <- INSTALA
751733  call 0x4f4d60          ; controlador(this=base, alvo)
75174a  call [eax+0x80]        ; base->vt[0x80](matriz do alvo)
75178f  fstp [esi+0x188]       ; fov/escala
751797  call [eax+0x60]        ; *** camera+0x17c (= ctrl+0x310) = vetor do alvo *** <- MOVE
7517a1  call 0x4128d2
7517aa  call [eax+0x78]; add eax,0x20
7517b1  call 0x4128d2          ; *** camera+0x15c (= ctrl+0x2f0) = posição do alvo *** <- MOVE
7517c4  call 0x750da2          ; constrói a matriz do controlador
7517d0  call 0x478dfc          ; camera+0x11c = matriz
```

Varredura exaustiva: em toda a região da classe só existem **dois** acessos a
`camera+0x15c`/`camera+0x17c` — exatamente 0x7517b1 e 0x75179b. Ou seja,
**depois do construtor, a pose do controlador só é movida pelo modo 6 do
setMode**, e só a partir de um alvo válido.

### (b) `FreeCamera::updateTarget` — 0x758630 (chamado 1× em 0x758ebb, dentro do update por frame 0x758eab)

```
758634  edi = [esi+0x34]        ; o alvo
758637  if (!edi) return
75863b  if (![esi+0x19c]) return
758648  id = edi->[0x24]->vt[0x10]()        ; class id do alvo
758658  if (id == [0xe9960c]) [esi+0x198] = edi      <- INSTALA (direto)
758698  else               [esi+0x198] = 0x92f889(...) / 0x7a84b1(edi)
75869e  [esi+0x19c] = 0       ; consumiu o "dirty"
```

Ou seja o `camera+0x198` é **derivado** de `camera+0x34`. Sem o store do §2 ele
nunca é instalado por essa via — que é a que o jogo usa no frame a frame.

### Quem pede o modo 6

O modo pedido chega em `player+0xac` e é escrito por `Player::vt[0xac]` =
**0x6b41c5** (`setCameraMode(tempo, duração, modo)`, `[esi+0xac]=arg3` em
0x6b4279). Ele resolve a câmera por `player->vt[0x1e8](0)`.

No cliente medido `[player+0xac]` fica **9** para sempre: o caminho de resolução
do modo 9 (`Player::tickCamera` 0x6b3d0f..0x6b3d2c → `player->vt[0x54]` →
0x465d6f → `objeto->vt[0x1b8]`) devolve o stub **0x752399 = `push 9; pop eax; ret`**,
isto é, a própria câmera responde "modo 9". Circular, como já medido em
`t_5af57d9d`.

---

## 4. Sonda desta rodada (medida, não suposição)

`pool_camwrite_probe.c` (knob `CW=1`) ganhou um **detector de vínculo**: a cada
chamada de `0x75163f` ele lê `camera+0x34` e `camera+0x198` e imprime
`[cw] **BIND**` sempre que qualquer um dos dois **muda** (fora do cap), mais o
dump da pose `ctrl+0x2f0/0x300/0x310` no bloco de detalhe. Build: `/tmp/bfh-cb1`.

Baseline N2 (topologia CAMRUN R_CAMRUN.sh, `CLIT=620`):

```
[cw] **BIND** present=668 call#1 this=56922184 arg=1 camera+0x34: ffffffff->00000000 camera+0x198: ffffffff->00000000
[cw] 75163f #40 present=703 this=56922184 arg=9 ret=006b3d4d m84=00000001 m9c=ffffffff lst34=00000000 tgt198=00000000
[cw] 7515a0 #3080 present=1403 ... ret=00472dd3 -> 569222a0 m84=00000001
      [cw] view[0] = +nan +nan +nan +0.000000
[census] present 1320: draws=66 ... tris=66037
```

Ou seja: nível montado (66 draws / 66.037 tris, sustentado), `tickCamera`
chamada todo frame com modo 9, alvo 0, view NaN. Exatamente o estado do card
anterior — e agora **com o detector de vínculo armado**.

---

## 5. O EVENTO DE SPAWN existe, roda sozinho e morre num portão — medido

O caminho do spawn de soldado **está no lift e é executado pelo próprio jogo**
no join, sem nenhuma chamada nossa:

```
0x4e59aa  ecx = ClassManager[0x11df15c]
0x4e59c1  eax = cm->vt[0x40](&str1, &str2, 0)   ; monta o std::string do nome
0x4e59c5  ecx = this (GameServer)
0x4e59c7  call [edi+0x20]                       ; *** GameServer::vt[0x20] = 0x4e3d86 ***
0x4e59ca  cmp eax, 0xffffffff
```

e o deserializador 0x4e3d86:

```
4e3dac  entidade = 0x4e36fd(this-0xa8, nome, 0xff)     ; acha/cria o Player
4e3db6  if (!entidade) return -1
4e3dc9  entidade->vt[0x6c](arg2) / vt[0x64](arg2)
4e3e1f  if (arg2 != 0) -> 0x4e3f79                     ; branch "id explicito"
4e3e29  if (!0x46659c()) ...
4e3e37  PlayerManager[0x11fd0b4]->vt[0x34](0xff)
4e3e46  ClassManager[0x11df160]->vt[0x48]("Backend")  -> cls     ** portao 1 **
4e3e82  if (!cls) abort -> 0x4e3f68
4e3e8e  cls->vt[0x20]()                              -> provedor ** portao 2 **
4e3e91  if (!provedor) abort
4e3ea4  provedor->vt[0x18]()                         -> dados    ** portao 3 **
4e3ea9  if (!dados) abort
4e3eb1..4e3f4c  monta o SpawnInfo (0x69ead3 + vt[0x10]/vt[0xc]/vt[0x10c]/vt[0x108]/vt[0xd4]/vt[0xe0])
4e3f56  entidade->vt[0x520] = Player::applySpawnData 0x6b4751     <- SO AQUI o spawn aplica
4e3f68  abort: 0x69d685(this+0x148, entidade); retorna eax=-1
```

`Player::applySpawnData` (0x6b4751) e' quem faz
`player->vt[0x104](spawnInfo+0x34)` → `[player+0x164] = id do PCO`.

**Medido (rodada N4, `/tmp/N4_client.log`, sonda WRFIELD):**

```
[wf] spawn-deserializer 0x4e3d86 #1 this=0x1cce3bc8 a1=0x10040388("POCHero") a2=0x00000000 ret=0x004e59ca
[wf] spawn-deserializer 0x4e3d86 #1 -> eax=0x000000ff (255) | applySpawnData #0 | [+0x164]=0xffffffff
```

Ou seja: **o jogo pede o spawn (0x4e59c7), o deserializador roda, aborta antes do
applySpawnData e o campo do PCO fica em -1.** `applySpawnData` = 0 chamadas.
Nenhum efeito em `camera+0x34` (o detector `**BIND**` imprimiu **uma única**
linha, a da criação, e nunca mais mudou).

## 6. O que exatamente falta implementar

1. **O provedor de spawn `"Backend"`** — `ClassManager[0x11df160]->vt[0x48]("Backend")`
   (0x4e3e46). **Medido (rodada N5, sonda `SPAWNAT=900`, `pool_camwrite_probe.c`):**

   ```
   [sp] SPAWNAT=900 ClassManager=1003ef20 vt=00e78eb4 vt[0x48]=008604bd
   [sp]  estagio2  ClassManager.vt[0x48]("Backend") -> 1004b8e0        (existe)
   [sp]  estagio2b cls->vt[0x20]() -> 1c7368c0                          (existe)
   [sp]  estagio2c provedor->vt[0x18]() -> 00000000  (NULL: é AQUI que o spawn morre)
   ```

   Ou seja: a classe `"Backend"` existe, a instância existe, e o **terceiro
   portão** — `provedor->vt[0x18]()`, o objeto que devolve os dados de spawn do
   soldado — devolve **NULL**. É esse o portão exato (0x4e3ea4/0x4e3ea9). É o
   único ponto que separa o cliente do spawn real: sem registro de soldado do
   lado servidor, o provedor não tem o que devolver.
2. **O store `camera+0x34 = entidade`** — não existe em nenhum ponto do .text
   alcançável (§2). É esse store que dá à câmera o que seguir; sem ele
   `updateTarget` (0x758630) nunca instala `camera+0x198`, `setMode(6)`
   (0x751716) nunca instala o alvo refcounted, e as duas escritas de pose
   (0x7517b1 → ctrl+0x2f0, 0x75179b → ctrl+0x310) nunca acontecem.
3. Com (1)+(2), o resto do caminho já é do jogo: `0x75163f` modo 6 copia a
   matriz do alvo (vt[0x78] = +0x68 do PCO, medido em 0x6c826f) para
   `camera+0xa0`, move a pose e chama `0x750da2` para construir a view — sem
   nenhuma matriz sintética.

**Conclusão honesta:** o elo que falta não é a câmera, é o **PCO do soldado**.
O evento que o produz existe (0x4e3d86), é chamado pelo jogo, e aborta porque o
provedor `"Backend"->vt[0x20]()->vt[0x18]()` devolve NULL (sem registro de
soldado no servidor). A câmera fica exatamente no estado descrito pelo card:
alvo 0, `ctrl+0xb0` NaN, PNG de 303 cores (md5 `b3293d9b...`), 66 draws /
66.037 tris sustentados.

## 7. Gate (medido nesta rodada)

| critério | medido | ok? |
|---|---|---|
| `camera+0x34 != 0` | 0 do 1º ao último frame (`**BIND**` 1 linha, só a criação) | **NÃO** |
| `camera+0x198 != 0` | 0 sempre | **NÃO** |
| `controller+0xb0` finito | NaN em todo frame (`[cw] view[0..2] = +nan`) | **NÃO** |
| PNG 402+ com >10.000 cores | 303 cores, md5 `b3293d9b5825f56c8215a76c633a7b0b` (N2 e N5) | **NÃO** |
| draws≈66 / tris≈66.037 sustentados | present 1000→3180: 66 / 66.037 em todos | **SIM** |
| 0 crash · faults < 5000 | rc=124 (timeout do harness, não crash); 10 host faults | **SIM** |
| sem matriz injetada | nenhum knob injeta matriz; `CWMODE/CWDAP/CWTGT` OFF nas rodadas N2/N4/N5 | **SIM** |

Gate = **FAIL** nas quatro primeiras linhas. Entrega pelo *fallback honesto* do
card: o evento de spawn e o que exatamente falta (§5/§6), sem posicionar a
câmera à mão e sem matriz sintética.

## 8. Arquivos

- `pool_camwrite_probe.c.t_94032453` — sonda desta rodada (detector `**BIND**`,
  dump de pose `ctrl+0x2f0/0x300/0x310`, knob `SPAWNAT`).
- `excerpts/N2_baseline_cam.txt`, `excerpts/N2_census.txt` — baseline CAMRUN.
- `excerpts/N4_spawn_deser.txt` — o jogo chamando 0x4e3d86 e abortando.
- `excerpts/N5_spawn_gates.txt`, `excerpts/N5_census.txt` — os três portões e o
  census sustentado.
- `excerpts/frames_md5_colors.txt` — md5 + nº de cores de cada PNG.
- Binários usados: `/tmp/bfh-cb1` (BIND), `/tmp/bfh-cb2` (BIND+SPAWNAT).

