/* hlslc_host.c -- chama o D3DCompile do d3dcompiler_43 (wine) para produzir
 * bytecode SM1.x/SM3 de verdade.  Existe porque o runtime recompilado nao tem
 * como compilar HLSL: o D3DXCompileShader dele devolve um stub vazio
 * (vs_3_0 + END), e sem tabela de constantes nenhuma matriz chega ao desenho.
 *
 * Uso:  hlslc_host.exe <arquivo.hlsl> <entrypoint> <profile> <saida.cso>
 * Ex.:  hlslc_host.exe a.hlsl VSimpleShader vs_1_1 a.cso
 *
 * Build: x86_64-w64-mingw32-gcc -O2 -o hlslc_host.exe hlslc_host.c -lole32
 * Run:   wine hlslc_host.exe ...
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct ID3DBlob_s ID3DBlob;
struct ID3DBlob_s {
    void **vtable;
};
typedef long HRESULT;

typedef HRESULT (WINAPI *PFN_D3DCompile)(
    const void *pSrcData, SIZE_T SrcDataSize, LPCSTR pFileName,
    const void *pDefines, void *pInclude, LPCSTR pEntrypoint, LPCSTR pTarget,
    UINT Flags1, UINT Flags2, ID3DBlob **ppCode, ID3DBlob **ppErrorMsgs);

static void *vtbl_method(void *obj, int idx){
    void **vt = *(void ***)obj;
    return vt[idx];
}
/* ID3DBlob: IUnknown(3) + GetBufferPointer(3) + GetBufferSize(4) */
static const void *blob_ptr(void *b){
    typedef const void *(WINAPI *F)(void *);
    return ((F)vtbl_method(b, 3))(b);
}
static SIZE_T blob_size(void *b){
    typedef SIZE_T (WINAPI *F)(void *);
    return ((F)vtbl_method(b, 4))(b);
}
static void blob_release(void *b){
    typedef ULONG (WINAPI *F)(void *);
    ((F)vtbl_method(b, 2))(b);
}

int main(int argc, char **argv){
    /* modo lote: hlslc_host.exe --batch <lista.txt>
     * cada linha: <hlsl>|<entry>|<profile>|<saida.cso>
     * uma unica invocacao do wine para centenas de shaders. */
    if (argc >= 3 && strcmp(argv[1], "--batch") == 0){
        HMODULE h = LoadLibraryA("d3dcompiler_43.dll");
        if (!h){ fprintf(stderr, "sem d3dcompiler_43.dll\n"); return 4; }
        PFN_D3DCompile comp = (PFN_D3DCompile)GetProcAddress(h, "D3DCompile");
        if (!comp){ fprintf(stderr, "sem D3DCompile\n"); return 4; }
        FILE *L = fopen(argv[2], "r");
        if (!L){ fprintf(stderr, "nao abri lista %s\n", argv[2]); return 3; }
        char line[2048]; int ok = 0, bad = 0;
        while (fgets(line, sizeof line, L)){
            char *p1 = strchr(line, '|');
            if (!p1) continue;
            *p1++ = 0;
            char *p2 = strchr(p1, '|'); if (!p2) continue; *p2++ = 0;
            char *p3 = strchr(p2, '|'); if (!p3) continue; *p3++ = 0;
            char *nl = strpbrk(p3, "\r\n"); if (nl) *nl = 0;
            const char *path = line, *entry = p1, *profile = p2, *outp = p3;
            FILE *f = fopen(path, "rb");
            if (!f){ fprintf(stderr, "FALHA abrir %s\n", path); bad++; continue; }
            fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
            char *src = (char *)malloc((size_t)n + 1);
            if (!src){ fclose(f); bad++; continue; }
            if (fread(src, 1, (size_t)n, f) != (size_t)n){ fclose(f); free(src); bad++; continue; }
            src[n] = 0; fclose(f);
            ID3DBlob *code = NULL, *err = NULL;
            HRESULT hr = comp(src, (SIZE_T)n, path, NULL, NULL, entry, profile, 0, 0, &code, &err);
            if (err){
                const char *e = (const char *)blob_ptr(err); SIZE_T en = blob_size(err);
                if (e && en){ fprintf(stderr, "ERRO %s %s/%s: %.*s\n", path, entry, profile, (int)(en > 300 ? 300 : en), e); }
                blob_release(err);
            }
            if (FAILED(hr) || !code){ fprintf(stderr, "FALHA %s %s/%s\n", path, entry, profile); bad++; free(src); continue; }
            const void *p = blob_ptr(code); SIZE_T sz = blob_size(code);
            FILE *o = fopen(outp, "wb");
            if (o){ fwrite(p, 1, sz, o); fclose(o); ok++; }
            else { fprintf(stderr, "FALHA escrever %s\n", outp); bad++; }
            blob_release(code); free(src);
        }
        fclose(L);
        printf("BATCH ok=%d falhas=%d\n", ok, bad);
        return bad ? 1 : 0;
    }
    if (argc < 5){
        fprintf(stderr, "uso: %s <hlsl> <entrypoint> <profile> <saida.cso>\n", argv[0]);
        return 2;
    }
    const char *path = argv[1], *entry = argv[2], *profile = argv[3], *outp = argv[4];

    FILE *f = fopen(path, "rb");
    if (!f){ fprintf(stderr, "nao abri %s\n", path); return 3; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *src = (char *)malloc((size_t)n + 1);
    if (!src){ fclose(f); return 3; }
    if (fread(src, 1, (size_t)n, f) != (size_t)n){ fclose(f); free(src); return 3; }
    src[n] = 0; fclose(f);

    HMODULE h = LoadLibraryA("d3dcompiler_43.dll");
    if (!h){ fprintf(stderr, "sem d3dcompiler_43.dll (err %lu)\n", GetLastError()); return 4; }
    PFN_D3DCompile comp = (PFN_D3DCompile)GetProcAddress(h, "D3DCompile");
    if (!comp){ fprintf(stderr, "sem D3DCompile\n"); return 4; }

    ID3DBlob *code = NULL, *err = NULL;
    HRESULT hr = comp(src, (SIZE_T)n, path, NULL, NULL, entry, profile, 0, 0, &code, &err);
    if (err){
        const char *e = (const char *)blob_ptr(err);
        SIZE_T en = blob_size(err);
        if (e && en) fprintf(stderr, "ERRO[%s/%s]: %.*s\n", entry, profile, (int)en, e);
        blob_release(err);
    }
    if (FAILED(hr) || !code){
        fprintf(stderr, "falhou hr=0x%08lx\n", (unsigned long)hr);
        return 5;
    }
    const void *p = blob_ptr(code);
    SIZE_T sz = blob_size(code);
    FILE *o = fopen(outp, "wb");
    if (!o){ blob_release(code); return 6; }
    fwrite(p, 1, sz, o);
    fclose(o);
    blob_release(code);
    printf("OK %s %s -> %s (%lu bytes)\n", entry, profile, outp, (unsigned long)sz);
    return 0;
}
