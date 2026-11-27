# R261 (card t_7093e0b0) — o popup do "OK" é o **WEST_FE_NO_CREATED_SOLDIERS** do front end: a string que chega vazia é o **KEY** que o ActionScript passa ao `getString`, e a condição é o **front end estar com 0 soldados em present 820**

Binário de medida **`/tmp/bfh-r257`** (594 715 392 B): `SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-r257 ./build_f3d.sh`,
com os shards de `gen/swf` **instrumentados** (probe `SWFAPI`, ver §2 e §9). `python/bf2/__init__.py` intocado
(`612c22961dcc64fd13ed129175d6c4f7`), nenhum shard do exe modificado.
Rodadas: **R257A** (join 400, histograma de host calls), **R258A/R259A** (dump key/out do `getString`),
**R260A** (`FORCEJOIN_AT=900`), **R261A** (`FORCEJOIN=0`), **R262A/R263A/R264A** (gate, join 400).

## 1. Resumo em cinco medidas

1. Em present 820 o filme **não** está mostrando uma caixa de erro genérica: ele pede ao host as chaves
   `WEST_FE_NO_CREATED_SOLDIERS_TITLE` / `..._INFO` — é o popup de **"boas-vindas / você não tem herói criado"**.
2. O texto do popup é vazio porque **as duas chamadas que montam título e corpo levam KEY VAZIA**
   (`getString("")` → `L""`). A **mesma** função, no mesmo present, com key literal, devolve texto:
   `getString("WEST_FE_Button_Ok")` → `L"OK"` (2 wchars).
3. Logo depois do `popup_ok` o filme pede as chaves **corretas**
   (`WEST_FE_NO_CREATED_SOLDIERS_TITLE` → resultado de 15 wchars, texto não legível no dump byte-a-byte;
   `..._INFO` → 128 wchars, `"Welcome!\n\nYou need to first create a H…"`).
   Ou seja: **o carregador de strings NÃO está quebrado** — o texto chega, mas chega *depois* do OK já ter
   disparado. O que está vazio é a **variável do ActionScript** no instante em que o popup abre.
4. A condição, medida por A/B no **mesmo binário** (só `FORCEJOIN*` muda): com o start-game em **400** o
   front end está com **0 soldados** em 820 (`0` ocorrências de `Number of soldiers`; pede as chaves
   NO_CREATED_SOLDIERS) → popup → `popup_ok`. Com **900** (ou sem join) em 820 o filme imprime
   `Number of soldiers: 1` / `Adding soldier name: POCHero` / `Soldier( mcSoldierEntry1 ) is selected`
   e **não existe popup nenhum** (`showPopup`/`popup_ok` = 0).
5. A "classe string vazia" da linha existe de verdade, mas em **outro** serviço: a localização **por ID**
   devolve `"Unknown ID %d"` (21 ocorrências no boot, ids `0/42454/50012/50031/50013/9985002` e 4 lixos).
   A localização **por nome** (a que o filme usa) funciona. Ver §6.

## 2. O instrumento novo: `SWFAPI` — as chamadas de host do filme, com nome

O `SwiffPlayer.dll` (lift em `0x70500000`) expõe ao filme ~240 stubs, um por chamada de host
(`getString`, `playSound`, `setCursor`, `getSoldierCount`, `cancel`, …). O nome é escolhido por uma
cadeia `if (name == "…")` **linear** dentro do módulo; cada candidato é

```c
MR32(c->ebp+0xffffffccu) = (0x70505916u);   /* o stub devolvido se casar */
PUSH32(0x705edXXXu);                        /* o literal do nome          */
```

Parseando esse par em `gen/swf/shard_*.c` sai a tabela **stub → nome** (`tools/swfapi_patch.py`,
resultado em `/tmp/swf_stub_names.txt`, 243 entradas; 240 são funções de verdade). O patch põe `swf_ev2(stub, ecx, arg1, arg2)` na
entrada de cada stub (helper em `debug.c`), e `SWFAPI=1` imprime em ordem, intercalado com o `trace()` do
filme (`TXTT=1`):

```
[swfapi] 70505916 ecx=05fed744 a1=15519d88 a2=00000001     <- getString
[swfms]  key obj=155275b0 sz=0   res=7  ""                 <- resultado (std::wstring destino)
[swfms]  out obj=05fed40c sz=0   res=15 ""                 <- KEY (std::string) que o AS passou
```

`swf_ms` lê o layout MSVC9 deste exe (`_Bx` em +4, `_Mysize` +0x14, `_Myres` +0x18; inline quando
`_Myres < 16`, e `res==7` = wstring inline). Isso é o que separa **key** de **resultado** — sem essa
separação o dump engana (foi o que aconteceu na primeira tentativa).

## 3. A cadeia em present 820, com os valores brutos (R262A, `TXTT=1 SWFAPI=1`)

```
present 820
  [txt] Use of DEPRECATED method: _root.showPopup. Use PopupHandler.showPopup instead.
  [txt] PopupHandler:setCallbackFunction - m_object = _root.
  [txt] PopupHandler::setupOkPopupLinkButton.
  [swfapi] 70505916 …                     getString  #1  (título)
  [swfms] key sz=0 res=7  ""              -> devolveu VAZIO
  [swfms] out sz=0 res=15 ""              -> porque a KEY era VAZIA
  [txt] sprintf "westLargeScore_16"
  [txt] <<<<<<<<<<<< .
  [swfapi] 70505916 …                     getString  #2  (rótulo do OK)
  [swfms] key sz=2 res=7  "OK"            -> devolveu "OK"
  [swfms] out sz=17 res=31 "WEST_FE_Button_Ok"
  [txt] text = ''.
  [swfapi] 70505916 …                     getString  #3  (corpo)
  [swfms] key sz=0 res=7  ""  /  out sz=0 res=15 ""      -> KEY vazia de novo
  [txt] sprintf "westLargeScore_16"
  [txt] <<<<<<<<<<<< .
  [txt] mbstowcs 0x70583364 "LinkButton"  (x2)
  [txt] sprintf "ingameChatFontOutline_8" (x6)
  [txt] -------------- popup_ok ---------------            <- OK dispara SEM clique
  [swfapi] 70505916 …  key "WEST_FE_NO_CREATED_SOLDIERS_TITLE" -> key sz=15   ("…q…" no dump = 15 wchars)
  [swfapi] 70505916 …  key "WEST_FE_NO_CREATED_SOLDIERS_INFO"  -> key sz=128
        "W.e.l.c.o.m.e.!.|.n.|.n.Y.o.u. .n.e.e.d. .t.o. .f.i.r.s.t. .c.r.e.a.t.e. .a. .H."
  [txt] sprintf "ingameChatFontOutline_8" (x7)
  [txt] okPopupLinkButton.visible = false.
```

Os textos **corretos** chegam depois do `popup_ok` (7 campos de texto são criados com eles). O popup que
está na tela, portanto, foi montado com título e corpo vazios e o `popup_ok` o fecha no **mesmo present**
— é a leitura mais simples do dado: *popup sem mensagem é auto-dispensado pelo próprio filme*. (Hipótese
declarada: o AS não foi desmontado; o medido é a ordem e os valores acima.)

## 4. A API real por baixo do `getString` (endereços para o próximo card)

```
SwiffPlayer stub 0x70505916            (nome: "getString", arg1 = std::wstring* destino,
                                        arg2 = const std::string* key)
  -> hostobj->vt[0xb0]                 hostobj vtable = 0x00d593c4 (bfheroes.exe .rdata)
  -> bfheroes.exe 0x004b9cc9           push 0x1c; SEH prolog; 
                                       [0x11d99f8]->vt[0x18](&tmp, key)   <- tabela por NOME
                                       *dest = tmp ; return al=1
```

O singleton **`0x11d99f8`** é o serviço de strings que o `getString` consulta (`vt[0x18]` = lookup **por
nome**; é o mesmo objeto que o `vsprintf_s` de `Unknown ID` usa em `sub_00860092`? — **não** medido: lá o
objeto vem por argumento). `0x4b9cc9` é uma função pequena (SEH) que **não está
no lift** (`gen/all2` não tem `sub_004b9cc9`) — o lift dela não muda nada aqui porque ela não é o problema:
com key literal ela devolve texto certo.

## 5. A condição que dispara o `showPopup`: **0 soldados no front end**

A/B no mesmo binário, mudando **só** `FORCEJOIN`/`FORCEJOIN_AT`:

| rodada | `FORCEJOIN` | o que o filme faz em present 820 | `showPopup`/`popup_ok` (`TXTT=1`) | md5 do frame 900 |
|---|---|---|---|---|
| **R261A** | 0 (sem join) | `Number of soldiers: 1.` (única ocorrência) | **0** | `dc8d37e7` (CharacterSelection) |
| **R264A** / R262A | 400 | `getString` com key vazia + `WEST_FE_NO_CREATED_SOLDIERS_*` | **1** `popup_ok` (medido em R262A) | `b787881f` (popup) |
| **R260A** | 900 | `Number of soldiers: 1.` · `Adding soldier name: POCHero.` · `Soldier( mcSoldierEntry1 ) is selected.` | **0** | `dc8d37e7` |

(R264A é a rodada do gate com `GLDUMP`; R262A é a mesma configuração com `TXTT=1` para as linhas de
`trace()`. R261A é `FORCEJOIN=0` — a rodada sem join, que é o terceiro ponto do A/B.)

Ou seja: **o popup não é reação a erro de string nenhum** — é a tela de "você ainda não tem herói criado",
que o front end mostra quando a lista de soldados que ele tem em mãos está **vazia**, e ela está vazia
porque o **start-game (`0x408d3b`) foi forçado no meio do login** (frame 400). Com o start-game em 900,
ou sem ele, a lista tem 1 (POCHero) e o popup não existe.

O que **não** foi medido (fica para o próximo card): *quem* esvazia a lista do filme quando o start-game
roda em 400. O histograma de host calls (R257A, **403 chamadas**, 19 nomes distintos: `registerClass` 174,
`getString` 144, `addProperty` 48, `setCursor`, `playSound`, `createWindow`, `createView`, `push`,
`splice`, `refreshBookmarkList/VIPServerList`, `playMenuMusic`, `showAdvertisement`, câmeras, `init`) **não
tem nenhum getter de soldado** (`getSoldierCount`/`getSoldierName`/`isSoldierListReady` nunca são
chamados). Portanto a lista chega ao filme por **push host→filme**, que não passa por nenhum dos 240 stubs — é esse
canal que falta instrumentar.

## 6. A "classe string vazia" da linha, medida onde ela existe de fato

A localização **por ID** (não por nome) devolve lixo. `sub_00860092` (`gen/all2/shard_0031.c`) faz
`vt[0x24](id, &str)` e, quando o lookup devolve false, formata o literal **`"Unknown ID %d"`** (VA
`0xe786cc`) dentro da string de saída (o ramo `L_008600e8`). Medido no boot (present ≤ 1; é `vsprintf_s`,
não precisa de `TXTT`):

```
[vsprintf_s] "Unknown ID 0"        [vsprintf_s] "Unknown ID 42454"
[vsprintf_s] "Unknown ID 50012"    [vsprintf_s] "Unknown ID 50031"   [vsprintf_s] "Unknown ID 50013"
[vsprintf_s] "Unknown ID 9985002"  [vsprintf_s] "Unknown ID -1617644548"
[vsprintf_s] "Unknown ID 862549759" [vsprintf_s] "Unknown ID -1416804868" [vsprintf_s] "Unknown ID -1155546293"
```

(21 linhas no total em R264A.) Os ids negativos são ponteiros lidos como int — ou seja, **o lookup por id
falha** para esses valores e alguns chamadores passam lixo. Isso é um defeito real e da mesma família que o card
suspeitava, mas **não** é a causa do popup: as strings do popup vão pela entrada **por nome**
(`0x11d99f8->vt[0x18]`), que devolve texto correto (§3/#2).

## 7. Gate — md5 por frame em ordem + `[census]`

Rodada do gate: **R264A** (`FORCEJOIN_AT=400`, `TXTT` off nessa rodada, `SWFAPI=1`,
`GLDUMPDIR=/tmp/match28`), mais **R262A/R263A** para os frames vizinhos:

```
400  f3a177d8cddae706bdef22ede7c9df42   (logo BATTLE)
820  2d4d5f56cc1234f73bfb83b6cf8d546a   (só o véu/dim do popup: PNG de cor única 45,45,45)
900  b787881f5900e17fe7f7ae8518ff1d82   (popup com "OK" e um banner; SEM título/corpo)
1400 b787881f5900e17fe7f7ae8518ff1d82   (idem — o ciclo)
[ R263A ] 901 = b787881f · 1401 = b787881f · 1402 = b787881f
```

**Os frames 2000/2600 do `GLDUMP` do card não são alcançáveis nesta configuração — isso é o próprio muro,
medido:** em R265A (`GLDUMP=2000,2600`, `CLIT=520`) o `present` **para em 1440** (`[gl] present=1440
draws_avg=0.0 frame_ms_avg=62.31 (16.0 fps)`) e o processo fica em **spin de 116 % de CPU** com `[fatal]
host fault` — o mesmo spin de container pós-`GameClient::shutdown` que o R255 §5b descreveu (lá ele parava
em 1920). Nenhum PNG de 2000/2600 é produzido porque não há mais `Present`.

```
[census] present 400:  draws=12 shader=0 ff=12 ui=11 lines=0 rt=0 tris=376 | mat=0 | xform V=0 P=0 W=0
[census] present 820:  draws=9  shader=0 ff=9  ui=9  lines=0 rt=0 tris=234 | mat=0 | xform V=0 P=0 W=0
[census] present 900:  draws=15 shader=0 ff=15 ui=13 lines=0 rt=0 tris=596 | mat=0 | xform V=0 P=0 W=0
[census] present 1400: draws=15 shader=0 ff=15 ui=13 lines=0 rt=0 tris=596 | mat=0 | xform V=0 P=0 W=0
```

`frame_0900.png` (lido a olho): banner no canto superior esquerdo, **"OK"** visível, **nenhum título e
nenhum corpo de texto** — é o popup vazio do §3, não uma caixa de erro. Nenhum frame de mundo em nenhuma
das rodadas (mat/V/P/W = 0 até 1400).

## 8. O que fica para o próximo card

1. **O canal host→filme da lista de soldados.** Não é um dos 240 stubs (nenhum getter de soldado é
   chamado). Hipótese a medir: o engine empurra a lista por uma chamada do exe para dentro do
   `SwiffPlayer` (SetVariable/callFunction) — o instrumento é o outro lado (chamadas do exe no objeto do
   player), não `SWFAPI`.
2. **Não forcе o start-game durante o login:** `FORCEJOIN_AT >= 900` (ou join sem forçar) mantém 1 soldado
   e não há popup — é a rota que o R255 já usava para sair do ciclo.
3. O `popup_ok` de 820 é o **auto-dismiss de um popup sem mensagem**; a cura "na origem" é o filme ter a
   mensagem antes de abrir (item 1), não mexer em `sub_004f29fb`/`0x4f2565`.
4. A tabela de localização **por ID** está vazia (`Unknown ID %d`, §6) — card separado, mas é dívida real:
   qualquer mensagem do jogo pedida por id sai como `"Unknown ID n"`.

## 9. Knobs e artefatos desta rodada

- **`SWFAPI=1`** (novo, `debug.c`): `swf_ev2(stub, ecx, arg1, arg2)` na entrada dos 240 stubs + `swf_ms`
  (layout de `std::string`/`std::wstring` MSVC9 deste exe) e `swf_cstr`.
- **`tools/swfapi_patch.py`** (novo): regera `/tmp/swfdbg` (shards de `gen/swf` com o probe) e
  `/tmp/swf_stub_names.txt` (stub → nome). Build:
  ```bash
  python3 tools/swfapi_patch.py
  mkdir -p /tmp/swfobj2 && cp -p /tmp/swfobj/*.o /tmp/swfobj2/
  cd /tmp/swfdbg && ls *.c | xargs -P 8 -I{} sh -c 'b=$(basename {} .c); \
     gcc -O0 -w -I/root/bfh-work/bfh-runtime -I/root/bfh-work/nfsu2-web-src/gen/swf \
     -c {} -o /tmp/swfobj2/$b.o'
  cd /root/bfh-work/bfh-runtime && SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-swfapi ./build_f3d.sh
  SWFAPI=1 TXTT=1 TAG=R2xx BIN=/tmp/bfh-swfapi MATCH=/tmp/matchNN \
     FORCEJOIN=1 FORCEJOIN_AT=400 GLDUMP=400,820,900,1400 CLIT=200 ./R261_pair.sh
  ```
- **`R261_pair.sh`** (novo): `R253_pair.sh` com `FORCEJOIN` por env (`FORCEJOIN=0` = rodada sem join),
  que é o A/B que nomeou a condição.
- `debug.c` também ganhou `swf_str`/`swf_cstr` (dumps de C string de convidado, com checagem de página).
