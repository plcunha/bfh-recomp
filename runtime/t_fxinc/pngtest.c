/* tools/pngtest.c — harness for d3dxpng.c (card t_65d3172d).
 *
 *   gcc -O1 -w -o /tmp/pngtest tools/pngtest.c d3dxpng.c -lz
 *   /tmp/pngtest <arquivo.png> /tmp/out.ppm
 *
 * The PPM it writes is raw RGB, so it can be compared byte for byte with any
 * reference decoder.  R32 verified it against PIL on the whole tree:
 *   python3 -c "..."; see R32_EVIDENCIA.md §4(d) — 2049 PNGs, 0 differences.
 */
#include <stdio.h>
#include <stdlib.h>
unsigned *png_decode_bgra32(const unsigned char*, size_t, unsigned*, unsigned*, char*, size_t);
int main(int argc, char **argv){
    FILE *f = fopen(argv[1], "rb"); if (!f) return 2;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc(n ? n : 1);
    if (fread(b, 1, n, f) != (size_t)n) return 2;
    fclose(f);
    unsigned w = 0, h = 0; char err[80]; err[0] = 0;
    unsigned *px = png_decode_bgra32(b, n, &w, &h, err, sizeof err);
    if (!px){ printf("FAIL: %s\n", err); return 1; }
    FILE *o = fopen(argv[2], "wb");
    fprintf(o, "P6\n%u %u\n255\n", w, h);
    for (unsigned i = 0; i < w*h; i++){ unsigned c = px[i];
        unsigned char r[3] = { (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c };
        fwrite(r, 1, 3, o); }
    fclose(o);
    printf("OK %ux%u\n", w, h);
    return 0;
}
