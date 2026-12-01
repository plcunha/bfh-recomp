/* pool_fxcomp.c — testa se o compilador de EFEITO do Wine aceita o FX cru do jogo
 * Uso: fxcomp <in.fx> <out.bin> */
#include <windows.h>
#include <stdio.h>

typedef HRESULT (WINAPI *PCreateEffectCompiler)(const void *pSrcData, SIZE_T SrcDataLen,
    const void *pDefines, void *pInclude, UINT Flags, void **ppCompiler, void **ppParseErrors);
typedef HRESULT (WINAPI *PCompileEffect)(void *self, UINT Flags, void **ppEffect, void **ppErrorMsgs);

static const char *blobptr(void *b){ return ((const char* (WINAPI*)(void*))((void**)(*(void**)b))[3])(b); }
static SIZE_T blobsize(void *b){ return ((SIZE_T (WINAPI*)(void*))((void**)(*(void**)b))[4])(b); }

int main(int argc, char **argv){
    if (argc < 3){ fprintf(stderr, "uso: %s in.fx out.bin\n", argv[0]); return 2; }
    HMODULE h = LoadLibraryA("d3dx9_36.dll");
    if (!h){ fprintf(stderr, "sem d3dx9_36.dll\n"); return 3; }
    PCreateEffectCompiler cr = (PCreateEffectCompiler)GetProcAddress(h, "D3DXCreateEffectCompiler");
    if (!cr){ fprintf(stderr, "sem D3DXCreateEffectCompiler\n"); return 4; }

    FILE *f = fopen(argv[1], "rb"); if (!f) return 5;
    fseek(f,0,SEEK_END); long n = ftell(f); fseek(f,0,SEEK_SET);
    char *src = malloc(n+1); if (fread(src,1,n,f)!=(size_t)n) return 6; fclose(f); src[n]=0;

    void *comp=NULL, *errs=NULL;
    HRESULT hr = cr(src, (SIZE_T)n, NULL, NULL, 0, &comp, &errs);
    if (errs){ fprintf(stderr, "[parse] %s\n", blobptr(errs)); }
    if (FAILED(hr) || !comp){ fprintf(stderr, "CREATE FALHOU hr=0x%08lx\n",(unsigned long)hr); return 7; }
    printf("CreateEffectCompiler OK comp=%p\n", comp);

    void *eff=NULL, *e2=NULL;
    PCompileEffect ce = (PCompileEffect)((void**)(*(void**)comp))[4]; /* IUnknown 0,1,2; CompileShader 3; CompileEffect 4 */
    hr = ce(comp, 0, &eff, &e2);
    if (e2){ fprintf(stderr, "[compile] %s\n", blobptr(e2)); }
    if (FAILED(hr) || !eff){ fprintf(stderr, "COMPILE FALHOU hr=0x%08lx\n",(unsigned long)hr); return 8; }
    SIZE_T len = blobsize(eff); const char *d = blobptr(eff);
    FILE *o=fopen(argv[2],"wb"); fwrite(d,1,len,o); fclose(o);
    printf("COMPILE OK %u bytes token=0x%08x\n",(unsigned)len, len>=4?*(const unsigned*)d:0u);
    return 0;
}
