/* pool_hlslc.c — driver minimo: HLSL -> bytecode D3D (SM1-3) usando o
 * d3dcompiler_43 do Wine. Uso: hlslc <in.txt> <entry> <profile> <out.bin>
 * Card: reavaliacao — provar que existe caminho offline para compilar os .fx */
#include <windows.h>
#include <stdio.h>

typedef HRESULT (WINAPI *PD3DCompile)(const void *pSrcData, SIZE_T SrcDataSize,
    LPCSTR pFileName, const void *pDefines, void *pInclude, LPCSTR pEntrypoint,
    LPCSTR pTarget, UINT Flags1, UINT Flags2, void **ppCode, void **ppErrorMsgs);

static const char *blob_data(void *blob){ return *(const char* const*)((char*)blob + 0*sizeof(void*)); }

int main(int argc, char **argv){
    if (argc < 5){ fprintf(stderr, "uso: %s in.txt entry profile out.bin\n", argv[0]); return 2; }
    HMODULE h = LoadLibraryA("d3dcompiler_43.dll");
    if (!h){ fprintf(stderr, "sem d3dcompiler_43.dll (err %lu)\n", GetLastError()); return 3; }
    PD3DCompile comp = (PD3DCompile)GetProcAddress(h, "D3DCompile");
    if (!comp){ fprintf(stderr, "sem D3DCompile\n"); return 4; }

    FILE *f = fopen(argv[1], "rb");
    if (!f){ fprintf(stderr, "nao abriu %s\n", argv[1]); return 5; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *src = (char*)malloc(n + 1);
    if (fread(src, 1, n, f) != (size_t)n){ fclose(f); return 6; }
    fclose(f); src[n] = 0;

    void *code = NULL, *errs = NULL;
    HRESULT hr = comp(src, (SIZE_T)n, "pool.fx", NULL, NULL, argv[2], argv[3],
                      0, 0, &code, &errs);
    if (errs){
        void *evt = *(void**)errs;
        const char *e = ((const char* (WINAPI*)(void*))((void**)evt)[3])(errs);
        fprintf(stderr, "[erro] %s\n", e ? e : "(sem texto)");
    }
    if (FAILED(hr) || !code){ fprintf(stderr, "FALHOU hr=0x%08lx\n", (unsigned long)hr); return 7; }
    typedef const char* (WINAPI *PGetPtr)(void*);
    typedef SIZE_T (WINAPI *PGetSize)(void*);
    void *vt = *(void**)code;
    PGetPtr getptr = (PGetPtr)((void**)vt)[3];
    PGetSize getsize = (PGetSize)((void**)vt)[4];
    const char *data = getptr(code);
    unsigned len = (unsigned)getsize(code);
    FILE *o = fopen(argv[4], "wb");
    fwrite(data, 1, len, o); fclose(o);
    printf("OK %s %s -> %s (%u bytes) primeiro token=0x%08x\n",
           argv[2], argv[3], argv[4], len, len >= 4 ? *(const unsigned*)data : 0u);
    return 0;
}
