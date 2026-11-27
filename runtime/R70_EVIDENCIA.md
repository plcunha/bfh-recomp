# R70 — o datagrama de 78 B traduzido: framing medido e o cliente SAI do retry do `connect` (eax=0)

Binário R70: `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `2e45b45072bb877de765ad1c76a1ad14`**, 594 495 248 B
(R69 era `51b3ba22aed58bf5f5ab17debc08c560`, 594 490 896 B; backup do R69 em `/tmp/bfh-crt.r69`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (intacto).
Arquivos tocados: `win32_ext.c`, `build_f3d.sh` + novos `R70_server.py`, `R70_reply.sh`,
`R70_decode.py`.

Baseline canônico (knobs OFF, `BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1
+soldierName POCHero'`): binário R70, **4 de 5 rodadas `exit 0` com 32 `[fatal] host fault`, 0
`[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`, 0 `[forcejoin]`**; binário R69
(backup `/tmp/bfh-crt.r69`), 3 de 3 com 32/32/33. O contador de `host fault` **oscila 32/33 nos dois
binários** (é a mesma família de faults recuperados; o par extra depende do conteúdo do heap/ASLR —
o perfil é idêntico, `rip` difere por ASLR). A 5ª rodada do binário R70 (1 em 5) morreu no
**shutdown** (`SIGSEGV eip=0x004024c0`, depois de `conn broken`/`Goodbye`): caminho de shutdown já
conhecido como frágil nesta árvore (`build_f3d.sh` documenta o mesmo 0x4024c0 quando havia wrappers
de diagnóstico). As rodadas seguintes do MESMO binário voltaram a `exit 0` com os contadores do
baseline, então não é regressão do hook — e nada do que o card mede muda.

---

## 0. Resposta curta

**O handshake do `connect` fecha.** O cliente manda 78 B (tipo 1), o "servidor" responde **7 B**
(tipo 2 = accept) e o `NetClient::connect` (0x82c4db) devolve **0** em vez de 18/4:

```
[forcejoin] NetClient::connect -> eax=0x00000000  ... adapter+0xa0=2 +0xd8(addr)=0x10b856b0
[nc] #1 SAIDA   0x82bfa5 eax=0 (0x00000000) | +0xa0=2 +0xb8=3 +0xd8=0x10b856b0
[forcejoin] join -> eax=0x00000001
```

E o parse é **semântico**, não coincidência: o `id de sessão` que o servidor escolhe volta no tipo 4
que o próprio cliente manda em seguida (medido com 0x5A e com 0x77).

---

## 1. Framing do request (medido, não deduzido)

O writer de bits é `0x813f05(ecx=writer, arg1=valor, arg2=nbits)` e ele empacota **LSB-first**:
bit *i* do fluxo = bit *(i%8)* do byte *i/8* (`0x813f6c..0x814017`: `out = (prev >> (8-sbit)) |
(cur << sbit)`).

O montador é `0x82b82f(ecx=NetClient, arg1=bit, arg2=obj, arg3=obj)`, chamado de `0x82c0ec`
(`call 0x82b82f`, direto). Sequência de escrita (offsets de bit):

| bits | quem escreve | conteúdo |
|---|---|---|
| 0..3 | `0x84924a` (`push 1`) | 4 bits de tipo = **1** |
| 4..11 | `0x84924a` (dl) | 8 bits de id de cabeçalho = **1** |
| 12..43 | `0x813f05` | **magic `0x00001002`** (`movl $0x1002,-0x54(ebp)`) |
| 44..75 | `0x813f05` | `[NetClient+0xa8]` — medido `0x1a518600` |
| 76 | `0x813f05` | 1 bit de arg1 — medido **1** |
| 77..108 | `0x813f05` | 4 B de `strncpy_s(dst=ebp-0x58, …)` |
| 109..364 | `0x813f05` | 32 B de `strncpy_s(dst=ebp-0x50, …)` |
| 365..620 | `0x813f05` | 32 B de `strncpy_s(dst=ebp-0x30, …)` |

**Total 621 bits → `(bits+7)/8` = 78 bytes.** O comprimento vem de `[writer+0x18]` (high-water de
bits): `0x813f05` faz `if (bitpos > [+0x18]) [+0x18] = bitpos` (0x81400d..0x814012) e `0x82b9ad`
lê exatamente `[writer+0x18]`.

Antes disso o writer é reiniciado: `0x81408c(writer, buf=[NetClient+0xf8]=0x10b85080, cap=0x5c1)`
→ `0x813b10` grava `[+0]=buf`, `[+4]=0x5c1`, chama `0x813ade` (zera `[+0x14]`, `[+0x18]`, `[+0x20]`…)
→ `0x81401c(writer, 0x5c1<<3)` → `0x81401c(writer, 0)` **zera `[+0x18]` de novo** (é por isso que o
pacote tem 78 B e não 1473).

Prova numérica (mesmo pacote de 78 B, `python3 R70_decode.py /tmp/R70_dgram_1.bin`):

```
tipo = 1   hdr_id = 1
magic                  bits  12.. 43  = 0x00001002
[NetClient+0xa8]       bits  44.. 75  = 0x1a518600
arg1 bit               bits  76.. 76  = 0x1
strncpy_s #1 (4 B)     bits  77..108  = 0x87480002
strncpy_s #2 (32 B)    bits 109..364  = e0 ea fe 05 b0 56 b8 10 1c eb fe 05 1d e0 8a 00 a0 d7 66 00 ... 
strncpy_s #3 (32 B)    bits 365..620  = 8c ec fe 05 b0 56 b8 10 02 00 48 87 7f 00 00 01 00 ...
```

O magic cai **exatamente** em 12..43 com o valor certo — é isso que valida a ordem de bits e o
particionamento; não há outra leitura que produza 0x1002 ali.

## 2. O que é lixo e o que é campo — medido com `NCMSG=1`

Hook novo (knob **OFF** por padrão): `sub_0082b82f` é renomeado em `shard_0005.o` para
`sub_0082b82f_lifted` e `win32_ext.c` fornece o wrapper (mesma técnica do `0x82bfa5`: o call é
direto, `dispatch_patch` não pegaria). Dump de uma chamada real:

```
[nc] 82b82f ENTRADA self=0x10b1b380 arg1=0x00000001 (bit=1) arg2=0x05feec8c arg3=0x05feeba8
     [self+0xa8]=0x1a518600 [self+0xf8]=0x10b85080
[nc] 82b82f arg2=0x05feec8c len=15 data=0x05feec90 (inline)   0000: 00 00 00 00 00 00 00 00 a4 3e 80 00 b8 ec fe 05
[nc] 82b82f arg3=0x05feeba8 len=15 data=0x05feebac (inline)   0000: 00 00 00 00 ae d8 01 00 ff ff ff ff 4c 28 45 00
[nc] 82b82f SAIDA eax=0 buf=0x10b85080 bits=621 bitpos=621 bytes=78
[nc]     bloco1(ebp-0x50)  0000: e0 ea fe 05 b0 56 b8 10 1c eb fe 05 1d e0 8a 00 a0 d7 66 00 ea 0f 36 27 04 01 03 0f 80 b3 b1 10
[nc]     bloco2(ebp-0x30)  0000: 8c ec fe 05 b0 56 b8 10 02 00 48 87 7f 00 00 01 00 00 00 00 00 00 00 00 00 00 00 00 6f 12 83 3a
[nc]     arg3dword         0000: 02 00 48 87
[nc] 82b82f arg2 pos=... (idêntico ao de cima)   arg3 pos=... (idêntico ao de cima)
```

Conclusões medidas:

1. **As três cópias de `0x82b82f` NÃO escrevem nada.** Os três campos são preenchidos com
   `call [0x12b97f8]` = **`MSVCR90.dll!strncpy_s`** (medido com `IATWHO=12b97f8`:
   `[iatwho] slot 012b97f8 = MSVCR90.dll!strncpy_s idx=341`). O `win32.c` **não implementa
   `strncpy_s`** (tem `strncpy`, `memcpy_s`, `strcpy_s` não; `grep -n strncpy_s win32.c` = 0 linhas),
   então o import cai no default (retorna 0 e não copia). Os dois objetos-fonte ficam **idênticos
   antes e depois** da chamada (dumps `arg2`/`arg3` pre e pos iguais) e os destinos ficam com o que
   já estava na pilha.
2. **Os dois blocos de 0x100 bits do pacote são byte-a-byte os locais não inicializados** do frame
   de `0x82b82f` (ebp-0x50 e ebp-0x30) — comparado programaticamente:
   `bloco1 frame == bloco1 pacote: True`, `bloco2 frame == bloco2 pacote: True`.
3. A "cauda variável" é **lixo de pilha de verdade** (endereços como `0x05feeae0`, `0x10b856b0` que é
   o próprio objeto de endereço, e um dword que muda a cada processo). **Não é "setting ausente"**:
   o caminho das settings (`"mods/bfheroes"` 0xe6b714 e `"GSModDirectory"` 0xe6b724` via
   `[0x11df15c]->vt+0x40`) só alimenta o *terceiro* bloco, e o que falha ali é a cópia, não a
   consulta.

Ou seja: **o request de connect é 45 bits de conteúdo real (tipo+id+magic+[nc+0xa8]+1 bit) e o resto
é resíduo de pilha.** Responder no dialeto correto não depende de decifrar o resíduo.

## 3. O lado do `recv` (é ele que define a resposta)

`0x82c110` (dentro de `0x82bfa5`, quando `[+0xb8] > 0`): `recv(addrObj, [NetClient+0xd4], 0x5c0)`
= `vt+0xc`. Havendo bytes (`eax > 0`):

```
0x82c137  call 0x81408c        ; reader: buffer=bytes, cap=len, reset
0x82c140  [reader+0x38] = 1
0x82c14d  call 0x8492e9        ; le 4 bits -> [ebp-0x38] (tipo), 8 bits -> [ebp-0x2d] (id)
0x82c162  eax = tipo - 2
0x82c167  je 0x82c1d9          ; tipo 2 -> 0x82bec6  (ACCEPT)
0x82c16a  dec eax; je 0x82c1d0 ; tipo 3 -> 0x82b2d8  (REJECT)
           qualquer outro tipo cai no contador de timeout e devolve 0x12
```

### 3.1 `0x82bec6` = o handler do accept (`tipo 2`)

```
0x82bed2  call 0x58ece1(8)   ; 8 bits  -> [NetClient+0xa4]  (id de sessao)
0x82bee5  call 0x58ece1(32)  ; 32 bits -> ebx               (timestamp)
0x82bef4  call 0x58ece1(1)   ; 1 bit   -> flag
0x82bf11  if (reader->erro(+0x20)) return 6      <- datagrama CURTO cai aqui
0x82bf4e  call 0x82b363      ; manda TIPO 4 com 8 bits = [NetClient+0xa4]
0x82bf64  [adapter+0xa0] = 2 ; estado "aceito"
0x82bf9a  call 0x82b041(self, 5, 200)             ; transicao de estado do connect
0x82bf9f  return 0
```

`0x58ece1(n)` = `0x8139bb(reader, &out, n)` (o leitor espelho do writer, mesma ordem LSB-first).

**Total do tipo 2 = 4+8 (cabeçalho) + 8+32+1 (corpo) = 53 bits = 7 bytes.** Foi essa a diferença
entre a primeira tentativa (6 bytes = 48 bits) e o sucesso: com 48 bits o reader estoura o buffer,
marca `[reader+0x20]=1` e `0x82bf11` devolve **6** — medido na 1ª rodada
(`[nc] #1 SAIDA eax=6 (0x82c105 0x82b82f falhou)`, com o `05 d0` do tipo 5 saindo depois).

### 3.2 `0x82b2d8` = o handler do reject (`tipo 3`)

Medido com um servidor que responde `13 00` (tipo 3 + id): o cliente **não** manda o tipo 4, o
adapter volta a `+0xa0=0` e o endereço é destruído (`+0xd8=0`):

```
[nc] #1 SAIDA 0x82bfa5 eax=0 | adapter=0x10b1b500 +0xa0=0 +0xd8=0x00000000
```

## 4. A resposta que o cliente aceita (e o par request/response)

Servidor: `R70_server.py` (bind 0.0.0.0:18567, responde ao tipo 1 com o tipo 2). A ponte da HLE
(`NCSEND=3`) entrega os bytes ao `recv` do jogo — nada disso precisa de rebuild nem de ID inventado:
o layout todo veio do handler de `0x82c14d`/`0x82bec6`.

Rodada canônica (`bash R70_reply.sh`, SID=0x5A):

```
--- request (cliente -> 18567, 78 B) ---------------------------------------
11 20 00 01 00 00 60 18 a5 51 00 00 e9 10 5c dd bf 00 d6 0a 17 82 63 dd
bf a0 03 5c 11 00 f4 da 0c 00 00 00 00 00 20 60 e0 01 70 36 16 82 91 dd
bf 00 d6 0a 17 42 00 00 e9 f0 0f 00 20 00 00 00 00 00 00 00 00 00 00 00
00 00 e0 4d 62 50 07
   tipo=1 hdr_id=1 magic=0x1002 [nc+0xa8]=0x1a518600 arg1=1  (+ 68 B de pilha)
--- response (18567 -> cliente, 7 B) ---------------------------------------
12 a0 05 00 00 00 00
   tipo=2 hdr_id=1 sid=0x5A ts=0 flag=0        (53 bits)
--- cliente aceita e continua o handshake (2 B) ----------------------------
a4 25
   tipo=4 id=0x5A  <- DEVOLVE o id de sessao que o servidor escolheu
```

Resultado medido:

```
[nc] RX from 127.0.0.1:18567 7 bytes (entregues 7 ao jogo)
[nc] #1 SAIDA 0x82bfa5 eax=0 | adapter +0xa0=2 +0xb8=3 +0xd8=0x10b856b0
[forcejoin] NetClient::connect -> eax=0x00000000
[forcejoin] join -> eax=0x00000001
tcpdump: 78 B -> 7 B -> 2 B
```

Prova de que o parse é semântico (não um eco que "cai bem"): trocando o id de sessão o cliente
devolve o novo id —

| servidor manda | cliente responde | connect |
|---|---|---|
| `12 a0 05 00 00 00 00` (sid 0x5A, ts 0) | `a4 25` (tipo 4, id 0x5A) | **0** |
| `12 70 47 34 23 12 01` (sid 0x77, ts 0x11223344) | `74 27` (tipo 4, id 0x77) | **0** |
| `13 00` (tipo 3 = reject) | — (não manda tipo 4) | 0, mas `+0xa0=0` e `+0xd8=0` |
| eco do próprio pacote (78 B, tipo 1) | — | 18 → 4 (orçamento de retry estoura) |

O último caso é o que o R69 tinha: o eco do request tem tipo 1, que o `0x82c14d` não trata → volta
para o contador de timeout e o `connect` continua em 18 até zerar `[+0xb8]`.

Depois do accept o cliente segue para o estado 5 e entra no **ingame** (UI de scoreboard) — no log da
rodada aparecem `Ingame/Scoreboard/Optionbar/option_active0.tga` e o `[forcejoin] join -> 1`. As
próximas paredes ficam registradas em §6.

## 5. Como reproduzir

```
# request/response com o servidor que aceita (SID=0x5A por padrao)
cd /root/bfh-work/bfh-runtime && bash R70_reply.sh        # -> /tmp/R70_reply.log, /tmp/R70_cap.pcap

# varia o id de sessao / timestamp (prova do parse semantico)
SID=0x77 TS=0x11223344 CLIT=45 bash R70_reply.sh

# reject (tipo 3)
MODE=reject CLIT=45 bash R70_reply.sh

# dump do montador de pacote (campos + estado do writer + os 2 blocos)
NCMSG=1 LOG=/tmp/R70_msg.log SRVLOG=/tmp/R70_msg_srv.log CAP=/tmp/R70_msg.pcap bash R70_reply.sh

# decodificar um datagrama capturado
python3 R70_decode.py /tmp/R70_dgram_1.bin
```

## 6. Knobs e arquivos

| knob | efeito | default |
|---|---|---|
| `NCMSG=1` | dump do montador `0x82b82f`: args, `[nc+0xa8]`, estado do writer, os 3 destinos de `strncpy_s` e os 78 B montados | OFF |
| `NCSEND=1\|2\|3`, `NCDBG=1`, `FORCEJOIN*` | do R69, sem mudança | OFF |
| `IATWHO=<hex>` | já existia: diz o nome do import de um slot da IAT (`IATWHO=12b97f8` → `strncpy_s`) | OFF |

Arquivos tocados no `bfh-runtime`: `win32_ext.c` (wrapper de `0x82b82f`, knob `NCMSG`),
`build_f3d.sh` (objcopy `sub_0082b82f` → `_lifted` em `shard_0005.o`) e os novos `R70_server.py`,
`R70_reply.sh`, `R70_decode.py`. Nada em `/root/bfh-recovery` nem em
`/root/bfh-pool/projects/bfh-browser`; `python/bf2/__init__.py` intacto.

## 7. O que NÃO foi feito / próximo degrau

1. **`strncpy_s` não existe no `win32.c`** (achado colateral, medido): as três cópias do montador de
   pacote são no-op. Implementar `errno_t strncpy_s(char*, size_t dstsz, const char*, size_t count)`
   com a semântica MSVC (copia até `min(strlen,count)`, `count >= dstsz` → `dst[0]=0` + ERANGE) fecha
   o buraco — mas note que, no caso medido, `src[0]=0`, então só o primeiro byte de cada bloco
   passaria a ser 0; o resto continua pilha e o datagrama continua não-determinístico **por desenho
   do engine** (ele manda 32 B de um objeto que carrega 1 byte de string).
2. **Consertar na origem** (item 3 do card, opcional): materializar o transporte que `0x11fcce0`
   deveria apontar (`0x7875dc`/`0x8b0ef5`) para o envio do engine deixar de ser inerte e a ponte HLE
   sair do caminho. O aceite e o `a4 25` já são o dialeto medido; a ponte serve de referência.
3. **Paredes novas, agora com o connect fechado** (medidas nesta rodada, todas depois do ingame):
   - `[missing] tail dispatch a 0x0082c2b9` (dentro do netcode; se for case de jump table, liftar com
     `JTSWITCH=1`) — acontece já na primeira volta do loop do engine depois do accept;
   - `[missing] chamada indireta a 0x004b8b07 (feita de 0x004093b1)`.
4. Só depois disso: `Levels/seaside_skirmish/client.zip` (24 567 164 B no disco) e o PNG de mundo.
