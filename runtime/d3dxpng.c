/* d3dxpng.c -- minimal PNG decoder for the D3DX texture path (card t_65d3172d).
 *
 * WHY: the Flash menu's art is PNG (484 files under
 * Menu/External/FlashMenu/images).  D3DXCreateTextureFromFileInMemory created
 * the texture object with the right size and format but never had pixels --
 * the log said "(pixels not decoded)" -- so even when the renderer bound the
 * texture (R32: it does, 8 non-NULL binds on the first frame) the bind carried
 * an empty surface.  D3DX's contract is "decode the file and give me a
 * texture", and this is the missing half of that contract.
 *
 * Supports what the game ships: 8/16-bit depth, colour types 0 (grey),
 * 2 (RGB), 3 (palette, 1/2/4/8 bit), 4 (grey+alpha), 6 (RGBA), filters 0..4,
 * many IDAT chunks.  Interlaced files are rejected by NAME (not silently
 * mis-decoded), and every rejection carries a reason string.
 *
 * Output is host memory, w*h dwords in D3DCOLOR order (0xAARRGGBB, i.e. the
 * bytes in memory are B,G,R,A as D3D9 expects for A8R8G8B8).
 *
 * Written against zlib (already linked for the DDS path), no other dependency.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

typedef unsigned char u8;

static unsigned be32(const u8 *p){
    return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) | ((unsigned)p[2] << 8) | p[3];
}
static void fail(char *err, size_t n, const char *msg){
    if (err && n){ snprintf(err, n, "%s", msg); }
}

/* Adam7 passes: x0,y0,dx,dy */
static const unsigned char ADAM7[7][4] = {
    {0,0,8,8},{4,0,8,8},{0,4,4,8},{2,0,4,4},{0,2,2,4},{1,0,2,2},{0,1,1,2}
};

static int paeth(int a, int b, int c){
    int p = a + b - c, pa = p > a ? p - a : a - p,
        pb = p > b ? p - b : b - p, pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc) return a;
    return pb <= pc ? b : c;
}

/* {r,g,b,a} sample reader for one scanline in the file's own layout. */
static void read_px(const u8 *row, unsigned x, unsigned bd, unsigned ct,
                    const u8 *plte, unsigned nplte, const u8 *trns, unsigned ntrns,
                    unsigned char out[4])
{
    unsigned sample[4] = {0,255,255,255};
    switch (ct){
    case 0: {   /* grey */
        if (bd == 16){ unsigned v = ((unsigned)row[x*2] << 8) | row[x*2+1]; sample[0] = v >> 8; }
        else if (bd == 8) sample[0] = row[x];
        else { unsigned per = 8u / bd, sh = (per - 1u - (x % per)) * bd;
               unsigned mask = (1u << bd) - 1u;
               sample[0] = (row[x / per] >> sh) & mask;
               sample[0] = (unsigned)(sample[0] * 255u / mask); }
        sample[1] = sample[2] = sample[0]; break; }
    case 2: {   /* rgb */
        if (bd == 16){ sample[0] = ((unsigned)row[x*6+0] << 8 | row[x*6+1]) >> 8;
                       sample[1] = ((unsigned)row[x*6+2] << 8 | row[x*6+3]) >> 8;
                       sample[2] = ((unsigned)row[x*6+4] << 8 | row[x*6+5]) >> 8; }
        else { sample[0] = row[x*3+0]; sample[1] = row[x*3+1]; sample[2] = row[x*3+2]; }
        break; }
    case 3: {   /* palette */
        unsigned idx;
        if (bd == 8) idx = row[x];
        else { unsigned per = 8u / bd, sh = (per - 1u - (x % per)) * bd;
               unsigned mask = (1u << bd) - 1u;
               idx = (row[x / per] >> sh) & mask; }
        if (idx < nplte){ sample[0] = plte[idx*3+0]; sample[1] = plte[idx*3+1];
                          sample[2] = plte[idx*3+2]; }
        else { sample[0] = sample[1] = sample[2] = 0; }
        sample[3] = (idx < ntrns) ? trns[idx] : 255;
        break; }
    case 4: {   /* grey + alpha */
        if (bd == 16){ sample[0] = row[x*4+0]; sample[3] = row[x*4+2]; }
        else { sample[0] = row[x*2+0]; sample[3] = row[x*2+1]; }
        sample[1] = sample[2] = sample[0]; break; }
    case 6:     /* rgba */
        if (bd == 16){ sample[0] = row[x*8+0]; sample[1] = row[x*8+2];
                       sample[2] = row[x*8+4]; sample[3] = row[x*8+6]; }
        else { sample[0] = row[x*4+0]; sample[1] = row[x*4+1];
               sample[2] = row[x*4+2]; sample[3] = row[x*4+3]; }
        break;
    }
    out[0] = (u8)sample[0]; out[1] = (u8)sample[1];
    out[2] = (u8)sample[2]; out[3] = (u8)sample[3];
}

/* bits per pixel in the file layout */
static unsigned png_bpp(unsigned bd, unsigned ct){
    unsigned ch = ct == 0 ? 1u : ct == 2 ? 3u : ct == 3 ? 1u : ct == 4 ? 2u : 4u;
    unsigned bpp = ch * bd;
    return bpp < 8u ? 8u : bpp;         /* PNG packs sub-byte samples in >=1 byte */
}

/* Decode a PNG blob into w*h D3DCOLOR dwords.  Returns malloc'd memory or
 * NULL, with a reason in err. */
unsigned *png_decode_bgra32(const u8 *d, size_t n, unsigned *ow, unsigned *oh,
                            char *err, size_t errsz)
{
    static const u8 sig[8] = {0x89,'P','N','G',0x0d,0x0a,0x1a,0x0a};
    if (n < 8u || memcmp(d, sig, 8) != 0){ fail(err, errsz, "not a PNG"); return 0; }
    unsigned w = 0, h = 0, bd = 8, ct = 0, interlace = 0;
    u8 plte[256*3]; unsigned nplte = 0;
    u8 trns[256];  unsigned ntrns = 0;
    u8 *idat = 0; size_t idatn = 0, idatcap = 0;
    int have_ihdr = 0;

    size_t p = 8;
    while (p + 12u <= n){
        unsigned len = be32(d + p);
        const u8 *type = d + p + 4u;
        if (p + 12u + len > n){ fail(err, errsz, "truncated chunk"); goto done; }
        const u8 *data = d + p + 8u;
        if (!memcmp(type, "IHDR", 4)){
            if (len < 13u){ fail(err, errsz, "short IHDR"); goto done; }
            w = be32(data + 0); h = be32(data + 4);
            bd = data[8]; ct = data[9]; interlace = data[12];
            have_ihdr = 1;
            if (data[10] != 0u || data[11] != 0u){ fail(err, errsz, "bad compression/filter"); goto done; }
            if (interlace){ fail(err, errsz, "interlaced PNG (Adam7) not supported"); goto done; }
            if (bd != 1u && bd != 2u && bd != 4u && bd != 8u && bd != 16u){
                fail(err, errsz, "unsupported bit depth"); goto done; }
            if (ct != 0u && ct != 2u && ct != 3u && ct != 4u && ct != 6u){
                fail(err, errsz, "unsupported colour type"); goto done; }
        }
        else if (!memcmp(type, "PLTE", 4)){
            nplte = len / 3u; if (nplte > 256u) nplte = 256u;
            memcpy(plte, data, nplte * 3u);
        }
        else if (!memcmp(type, "tRNS", 4)){
            ntrns = len; if (ntrns > 256u) ntrns = 256u;
            memcpy(trns, data, ntrns);
        }
        else if (!memcmp(type, "IDAT", 4)){
            if (idatn + len > idatcap){
                size_t nc = idatcap ? idatcap : 65536u;
                while (nc < idatn + len) nc <<= 1;
                u8 *nb = realloc(idat, nc);
                if (!nb){ fail(err, errsz, "out of memory"); goto done; }
                idat = nb; idatcap = nc; }
            memcpy(idat + idatn, data, len); idatn += len;
        }
        else if (!memcmp(type, "IEND", 4)) break;
        p += 12u + len;
    }
    if (!have_ihdr || !idatn){ fail(err, errsz, "no IHDR/IDAT"); goto done; }
    if (!w || !h || w > 8192u || h > 8192u){ fail(err, errsz, "bad size"); goto done; }
    if (ct == 3u && !nplte){ fail(err, errsz, "palette PNG without PLTE"); goto done; }

    {   unsigned bpp = png_bpp(bd, ct);
        size_t stride = ((size_t)w * bpp + 7u) / 8u;
        size_t raw = (stride + 1u) * h;
        u8 *inf = malloc(raw);
        unsigned *out = 0;
        if (!inf){ fail(err, errsz, "out of memory"); goto done; }
        {   uLongf dl = (uLongf)raw;
            if (uncompress(inf, &dl, idat, (uLong)idatn) != Z_OK || dl < raw){
                free(inf); fail(err, errsz, "inflate failed"); goto done; } }
        out = malloc((size_t)w * h * 4u);
        if (!out){ free(inf); fail(err, errsz, "out of memory"); goto done; }
        /* unfilter in place: row 0..h-1, each preceded by its filter byte */
        {   u8 *prev = 0;
            for (unsigned y = 0; y < h; y++){
                u8 *row = inf + y * (stride + 1u);
                unsigned ft = row[0];
                u8 *cur = row + 1;
                size_t bppb = (bpp + 7u) / 8u;
                for (size_t i = 0; i < stride; i++){
                    int a = i >= bppb ? cur[i - bppb] : 0;
                    int b = prev ? prev[i] : 0;
                    int c = (prev && i >= bppb) ? prev[i - bppb] : 0;
                    switch (ft){
                    case 0: break;
                    case 1: cur[i] = (u8)(cur[i] + a); break;
                    case 2: cur[i] = (u8)(cur[i] + b); break;
                    case 3: cur[i] = (u8)(cur[i] + ((a + b) >> 1)); break;
                    case 4: cur[i] = (u8)(cur[i] + paeth(a, b, c)); break;
                    default: free(inf); free(out);
                             fail(err, errsz, "bad filter type"); goto done; }
                }
                {   unsigned *o = out + (size_t)y * w;
                    for (unsigned x = 0; x < w; x++){
                        unsigned char s[4];
                        read_px(cur, x, bd, ct, plte, nplte, trns, ntrns, s);
                        o[x] = ((unsigned)s[3] << 24) | ((unsigned)s[0] << 16)
                             | ((unsigned)s[1] << 8) | (unsigned)s[2]; }
                }
                prev = cur;
            }
        }
        free(inf);
        *ow = w; *oh = h;
        free(idat);
        return out;
    }
done:
    free(idat);
    return 0;
}
