# R60 — o scan de `Levels` sobrevive aos 16 níveis; o `0x4e54c0` passa a devolver 1

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `3cb68e6d7cbb951bad8f37f081b9bcfb`,
594 317 128 B).
Baseline da build final (**sem env algum**, `/tmp/R60_base2.log`): `exit 0`, **0 SIGSEGV**,
**0 `[missing]`**, 35 linhas `SettingsManager.`, 367 `vsprintf_s`, `guest exit(0)`, 5
`UNRESOLVED` e 1 `bad string` (os MESMOS do baseline do R59 — pré-existentes);
`python/bf2/__init__.py` intacto (`612c22961dcc64fd13ed129175d6c4f7`); 18270/18275 de pé;
18567 ausente; nada novo em `mods/bfheroes/` (só o que o próprio jogo grava: `Usersettings.con`,
`Logs/Backend/*`, `Objects/Items/*.xml`).

---

## 1. Resposta curta

O scan de `Levels` **agora percorre os 16 níveis** com `READNAMEFIX=1` e o MapInfo de cada nível
recebe nome/briefing/locid/music **e os modos** — inclusive
`seaside_skirmish  modes n=2  mode[0]="gpm_tdm"  mode[1]="gpm_tut"`.
A causa de ele descarrilar não era o `[0x12a1d68]` em si: era o **guard que eu tinha escrito**
para emular o callee nulo — ele não consumia o endereço de retorno (o dispatcher genérico faz
`POP32(c->eip)`), então o chamador voltava com **esp 4 bytes abaixo** e o epílogo do parser
restaurava `ebx/esi/edi` dos slots errados. Medido, e corrigido (POP32 + `ret 8`).

Com isso o boot deixa de degenerar; e com `MAPADD` (o próprio `MapList::add`, chamado antes do
start) o `[maplist+0x3c]` sai de 0 → 1 e o **`0x004e54c0` devolve `al=1`** (antes: 0), com
`0x408d3b` também `al=1` e `game=[0x116e390]=0x10db85e0`.

**O que ainda NÃO acontece**: o socket no **18567**. O start devolve sucesso, mas a string de
nível que ele recebe (`arg0` = `0x01174b4c`) está **vazia** e o jogo não carrega mapa nenhum —
logo não há bind. Muro nomeado no §7.

## 2. O call nulo do `<name>` — semântica REAL do callee (medida no exe)

```
4af005  mov eax,ds:0x12a1d68        ; gerenciador de strings/localizacao (= 0 aqui)
4af00a  mov esi,[eax]               ; vtable dele (com eax=0: lê o dword em 0x3c)
4af011  call [eax_node+4]           ; texto do elemento — é um **wchar_t*** (UTF-16)
4af01a  push eax                    ; arg1 = const wchar_t*
4af01b  lea eax,[ebp-0x60]; push eax; arg0 = out
4af01f  call [esi+0x3c]             ; slot +0x3c da vtable 0xeaa28c = 0x94dc0d
4af021  ...
```

O slot é **0x94dc0d**, `__thiscall(out, wchar_t*)` com **`ret 8`**:

```
94dc0d  ...  [0x11d99f8]->vt+0x18(&tmp, txt)      ; lookup da localizacao
94dc42  cmp ds:0x12a1d68, 0 ; je fallback
94dc??  ??0?$basic_string@GU…QAE@ABV01@@Z (copia wstring)
94dc59  fallback: 0x401032(out, txt)              ; assign do texto CRU
94dc72  mov eax,edi                                ; devolve o ponteiro de saida
94dc79  ret 8
```

**`out` é uma `basic_string<wchar_t>`** — o chamador a destrói com
`??1?$basic_string@GU…QAE@XZ` (0x4af057). Escrever ali uma `std::string` de chars faz o dtor
**wide** ler os bytes inline como ponteiro de heap (`_Myres=15 > 7` para `el=2`) e chamar
`free()` em lixo. Foi exatamente o que a primeira versão do guard fez: medido
`[msvcp] bad string object 0x00d53014 (size=4910098 res=4908229 p=004b2799)` e, logo depois,
`[heap] BIG alloc 67108868` / `536870916` + `arena exhausted` + 303 209 `[fatal] host fault`
(`/tmp/R60_a.log`).

## 3. O bug que derrubava o scan: o guard não comia o `retorno`

Probe `IESP=4af010,4af060` (esp de cada call indireto na faixa), ANTES da correção:

```
[strguard] <name>: ... + pop 8
[iesp] site=004af021 target=00000000 esp=05fee734   <- call do <name>
[iesp] site=004af043 target=f00000ce esp=05fee734   <- ??4 (assign)
```

Depois de um call que faz `ret 8`, o esp do chamador tem de ser `ret_slot + 4 (ret) + 8 (args)`;
o dispatcher genérico faz `POP32(c->eip)` (come o retorno) e o callee emulado tem de somar 8.
O guard somava **só 8** → esp 4 bytes abaixo. Consequência medida com `REGCHK=1` (compara os
callee-saved antes/depois do corpo liftado do parser):

```
[regchk] parser do .desc NAO preservou: ebx 00000000->100c7900 esi 100c7900->100477c0
                                       edi 100477c0->eb405c97 ebp 05fee9c4->05fee9c4
```

Esse padrão (cada registrador recebendo o valor do **vizinho**, e o último lixo) é a assinatura
de `esp` 4 abaixo no epílogo. Com `POP32(c->eip)` + `esp += 8`: **0 `[regchk]`**, e o scan vai
até o fim (§4).

## 4. Medida do alvo do card: 16 níveis + modos (`/tmp/R60_gate.log`, `DESC=1`)

```
[desc] post rec=… nivel="heat"                    … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="heat_snow"               … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="lake"                    … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="lake_night"              … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="lake_snow"               … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="Mayhem"                  … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="ruin"                    … modes n=1  mode[0]="gpm_hoth"
[desc] post rec=… nivel="seaside_skirmish"        … modes n=2  mode[0]="gpm_tdm" mode[1]="gpm_tut"
[desc] post rec=… nivel="seaside_skirmish_night"  … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="Smack2"                  … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="smack2_night"            … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="smack2_snow"             … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="village"                 … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="village_snow"            … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="woodlands"               … modes n=1  mode[0]="gpm_tdm"
[desc] post rec=… nivel="woodlands_snow"          … modes n=1  mode[0]="gpm_tdm"
```

16/16, `ret al=1` em todos, `this` do ModInfo estável (`0x100477c0`) durante todo o scan.
(`name` continua `""` — o texto do `<name>` chega vazio; é o comportamento do caminho de fallback
do 0x94dc0d, que só copia o texto cru. Não afeta o gate.)

## 5. Os DOIS outros calls nulos que derrubavam o boot logo depois

No baseline eles já existem (5 `UNRESOLVED` iguais nos dois logs), e o baseline "sobrevive por
sorte": `CustomizationManager::init` (**0x47752a**) usa o **GeometryTemplateManager**
`[0x1175464]` (registrado em **0x4736ea** por `[0x11df160]->vt+0x48`) **antes de ele existir**:

```
47755d  mov ecx,[0x1175464] ; mov edx,[ecx] ; push eax ; call [edx+0x64]   (site 0x477569)
4775fb  mov ecx,[0x1175464] ; mov edx,[ecx] ; push eax ; call [edx+0x68]   (site 0x477607)
```

Os dois são `__thiscall(nome)` com **1 argumento empilhado**; engolidos, deixavam 8 bytes na
pilha. Emulados como no-op + `pop 4` (sob o mesmo knob), o boot segue:

| | antes | depois |
|---|---|---|
| linhas do log | 303 728 | 5 661 |
| `[fatal] host fault` | 303 209 | 32 (os mesmos do baseline) |
| `BIG alloc` / `arena exhausted` | 2 / 1 | 0 / 0 |
| `SettingsManager.` | 0 | 35 (= baseline) |
| `exit` | 124 (storm) | 0 |

## 6. O gate da maplist — layout e medida

* **`[0x117656c]` é o objeto `MapList`** (estático, `0x011764e0`); o **primeiro membro (+0) é uma
  `std::string`** com o *arquivo* da maplist — é ela que o init preenche com
  `mods/bfheroes/Settings/maplist.con` em **0x40f286** (`std::string::assign` com
  `ecx = [0x117656c]`), e é `[eax+0x14] == 0` (o `_Mysize` dessa string) que o código testa em
  0x40f1bb. O **count** é `+0x3c`; `MapList::count` = **0x48d101**.
* **`0x48e15d` = `MapList::add(ecx=maplist, arg0=&level, arg1=&mode, arg2=maxPlayers, arg3=flag)`,
  `ret 0x10`**: clampa `arg2` em `[0,0x40]`, chama **`find` 0x48d150** e só insere se casar.
* **`0x48d150` = `find`**: (1) lê o setting **`GSDedicated`** — se for verdadeiro **e** o modo não
  for `gpm_tut`, devolve 0 (só tutorial em servidor dedicado); (2) `[0x11df15c]->vt+0x48(&"ModInfo")`
  → instância do ModInfo; (3) `->vt+0x20(&level)` = **0x4ae4c5** → registro do nível; (4) percorre
  `[rec+0x90, rec+0x94)` com stride 0x2c comparando o modo. Medido agora: o registro de
  `seaside_skirmish` tem `begin=0x100dc620 end=0x100dc678` com `"gpm_tdm"` e `"gpm_tut"`, e o
  `find` **casa** — ou seja `GSDedicated` é falso neste boot (gpm_tdm é aceito).
* `MAPADD2` (a sonda do R59, no fim do parse) **não podia** funcionar: ela roda *antes* de o
  registro ser inserido no ModInfo (o `push_back` em `ModInfo+0xfc` acontece no chamador, 0x4af7c5,
  depois do parser retornar) → o `find` de dentro do `add` nunca acha o mapa. Por isso o
  `MAPADD2` dava 0 mesmo com os modos certos.
* **Sonda nova `MAPADD` (pré-start)**: chama `0x48e15d` com a maplist real **dentro do wrapper de
  `0x4e54c0`, antes do corpo liftado**. Medido (`/tmp/R60_gate.log`):

```
[mapadd] pre-start append("seaside_skirmish","gpm_tdm") maplist=0x011764e0 -> al=1 count 0 -> 1
[srv] GameServer::start(0x4e54c0) this=0x10db8688 portPtr=0x01174b4c portVal=0
      arg2=0x00004887(<-- 18567) arg3=0 maplist.count=1 -> al=1 eax=0x00e77f01
[srv] 0x408d3b start this=0x1003ec00 -> al=1 (eax=0x00e77f01) game=[0x116e390]=0x10db85e0
```

`0x4e54c0` = `GameServer::start(ecx=GameServer, arg0=&level(std::string), arg1=port, arg2=0)`,
`ret 0xc`. O `arg1` já chega **18567**; o caminho de sucesso (0x4e583a) faz
`maplist->0x48e0d1()` + `0x48dad6(&[ebp+0x48])` (pega o mapa corrente) + `[0x11df15c]->vt+0x44`
(seta o setting) e `[0x11e23d4]->vt+0x28()`.

## 7. Muro seguinte (nomeado, com a medida)

**Não há socket no 18567.** `ss -tlnp | grep 18567` = vazio durante todo o run; os únicos
`[net] bind` do log são os 18270/18275 (Python host) e o `GM: GameManager listening on port 49567`.
Duas medidas dizem onde está o buraco:

1. **A string de nível que o start recebe está vazia**: `arg0 = 0x01174b4c`,
   `MR32(0x01174b4c) = 0` — é uma `std::string` não construída (`GSLoadLevel`, o setting que
   `+loadLevel` preencheria; não existe a string `loadLevel` no .rdata, só a mensagem de erro).
   Sem nível, não há load de mapa, logo não há bind.
2. **O caminho que *deveria* carregar a maplist não roda**: `Settings/maplist.con` existe em
   `mods/bfheroes/Settings/` com `maplist.append "seaside_skirmish" "gpm_tut" 16`, mas o
   `Settings/maplist.con` **nunca é aberto** no boot (0 `[file] CANNOT OPEN` para ele, nenhuma
   chamada de `0x48e15d`/`0x48d150` espontânea: `MAPADDDBG=1` sem `MAPADD` mostra zero linhas).
   Injetar pelo executor de console real (`MAPFIX`, 0x80d9e1) devolve `eax=0`, `out=""` e **não
   chega** em `0x48e15d` — nem `maplist.load` nem `maplist.append "…" …`:
   `/tmp/R60_j.log`, `/tmp/R60_k.log`.
   Além disso o bloco que faria o append dentro do próprio start (0x4e56f4…0x4e5776) está atrás de
   **`if (GSMigrating)`** (`[ebp+0x47]`, lido com `[0x11df15c]->vt+0x50`), que é falso aqui.

Próximo round: por onde o jogo carrega a maplist (ou seja, quem chama `maplist.load` /
`0x48e15d` nos 6 call sites restantes: 0x44b0ce, 0x44b13a, 0x4baead, 0x4bb088, 0x4d8339) e como
o `arg0` (GSLoadLevel) do `0x4e54c0` é preenchido — é isso que vira o load do mapa, o listener no
18567 e o `gpm_tdm.py`.

## 8. Sondas e hooks desta rodada (todas por env, desligadas)

| knob | o que faz |
|---|---|
| `READNAMEFIX=1` | (R59) classes ASCII reais no `ImAlnum`/`IsAlpha` do TiXml — o que faz o `.desc` ser interpretado |
| `STRGUARD=1` | **novo**: emula o slot nulo do `<name>` (escreve uma **wstring** no out, `POP32(eip)` + `esp += 8`) **e** os dois `GeometryTemplateManager->vt+0x64/0x68` do `CustomizationManager::init` (no-op + pop 4) |
| `MAPADD="lvl,mode[;lvl,mode]"` | **novo**: `MapList::add` do engine com a maplist real, **antes** do `0x4e54c0` |
| `MAPADDDBG=1` | loga todo `add`/`find` (0x48e15d/0x48d150) com argumentos e resultado |
| `REGCHK=1` | compara `ebx/esi/edi/ebp` antes/depois do corpo liftado do parser (foi assim que o esp-4 apareceu) |
| `STRBADBT=1` | backtrace do guest no `[msvcp] bad string object` |
| `DESC=1|2|3`, `SRVDBG=1`, `IESP=…` | do R59 + `[iesp]` usado para medir o esp dos calls do handler |
| `MAPFIX="cmd;cmd"` | agora roda **uma vez, dentro de 0x4e54c0** (antes rodava em 0x408d3b, tarde demais) |

Hooks objcopy novos: **`sub_0048e15d`** (`MapList::add`) e **`sub_0048d150`** (`MapList::find`),
com `.pristine` guardado ao lado dos `.o`. `bfh_wstr_build` exportado de `msvcp_str.c`.

## 9. Regras respeitadas

`nice -n 19` em tudo; 1 writer; `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser` não
tocados; `python/bf2/__init__.py` intacto (md5 acima); nenhum arquivo novo em `mods/bfheroes/`;
baseline sem env continua `exit 0` / 0 SIGSEGV / 0 `[missing]` / 35 `SettingsManager.` /
367 `vsprintf_s` / `guest exit(0)`; 18270/18275 de pé, 18567 ausente.
