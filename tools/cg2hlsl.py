#!/usr/bin/env python3
"""Cg (.fx do BFH) -> HLSL compilavel.

Os .fx do jogo sao Cg/D3DX-effect: mesma familia do HLSL, mas com tipos (vec4,
mat4x4, scalar), blocos `technique`/`pass` que o D3DCompile nao aceita, `asm{}`
inline e anotacoes `<...> = {...}`.  Este script tira o que o compilador rejeita
e normaliza os tipos, deixando o corpo das funcoes intacto.

Uso: cg2hlsl.py <entrada.fx> <saida.hlsl>
     cg2hlsl.py --entries <entrada.fx>      # lista "entry profile" dos compile
"""
import re, sys

HLSL_KW = {
    'true','false','NULL','if','else','for','while','do','return','break','continue',
    'struct','switch','case','default','in','out','inout','const','static','volatile',
    'void','float','float1','float2','float3','float4','int','bool','half','fixed',
    'sampler','float1x1','float2x2','float3x3','float4x4',
}

TYPEMAP = [
    (r'\bvec2\b', 'float2'), (r'\bvec3\b', 'float3'), (r'\bvec4\b', 'float4'),
    (r'\bmat2x2\b', 'float2x2'), (r'\bmat2x3\b', 'float2x3'), (r'\bmat2x4\b', 'float2x4'),
    (r'\bmat3x2\b', 'float3x2'), (r'\bmat3x3\b', 'float3x3'), (r'\bmat3x4\b', 'float3x4'),
    (r'\bmat4x2\b', 'float4x2'), (r'\bmat4x3\b', 'float4x3'), (r'\bmat4x4\b', 'float4x4'),
    (r'\bscalar\b', 'float'), (r'\bhalf\b', 'float'), (r'\bfixed\b', 'float'),
]

def strip_comments(t):
    out = []
    i = 0
    n = len(t)
    while i < n:
        c = t[i]
        if c == '/' and i + 1 < n and t[i+1] == '*':
            j = t.find('*/', i + 2)
            i = n if j < 0 else j + 2
            out.append(' ')
        elif c == '/' and i + 1 < n and t[i+1] == '/':
            j = t.find('\n', i)
            i = n if j < 0 else j
        elif c == '"':
            j = i + 1
            while j < n and t[j] != '"':
                if t[j] == '\\': j += 1
                j += 1
            out.append(t[i:j+1]); i = j + 1
        else:
            out.append(c); i += 1
    return ''.join(out)

def drop_balanced(t, opener_pat):
    """Remove `opener_pat ... { ... }` com chaves balanceadas."""
    out = []
    i = 0
    while True:
        m = re.search(opener_pat, t[i:], re.S)
        if not m:
            out.append(t[i:])
            break
        start = i + m.start()
        out.append(t[i:start])
        j = t.find('{', start)
        if j < 0:
            break
        depth = 0
        k = j
        while k < len(t):
            if t[k] == '{': depth += 1
            elif t[k] == '}':
                depth -= 1
                if depth == 0: break
            k += 1
        i = k + 1
    return ''.join(out)

def drop_annotation_artifacts(t):
    # `string X ="...";` e restos de anotacao `> = {...};`
    t = re.sub(r'\bstring\s+\w+\s*=\s*"[^"]*"\s*;', ' ', t)
    t = re.sub(r'^\s*>\s*=\s*\{[^}]*\}\s*;', ' ', t, flags=re.M)
    t = re.sub(r';\s*>\s*=\s*\{[^}]*\}\s*;', ';', t)
    # `:register(vs_1_1, c12)` e' sintaxe do Cg/efeito, nao do HLSL
    t = re.sub(r':\s*register\s*\([^)]*\)', '', t)
    # anotacoes `< string X = "..."; float Y = 1; >` completas (so' na mesma linha)
    prev = None
    while prev != t:
        prev = t
        t = re.sub(r'<[^<>\n]*[=;][^<>\n]*>', ' ', t)
    # anotacao TRUNCADA na emenda de chunk: `<` no FIM da linha.
    # NAO usar `<[^>]*$`: estes arquivos sao minificados em linhas de ~10 KB e
    # um `<` de comparacao (a < b) faria o regex comer o resto da linha inteira
    # -- foi assim que uma declaracao inteira sumiu e o compilador passou a ver
    # "no compatible 5 parameter declaration".
    t = re.sub(r'<\s*$', ';', t, flags=re.M)
    # `<` iniciando anotacao de verdade: seguido de membro tipado (`string X =`)
    t = re.sub(r'<\s*(?=(?:string|float\d?|int|bool|texture|sampler)\b[^<>;]{0,200}=)[^<>;]*;', ';', t)
    # restos vazios dos blocos technique/pass/asm removidos
    prev = None
    while prev != t:
        prev = t
        t = re.sub(r'\{\s*\}', ' ', t)
    # `};>` / `; >` nas emendas de chunk: o `<` da anotacao se perdeu e o `>`
    # sobrou.  Nao e' comparacao (depois de `}` ou `;` um `>` nunca e' operador).
    t = re.sub(r'([};])\s*>(?![=>])', r'\1', t)
    return t

def strip_global_initializers(t):
    """Remove `= ...` de declaracoes de escopo GLOBAL.

    O vkd3d-shader aborta com "not yet implemented feature: Uniform initializer"
    para `float4 x = float4(...)` fora de funcao.  Esses globais sao parametros
    do efeito, preenchidos em tempo de execucao (SetMatrix/SetVector); o valor
    inicial nao influi no bytecode.  Dentro de funcao o '=' e' preservado.
    """
    out = []
    i, n = 0, len(t)
    depth = 0
    at_line_start = True
    while i < n:
        c = t[i]
        if c == '\n':
            at_line_start = True
            out.append(c); i += 1; continue
        if c in ' \t':
            out.append(c); i += 1; continue
        if at_line_start and c == '#':
            # linha de preprocessador: copia inteira
            j = t.find('\n', i)
            if j < 0: out.append(t[i:]); break
            out.append(t[i:j]); i = j; continue
        at_line_start = False
        if c == '{':
            depth += 1; out.append(c); i += 1; continue
        if c == '}':
            depth -= 1; out.append(c); i += 1; continue
        if depth == 0 and c == '=' and i + 1 < n and t[i+1] != '=' :
            prev = t[i-1] if i else ' '
            if prev not in '=!<>+-*/%&|^':
                # acha o ';' que fecha, respeitando parenteses/colchetes
                j = i + 1
                par = 0; brk = 0
                while j < n:
                    ch = t[j]
                    if ch in '([': par += 1
                    elif ch in ')]': par -= 1
                    elif ch == '{': brk += 1
                    elif ch == '}': brk -= 1
                    elif ch == ';' and par <= 0 and brk <= 0: break
                    j += 1
                out.append(';')
                i = j + 1
                continue
        out.append(c); i += 1
    return ''.join(out)

def hoist_uniform_params(t, entry_args):
    """Troca parametro uniforme (sem semantic) pelo ARGUMENTO que o efeito passa.

    Em Cg, `VSimpleShader(appdata input, mat4x4 wvp)` e chamado como
    `compile vs_1_1 VSimpleShader(viewProjMatrix)`: o shader le a global
    viewProjMatrix.  Em HLSL o parametro tem de sair da assinatura; o corpo
    passa a referenciar o nome do ARGUMENTO, para que a matriz chegue pelo
    registrador certo quando o jogo fizer SetMatrix("viewProjMatrix").
    """
    out_globals = []
    entry_renames = {}
    def fix(m):
        whole = m.group(0)
        ret, name, params = m.group(1), m.group(2), m.group(3)
        if not params.strip() or name not in entry_args:
            return whole
        args = entry_args[name]
        parts, cur, depth = [], '', 0
        for ch in params:
            if ch in '<([': depth += 1
            elif ch in '>)]': depth -= 1
            if ch == ',' and depth == 0:
                parts.append(cur); cur = ''
            else:
                cur += ch
        if cur.strip(): parts.append(cur)
        keep, renames = [], {}
        u = 0   # os argumentos do `compile` sao SO' os uniformes, nao todos os
        for p in parts:
            if ':' in p:
                keep.append(p); continue
            mm = re.match(r'\s*([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*$', p)
            if mm and re.fullmatch(r'(?:float|int|bool|half|fixed|sampler)'
                                   r'(?:[1-4](?:x[1-4])?)?', mm.group(1)):
                raw = args[u] if u < len(args) else None
                # o argumento pode ser um LITERAL: `compile vs_1_1 VShader(0.025)`,
                # ou uma KEYWORD: `VShader(true)` virava `bool true;`.
                argn = (raw if (raw and re.fullmatch(r'[A-Za-z_]\w*', raw)
                                and raw not in HLSL_KW) else mm.group(2))
                u += 1
                renames[mm.group(2)] = argn
                # a global pode ja existir nos includes (viewProjMatrix esta);
                # declarar de novo e' erro de escopo
                if not re.search(r'\b(?:float|int|bool|half|fixed|sampler)[1-4]?'
                                 r'(?:x[1-4])?\s+' + re.escape(argn) +
                                 r'\s*(?:\[[^\]]*\]\s*)?[;:]', t):
                    out_globals.append(f'{mm.group(1)} {argn};')
            else:
                keep.append(p)
        new = whole.replace(params, ','.join(keep), 1)
        if renames:
            entry_renames.setdefault(name, {}).update(renames)
        return new
    t2 = re.sub(r'\b([A-Za-z_]\w*(?:\d(?:x\d)?)?)\s+([A-Za-z_]\w*)\s*\(([^()]*)\)\s*(\:\s*[A-Za-z_]\w*)?\s*(\{)',
                fix, t)
    # Segundo passe: o regex acima termina no `{`, entao o CORPO nao esta no
    # match e o rename tem de ser feito aqui, delimitado pelas chaves.
    for fname, renames in entry_renames.items():
        # DEFINICAO (precedida de tipo de retorno), nunca um call site: casar
        # `fname(` solto acertava a primeira chamada e renomeava dentro do bloco
        # errado, destruindo o efeito (fx011 caiu de 16/16 para 0/16).
        m = re.search(r'\b[A-Za-z_]\w*(?:\d(?:x\d)?)?\s+' + re.escape(fname) +
                      r'\s*\([^()]*\)\s*(?::\s*\w+)?\s*\{', t2)
        if not m:
            continue
        start = m.end() - 1
        depth, k = 0, start
        while k < len(t2):
            if t2[k] == '{': depth += 1
            elif t2[k] == '}':
                depth -= 1
                if depth == 0: break
            k += 1
        head, body, tail = t2[:start], t2[start:k+1], t2[k+1:]
        for old, newn in renames.items():
            body = re.sub(r'\b' + re.escape(old) + r'\b', newn, body)
        t2 = head + body + tail
    if out_globals:
        uniq = []
        for g in out_globals:
            if g not in uniq: uniq.append(g)
        t2 = '\n'.join(uniq) + '\n' + t2
    return t2

IFACE_INC = r'\btechnique\b[^{]*\{'

def resolve_includes(t, incdir, depth=0, seen=None):
    """Inlina `#include "shaders/nome.fx"` com o arquivo decifrado inc_nome.fx.
    Os .fx do jogo incluem por caminho ("shaders/datatypes.fx"); os decifrados
    ficam em inc_<basename>.  Sem isso o compilador nao ve os structs nem as
    globais (viewProjMatrix, worldViewMatrix, ...) e todo entry falha."""
    import os
    if seen is None: seen = set()
    if depth > 8: return t
    def rep(m):
        base = os.path.basename(m.group(1).replace('\\', '/'))
        p = os.path.join(incdir, 'inc_' + base)
        if base in seen or not os.path.exists(p):
            return ''
        seen.add(base)
        inner = open(p, encoding='latin1').read()
        inner = cg2hlsl(inner, define_macros=False, incdir=incdir, depth=depth + 1, seen=seen)
        return '\n/* --- inc_' + base + ' --- */\n' + inner + '\n'
    return re.sub(r'#include\s+"([^"]+)"', rep, t)

def cg2hlsl(text, define_macros=True, incdir=None, depth=0, seen=None, entries=None):
    t = strip_comments(text)
    # entry points calculados ANTES de remover os blocos technique
    if entries is None:
        entries = {e: a for e, _p, a in globals()['entries'](t)}
    if incdir:
        t = resolve_includes(t, incdir, depth, seen)
    # blocos que o D3DCompile rejeita
    t = drop_balanced(t, r'\basm\s*\{')
    t = drop_balanced(t, r'\btechnique\b[^{]*\{')
    t = drop_balanced(t, r'\bpass\s+\w+\s*\{')
    t = re.sub(r'\btechnique\s+\w+\s*;', ' ', t)
    t = drop_annotation_artifacts(t)
    t = strip_global_initializers(t)
    # `#line` dos .fx/includes desalinha a numeracao dos erros do compilador
    # (ele reporta a linha do arquivo ORIGINAL, nao a do HLSL gerado).
    t = re.sub(r'^\s*#line\s+.*$', ' ', t, flags=re.M)
    t = re.sub(r'\buniform\b', ' ', t)
    t = re.sub(r'\bin\s+(\w+)\s*:', r'\1 :', t)          # Cg: `in vec4 x : POSITION`
    # Cg genericos -> tipos HLSL (antes dos typedefs, que dependem deles)
    t = re.sub(r'\bvector\s*<\s*float\s*,\s*(\d)\s*>', r'float\1', t)
    t = re.sub(r'\bvector\s*<\s*(\w+)\s*,\s*(\d)\s*>', r'float\2', t)
    t = re.sub(r'\bmatrix\s*<\s*float\s*,\s*(\d)\s*,\s*(\d)\s*>', r'float\1x\2', t)
    t = re.sub(r'\bmatrix\s*<\s*(\w+)\s*,\s*(\d)\s*,\s*(\d)\s*>', r'float\2x\3', t)
    # Cg declara os tipos BASICOS como typedef; em HLSL eles ja existem e o
    # typedef colide ("Type 'float' is already defined"). Some com todos.
    t = re.sub(r'\btypedef\s+[\w<>,\s]+?\s+(float\d?(?:x\d)?|half\d?|fixed\d?|scalar|vec\d|mat\dx\d)\s*;', ' ', t)
    for pat, rep in TYPEMAP:
        t = re.sub(pat, rep, t)
    # Amostradores: o Cg usa `sampler` generico; o HLSL exige o tipo casando com
    # o parametro (`sampler2D`), e `tex1D` ainda exige `sampler1D`.  Unificar
    # TUDO em `sampler` (generico, valido em SM3) resolve os dois lados de uma
    # vez e mantem `sampler_state` intacto.
    t = re.sub(r'\bsampler(?:1D|2D|3D|CUBE)\b', 'sampler', t)
    t = hoist_uniform_params(t, entries)
    if define_macros:
        # `#if NVIDIA` etc. nao existem no HLSL: o compilador trata como 0, que
        # e' o ramo correto (o do hardware real, nao o do path NV).
        t = ('#define NVIDIA 1\n#define NV3X 1\n'
             '#define D3DXFX_DONOTSAVESTATE 0\n'
             '#define D3DXFX_DONOTSAVESHADERSTATE 0\n'
             '#define D3DXFX_DONOTSAVESAMPLERSTATE 0\n') + t
    # colapsa linhas vazias excessivas
    t = re.sub(r'\n{3,}', '\n\n', t)
    return t

def entries(text):
    """Lista (entry, profile, args) de `compile vs_1_1 Nome(arg1, arg2)`.

    Os argumentos importam: `VSimpleShader(viewProjMatrix)` significa que o
    shader le a GLOBAL viewProjMatrix.  Um parametro uniforme sem semantic tem
    de ser trocado pelo nome do argumento correspondente, nao por um global
    novo com o nome do parametro -- senao o SetMatrix("viewProjMatrix") do jogo
    escreve num registrador que o shader nao le.
    """
    seen = []
    for m in re.finditer(r'compile\s+((?:vs|ps)_\d_\d)\s+(\w+)\s*\(([^)]*)\)', text):
        args = [a.strip() for a in m.group(3).split(',') if a.strip()]
        pair = (m.group(2), m.group(1), args)
        if (pair[0], pair[1]) not in [(p[0], p[1]) for p in seen]:
            seen.append(pair)
    return seen

if __name__ == '__main__':
    if len(sys.argv) < 3:
        print(__doc__); sys.exit(2)
    if sys.argv[1] == '--entries':
        txt = open(sys.argv[2], encoding='latin1').read()
        for e, p, a in entries(txt):
            print(e, p, a)
        sys.exit(0)
    txt = open(sys.argv[1], encoding='latin1').read()
    import os
    incdir = os.environ.get('INCDIR') or os.path.dirname(os.path.abspath(sys.argv[1]))
    hlsl = cg2hlsl(txt, incdir=incdir)
    open(sys.argv[2], 'w', encoding='latin1').write(hlsl)
    print(f'{sys.argv[1]} -> {sys.argv[2]} ({len(txt)} -> {len(hlsl)} bytes), '
          f'{len(entries(txt))} entradas')
