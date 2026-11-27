# RA1092B — card t_a1092b67: o splitter do Console rejeitava ARGUMENTO ENTRE ASPAS

Binário de medição: **`/tmp/bfh-a1092`** (md5 `249ecd52d75642ed1242266f4bb6e102`).
Receita do gate: `R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `flock`,
`nice -n 19`, `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto),
`EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish
FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 SCRDBG=1 SDBG=1
HEAPSCAN=df9354,dfb694,e9d6ec HEAPSCAN_AT=1400 HEAPSCAN_EVERY=200"`.
TAG=RA1092B, rodada de 1200 presents (~20 min).

---

## 0. Resultado em uma linha

**A causa não era a flag de aspas do guest.** É o **bit de `eof` do HLE de
`basic_istream::get()`**: ele era marcado **assim que o último caractere era consumido**, e não
quando uma extração **bate no fim** (semântica MSVC). Com isso, quando a **aspa que fecha** o
argumento é o último caractere da linha (todo `run "…"`, `setHudString "…"`, `setName "…"`), o
splitter (`0x809514`) chega em `0x809602` com o bit já ligado, cai em `0x80960e` com `inQuotes`
ainda 1 e morre em **`0x809707` = `no closing '\"'`** → `-1` → `0x80a801` (`push 2`) descarta a
linha inteira.

Conserto (1 linha de semântica em `msvcp_str.c`, a MESMA regra que o `?getline@` do mesmo arquivo
já aplica): `get()`/`peek()` marcam `eof` **só** quando a extração bate no fim.

---

## 1. O que a medição mostrou (e derrubou do card)

O card trazia duas conclusões do R367 que a medição **refutou**:

### 1.1 `errText=""` era artefato do INSTRUMENTO, não caminho silencioso

O wrapper `SDBG` do splitter lia a `std::string *err` **antes** de chamar o corpo:

```c
msg[0] = 0;
if (perr) bfh_dump_str(perr, msg, sizeof msg);   /* ANTES */
sub_00809514_lifted(c);
... fprintf(..., "(errText=\"%s\")", msg);       /* imprime o valor velho */
```

Ou seja: `errText` **sempre** sairia vazio. Lido **depois** do corpo (fix neste card), o caminho
aparece com a mensagem real. Isso explica por que R367 concluiu "`0x8095f8` (`token._Mysize==0`)":
não era esse o caminho.

### 1.2 O caminho real é `0x809707` (`no closing '"'`) — traço por bloco

`OTRK=1` (novo knob; `bfh_otrk()` chamado em cada label de `gen/all2/shard_0001.c`, o `.c` de onde
`/tmp/bfhobj4/shard_0001.o` é compilado). Rodada R369B, binário pré-fix, primeira linha que falha
(linha de 40 caracteres, argumento entre aspas de `pos=26` a `40`):

```
[otrk] L_0080958e   eax=0e000300 flag=1 cnt=0 token=11 state=00 pos=39/40   <- istream::get()
[otrk] L_0080959b   eax=00000022 flag=1 cnt=0 token=11 state=03 pos=40/40   <- char = 0x22 ('"')
[otrk] L_008095ab   eax=00000022 flag=1 cnt=0 token=11 state=03 pos=40/40   <- cmp 0x22
[otrk] L_008095b0   eax=00000022 flag=1 cnt=0 token=11 state=03 pos=40/40   <- inQuotes != 0 -> 0x809602
[otrk] L_00809602   eax=00000022 flag=1 cnt=0 token=11 state=03 pos=40/40   <- testa o bit de estado
[otrk] L_0080960e   eax=0e000300 flag=1 cnt=0 token=11 state=03 pos=40/40   <- bit ligado + inQuotes -> 0x809707
[otrk] L_00809707   eax=0e000300 flag=1 cnt=0 token=11 state=03 pos=40/40   <- err = "no closing '\"'"
[split] ... -> -1
```

O token está **completo e correto** (`token=11` = `"FirstStrike"` sem as aspas). O único defeito é
`state=03` no instante em que a aspa de fechamento é processada: os dois bits do `iostate` já estão
ligados porque `pos` chegou a `tn` **no próprio `get()` que devolveu a aspa**.

### 1.3 A flag `inQuotes` (-0x2d) do guest NÃO é o defeito

Leitura estática de `0x809514` (exe `poc/game/bfheroes.exe`, base 0x400000, idêntico ao
`game-full`): **não existe** nenhuma escrita em `-0x2d` além de `0x809566` (0) e `0x8095b6` (1).
O `count++` só acontece em `0x8096ca`, alcançado por duas portas:

* `0x809633: cmp byte [ebp-0x2d],0 / je 0x8096ca` — só quando **não** há aspas abertas;
* `0x8096b9` (expansão de variável `v_`/`c_`, ver §1.4) — **incondicional ao estado das aspas**.

E `0x8095f8` (`[ebx+0x14]` = `_Mysize` do argumento == 0) **não devolve -1**: ele cai em
`0x8096f8 -> 0x8096ed`, que faz `mov eax,[ebp-0x34]` (**o contador**) e retorna — é o fim normal da
lista de argumentos, não um erro. Quem devolve `-1` é só `0x809715 -> 0x809722`.

### 1.4 O argumento entre aspas já era ACEITO — depois do token copiado

Para linha comum, o 6º argumento do splitter (`m`, lido em `[ebp+0x1c]`) vale **0**
(`eax=0` em `0x80aa2c` = linha que não é `var`/`const`, mais `10*byte[console+0x8b4][0x18]`).
Logo `cmp count,[ebp+0x1c]; jge 0x8096b9` **sempre** desvia para a expansão de variável:
`sub_008093b9` compara o argumento com `"v_"` (`0xe6260c`) e `"c_"` (`0xe62628`) com `strncmp`;
se não for nenhum dos dois, faz `*dest = *arg` (`0x8094a9`, `??4`) e devolve **al=1** —
isto é, **o argumento entre aspas passa** e o contador anda. Só que isso só é alcançado quando o
bit de estado está **limpo** em `0x809602`.

---

## 2. Conserto

`msvcp_str.c`, handler de `?get@`/`?peek@` da side table (`basic_istream<char>::get()`,
`QAEHXZ`, e `?peek@`):

```c
 if (g_ss[ix].pos < tn){
     ch = (int)MR8(tp + g_ss[ix].pos);
     if (!peek) g_ss[ix].pos++;
-    g_ss[ix].eof = (g_ss[ix].pos >= tn);      /* ansioso: "consumi o ultimo char" == eof */
+    g_ss[ix].eof = 0;                          /* MSVC: eofbit so' quando a extracao bate no fim */
 } else g_ss[ix].eof = 1;
```

Não é uma regra nova no arquivo: o `?getline@` logo acima já documenta e aplica exatamente isso
("getline sets eofbit only when it runs out of text WITHOUT finding the delimiter"). O `>> std::ws`
continua marcando `eof` quando **chega** ao fim — que é o que o MSVC faz (`ws` põe `eofbit` ao ver
`eof` no `sgetc`), e é o que faz o laço do splitter terminar em `0x8095f8 -> return count`.

Instrumento também corrigido: o `SDBG` passou a ler a `err` **depois** do corpo (§1.1).

---

## 3. Gate RA1092B (pós-fix, bin `/tmp/bfh-a1092`)

Rodada de 1200 presents, TAG=RA1092B, 2026-11-26 00:08.

| Métrica | valor |
|---|---|
| `[split] ... -> -1` (SDBG=1) | **0** (eram ~4 583) |
| `[script] vt+0x18` (scripts .con abertos) | **5 064** |
| `run "Weapons/HudSetupWeapons.con"` | `[script] vt+0x18 path="Menu/HUD/HudSetup/Weapons/HudSetupWeapons.con"` |
| `inGameEventManager.setName "FirstStrike"` | eax=0 (cmd lookup resolve) |
| `inGameEventManager.setSound "AUTO_RULES_headshot"` | eax=0 |
| `inGameEventManager.setHudString INGAMEEVENT_*` | eax=0 |
| caminhos HUD distintos | 36 (13 `run "…"` do HUD abrem) |
| host faults | 603 (baseline 480-648) |
| PNG frame_0400 | `1cfe5fedfdc973ec464a528e0207898d` |
| PNG frame_0900 | `1cfe5fedfdc973ec464a528e0207898d` |
| PNG frame_1200 | `dc8d37e7958ed426bc3abdc4f47669ad` |
| PNG frame_1400 | `e4f663df9122903e8215596b3693e8da` |
| PNG frame_2000 | `e4f663df9122903e8215596b3693e8da` |
| census present 1240 | draws=46 shader=0 ff=46 ui=45 lines=1 tris=1100, mat=0, V=P=W=0 |
| python/bf2/__init__.py | `612c22961dcc64fd13ed129175d6c4f7` intacto |
| selftests | sem falhas (0 `[crt] selftest` FAIL) |

Distribuição dos `[line]` (knob LINEDBG, não ativo por default na rodada de gate — ativado
em medição separada): ~3 547 eax=0, ~425 eax=1, **2 eax=2** (os mesmos 2 arquivos ausentes
do dado, não relacionados a aspas).

Hygiene do lift: o `gen/all2/shard_0001.c` foi instrumentado com `bfh_otrk()` em 25 labels para
o diagnóstico (§1.2) e **restaurado para o .c limpo**; o `.o` final compila do `.c` restaurado.
O binário `/tmp/bfh-a1092` NÃO carrega `OTRK` (só `SDBG`/`LINEDBG`, default OFF).

---

## 4. Arquivos alterados

- `msvcp_str.c` (linha 1477): `get()`/`peek()` marcam `eof=0` após consumir caractere
- `bfh_easyweb.c` (linha 1393): `err` lida **depois** do corpo do splitter