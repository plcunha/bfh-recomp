# R381–R382 — card t_d4301fe5: os 14 .mesh das estradas abrem mas NENHUM .dds de material é pedido

Binário do gate: **`/tmp/bfh-mesh2`** (construído de `/tmp/bfhrt4` + `/tmp/bfhobj4` + `/tmp/rdxobj`).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto).

Rodadas: R381A (probe com MESHDBG/MATLDBG/DDSDBG, mostrou mounts falhando), R382A (fix + gate), R382B (controle).

## Resultado

**Causa raiz encontrada: o `resolve_in()` em `fileio.c` tem um fast-path `stat()` que conflita com diretórios de case diferente.** Todos os 22 mounts de `Objects/*_client/server.zip` falhavam porque `resolve_in("mods/bfheroes/", "objects/roads_server.zip", ...)` fazia:

```
stat("mods/bfheroes/objects") → 0   ← diretório lowercase existe por escritas anteriores
```

Como o `stat()` do token lowercase **sucedia**, o lookup nunca entrava no ramo `opendir()+strcasecmp()` que acharia `Objects/`. O resultado: os zips reais (em `Objects/` maiúsculo) nunca montavam, suas texturas e dados compilados ficavam inacessíveis.

As texturas de estrada (`west_dirtroad01.dds`) existem em disco (caminho direto, sem precisar de zip), mas o arquivo `.dat` compilado e as texturas dentro do `Roads_client.zip` ficavam ocultos.

**Conserto**: substituir o `stat()` rápido de cada componente da resolução por `opendir()+strcasecmp()` — resolve o case canônico em vez de aceitar o primeiro `stat()` que passar.

### Gate (R382A fix vs R382B controle)

| Métrica | R382A (fix) | R382B (controle /tmp/bfh-l16) |
|---------|-------------|-------------------------------|
| Mounts OK | **32** | **10** |
| Mounts FAIL | **0** | **22** |
| `.mesh` completos | 14 | 14 |
| PNG frame_0900 | `1cfe5fed` | `1cfe5fed` |
| PNG frame_1200 | `dc8d37e7` | `dc8d37e7` |
| PNG frame_1400/2000 | `e4f663df` | `e4f663df` |
| `[census] present` | 1040 (draws=11) | 2160 (draws=46) |
| host faults | 489 | 661 |

PNGs **idênticos** entre fix e controle. Menos host faults no fix (menos retry de fopen em caminho errado).

### Arquivos alterados

1. **`fileio.c:97-113`** — `resolve_in()`: remove o fast-path `stat()` que causava o falso positivo de case; toda resolução de componente agora passa por `opendir()+strcasecmp()`.
2. **`pool_meshwrap.c`** (novo) — wrappers de `sub_70191b2d`, `sub_70212731`, `sub_70191f41` atrás de knobs `MESHDBG=1`, `MATLDBG=1`, `DDSDBG=1`.
3. **`build_f3d.sh`** — `pool_meshwrap` adicionado a `SRCS`; objcopy renames para os três símbolos do RendDX9.

### O que NÃO fecha (próximo card)

`mat=0` persiste mesmo com os 32 zips montados. Mesmo sem `customTextureSuffix ""`, o nome da textura das estradas vem do `.dat` compilado (`objects\roads\textures\west_dirtroad01\n...`) sem extensão `.dds`, e a resolução desse nome para `TextureManager::getTexture` ainda não acontece no rendering pipeline principal porque:

1. O `MaterialManager.createCell` (3277×/rodada) cria células com IDs numéricos, não nomes de arquivo.
2. As texturas carregadas são atlas/HUD/font — o material das estradas nunca chega ao `TextureManager`.
3. O fluxo `GeometryTemplate.setMaterialTexture` (que mapeia material→textura) não existe nos arquivos `.tweak` nem `.con` do jogo para o tipo `StaticMesh` (ao contrário do editor, onde `RoadTemplateTexture.SetTextureFile` existe).

O elo célula→textura ainda precisa ser traçado no `MaterialManager` interno — não no sistema de arquivos (que agora funciona).