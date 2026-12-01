/* bfh_gl.c -- BFH render backend: the D3D9 HLE (com.c) -> OpenGL offscreen.
 *
 * CARD D (t_f082059f).  Until now `metal_*` was a set of inert stubs
 * (bfh_metal_stubs.c): the HLE recorded every D3D9 call and threw the geometry
 * away, so `Present -> S_OK` was a log line, not an image.  This file is the
 * missing half: it implements the SAME `metal_*` seam against OpenGL and the
 * machine has no GPU (/dev/dri absent) and no X display, so it runs on
 * **Mesa's software rasteriser (llvmpipe)** through **EGL surfaceless** with an
 * FBO as the back buffer.
 *
 * What com.c hands over (already measured, not assumed):
 *   metal_draw_tv(TVert *v, n, prim, tex)  -- vertices in CLIP SPACE with the
 *   vertex shader already run by vsemu on the CPU (gfx.h documents the layout).
 *   metal_clear_target_ex(argb, flags, z)  -- Clear.
 *   metal_set_blend/cull/depth/samplers/texproj -- the render state, already
 *   decoded from the D3D9 render states by com.c's rs_apply().
 *   metal_create_texture/upload            -- D3D9 textures; the payload is
 *   D3DCOLOR (0xAARRGGBB -> bytes B,G,R,A in memory).
 *
 * Consequences of that seam, stated honestly:
 *   - metal_draw_raw / metal_draw_ix return 0: the GPU-vertex-shader path
 *     needs MSL (Metal) and there is none here, so com.c's proven CPU path runs
 *     instead and calls metal_draw_tv.  Nothing is dropped, it is re-routed.
 *   - D3D9 shaders are NOT executed: the effect bytecode in this build is the
 *     8-byte stub D3DXAssembleShader produces, so the CPU interpreter yields no
 *     inputs and com.c's fixed-function fallback (vertex declaration -> raw
 *     position/colour/uv) is what feeds this backend.  See ESTADO.md "D3D9->GL".
 *
 * Env knobs (all off by default):
 *   GLDUMP="1,2,60"  frames to dump as /tmp/frame_NNNN.png
 *   GLDUMPDIR=<dir>  where (default /tmp)
 *   GLFRAME_W/H      force the FBO size (default: what CreateDevice asked)
 *   GLCULL=1         enable real face culling (default: off, documented)
 *   GLLOG=1          per-draw log (first 40 draws)
 *   GLSTATS=1        sample the frame every present, print unique-colour stats
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <stddef.h>
#include <zlib.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "gfx.h"      /* TVert: clip-space vertex, the layout com.c fills */

/* ---------------------------------------------------------------- env ---- */
static int gl_env_on(const char *n){
    static char seen[64][24]; static int val[64]; static int n_seen = 0;
    for (int i = 0; i < n_seen; i++) if (!strcmp(seen[i], n)) return val[i];
    const char *e = getenv(n);
    int v = (e && *e && *e != '0');
    if (n_seen < 64){ snprintf(seen[n_seen], sizeof seen[0], "%s", n); val[n_seen] = v; n_seen++; }
    return v;
}
static int gl_env_int(const char *n, int def){ const char *e = getenv(n); return (e && *e) ? atoi(e) : def; }

/* ------------------------------------------------------------- PNG out ---- */
static void be32w(unsigned char *p, uint32_t v){ p[0]=(unsigned char)(v>>24); p[1]=(unsigned char)(v>>16);
                                                 p[2]=(unsigned char)(v>>8);  p[3]=(unsigned char)v; }
static int png_dump(const char *path, const unsigned char *rgba, int w, int h, int flip)
{
    /* rows: filter byte 0 + RGB(A).  Bottom-up GL readback is flipped here so
     * the PNG has the same orientation as the D3D9 window. */
    size_t stride = (size_t)w * 4u, raw = (stride + 1u) * (size_t)h;
    unsigned char *buf = malloc(raw);
    if (!buf) return 0;
    for (int y = 0; y < h; y++){
        const unsigned char *src = rgba + (size_t)(flip ? (h - 1 - y) : y) * stride;
        unsigned char *dst = buf + (size_t)y * (stride + 1u);
        dst[0] = 0;
        memcpy(dst + 1, src, stride);
    }
    uLongf clen = compressBound((uLong)raw);
    unsigned char *cbuf = malloc(clen);
    if (!cbuf){ free(buf); return 0; }
    if (compress2(cbuf, &clen, buf, (uLong)raw, 1) != Z_OK){ free(buf); free(cbuf); return 0; }
    free(buf);
    FILE *f = fopen(path, "wb");
    if (!f){ free(cbuf); return 0; }
    static const unsigned char sig[8] = {0x89,'P','N','G',0x0d,0x0a,0x1a,0x0a};
    fwrite(sig, 1, 8, f);
    unsigned char hdr[25], *chunk = malloc(12u + (size_t)clen);
    if (!chunk){ fclose(f); free(cbuf); return 0; }
    be32w(hdr, 13); memcpy(hdr + 4, "IHDR", 4);
    be32w(hdr + 8, (uint32_t)w); be32w(hdr + 12, (uint32_t)h);
    hdr[16] = 8; hdr[17] = 6; hdr[18] = 0; hdr[19] = 0; hdr[20] = 0;
    be32w(hdr + 21, (uint32_t)crc32(0, hdr + 4, 17));
    fwrite(hdr, 1, 25, f);
    be32w(chunk, (uint32_t)clen); memcpy(chunk + 4, "IDAT", 4);
    memcpy(chunk + 8, cbuf, clen);
    be32w(chunk + 8 + clen, (uint32_t)crc32(0, chunk + 4, (uInt)(4 + clen)));
    fwrite(chunk, 1, 12u + (size_t)clen, f);
    be32w(chunk, 0); memcpy(chunk + 4, "IEND", 4); be32w(chunk + 8, (uint32_t)crc32(0, chunk + 4, 4));
    fwrite(chunk, 1, 12, f);
    fclose(f); free(chunk); free(cbuf);
    return 1;
}

/* ------------------------------------------------------------- EGL init --- */
static EGLDisplay g_dpy;
static EGLContext g_ctx;
static EGLSurface g_surf;
static int        g_gl_ok = 0, g_gl_tried = 0;
static GLuint     g_fbo = 0, g_cfbo = 0, g_ctex = 0, g_depthrb = 0;
static unsigned   g_bw = 1280, g_bh = 720;      /* back buffer size */
static unsigned   g_fw = 0, g_fh = 0;           /* FBO size (created lazily) */
static const char *g_gl_vendor = "?", *g_gl_renderer = "?", *g_gl_version = "?";

/* programs */
static GLuint g_prog_tv = 0;                    /* TVert: clip-space quads */
static struct {
    GLint pos, col, t0, tex, tp, hastex, aref, atest, fog, vflip;
} g_u_tv;

/* unlit full-screen quad (used by metal_blit_rect / dump path) */
static GLuint g_prog_quad = 0;
static struct { GLint pos, col; } g_u_quad;

/* streaming vertex buffer */
static GLuint g_vbo = 0;

/* state mirror (com.c decodes D3D9 -> these; see rs_apply) */
static unsigned g_blend_key = 0;      /* opaque-packed: see metal_set_blend */
static float    g_alpha_ref = 0.f;
static unsigned g_cullmode = 1;
static unsigned g_depth_mode = 0;
static unsigned g_clear_argb = 0xff000000u;
static unsigned g_smp[4] = {0,0,0,0};
static float    g_texproj[4] = {0,0,0,0};
static unsigned g_stage_tex[4] = {0,0,0,0};
static unsigned g_cur_rt = 0;         /* metal texture id bound as render target (0 = bb) */
static unsigned g_cur_z = 0;
static float    g_fog[2] = {0.f, 0.f};

/* counters */
static long g_frames = 0, g_frames_dropped = 0, g_tris = 0, g_tris_frame = 0;
static long g_tex_created = 0, g_tex_uploaded = 0;
static unsigned long g_tex_released = 0;

/* textures: id -> GL object.  id 0 is "none". */
#define GL_MAXTEX 16384
static struct GLTex { GLuint gl; unsigned w, h, levels, fmt; int used; int rt; int cube; } g_tex[GL_MAXTEX];
static unsigned g_tex_hi = 0;

static void gl_load_programs(void);
static void ensure_init(void);

static void gl_init_fbo(unsigned w, unsigned h);

/* ------------------------------------------------------ texture helpers --- */
static int fmt_bpp(unsigned f)
{
    switch (f){
    case 21: case 22: case 23: case 26: return 4;     /* A8R8G8B8/X8R8G8B8/R5G6B5/A4R4G4B4(2!)*/
    case 32: case 33: case 34: return 4;              /* A8B8G8R8 family */
    case 28: return 4;                                /* A8B8G8R8? */
    case 50: return 1;                                /* L8 */
    case 51: return 2;                                /* A8L8 */
    case 1:  case 2:  case 3:  case 4:  case 5: case 6: return 0; /* DXT*: block */
    default: return 4;
    }
}
unsigned metal_level_pitch(unsigned w, unsigned level, unsigned d3dfmt)
{
    if (!w) return 0;
    unsigned lw = w >> level; if (!lw) lw = 1u;
    switch (d3dfmt){
    case 1: case 2: case 3: case 4: case 5: case 6:        /* DXTn: 16 bytes / 4 texels */
        { unsigned bw = lw < 4u ? 1u : (lw + 3u) / 4u; return bw * 16u; }
    case 21: case 22: case 32: case 33: case 34: case 28: return lw * 4u;
    case 23: case 25: case 26:                             /* 16-bit */
    case 51: return lw * 2u;
    case 50: return lw;
    default: return lw * 4u;
    }
}
unsigned metal_level_rows(unsigned h, unsigned level, unsigned d3dfmt)
{
    unsigned lh = h >> level; if (!lh) lh = 1u;
    if (d3dfmt >= 1u && d3dfmt <= 6u && lh > 4u) lh = (lh + 3u) / 4u;
    return lh;
}

/* the guest payload is D3DCOLOR (B,G,R,A in memory).  GL wants RGBA, rows
 * flipped (D3D9 UV origin is the top-left, GL's is the bottom-left), so the
 * upload converts and flips in one pass.  Only 32-bit formats are converted:
 * anything else is uploaded as-is and says so once. */
static void upload_rgba32(struct GLTex *t, unsigned level, const void *data,
                          unsigned pitch, unsigned w, unsigned h, unsigned fmt)
{
    if (!data || !w || !h) return;
    unsigned lw = (t->w >> level); if (!lw) lw = 1u;
    unsigned lh = (t->h >> level); if (!lh) lh = 1u;
    if (w > lw) w = lw;
    if (h > lh) h = lh;
    unsigned char *conv = malloc((size_t)w * h * 4u);
    if (!conv) return;
    const unsigned char *src = data;
    for (unsigned y = 0; y < h; y++){
        const unsigned char *row = src + (size_t)y * (pitch ? pitch : w * 4u);
        unsigned char *dst = conv + (size_t)(h - 1u - y) * w * 4u;   /* flip */
        for (unsigned x = 0; x < w; x++){
            unsigned char b = row[x*4+0], g = row[x*4+1], r = row[x*4+2], a = row[x*4+3];
            if (fmt == 22u) a = 255u;                                /* X8R8G8B8: no alpha */
            dst[x*4+0] = r; dst[x*4+1] = g; dst[x*4+2] = b; dst[x*4+3] = a;
        }
    }
    glBindTexture(GL_TEXTURE_2D, t->gl);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (level == 0)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)w, (GLsizei)h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, conv);
    else
        glTexSubImage2D(GL_TEXTURE_2D, (GLint)level, 0, 0, (GLsizei)w, (GLsizei)h,
                        GL_RGBA, GL_UNSIGNED_BYTE, conv);
    free(conv);
    g_tex_uploaded++;
}

static void tex_params(struct GLTex *t)
{
    glBindTexture(GL_TEXTURE_2D, t->gl);
    /* D3D9 sampler state arrives decoded in g_smp[] (com.c smp_push), but the
     * menu uses CLAMP for its UI atlas and WRAP elsewhere; the sampler update
     * is applied per draw in tv_bind_texture().  Here: sane defaults. */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

unsigned metal_create_texture_ex(unsigned w, unsigned h, unsigned levels,
                                 unsigned d3dfmt, unsigned is_rt)
{
    ensure_init();
    if (!g_gl_ok) return 0;
    if (!w || !h) return 0;
    unsigned id = ++g_tex_hi;
    if (id >= GL_MAXTEX) return 0;
    struct GLTex *t = &g_tex[id];
    memset(t, 0, sizeof *t);
    GLuint gl = 0;
    glGenTextures(1, &gl);
    if (gl_env_on("GLRTDBG") && id >= 20)
        fprintf(stderr, "  [gltex] create id=%u gl=%u %ux%u rt=%u\n", id, gl, w, h, is_rt);
    t->gl = gl; t->w = w; t->h = h; t->levels = levels ? levels : 1u;
    t->fmt = d3dfmt; t->used = 1; t->rt = is_rt ? 1 : 0;
    glBindTexture(GL_TEXTURE_2D, gl);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    /* allocate storage up front: a render target is drawn into before anything
     * uploads it, and an empty texture would sample garbage */
    unsigned char *zero = calloc((size_t)w * h, 4u);
    if (zero){
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)w, (GLsizei)h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, zero);
        free(zero);
    }
    tex_params(t);
    g_tex_created++;
    return id;
}
unsigned metal_create_texture(unsigned w, unsigned h, unsigned levels, unsigned d3dfmt)
{   return metal_create_texture_ex(w, h, levels, d3dfmt, 0u); }
unsigned metal_create_texture_cube(unsigned w, unsigned levels, unsigned d3dfmt, unsigned n)
{
    (void)n;
    unsigned id = metal_create_texture_ex(w, w, levels, d3dfmt, 0u);
    if (id) g_tex[id].cube = 1;
    return id;
}
void metal_free_texture(unsigned id)
{
    if (!id || id >= GL_MAXTEX) return;
    struct GLTex *t = &g_tex[id];
    if (!t->used) return;
    if (g_cur_rt == id){ g_cur_rt = 0; }
    if (gl_env_on("GLRTDBG") && id >= 20)
        fprintf(stderr, "  [gltex] free id=%u gl=%u rt=%u\n", id, t->gl, t->rt);
    glDeleteTextures(1, &t->gl);
    t->used = 0; t->gl = 0;
    g_tex_released++;
}
void metal_upload_texture(unsigned id, unsigned level, const void *data,
                          unsigned pitch, unsigned w, unsigned h, unsigned d3dfmt)
{
    if (!id || id >= GL_MAXTEX || !g_tex[id].used) return;
    upload_rgba32(&g_tex[id], level, data, pitch, w, h, d3dfmt);
}
void metal_upload_texture_face(unsigned id, unsigned level, unsigned face, const void *data,
                              unsigned pitch, unsigned w, unsigned h, unsigned fmt)
{
    (void)face;
    metal_upload_texture(id, level, data, pitch, w, h, fmt);
}
int metal_read_texture(unsigned id, void *dst, unsigned w, unsigned h)
{
    /* used to read back a render target (LockRect on a RT).  We can do it for
     * real: bind its FBO and read the pixels. */
    if (!id || id >= GL_MAXTEX || !g_tex[id].used || !dst) return 0;
    ensure_init();
    if (!g_gl_ok) return 0;
    GLuint fb = 0;
    if (!g_tex[id].rt) return 0;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_tex[id].gl, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE){
        unsigned rw = w ? w : g_tex[id].w, rh = h ? h : g_tex[id].h;
        if (rw > g_tex[id].w) rw = g_tex[id].w;
        if (rh > g_tex[id].h) rh = g_tex[id].h;
        glReadPixels(0, 0, (GLsizei)rw, (GLsizei)rh, GL_RGBA, GL_UNSIGNED_BYTE, dst);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glDeleteFramebuffers(1, &fb);
    return 1;
}
void metal_tex_size(unsigned id, unsigned *w, unsigned *h)
{
    if (id && id < GL_MAXTEX && g_tex[id].used){ if (w) *w = g_tex[id].w; if (h) *h = g_tex[id].h; return; }
    if (w) *w = 0; if (h) *h = 0;
}
/* card t_2bdeff39: one call that tells a probe everything the sampler will see
 * -- including whether the id is still a live RT (a freed id samples nothing and
 * would explain "the blit paints black" without any UV being wrong). */
int metal_tex_info(unsigned id, unsigned *w, unsigned *h, unsigned *used,
                   unsigned *rt, unsigned *glid)
{
    if (w) *w = 0; if (h) *h = 0; if (used) *used = 0;
    if (rt) *rt = 0; if (glid) *glid = 0;
    if (!id || id >= GL_MAXTEX) return 0;
    struct GLTex *t = &g_tex[id];
    if (w) *w = t->w; if (h) *h = t->h;
    if (used) *used = t->used; if (rt) *rt = t->rt; if (glid) *glid = t->gl;
    return t->used ? 1 : 0;
}
int metal_tex_is_cube(unsigned id){ return (id && id < GL_MAXTEX) ? g_tex[id].cube : 0; }
long metal_tex_created(void){ return g_tex_created; }
unsigned long metal_tex_released(void){ return g_tex_released; }
long metal_tex_uploaded(void){ return g_tex_uploaded; }
long metal_tris(void){ return g_tris; }
/* R200: tris of the frame being presented.  g_tris is cumulative since boot and
 * was printed as if it were the frame's (the 1,56 M lie of R160). */
long metal_tris_frame(void){ return g_tris_frame; }
void metal_raw_overflow(unsigned *n, unsigned *kb){ if (n) *n = 0; if (kb) *kb = 0; }
void metal_pool_cpu(const uint8_t **p, unsigned *n){ if (p) *p = 0; if (n) *n = 0; }
void metal_mirror_forget(uint32_t t){ (void)t; }
int  metal_mirror(uint32_t a, uint32_t b, const void *p, uint32_t n, unsigned e, uint32_t *o, uint32_t *q)
{   (void)a;(void)b;(void)p;(void)n;(void)e; if (o) *o = 0; if (q) *q = 0; return 0; }

/* ---------------------------------------------------------------- state --- */
void metal_set_blend(unsigned key, float alpha_ref)
{
    g_blend_key = key; g_alpha_ref = alpha_ref;
    /* key layout is com.c's rs_apply: let it be opaque here and decode in
     * apply_blend() -- the D3D9 render states that matter are carried in it. */
}
void metal_set_blendcolor(unsigned argb){ (void)argb; }
void metal_set_cull(unsigned m){ g_cullmode = m; }
void metal_set_depth(unsigned m){ g_depth_mode = m; }
void metal_set_fog(unsigned a, unsigned b){ g_fog[0] = (float)a; g_fog[1] = (float)b; }
void metal_set_clear_color(unsigned argb){ g_clear_argb = argb; }
void metal_set_samplers(const unsigned k[4]){ for (int i=0;i<4;i++) g_smp[i] = k[i]; }
void metal_set_stage_tex(unsigned a, unsigned b, unsigned c){ g_stage_tex[1]=a; g_stage_tex[2]=b; g_stage_tex[3]=c; }
void metal_set_texproj(const float k[4]){ for (int i=0;i<4;i++) g_texproj[i] = k[i]; }
void metal_set_zsurf(unsigned z){ g_cur_z = z; }
void metal_z_forget(unsigned z){ (void)z; }
void metal_set_bb_samples(unsigned n){ (void)n; }
void metal_hd_mark_road(unsigned tid, unsigned w, unsigned h){ (void)tid;(void)w;(void)h; }
void metal_hd_vs_info(int a, int b){ (void)a;(void)b; }
void metal_miplevel_report(void){ }

/* shaders: this backend runs com.c's CPU vertex shader and a fixed GLSL
 * fragment pass, so a translated program is not used.  metal_vs_ready() says
 * "no" so com.c keeps its proven CPU path instead of the raw-vertex one. */
void metal_register_vs(int id, const char *msl){ (void)id;(void)msl; }
void metal_register_ps(int id, const char *msl){ (void)id;(void)msl; }
int  metal_vs_ready(int id){ (void)id; return 0; }
void metal_set_ps(int id, const float *c){ (void)id;(void)c; }

/* --------------------------------------------------------- view / sizing -- */
void metal_view_size(unsigned *w, unsigned *h){ if (w) *w = g_bw; if (h) *h = g_bh; }
void metal_game_size(unsigned *w, unsigned *h){ if (w) *w = g_bw; if (h) *h = g_bh; }
void metal_set_game_size(unsigned w, unsigned h){
    if (!w || !h) return;
    if (w == g_bw && h == g_bh) return;
    g_bw = w; g_bh = h;
    if (g_gl_ok && (g_fw != g_bw || g_fh != g_bh)) gl_init_fbo(g_bw, g_bh);
}
void metal_native_size(unsigned w, unsigned h, unsigned *ow, unsigned *oh){ if (ow) *ow = w; if (oh) *oh = h; }
void metal_want_size(unsigned w, unsigned h){ metal_set_game_size(w, h); }
void metal_resize(unsigned w, unsigned h){ metal_set_game_size(w, h); }
void metal_set_ui_aspect(float x, float y){ (void)x;(void)y; }
void metal_set_ui_clip(int on, float a, float b, float c, float d){ (void)on;(void)a;(void)b;(void)c;(void)d; }
void metal_fill_mouse(unsigned char *dst, unsigned n){
    /* card t_cd63d679: DIMOUSESTATE2 from the synthetic mouse driver
     * (bfh_input.c).  Nothing in this build polls the mouse device, but the
     * state must not lie if it ever does. */
    void bfh_mouse_di_state(unsigned char *m, unsigned n);
    if (dst && n) bfh_mouse_di_state(dst, n);
}
static int g_cur_x = -1, g_cur_y = -1;
void metal_set_cursor(int x, int y){ g_cur_x = x; g_cur_y = y; }
void metal_get_cursor(int *x, int *y){
    if (x) *x = g_cur_x >= 0 ? g_cur_x : (int)g_bw/2;
    if (y) *y = g_cur_y >= 0 ? g_cur_y : (int)g_bh/2;
}
void metal_blit_rect(unsigned a, unsigned b, const int *r){ (void)a;(void)b;(void)r; }

/* --------------------------------------------------------------- GL setup - */
static const char *VS_TV =
"attribute vec4 a_pos;\n"
"attribute vec4 a_col;\n"
"attribute vec4 a_t0;\n"
"uniform int u_tp;\n"
"uniform int u_vflip;\n"
"varying vec4 v_col;\n"
"varying vec4 v_t0;\n"
"void main(){\n"
"  v_col = a_col;\n"
"  vec4 t = a_t0;\n"
"  if (u_tp == 2) { float w = (a_t0.w != 0.0) ? a_t0.w : 1.0; t = vec4(a_t0.xy / w, a_t0.z / w, 1.0); }\n"
"  else if (u_tp == 1) { float z = (a_t0.z != 0.0) ? a_t0.z : 1.0; t = vec4(a_t0.xy / z, a_t0.z, a_t0.w); }\n"
"  if (u_vflip == 1) t.y = 1.0 - t.y;\n"
"  v_t0 = t;\n"
"  gl_Position = a_pos;\n"
"}\n";
static const char *FS_TV =
"precision mediump float;\n"
"varying vec4 v_col;\n"
"varying vec4 v_t0;\n"
"uniform sampler2D u_tex;\n"
"uniform int u_hastex;\n"
"uniform int u_atest;\n"
"uniform float u_aref;\n"
"void main(){\n"
"  vec4 c = v_col;\n"
"  if (u_hastex == 1) c *= texture2D(u_tex, v_t0.xy);\n"
"  if (u_atest == 1 && c.a < u_aref) discard;\n"
"  gl_FragColor = c;\n"
"}\n";
static const char *VS_QUAD =
"attribute vec2 a_pos;\n"
"varying vec2 v_uv;\n"
"void main(){ v_uv = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }\n";
static const char *FS_QUAD =
"precision mediump float;\n"
"varying vec2 v_uv;\n"
"uniform sampler2D u_tex;\n"
"void main(){ gl_FragColor = texture2D(u_tex, v_uv); }\n";

static GLuint mk_prog(const char *vs, const char *fs, int *ok)
{
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    GLint st = 0;
    *ok = 0;
    glShaderSource(v, 1, &vs, 0); glCompileShader(v);
    glGetShaderiv(v, GL_COMPILE_STATUS, &st);
    if (!st){ char log[512]; glGetShaderInfoLog(v, sizeof log, 0, log);
              fprintf(stderr, "[gl] vertex shader: %s\n", log); return 0; }
    glShaderSource(f, 1, &fs, 0); glCompileShader(f);
    glGetShaderiv(f, GL_COMPILE_STATUS, &st);
    if (!st){ char log[512]; glGetShaderInfoLog(f, sizeof log, 0, log);
              fprintf(stderr, "[gl] fragment shader: %s\n", log); return 0; }
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos");
    glBindAttribLocation(p, 1, "a_col");
    glBindAttribLocation(p, 2, "a_t0");
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &st);
    if (!st){ char log[512]; glGetProgramInfoLog(p, sizeof log, 0, log);
              fprintf(stderr, "[gl] link: %s\n", log); return 0; }
    glDeleteShader(v); glDeleteShader(f);
    *ok = 1;
    return p;
}

static void gl_load_programs(void)
{
    int ok = 0;
    g_prog_tv = mk_prog(VS_TV, FS_TV, &ok);
    if (!ok){ g_gl_ok = 0; return; }
    g_u_tv.pos    = glGetAttribLocation(g_prog_tv, "a_pos");
    g_u_tv.col    = glGetAttribLocation(g_prog_tv, "a_col");
    g_u_tv.t0     = glGetAttribLocation(g_prog_tv, "a_t0");
    g_u_tv.tex    = glGetUniformLocation(g_prog_tv, "u_tex");
    g_u_tv.tp     = glGetUniformLocation(g_prog_tv, "u_tp");
    g_u_tv.hastex = glGetUniformLocation(g_prog_tv, "u_hastex");
    g_u_tv.atest  = glGetUniformLocation(g_prog_tv, "u_atest");
    g_u_tv.aref   = glGetUniformLocation(g_prog_tv, "u_aref");
    g_u_tv.vflip  = glGetUniformLocation(g_prog_tv, "u_vflip");
    g_u_quad.pos  = glGetAttribLocation(g_prog_quad, "a_pos");
    glGenBuffers(1, &g_vbo);
}

static void gl_init_fbo(unsigned w, unsigned h)
{
    if (!g_gl_ok) return;
    if (g_fw == w && g_fh == h && g_fbo) return;
    if (w < 16) w = 16; if (h < 16) h = 16;
    if (g_fw != w || g_fh != h){
        if (g_ctex) glDeleteTextures(1, &g_ctex);
        glGenTextures(1, &g_ctex);
        glBindTexture(GL_TEXTURE_2D, g_ctex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)w, (GLsizei)h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (g_depthrb) glDeleteRenderbuffers(1, &g_depthrb);
        glGenRenderbuffers(1, &g_depthrb);
        glBindRenderbuffer(GL_RENDERBUFFER, g_depthrb);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, (GLsizei)w, (GLsizei)h);
        g_fw = w; g_fh = h;
    }
    if (!g_fbo) glGenFramebuffers(1, &g_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_ctex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g_depthrb);
    GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (st != GL_FRAMEBUFFER_COMPLETE){
        fprintf(stderr, "[gl] FBO incomplete: 0x%x\n", st);
        g_gl_ok = 0; return;
    }
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
}

static int egl_try(int surfaceless)
{
    static const EGLint cfg_attr[] = {
        EGL_SURFACE_TYPE,    EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_NONE
    };
    static const EGLint ctx_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLint major = 0, minor = 0, ncfg = 0;
    EGLConfig cfg;

    if (surfaceless){
        PFNEGLGETPLATFORMDISPLAYEXTPROC getpd =
            (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
        if (!getpd) return 0;
        g_dpy = getpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0);
    } else {
        g_dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    }
    if (g_dpy == EGL_NO_DISPLAY) return 0;
    if (!eglInitialize(g_dpy, &major, &minor)) return 0;
    if (!eglBindAPI(EGL_OPENGL_ES_API)) return 0;
    if (!eglChooseConfig(g_dpy, cfg_attr, &cfg, 1, &ncfg) || ncfg < 1) return 0;
    g_ctx = eglCreateContext(g_dpy, cfg, EGL_NO_CONTEXT, ctx_attr);
    if (g_ctx == EGL_NO_CONTEXT) return 0;
    if (surfaceless){
        /* no surface at all: everything goes to the FBO */
        if (!eglMakeCurrent(g_dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, g_ctx)) return 0;
        g_surf = EGL_NO_SURFACE;
    } else {
        static const EGLint pb[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
        g_surf = eglCreatePbufferSurface(g_dpy, cfg, pb);
        if (g_surf == EGL_NO_SURFACE) return 0;
        if (!eglMakeCurrent(g_dpy, g_surf, g_surf, g_ctx)) return 0;
    }
    return 1;
}

static void ensure_init(void)
{
    if (g_gl_ok || g_gl_tried) { if (g_gl_ok) gl_init_fbo(g_fw ? g_fw : g_bw, g_fh ? g_fh : g_bh); return; }
    g_gl_tried = 1;
    g_bw = (unsigned)gl_env_int("GLFRAME_W", (int)g_bw);
    g_bh = (unsigned)gl_env_int("GLFRAME_H", (int)g_bh);
    if (!g_bw) g_bw = 1280; if (!g_bh) g_bh = 720;

    int got = egl_try(1);
    if (!got){
        fprintf(stderr, "[gl] EGL surfaceless failed, trying the default display\n");
        got = egl_try(0);
    }
    if (!got){
        fprintf(stderr, "[gl] no EGL context (need xvfb-run for GLX); backend disabled\n");
        g_gl_ok = 0; return;
    }
    g_gl_vendor   = (const char *)glGetString(GL_VENDOR);
    g_gl_renderer = (const char *)glGetString(GL_RENDERER);
    g_gl_version  = (const char *)glGetString(GL_VERSION);
    g_gl_ok = 1;
    gl_load_programs();
    if (!g_gl_ok) return;
    gl_init_fbo(g_bw, g_bh);
    fprintf(stderr, "[gl] backend up: %s | %s | %s | %ux%u offscreen FBO (EGL %s)\n",
            g_gl_vendor ? g_gl_vendor : "?", g_gl_renderer ? g_gl_renderer : "?",
            g_gl_version ? g_gl_version : "?", g_fw, g_fh, got ? "surfaceless" : "pbuffer");
    { extern int metal_available(void); }
}

int metal_available(void){ ensure_init(); return g_gl_ok; }
int metal_window_ready(void){ return metal_available(); }

/* ------------------------------------------------------------- clear/present */
static int g_mini_done = 0;
static void metal_bind_rt(unsigned id);
static void clear_now(unsigned argb, unsigned flags, float z, float stencil)
{
    if (!g_gl_ok) return;
    /* Clear must target the BOUND render target, not always the back buffer:
     * the world's pass clears rt26/rt27 at the start of every frame, and with
     * the back buffer hard-coded here the offscreen targets were never cleared
     * (their shared depth buffer kept whatever an earlier pass left, so the
     * scene's own draws failed LESSEQUAL) and the back buffer was silently
     * cleared behind the renderer's back. */
    if (g_cur_rt && g_cur_rt < GL_MAXTEX && g_tex[g_cur_rt].used) metal_bind_rt(g_cur_rt);
    else glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glViewport(0, 0, (GLsizei)g_fw, (GLsizei)g_fh);
    GLbitfield m = 0;
    if (!flags || (flags & 1u)) m |= GL_COLOR_BUFFER_BIT;
    if (flags & 2u) m |= GL_DEPTH_BUFFER_BIT;
    if (flags & 4u) m |= GL_STENCIL_BUFFER_BIT;
    float a = (float)((argb >> 24) & 0xffu) / 255.f;
    float r = (float)((argb >> 16) & 0xffu) / 255.f;
    float g = (float)((argb >> 8)  & 0xffu) / 255.f;
    float b = (float)( argb        & 0xffu) / 255.f;
    glClearColor(r, g, b, a);
    glClearDepthf(z);
    glClearStencil((GLint)stencil);
    glDisable(GL_SCISSOR_TEST);
    /* D3D's Clear ignores the write masks; glClear does NOT.  The world's pass
     * leaves depthmask=0, so Clear(ZBUFFER) was a no-op and the depth kept the
     * previous pass's zeros -- which is exactly what makes the terrain's
     * LESSEQUAL reject every fragment (measured: rt27 receives 103.208 draws /
     * 1.5M tris and produces ONE colour; with the depth attachment removed the
     * same target shows 2.857 colours from 16.155 draws).  Force the masks on
     * for the clear and put them back afterwards. */
    { GLboolean dm = GL_TRUE, cm[4] = {1,1,1,1}, sm = 0;
      int need_d = (m & GL_DEPTH_BUFFER_BIT) != 0, need_c = (m & GL_COLOR_BUFFER_BIT) != 0;
      if (need_d){ glGetBooleanv(GL_DEPTH_WRITEMASK, &dm); glDepthMask(GL_TRUE); }
      if (need_c){ glGetBooleanv(GL_COLOR_WRITEMASK, cm); glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE); }
      if (m & GL_STENCIL_BUFFER_BIT){ glGetBooleanv(GL_STENCIL_WRITEMASK, &sm); glStencilMask(0xFFu); }
      glClear(m);
      if (need_d) glDepthMask(dm);
      if (need_c) glColorMask(cm[0], cm[1], cm[2], cm[3]);
      if (m & GL_STENCIL_BUFFER_BIT) glStencilMask(sm);
    }
    if (gl_env_on("GLRTDBG") && (flags & 1u)){
        GLint fb2 = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb2);
        static int ncl = 0;
        if (ncl < 40){ ncl++;
            fprintf(stderr, "  [glrt] clear color on fbo=%d g_cur_rt=%u gtex.gl=%u used=%d\n",
                    (int)fb2, g_cur_rt,
                    g_cur_rt < GL_MAXTEX ? g_tex[g_cur_rt].gl : 0u,
                    g_cur_rt < GL_MAXTEX ? g_tex[g_cur_rt].used : 0); }
    }
}
void metal_clear_target(unsigned c){ clear_now(c, 1u, 1.f, 0.f); }
void metal_clear_target_ex(unsigned c, unsigned d, float z){ clear_now(c, d, z, 0.f); }

/* Bind (or re-bind) the FBO that renders into texture id.  Kept in one place
 * because the binding must survive other GL work in between: the FBO is
 * re-attached whenever the GL texture name behind the id changes (a recreated
 * render target gets a new name through glGenTextures), and every draw path
 * calls this again before drawing so a stray bind cannot redirect the pass
 * into the back buffer. */
static GLuint g_fbo_rt[4096];
static GLuint g_drb[4096]; static int g_drb_w[4096], g_drb_h[4096];
static void metal_bind_rt(unsigned id)
{
    static GLuint rt_fbo = 0, rt_drb = 0, rt_gl = 0;
    static unsigned rt_id = 0;
    /* card t_017c1fc6: ONE depth renderbuffer shared by every offscreen target
     * is not what D3D does -- each surface has its own depth-stencil surface --
     * and it is measurable: with real per-vertex depth (SCNDEPTH=1) the level
     * pass splits the map into rt26 (#1..#32) and rt27 (#33..#64), the second
     * half then fails LEQUAL against the first half's depth and rt27 drops from
     * 36.2% to 11.5% ink.  GLRTDEPTH=1 gives each target its own depth buffer
     * (and clears a freshly created one to 1.0 = far, since D3D leaves a new
     * depth surface undefined); SCNPERSP implies it (card t_749cec8e). */
    static int perrt = -1;
    /* card t_749cec8e: the perspective sky reaches the frame's lateral bands only
     * if it can sit BEHIND the terrain, i.e. through a depth buffer that actually
     * sorts (SCNPERSP).  That needs one depth surface per target, exactly as
     * GLRTDEPTH gives: with the shared one, rt27 loses the first half's depth.
     * card t_749cec8e: the sky's occlusion needs it too, so SCNPERSP (default
     * ON since t930) implies it; SCNPERSP=0 restores the shared buffer. */
    if (perrt < 0){
        /* the effective default of com.c's SCNPERSP is ON (card t_749cec8e), so
         * "unset" must count as on here too: only SCNPERSP=0 turns it off. */
        const char *sp = getenv("SCNPERSP");
        int spon = (sp && *sp == '0') ? 0 : 1;
        perrt = (gl_env_on("GLRTDEPTH") || spon) ? 1 : 0;
    }
    if (perrt && id < 4096u){
        if (!g_fbo_rt[id]) glGenFramebuffers(1, &g_fbo_rt[id]);
        glBindFramebuffer(GL_FRAMEBUFFER, g_fbo_rt[id]);
        if (rt_id != id || rt_gl != g_tex[id].gl ||
            g_drb_w[id] != (int)g_tex[id].w || g_drb_h[id] != (int)g_tex[id].h){
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D, g_tex[id].gl, 0);
            if (!g_drb[id]) glGenRenderbuffers(1, &g_drb[id]);
            int fresh = (g_drb_w[id] != (int)g_tex[id].w || g_drb_h[id] != (int)g_tex[id].h);
            glBindRenderbuffer(GL_RENDERBUFFER, g_drb[id]);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16,
                                  (GLsizei)g_tex[id].w, (GLsizei)g_tex[id].h);
            if (!gl_env_on("GLRTNODEPTH"))
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                          GL_RENDERBUFFER, g_drb[id]);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                fprintf(stderr, "[gl] RT fbo incomplete for tex %u (per-rt depth)\n", id);
            rt_id = id; rt_gl = g_tex[id].gl;
            g_drb_w[id] = (int)g_tex[id].w; g_drb_h[id] = (int)g_tex[id].h;
            if (fresh && !gl_env_on("GLRTNODEPTH")){
                glDepthMask(GL_TRUE);
                glClearDepthf(1.f);
                glClear(GL_DEPTH_BUFFER_BIT);
            }
        }
        glViewport(0, 0, (GLsizei)g_tex[id].w, (GLsizei)g_tex[id].h);
        return;
    }
    if (rt_id != id || rt_gl != g_tex[id].gl){
        if (!rt_fbo) glGenFramebuffers(1, &rt_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, rt_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_tex[id].gl, 0);
        if (!rt_drb) glGenRenderbuffers(1, &rt_drb);
        glBindRenderbuffer(GL_RENDERBUFFER, rt_drb);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16,
                              (GLsizei)g_tex[id].w, (GLsizei)g_tex[id].h);
        if (!gl_env_on("GLRTNODEPTH"))
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rt_drb);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            fprintf(stderr, "[gl] RT fbo incomplete for tex %u\n", id);
        rt_id = id;
        rt_gl = g_tex[id].gl;
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, rt_fbo);
    }
    glViewport(0, 0, (GLsizei)g_tex[id].w, (GLsizei)g_tex[id].h);
}

void metal_set_render_target(unsigned texid)
{
    unsigned id = texid & 0xFFFFu;
    ensure_init();
    if (!g_gl_ok) return;
    g_cur_rt = id;
    if (!id){
        glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
        glViewport(0, 0, (GLsizei)g_fw, (GLsizei)g_fh);
        return;
    }
    if (id >= GL_MAXTEX || !g_tex[id].used){
        if (gl_env_on("GLRTDBG"))
            fprintf(stderr, "  [glrt] set_rt(%u) IGNORED used=%d\n", id,
                    (id < GL_MAXTEX) ? g_tex[id].used : -1);
        return;
    }
    metal_bind_rt(id);
}
void metal_reset_rts(void){ g_cur_rt = 0; if (g_gl_ok) glBindFramebuffer(GL_FRAMEBUFFER, g_fbo); }

/* card t_97aa2d2d: is the final frame the CURRENT pass or a montage that
 * includes leftovers of earlier presents?  The level pass never clears the
 * back buffer (measured: the frame's only Clear targets rt27 and rt26), so
 * "what this frame paints" and "what the frame shows" are different quantities
 * and only a run with the back buffer blanked separates them.  BBCLEAR=1 clears
 * the back buffer to black at BeginScene (measurement knob, default off). */
static int bb_clear_on(void)
{
    static int v = -1;
    if (v < 0){ const char *e = getenv("BBCLEAR"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
void metal_begin_frame(void)
{
    ensure_init();
    if (!g_gl_ok) return;
    if (g_cur_rt) metal_set_render_target(0);
    /* D3D9 BeginScene does not clear; the renderer calls Clear itself.  A
     * magenta frame that is never cleared is a bug we want to SEE, but the
     * renderer's first act is Clear, so leave the target untouched. */
    if (bb_clear_on()){
        glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glEnable(GL_DITHER);
}

/* --- frame accounting + dump ------------------------------------------- */
static long g_draws_since_present = 0;
static double g_t_last = 0, g_t_sum = 0; static long g_t_n = 0;
static double now_ms(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}
static int want_dump(long f)
{
    const char *e = getenv("GLDUMP");
    if (!e || !*e) return 0;
    if (!strcmp(e, "all")) return 1;
    if (!strcmp(e, "first")) return f <= 3;
    {   const char *p = e;
        while (*p){
            int v = atoi(p);
            if (v == (int)f) return 1;
            while (*p && *p != ',') p++;
            if (*p == ',') p++;
        } }
    return 0;
}
/* sample the frame: how many distinct colours, where the ink lands */
static void frame_stats(const unsigned char *rgba, unsigned w, unsigned h, const char *tag)
{
    unsigned n = 0, ink = 0, minx = w, maxx = 0, miny = h, maxy = 0;
    static unsigned ring[4096];
    unsigned nring = 0;
    unsigned step = (w > 400 || h > 300) ? 4u : 1u;
    unsigned long sum[3] = {0,0,0};
    unsigned first = 0;
    for (unsigned y = 0; y < h; y += step){
        for (unsigned x = 0; x < w; x += step){
            const unsigned char *p = rgba + ((size_t)y * w + x) * 4u;
            unsigned c = ((unsigned)p[0] << 16) | ((unsigned)p[1] << 8) | p[2];
            if (!n) first = c;
            n++; sum[0] += p[0]; sum[1] += p[1]; sum[2] += p[2];
            if (c != first){ ink++;
                if (x < minx) minx = x; if (x > maxx) maxx = x;
                if (y < miny) miny = y; if (y > maxy) maxy = y; }
            { unsigned k, seen = 0;
              for (k = 0; k < nring; k++) if (ring[k] == c){ seen = 1; break; }
              if (!seen && nring < 4096) ring[nring++] = c; }
        }
    }
    fprintf(stderr, "[gl] frame %s: %ux%u sampled=%u distinct=%u nonuniform_px=%u/%u (%.1f%%)"
                    " mean=(%.1f,%.1f,%.1f) bbox=[%u,%u..%u,%u]\n",
            tag, w, h, n, nring, ink, n, n ? 100.0 * ink / n : 0.0,
            n ? (double)sum[0]/n : 0.0, n ? (double)sum[1]/n : 0.0, n ? (double)sum[2]/n : 0.0,
            ink ? minx : 0u, ink ? miny : 0u, maxx, maxy);
}

/* ------------------------------------------------------- X11 window host --
 * The Win32 window the game "creates" is VIRTUAL: this runtime is a Win32 HLE
 * and has no X server of its own (the guest's CreateWindowExA is answered in
 * win32_ext.c).  With BFH_X11WIN=1 every frame the renderer
 * PRESENTS is copied 1:1 into a real X11 window - an Xvfb display is enough -
 * so the game can be looked at and captured with `import`/`xwd` on a headless
 * machine.  The pixels are the renderer's own back buffer: nothing is
 * composited, scaled or synthesized here.
 *
 *   BFH_X11WIN=1        open the window on $DISPLAY
 *   BFH_X11EVERY=<n>    show every n-th presented frame (default 1)
 *   BFH_X11TITLE=<s>    window title (default "Battlefield Heroes ...")
 */
static Display *g_xdpy;
static Window   g_xwin;
static GC       g_xgc;
static XImage  *g_ximg;
static int      g_x11_on = -1, g_x11_w, g_x11_h, g_x11_every = 1;
static long     g_x11_shown;

static int x11_open(unsigned w, unsigned h)
{
    if (g_x11_on < 0){
        const char *e = getenv("BFH_X11WIN");
        g_x11_on = (e && *e && *e != '0');
        e = getenv("BFH_X11EVERY"); if (e && *e) g_x11_every = atoi(e);
        if (g_x11_every < 1) g_x11_every = 1;
    }
    if (!g_x11_on) return 0;
    if (g_xwin) return 1;
    XInitThreads();
    g_xdpy = XOpenDisplay(NULL);
    if (!g_xdpy){
        fprintf(stderr, "[x11] BFH_X11WIN=1 but XOpenDisplay(NULL) failed (DISPLAY=%s)\n",
                getenv("DISPLAY") ? getenv("DISPLAY") : "(unset)");
        g_x11_on = 0; return 0; }
    int scr = DefaultScreen(g_xdpy);
    g_xwin = XCreateSimpleWindow(g_xdpy, RootWindow(g_xdpy, scr), 0, 0, w, h, 0,
                                 BlackPixel(g_xdpy, scr), BlackPixel(g_xdpy, scr));
    { const char *t = getenv("BFH_X11TITLE");
      XStoreName(g_xdpy, g_xwin, (t && *t) ? t : "Battlefield Heroes - bfh-runtime (D3D9 HLE)"); }
    { XSizeHints *sh = XAllocSizeHints();
      if (sh){ sh->flags = PMinSize | PMaxSize;
               sh->min_width = sh->max_width = (int)w;
               sh->min_height = sh->max_height = (int)h;
               XSetWMNormalHints(g_xdpy, g_xwin, sh); XFree(sh); } }
    XSelectInput(g_xdpy, g_xwin, ExposureMask | StructureNotifyMask);
    XMapWindow(g_xdpy, g_xwin);
    g_xgc = XCreateGC(g_xdpy, g_xwin, 0, NULL);
    g_x11_w = (int)w; g_x11_h = (int)h;
    XSync(g_xdpy, False);
    fprintf(stderr, "[x11] window 0x%08lx mapped on %s (%ux%u)  capture: import -window 0x%08lx out.png\n",
            (unsigned long)g_xwin, DisplayString(g_xdpy), w, h, (unsigned long)g_xwin);
    return 1;
}

static void x11_blit(const unsigned char *rgba, unsigned w, unsigned h)
{
    if (!x11_open(w, h)) return;
    if ((int)w != g_x11_w || (int)h != g_x11_h) return;
    if (!g_ximg){
        g_ximg = XCreateImage(g_xdpy, DefaultVisual(g_xdpy, DefaultScreen(g_xdpy)),
                              24, ZPixmap, 0, NULL, w, h, 32, 0);
        if (!g_ximg){ fprintf(stderr, "[x11] XCreateImage failed\n"); g_x11_on = 0; return; }
        g_ximg->data = malloc((size_t)g_ximg->bytes_per_line * h);
        if (!g_ximg->data){ fprintf(stderr, "[x11] out of memory for the XImage\n"); g_x11_on = 0; return; }
    }
    /* GL readback is bottom-up and RGBA; X row 0 is the top of the window and
     * a 24/32-bpp little-endian pixel is B,G,R,X in memory. */
    unsigned char *d = (unsigned char *)g_ximg->data;
    int bpl = g_ximg->bytes_per_line;
    for (unsigned y = 0; y < h; y++){
        const unsigned char *s = rgba + (size_t)(h - 1u - y) * w * 4u;
        unsigned char *p = d + (size_t)y * (size_t)bpl;
        for (unsigned x = 0; x < w; x++){ p[0] = s[2]; p[1] = s[1]; p[2] = s[0]; p[3] = 0; s += 4; p += 4; }
    }
    XPutImage(g_xdpy, g_xwin, g_xgc, g_ximg, 0, 0, 0, 0, w, h);
    XFlush(g_xdpy);
    while (XPending(g_xdpy)){ XEvent ev; XNextEvent(g_xdpy, &ev); }
    g_x11_shown++;
    if ((g_x11_shown % 100) == 0)
        fprintf(stderr, "[x11] %ld frames shown in the window\n", g_x11_shown);
}

/* card t_905fd3d8: the CONTENT of the back buffer and of a render target, as
 * a frame_stats line.  Used by the renderer's RTDUMP probe: "the level drew
 * 66 draws into 65 targets and the back buffer is black" is only answerable by
 * reading the targets, not by counting draws. */
/* card t_97aa2d2d: RTIMG=<f[,g,...]> writes the probed render targets and the
 * back buffer as PNGs, so "the frame is black in the middle" can be compared
 * pixel by pixel against what the pass actually produced. */
/* card t_c5596296: RTIMG compares against a frame number, but the render-target
 * dump runs from com_census_frame() BEFORE metal_present() bumps g_frames, so
 * "RTIMG=400" asked for a target at g_frames==399 and silently wrote no
 * per-target PNG (the back buffer, dumped inside metal_present, did write).
 * The caller now passes the present number explicitly. */
static int rtimg_here_frame(long f)
{
    const char *e = getenv("RTIMG");
    if (!e || !*e) return 0;
    if (!strcmp(e, "all")) return 1;
    {   const char *p = e;
        while (*p){
            long v = strtol(p, (char **)0, 10);
            if (v == f) return 1;
            while (*p && *p != ',') p++;
            if (*p == ',') p++;
        } }
    return 0;
}
static int rtimg_here(void)
{
    return rtimg_here_frame(g_frames);
}

void metal_fbo_stats(const char *tag)
{
    ensure_init();
    if (!g_gl_ok) return;
    unsigned w = g_fw, h = g_fh;
    if (!w || !h) return;
    unsigned char *px = malloc((size_t)w * h * 4u);
    if (!px) return;
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    frame_stats(px, w, h, tag);
    if (rtimg_here()){
        const char *dir = getenv("GLDUMPDIR"); if (!dir || !*dir) dir = "/tmp";
        char path[512];
        snprintf(path, sizeof path, "%s/bb_%04ld.png", dir, g_frames);
        png_dump(path, px, (int)w, (int)h, 1);
        fprintf(stderr, "[rtimg] backbuffer -> %s\n", path);
    }
    free(px);
    if (g_cur_rt) metal_set_render_target(g_cur_rt); else glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
}
/* pooL: leitura do DEPTH do target offscreen para descobrir contra qual valor
 * o teste rejeita.  Le uma grade de pixels e imprime histograma grosso. */
void metal_rt_depth_stats(unsigned id, const char *tag)
{
    if (id >= 4096u || !g_fbo_rt[id] || !g_drb[id]) {
        fprintf(stderr, "  [depth] %s id%u: sem fbo/drb\n", tag, id);
        return;
    }
    GLint prev = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo_rt[id]);
    int w = g_tex[id].w, h = g_tex[id].h;
    if (w <= 0 || h <= 0) { glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev); return; }
    int sx = w / 64, sy = h / 64; if (sx < 1) sx = 1; if (sy < 1) sy = 1;
    int n = 0, near = 0, far = 0, valid = 0;
    double sum = 0, mn = 2, mx = -2;
    for (int y = 0; y < h; y += sy)
        for (int x = 0; x < w; x += sx) {
            GLushort u16 = 1; float d = 999.f;
            glReadPixels(x, y, 1, 1, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, &u16);
            d = (float)u16 / 65535.f;
            n++;
            if (!(d == d)) continue;
            if (d < mn) mn = d;
            if (d > mx) mx = d;
            sum += d;
            if (d <= 0.001f) near++;
            else if (d >= 0.999f) far++;
            else valid++;
        }
    { GLenum ge = glGetError(); if (ge) fprintf(stderr, "  [depth] glGetError=0x%x no readback\n", ge); }
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev);
    fprintf(stderr,
            "  [depth] %s id%u %dx%d amostras=%d z=0:%d z=1:%d meio(%d):%d min=%.4f max=%.4f avg=%.4f\n",
            tag, id, w, h, n, near, far, valid,
            (double)mn, (double)mx, n ? sum / n : 0.0);
}

void metal_tex_stats_at(unsigned id, const char *tag, long frame)
{
    ensure_init();
    if (!g_gl_ok || !id || id >= GL_MAXTEX || !g_tex[id].used || !g_tex[id].rt) return;
    unsigned w = g_tex[id].w, h = g_tex[id].h;
    if (!w || !h) return;
    unsigned char *px = malloc((size_t)w * h * 4u);
    if (!px) return;
    if (metal_read_texture(id, px, w, h)){
        frame_stats(px, w, h, tag);
        if (rtimg_here_frame(frame)){
            const char *dir = getenv("GLDUMPDIR"); if (!dir || !*dir) dir = "/tmp";
            char path[512];
            snprintf(path, sizeof path, "%s/rt%u_%04ld.png", dir, id, frame);
            png_dump(path, px, (int)w, (int)h, 1);
            fprintf(stderr, "[rtimg] rt%u -> %s\n", id, path);
        }
    }
    free(px);
    if (g_cur_rt) metal_set_render_target(g_cur_rt);
}
void metal_tex_stats(unsigned id, const char *tag)
{
    metal_tex_stats_at(id, tag, g_frames);
}

void metal_present(void)
{
    ensure_init();
    if (g_cur_rt) metal_set_render_target(0);
    g_frames++;
    double t0 = now_ms();
    glFinish();

    long f = g_frames;
    int dump = want_dump(f);
    int stats = dump || gl_env_on("GLSTATS");
    /* BFH_X11WIN: the frames that go to a real X11 window are read back too
     * (BFH_X11EVERY=<n> shows every n-th frame). */
    int x11 = gl_env_on("BFH_X11WIN") && (g_x11_every <= 1 || (f % g_x11_every) == 0);

    unsigned w = g_fw, h = g_fh;
    unsigned char *px = 0;
    if (dump || stats || x11){
        px = malloc((size_t)w * h * 4u);
        if (px){
            glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, px);
        }
    }
    if (dump && px){
        const char *dir = getenv("GLDUMPDIR"); if (!dir || !*dir) dir = "/tmp";
        char path[512];
        snprintf(path, sizeof path, "%s/frame_%04ld.png", dir, f);
        int ok = png_dump(path, px, (int)w, (int)h, 1);
        fprintf(stderr, "[gl] present %ld: %ld draws, %ld tris, PNG %s (%ux%u)%s\n",
                f, g_draws_since_present, g_tris_frame, ok ? "written" : "FAILED", w, h, ok ? "" : "");
        if (ok) fprintf(stderr, "[gl] frame %ld -> %s\n", f, path);
    }
    if (stats && px){
        char tag[64]; snprintf(tag, sizeof tag, "#%ld", f);
        frame_stats(px, w, h, tag);
    }
    if (x11 && px) x11_blit(px, w, h);
    free(px);

    /* KICK_TUTORIAL fires from the message pump (win32_ext.c PeekMessage), not
     * from here: see bfh_kick_tutorial in main.c. */

    double dt = now_ms() - t0;
    g_draws_since_present = 0;
    g_tris_frame = 0;                    /* per-frame, not since boot (R200) */
    if (g_t_last > 0){ double df = now_ms() - g_t_last; g_t_sum += df; g_t_n++; }
    g_t_last = now_ms();
    if (g_t_n && (f % 60) == 0)
        fprintf(stderr, "[gl] present=%ld draws_avg=%.1f frame_ms_avg=%.2f (%.1f fps) readback_ms=%.2f\n",
                f, 0.0, g_t_sum / (double)g_t_n, 1000.0 * (double)g_t_n / g_t_sum, dt);
}

long metal_frames(void){ return g_frames; }

long metal_frames_dropped(void){ return g_frames_dropped; }
void metal_request_quit(void){ }
void metal_request_dump(long f, const char *l){ (void)f; (void)l; }
void metal_request_click(double x, double y){ (void)x; (void)y; }

/* ------------------------------------------------------------- drawing --- */
static GLuint gl_tex_of(unsigned id)
{
    if (!id || id >= GL_MAXTEX || !g_tex[id].used) return 0;
    return g_tex[id].gl;
}

/* D3D9 blend key from com.c's rs_apply():
 *   bit0 ALPHABLENDENABLE | bits1-5 SRCBLEND | bits6-10 DESTBLEND
 *   bits11-13 BLENDOP (1 add, 2 sub, 3 revsub, 4 min, 5 max) | bits14-17 COLORWRITEENABLE */
static GLenum d3d_blend(GLenum f, int is_dst)
{
    switch (f){
    case 1: return GL_ZERO;
    case 2: return GL_ONE;
    case 3: return is_dst ? GL_DST_COLOR : GL_SRC_COLOR;
    case 4: return is_dst ? GL_ONE_MINUS_DST_COLOR : GL_ONE_MINUS_SRC_COLOR;
    case 5: return GL_SRC_ALPHA;
    case 6: return GL_ONE_MINUS_SRC_ALPHA;
    case 7: return GL_DST_ALPHA;
    case 8: return GL_ONE_MINUS_DST_ALPHA;
    case 9: return GL_DST_COLOR;
    case 10: return GL_ONE_MINUS_DST_COLOR;
    case 11: return GL_SRC_ALPHA_SATURATE;
    default: return GL_ONE;
    }
}
static void apply_blend(void)
{
    unsigned k = g_blend_key;
    unsigned cw = (k >> 14) & 15u;
    glColorMask((cw & 1u) ? GL_TRUE : GL_FALSE, (cw & 2u) ? GL_TRUE : GL_FALSE,
                (cw & 4u) ? GL_TRUE : GL_FALSE, (cw & 8u) ? GL_TRUE : GL_FALSE);
    if (gl_env_on("GLNOBLEND")){
        glDisable(GL_BLEND); glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE); return;
    }
    if (!(k & 1u)){ glDisable(GL_BLEND); return; }
    unsigned src = (k >> 1) & 31u, dst = (k >> 6) & 31u, op = (k >> 11) & 7u;
    GLenum eq = (op == 2) ? GL_FUNC_SUBTRACT : (op == 3) ? GL_FUNC_REVERSE_SUBTRACT
              : (op == 4) ? GL_MIN : (op == 5) ? GL_MAX : GL_FUNC_ADD;
    glEnable(GL_BLEND);
    glBlendEquation(eq);
    glBlendFuncSeparate(d3d_blend(src, 0), d3d_blend(dst, 1), GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}
static void apply_depth(void)
{
    /* com.c's packing: bit0 ZENABLE | bit1 ZWRITEENABLE | bits2-4 ZFUNC */
    if (g_depth_mode & 1u){
        unsigned zf = (g_depth_mode >> 2) & 7u;
        static const GLenum fn[9] = { GL_LEQUAL, GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL,
                                      GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS };
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(zf <= 8u ? fn[zf] : GL_LEQUAL);
        glDepthMask((g_depth_mode & 2u) ? GL_TRUE : GL_FALSE);
    } else {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
    }
}
static void apply_cull(void)
{
    if (!gl_env_on("GLCULL")){ glDisable(GL_CULL_FACE); return; }   /* documented in ESTADO.md */
    if (g_cullmode == 1u || !g_cullmode){ glDisable(GL_CULL_FACE); return; }
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glCullFace(g_cullmode == 2u ? GL_FRONT : GL_BACK);
}

static int prim_to_gl(unsigned pt, GLenum *mode, unsigned nverts)
{
    switch (pt){
    case 1: *mode = GL_POINTS;    return (int)nverts;
    case 2: *mode = GL_LINES;     return (int)(nverts / 2u) * 2;
    case 3: *mode = GL_LINE_STRIP;return (int)nverts;
    case 4: *mode = GL_TRIANGLES; return (int)(nverts / 3u) * 3;
    case 5: *mode = GL_TRIANGLE_STRIP; return (int)nverts;
    case 6: *mode = GL_TRIANGLE_FAN;   return (int)nverts;
    default: *mode = GL_TRIANGLES; return (int)(nverts / 3u) * 3;
    }
}


/* ---------------------------------------------------- GLMINI probe (t_958b2604) --
 * "glDrawArrays into the RT yields no fragment" was inferred from frame_stats,
 * which calls a target whose every pixel equals pixel(0,0) "distinct=1, ink=0".
 * A draw that paints the WHOLE target one colour (black on a black clear)
 * is indistinguishable from a draw that did nothing.  This probe separates the
 * two: it reads the target as raw RGBA at known pixels, then does a staged
 * experiment on the very same FBO:
 *   1. clear to magenta, read back   -> does a clear still land?
 *   2. draw a full-screen triangle from a static array with the same program,
 *      read back                     -> does rasterisation work on this FBO?
 *   3. clear to magenta again, draw the GUEST vertices, read back
 *                                    -> what does the guest geometry paint?
 * Off by default (GLMINI=1).
 */
static void mini_pixels(const char *tag, unsigned w, unsigned h)
{
    unsigned char *px = malloc((size_t)w * h * 4u);
    if (!px) return;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    GLenum er = glGetError();
    const unsigned char *c0 = px, *cc = px + ((size_t)(h/2) * w + w/2) * 4u;
    unsigned long n = 0, diff = 0, sum[3] = {0,0,0};
    unsigned mn[4] = {255,255,255,255}, mx[4] = {0,0,0,0};
    unsigned step = (w > 400 || h > 300) ? 4u : 1u;
    unsigned first = c0[0] | (c0[1] << 8) | (c0[2] << 16) | (c0[3] << 24);
    for (unsigned y = 0; y < h; y += step)
        for (unsigned x = 0; x < w; x += step){
            const unsigned char *p = px + ((size_t)y * w + x) * 4u;
            unsigned c = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
            n++; sum[0]+=p[0]; sum[1]+=p[1]; sum[2]+=p[2];
            if (c != first) diff++;
            for (int k = 0; k < 4; k++){ if (p[k] < mn[k]) mn[k] = p[k]; if (p[k] > mx[k]) mx[k] = p[k]; }
        }
    fprintf(stderr, "  [mini]%-16s err=0x%x px(0,0)=(%u,%u,%u,%u) px(c)=(%u,%u,%u,%u)"
                    " min=(%u,%u,%u,%u) max=(%u,%u,%u,%u) diff_from_px00=%lu/%lu mean=(%.1f,%.1f,%.1f)\n",
            tag, (unsigned)er, c0[0],c0[1],c0[2],c0[3], cc[0],cc[1],cc[2],cc[3],
            mn[0],mn[1],mn[2],mn[3], mx[0],mx[1],mx[2],mx[3], diff, n,
            n?(double)sum[0]/n:0.0, n?(double)sum[1]/n:0.0, n?(double)sum[2]/n:0.0);
    free(px);
}

static void mini_probe(const TVert *tv, unsigned nverts, unsigned prim)
{
    unsigned id = g_cur_rt;
    if (!id || id >= GL_MAXTEX || !g_tex[id].used) return;
    unsigned w = g_tex[id].w, h = g_tex[id].h;
    GLint vp[4] = {0,0,0,0}, cmask[4] = {0,0,0,0}, dmask = 0, dfunc = 0, prog = 0;
    GLfloat drange[2] = {0,0};
    glGetIntegerv(GL_VIEWPORT, vp); glGetIntegerv(GL_COLOR_WRITEMASK, cmask);
    glGetIntegerv(GL_DEPTH_WRITEMASK, &dmask); glGetIntegerv(GL_DEPTH_FUNC, &dfunc);
    glGetFloatv(GL_DEPTH_RANGE, drange); glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    fprintf(stderr, "  [mini] state: depth=%d blend=%d cull=%d stencil=%d scissor=%d dither=%d"
                    " colormask=%d,%d,%d,%d depthmask=%d depthfunc=0x%x depthrange=[%.3f..%.3f]"
                    " viewport=%d,%d %dx%d program=%d isprog_tv=%d rt=%u fbo=%ux%u\n",
            glIsEnabled(GL_DEPTH_TEST), glIsEnabled(GL_BLEND), glIsEnabled(GL_CULL_FACE),
            glIsEnabled(GL_STENCIL_TEST), glIsEnabled(GL_SCISSOR_TEST), glIsEnabled(GL_DITHER),
            cmask[0],cmask[1],cmask[2],cmask[3], dmask, (unsigned)dfunc,
            (double)drange[0], (double)drange[1], vp[0],vp[1],vp[2],vp[3],
            prog, glIsProgram(g_prog_tv) ? 1 : 0, id, w, h);
    (void)glGetError();

    /* 1: clear to magenta on this FBO */
    glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glViewport(0,0,(GLsizei)w,(GLsizei)h);
    glClearColor(1.f,0.f,1.f,1.f); glClearDepthf(1.f); glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    mini_pixels("1.clear-magenta", w, h);

    /* 2: full-screen triangle, static data, same program */
    TVert ft[3];
    memset(ft, 0, sizeof ft);
    ft[0].x=-1; ft[0].y=-1; ft[0].z=0.f; ft[0].w=1; ft[0].r=0; ft[0].g=1; ft[0].b=0; ft[0].a=1;
    ft[1].x= 3; ft[1].y=-1; ft[1].z=0.f; ft[1].w=1; ft[1].r=0; ft[1].g=1; ft[1].b=0; ft[1].a=1;
    ft[2].x=-1; ft[2].y= 3; ft[2].z=0.f; ft[2].w=1; ft[2].r=0; ft[2].g=1; ft[2].b=0; ft[2].a=1;
    glUseProgram(g_prog_tv);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof ft, ft, GL_STREAM_DRAW);
    /* attribs were set up by metal_draw_tv for the guest array with the same
     * stride/layout, so only the buffer contents change */
    glUniform1i(g_u_tv.hastex, 0); glUniform1i(g_u_tv.atest, 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    mini_pixels("2.static-triangle", w, h);

    /* 3: clear again, then the guest vertices exactly as the caller has them */
    glClearColor(1.f,0.f,1.f,1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    mini_pixels("3.reclear", w, h);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(nverts * sizeof(TVert)), tv, GL_STREAM_DRAW);
    GLenum mode; int n = prim_to_gl(prim, &mode, nverts);
    glDrawArrays(mode, 0, n);
    mini_pixels("4.guest-draw", w, h);
    {   /* what does vertex 0 actually carry, and what would the FS output? */
        fprintf(stderr, "  [mini] v0 pos=(%.4f %.4f %.4f %.4f) col=(%.4f %.4f %.4f %.4f)"
                        " hastex=%d atest=0 aref=%.3f\n",
                (double)tv[0].x, (double)tv[0].y, (double)tv[0].z, (double)tv[0].w,
                (double)tv[0].r, (double)tv[0].g, (double)tv[0].b, (double)tv[0].a,
                gl_tex_of(0) ? 1 : 0, (double)g_alpha_ref);
    }
    (void)glGetError();
}

void metal_draw_tv(const TVert *tv, unsigned nverts, unsigned prim, unsigned tex)
{
    ensure_init();
    if (!g_gl_ok || !tv || nverts < 2u || nverts > 262144u) return;
    if (g_cur_rt) {
        /* draw into the bound RT fbo, re-bound here so no other GL work
         * (texture upload, readback) can have redirected the pass */
        metal_bind_rt(g_cur_rt);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    }
    GLenum mode; int n = prim_to_gl(prim, &mode, nverts);
    if (n < 1) return;

    glUseProgram(g_prog_tv);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    /* TVert is 112 bytes: pos(4f) col(4f) spec(4f) t[4][4] */
    const GLsizei stride = (GLsizei)sizeof(TVert);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(nverts * sizeof(TVert)), tv, GL_STREAM_DRAW);
    glEnableVertexAttribArray((GLuint)g_u_tv.pos);
    glVertexAttribPointer((GLuint)g_u_tv.pos, 4, GL_FLOAT, GL_FALSE, stride,
                          (const void *)offsetof(TVert, x));
    glEnableVertexAttribArray((GLuint)g_u_tv.col);
    glVertexAttribPointer((GLuint)g_u_tv.col, 4, GL_FLOAT, GL_FALSE, stride,
                          (const void *)offsetof(TVert, r));
    glEnableVertexAttribArray((GLuint)g_u_tv.t0);
    glVertexAttribPointer((GLuint)g_u_tv.t0, 4, GL_FLOAT, GL_FALSE, stride,
                          (const void *)offsetof(TVert, t));

    GLuint gt = gl_tex_of(tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gt);
    glUniform1i(g_u_tv.tex, 0);
    glUniform1i(g_u_tv.hastex, gt ? 1 : 0);
    /* texture projection for stage 0 (com.c texproj_push: 0 plain, 1 xy/z, 2 xy/w) */
    int tp = (int)(g_texproj[0] / 16.0f);
    glUniform1i(g_u_tv.tp, tp);
    int atest = (g_alpha_ref > 0.f) ? 1 : 0;
    glUniform1i(g_u_tv.atest, gl_env_on("GLNOALPHATEST") ? 0 : atest);
    glUniform1f(g_u_tv.aref, g_alpha_ref);
    /* V flip: measured correct ON (default).  With the upload flip in
     * upload_rgba32() this puts the art upright and makes the renderer's own
     * glyph quads read their atlas the right way round ("Initializing..."
     * renders legibly); GLVFLIP=0 shows the opposite choice for A/B. */
    { static int vf = -1;
      if (vf < 0) vf = gl_env_on("GLVFLIP") ? 0 : 1;   /* GLVFLIP=1 disables */
      glUniform1i(g_u_tv.vflip, vf); }
    if (gt){
        int mn = (int)(g_smp[0] & 3u), mg = (int)((g_smp[0] >> 2) & 3u);
        int au = (int)((g_smp[0] >> 6) & 7u), av = (int)((g_smp[0] >> 9) & 7u);
        GLint wrap_s = (au == 1) ? GL_REPEAT : (au == 2) ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE;
        GLint wrap_t = (av == 1) ? GL_REPEAT : (av == 2) ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (mn == 1) ? GL_NEAREST : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (mg == 1) ? GL_NEAREST : GL_LINEAR);
    }
    apply_blend(); apply_depth(); apply_cull();

    /* t_958b2604: one-shot staged experiment on the live RT (GLMINI=1) */
    { static int mini = -1;
      if (mini < 0) mini = gl_env_on("GLMINI") ? 1 : 0;
      if (mini && g_cur_rt && !g_mini_done){ g_mini_done = 1; mini_probe(tv, nverts, prim); } }

    /* GLRTDBG=1: why a draw into an offscreen target leaves it untouched --
     * framebuffer completeness, viewport, scissor, GL error and the vertices. */
    { static int rb = -1;
      if (rb < 0) rb = gl_env_on("GLRTDBG") ? 1 : 0;
      if (rb && g_cur_rt){
          static int nrb = 0;
          if (nrb < 8){ nrb++;
              GLint vp[4] = {0,0,0,0}; glGetIntegerv(GL_VIEWPORT, vp);
              GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
              GLint att = -1;
              glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                                    GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &att);
              GLenum er = glGetError();
              GLint dbuf = 0, aen = -1, bufsz = -1;
              glGetIntegerv(0x8825 /* GL_DRAW_BUFFER0 */, &dbuf);
              if (g_u_tv.pos >= 0)
                  glGetVertexAttribiv((GLuint)g_u_tv.pos, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &aen);
              glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &bufsz);
              float x0=1e30f,x1=-1e30f,y0=1e30f,y1=-1e30f; long nan=0, beh=0;
              for (unsigned i2 = 0; i2 < nverts; i2++){
                  float w = tv[i2].w;
                  if (!(tv[i2].x == tv[i2].x) || !(w == w)){ nan++; continue; }
                  if (w <= 0.f){ beh++; continue; }
                  float X = tv[i2].x/w, Y = tv[i2].y/w;
                  if (X<x0) x0=X; if (X>x1) x1=X; if (Y<y0) y0=Y; if (Y>y1) y1=Y;
              }
              fprintf(stderr, "  [glrt] draw#%d rt=%u n=%u prim=%u fbo=0x%x viewport=%d,%d %dx%d"
                              " scissor=%d err=0x%x ndc=[%.3f..%.3f]x[%.3f..%.3f] beh=%ld nan=%ld"
                              " attached=%d gtex.gl=%u used=%d isrt=%d %ux%u"
                              " drawbuf=0x%x posloc=%d posenabled=%d vbo=%d"
                              " first=(%.4f %.4f %.4f %.4f)\n",
                      nrb, g_cur_rt, nverts, prim, (unsigned)st, vp[0], vp[1], vp[2], vp[3],
                      glIsEnabled(GL_SCISSOR_TEST) ? 1 : 0, (unsigned)er,
                      (double)x0,(double)x1,(double)y0,(double)y1, beh, nan,
                      (int)att, g_tex[g_cur_rt].gl, g_tex[g_cur_rt].used, g_tex[g_cur_rt].rt,
                      g_tex[g_cur_rt].w, g_tex[g_cur_rt].h,
                      (unsigned)dbuf, (int)g_u_tv.pos, (int)aen, (int)bufsz,
                      (double)tv[0].x, (double)tv[0].y, (double)tv[0].z, (double)tv[0].w);
              { GLenum er2 = glGetError(); if (er2) fprintf(stderr, "  [glrt]   err after = 0x%x\n", (unsigned)er2); }
              /* GLRTFORCE=1: strip every state that could reject a fragment,
               * to separate "state rejects the fragments" from "the draw
               * itself produces none" */
              if (gl_env_on("GLRTFORCE")){
                  glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE);
                  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
              }
          } } }

    /* DRAWSEQ=<frame#>: one line per draw of that frame with the FINAL
     * clip-space extent of the vertices (after the CPU vertex path), the
     * render target, the depth and blend keys.  This is the evidence for
     * "who is on screen": a draw whose NDC box is outside [-1,1] cannot
     * produce a pixel no matter what the UI does, and a draw into rt!=0
     * never reaches the back buffer.  Off by default (one cached getenv). */
    { static long ds_f = -2;
      if (ds_f == -2){ const char *e = getenv("DRAWSEQ"); ds_f = (e && *e) ? atol(e) : -1; }
      if (ds_f >= 0 && ds_f == (long)g_frames + 1){
          float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f,
                z0 = 1e30f, z1 = -1e30f, w0 = 1e30f, w1 = -1e30f;
          long behind = 0, nan = 0;
          for (unsigned i = 0; i < nverts; i++){
              float w = tv[i].w;
              if (w < w0) w0 = w;
              if (w > w1) w1 = w;
              if (!(tv[i].x == tv[i].x)){ nan++; continue; }
              float X = (w != 0.f) ? tv[i].x / w : tv[i].x;
              float Y = (w != 0.f) ? tv[i].y / w : tv[i].y;
              float Z = (w != 0.f) ? tv[i].z / w : tv[i].z;
              if (w <= 0.f) behind++;
              if (X < x0) x0 = X; if (X > x1) x1 = X;
              if (Y < y0) y0 = Y; if (Y > y1) y1 = Y;
              if (Z < z0) z0 = Z; if (Z > z1) z1 = Z;
          }
          fprintf(stderr, "  [drawseq] #%ld pt=%u n=%u tex=%u rt=%u zmode=0x%x blend=0x%x"
                          " ndc=[%.3f..%.3f]x[%.3f..%.3f] z=[%.3f..%.3f] w=[%.3f..%.3f]"
                          " behind=%ld nan=%ld%s\n",
                  g_draws_since_present + 1, prim, nverts, tex, g_cur_rt,
                  g_depth_mode, g_blend_key,
                  x0, x1, y0, y1, z0, z1, w0, w1, behind, nan,
                  (x1 < -1.f || x0 > 1.f || y1 < -1.f || y0 > 1.f) ? "  OFFSCREEN" : "");
      } }

    glDrawArrays(mode, 0, n);
    { static int rb2 = -1;
      if (rb2 < 0) rb2 = gl_env_on("GLRTDBG") ? 1 : 0;
      if (rb2 && g_cur_rt){
          static int n2 = 0;
          if (n2 < 4){ n2++;
              /* whole-target stats right after the draw, with the same
               * function RTDUMP uses, so "the RT is one colour" and "the draw
               * wrote nothing" are separated by evidence and not by inference */
              unsigned w2 = g_tex[g_cur_rt].w, h2 = g_tex[g_cur_rt].h;
              unsigned char *px = (w2 && h2) ? malloc((size_t)w2 * h2 * 4u) : 0;
              if (px){
                  char tg[64];
                  snprintf(tg, sizeof tg, "postdraw#%d rt%u", n2, g_cur_rt);
                  glPixelStorei(GL_PACK_ALIGNMENT, 1);
                  glReadBuffer(GL_COLOR_ATTACHMENT0);
                  glReadPixels(0, 0, (GLsizei)w2, (GLsizei)h2, GL_RGBA, GL_UNSIGNED_BYTE, px);
                  fprintf(stderr, "  [glrt]   %s err=0x%x ", tg, (unsigned)glGetError());
                  frame_stats(px, w2, h2, tg);
                  free(px);
              }
          } } }
    glDisableVertexAttribArray((GLuint)g_u_tv.pos);
    glDisableVertexAttribArray((GLuint)g_u_tv.col);
    glDisableVertexAttribArray((GLuint)g_u_tv.t0);

    { long add = (mode == GL_TRIANGLES) ? n / 3 : (mode == GL_TRIANGLE_STRIP || mode == GL_TRIANGLE_FAN) ? (n > 2 ? n - 2 : 0) : 0;
      g_tris += add; g_tris_frame += add; }
    g_draws_since_present++;
    if (gl_env_on("GLLOG") && g_draws_since_present < 40){
        fprintf(stderr, "  [gldraw] #%ld n=%d prim=%u mode=%u tex=%u(gl %u) first=(%.4g %.4g %.4g %.4g)"
                        " col=(%.4g %.4g %.4g %.4g) uv=(%.4g %.4g)\n",
                g_draws_since_present, n, prim, (unsigned)mode, tex, gt,
                tv[0].x, tv[0].y, tv[0].z, tv[0].w, tv[0].r, tv[0].g, tv[0].b, tv[0].a,
                tv[0].t[0][0], tv[0].t[0][1]);
    }
}

/* The composite of the scene target is a draw WE synthesise in com.c (the
 * guest's own blit arrives with tex=0), so it must not inherit the guest's
 * depth/blend state: it is a full-screen copy, and a depth function inherited
 * from the UI pass (LEQUAL against a depth buffer the UI already wrote) rejects
 * every fragment -- measured t_958b2604: the composite ran with tex=rt27 bound
 * and the back buffer stayed byte-identical to the frame before it. */
void metal_draw_tv_blit(const TVert *tv, unsigned n, unsigned prim, unsigned tex)
{
    unsigned dz = g_depth_mode, bl = g_blend_key;
    /* keep COLORWRITEENABLE (bits 14-17 of the key) and only drop blending:
     * apply_blend() derives glColorMask FROM this key, so zeroing it made the
     * blit write nothing (glColorMask(0,0,0,0)) -- measured t_958b2604: the
     * composite ran with the right clip-space triangle and the back buffer
     * stayed byte-identical. */
    g_depth_mode = 0u; g_blend_key = (bl & 0x3C000u) | 0x3C000u;
    metal_draw_tv(tv, n, prim, tex);
    g_depth_mode = dz; g_blend_key = bl;
}

/* Raw vertices (GPU vertex shader path): this build has no MSL/GPU shader
 * translator, so it declines and com.c runs its CPU path instead. */
int metal_draw_raw(const void *v, unsigned n, unsigned stride, unsigned a,
                   unsigned b, int c, const float *m, unsigned d)
{   (void)v;(void)n;(void)stride;(void)a;(void)b;(void)c;(void)m;(void)d; return 0; }
int metal_draw_ix(unsigned vbo, unsigned stride, unsigned ibo, unsigned isz, unsigned n,
                  int base, unsigned tex, int gid, const float *m, unsigned nk, unsigned long long gh)
{   (void)vbo;(void)stride;(void)ibo;(void)isz;(void)n;(void)base;(void)tex;(void)gid;
    (void)m;(void)nk;(void)gh; return 0; }

/* ------------------------------------------------ widescreen (NFSU2 bits) -- */
double ws_render_factor(void){ return 1.0; }
double ws_max_pixels(void){ return 0.0; }
float  ws_persp_x(void){ return 1.0f; }
float  ws_persp_y(void){ return 1.0f; }
float  ws_ui_x(void){ return 1.0f; }
float  ws_ui_y(void){ return 1.0f; }
void   ws_report(void){ }
int    ws_set_fov_scale(const char *mode){ (void)mode; return 0; }
void   ws_set_mapping(float k){ (void)k; }
int    ws_fill_target(void){ return 0; }
int    ws_take_border_quad(void){ return 0; }

/* ------------------------------------------------------------- self test -- */
#ifdef BFH_GL_SELFTEST
/* Step 1 of the card: prove "open a GL context offscreen, clear, read back,
 * write a PNG" BEFORE any D3D9 translation.  Run:
 *   gcc -DBFH_GL_SELFTEST -o /tmp/gltest bfh_gl.c -lEGL -lGLESv2 -lz -lm
 *   /tmp/gltest out.png
 */
int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "/tmp/gltest.png";
    g_bw = 640; g_bh = 360;
    ensure_init();
    if (!g_gl_ok){ fprintf(stderr, "SELFTEST FAIL: no GL\n"); return 1; }
    clear_now(0xff204080u, 1u, 1.f, 0.f);           /* a known blue-ish */
    {   /* one triangle, known vertices, no texture: this exercises the same
         * path metal_draw_tv uses (clip-space TVert -> glDrawArrays) */
        TVert v[3];
        memset(v, 0, sizeof v);
        float xs[3] = {-0.6f, 0.6f, 0.0f}, ys[3] = {0.6f, 0.6f, -0.6f};
        float cs[3][4] = {{1,0,0,1},{0,1,0,1},{0,0,1,1}};
        for (int i = 0; i < 3; i++){
            v[i].x = xs[i]; v[i].y = ys[i]; v[i].z = 0.f; v[i].w = 1.f;
            v[i].r = cs[i][0]; v[i].g = cs[i][1]; v[i].b = cs[i][2]; v[i].a = cs[i][3];
            for (int s = 0; s < 4; s++){ v[i].t[s][0] = v[i].t[s][1] = 0.f;
                                         v[i].t[s][2] = 0.f; v[i].t[s][3] = 1.f; }
        }
        metal_draw_tv(v, 3, 4, 0);
    }
    glFinish();
    unsigned w = g_fw, h = g_fh;
    unsigned char *px = malloc((size_t)w * h * 4u);
    glReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    frame_stats(px, w, h, "selftest");
    int ok = png_dump(out, px, (int)w, (int)h, 1);
    fprintf(stderr, "SELFTEST %s -> %s (%ux%u)\n", ok ? "PASS" : "FAIL(png)", out, w, h);
    free(px);
    return ok ? 0 : 1;
}
#endif
