# R96 — card t_96a7b418: por que `ObjectTemplate.create <classe> <nome>` cria um template com a vtable-BASE

Binário de medição: `/tmp/bfh-r369` … `/tmp/bfh-r373` (mesma base `/tmp/bfh-l16`,
md5 `2c5a35dbd8041e389888c71d779d433a` do exe; só o runtime muda).
Receita do gate inalterada: `R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`,
`flock` (1 writer), `nice -n 19`, `pkill -9 -x exe` entre rodadas.

---

## 0. Estado em uma linha

Medido: o caminho do comando está **fechado e instrumentado** até a função que
resolve a classe; o mapa de classes do `ObjectTemplateManager` existe e tem
**71 entradas com nomes reais** (`Bundle` → `0x9471`, medido por `CLSDBG`), e o
registro de *fábricas* (`0x58a841`) **roda** (`GTRACE`). O que falta medir — e é
o que separa "cria a classe certa" de "cria o base" — é o retorno de
`findClassId` (`0x936fc2`) por classe criada.

---

## 1. Cadeia completa do comando (estática, com endereços)

```
Console::execLine 0x80a45a
  → splitArgs 0x809514
  → ConsoleCommandManager::find 0x863cc4   (mapa em [0x113199c]=0x11df1d0, 3221 chaves)
      devolve o DESCRITOR do comando: "ObjectTemplate"+"create" -> 0x11fed40
        descritor: vt=0xe986cc, +0x0c="create", +0x4c="IObjectTemplate*",
                   +0x50/+0x54="std::string", +0x78=0x418c2b (getObject -> NULL)
  → 0x80b4f8: como getObject()==NULL, chama o descritor vt+0x54 = 0x8648c7
      = ConsoleCommand::setArgs(this, args, n): grava n em +0x20 e os ponteiros
        de cada argumento (stride 0x1c) em +0x24+i*4
  → 0x918ea6 = ConsoleFunction "ObjectTemplate.create"::execute
        (vtable 0xe986cc +0x5c; exige [this+0x20] == 2)
        converte arg0 e arg1 em std::string (import 0x12b9540, "copy ctor")
        e chama:
      [0x11fd0b0] = ObjectTemplateManager (0x100a4920, vt 0xea061c)
        vt+0x64 = 0x936de1   createTemplate(class, name, -1)
           → vt+0x28 = 0x936fc2  findClassIdByNome  (mapa em mgr+0x4c,
                                  _Myhead em mgr+0x50 = 0x100a7900,
                                  _Mysize em mgr+0x54 = 71)
                                  no': {_Left@+0, _Parent@+4, _Right@+8,
                                        valor@+0xc, key@+0x10 (buf +0x14,
                                        size +0x24, cap +0x28)}
                                  devolve node+0xc  == ClassID
           → vt+0x68 = 0x93713b  createById(id, name, -1)
                se o nome ja' existe (0x938a93, unordered_map em mgr+0x40,
                3011 entradas) devolve o existente;
                senao: [0x11df160]->vt+0x30(id, 0xc364, 0)  = FABRICA
                       (0x11df160 = ConsoleObjectManager; vt+0x30 cria pelo ClassID)
```

A fábrica por classe é um par `{nome, ClassID, funcao}` registrado por
`0x58a841` (init do módulo, virtual — roda no boot, medido) via `0x44c846`,
e o `ClassID` é o mesmo valor que `0x51f1f5` (o outro init, também medido:
`GTRACE 0x51f1f5 eax=1`) insere no mapa `mgr+0x4c`:

```
0x51f4cf  push 0xd78db0        ; "ObjectSpawner"
0x51f4e9  push [0xe9975c]      ; ClassID 0x94a1
0x51f4f6  call [eax+0x1c]      ; = 0x9374df addTemplateClass(this, id, &nome)
```

As fábricas constroem a classe derivada de verdade, p.ex.:

```
0x51fdea  factory ObjectSpawner:  new(0x31c) + 0x6db492 (ObjectSpawnerTemplate ctor)
0x6db492  ctor: [esi]=0xdf9354  [esi+8]=0xdf933c  [esi+0x74]=0xdf9300
0x6e0d65  factory ControlPointTemplate -> ctor com [esi]=0xdfb694
```

⇒ Se `findClassId` devolver 0 (classe não achada), `createById(0, ...)` cria o
**ObjectTemplate base** (`0x929f34`: `[esi]=0xe9d704`, `[esi+8]=0xe9d6ec`) — que
é exatamente o que o `HEAPSCAN` mede: **666 objetos com `+8 == 0xe9d6ec` e 0 com
as vtables derivadas**.

## 2. Layout de `std::string` neste binário (medido, não suposto)

A função de hash do `unordered_map` de templates, `0x4f6a46`, lê:

```
esi = [ecx+0x14]      ; _Mysize
eax = [ecx+0x18]      ; _Myres
lea eax,[ecx+4]       ; buffer SSO em +4
if (cap>=0x10) eax=[eax] => [ecx+4] = ponteiro
```

ou seja o objeto string tem **buffer em +4, size em +0x14, cap em +0x18**
(0x1c bytes). O mesmo layout aparece em `0x936fc2` (lookup) e em
`0x9374df` (inserção). É esse layout que o HLE de MSVCP90 precisa produzir.

## 3. Instrumentos novos (todos default OFF)

| knob | o que mede |
|---|---|
| `MEMDBG=<hex>[,<hex>…]` | despeja slots/objetos estáticos (detecta objeto inline quando o valor é ponteiro de .rdata/.text), com strings; `MEMDBG_AT/EVERY/LEN` |
| `VTHIST=1` | histograma de vtables na janela do heap (`VTHIST_AT/EVERY/TOP/LO/HI`), com filtro "primeiro slot aponta para .text" |
| `CLSDBG=<n>` | anda o mapa de CLASSES do manager (mgr+0x4c) e imprime nome→ClassID |
| `GTRACE={0x936fc2,0x93713b}` | nome da classe pedida e ClassID devolvido / criação por id |
| `gtrace.c` | render de string agora marca o layout casado (`{L0}` buffer em +0, `{L4}` buffer em +4) |

## 4. Medições

<!-- preenchido abaixo -->
