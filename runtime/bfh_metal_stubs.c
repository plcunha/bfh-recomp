/* BFH: the Metal back end (metal.m) and NFSU2's widescreen.c do not exist in
 * this build.  com.c is the shared D3D9 HLE and calls into them; with the
 * linker's --unresolved-symbols=ignore-all an undefined call is a jump to
 * address 0, which is how the renderer used to die inside CreateDevice
 * (metal_set_game_size) and Present (metal_present).
 *
 * Everything here is deliberately inert: the D3D9 HLE records the state and
 * this file only counts what the renderer asks for, so the boot can be traced
 * to Present without a GPU back end.  metal_available() stays 0: com.c skips
 * the back-end-only work (resize, z surfaces, HD marks) when it is 0. */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int verbose(void){ static int v = -1; if (v < 0) v = getenv("METALLOG") != 0; return v; }
#define NOTE(...) do { if (verbose()) fprintf(stderr, "[metal] " __VA_ARGS__); } while (0)

int  metal_available(void){ return 0; }
int  metal_window_ready(void){ return 0; }

/* --- frame/present: the gate of the F2 phase ----------------------------- */
void metal_begin_frame(void){ }
void metal_present(void){
    static unsigned long n = 0;
    n++;
    if (n <= 5 || !(n & 63)) fprintf(stderr, "  [present] frame %lu (device present #%lu)\n", n, n);
}
void metal_request_quit(void){ }
void metal_request_dump(long f, const char *l){ (void)f; (void)l; }
void metal_request_click(double x, double y){ (void)x; (void)y; }
long metal_frames(void){ return 0; }
long metal_frames_dropped(void){ return 0; }

/* --- view / sizing ------------------------------------------------------- */
void metal_view_size(unsigned *w, unsigned *h){ if (w) *w = 1920u; if (h) *h = 1080u; }
void metal_set_game_size(unsigned w, unsigned h){ NOTE("game size %ux%u\n", w, h); }
void metal_game_size(unsigned *w, unsigned *h){ if (w) *w = 1920u; if (h) *h = 1080u; }
void metal_native_size(unsigned w, unsigned h, unsigned *ow, unsigned *oh){
    if (ow) *ow = w; if (oh) *oh = h; }
void metal_want_size(unsigned w, unsigned h){ (void)w; (void)h; }
void metal_resize(unsigned w, unsigned h){ (void)w; (void)h; }
void metal_set_ui_aspect(float x, float y){ (void)x; (void)y; }
void metal_set_ui_clip(int on, float a, float b, float c, float d){ (void)on;(void)a;(void)b;(void)c;(void)d; }

/* --- render state: the HLE already keeps this (com.c's g_rs) -------------- */
void metal_set_blend(unsigned key, float alpha_ref){ (void)key; (void)alpha_ref; }
void metal_set_blendcolor(unsigned argb){ (void)argb; }
void metal_set_cull(unsigned m){ (void)m; }
void metal_set_depth(unsigned m){ (void)m; }
void metal_set_fog(unsigned a, unsigned b){ (void)a; (void)b; }
void metal_set_clear_color(unsigned argb){ (void)argb; }
void metal_set_samplers(const unsigned k[4]){ (void)k; }
void metal_set_stage_tex(unsigned a, unsigned b, unsigned c){ (void)a;(void)b;(void)c; }
void metal_set_texproj(const float k[4]){ (void)k; }
void metal_set_render_target(unsigned texid){ (void)texid; }
void metal_set_zsurf(unsigned z){ (void)z; }
void metal_reset_rts(void){ }
void metal_z_forget(unsigned z){ (void)z; }
void metal_set_bb_samples(unsigned n){ (void)n; }
void metal_clear_target(unsigned c){ (void)c; }
void metal_clear_target_ex(unsigned c, unsigned d, float f){ (void)c;(void)d;(void)f; }
void metal_fill_mouse(unsigned char *dst, unsigned n){ if (dst && n) memset(dst, 0, n); }
void metal_get_cursor(int *x, int *y){ if (x) *x = 320; if (y) *y = 240; }
void metal_blit_rect(unsigned a, unsigned b, const int *r){ (void)a;(void)b;(void)r; }
void metal_mirror_forget(uint32_t t){ (void)t; }
int  metal_mirror(uint32_t a, uint32_t b, const void *p, uint32_t n, unsigned e, uint32_t *o, uint32_t *q){
    (void)a;(void)b;(void)p;(void)n;(void)e; if (o) *o = 0; if (q) *q = 0; return 0; }

/* --- shaders ------------------------------------------------------------- */
void metal_register_vs(int id, const char *msl){ (void)id; (void)msl; }
void metal_register_ps(int id, const char *msl){ (void)id; (void)msl; }
int  metal_vs_ready(int id){ (void)id; return 0; }
void metal_set_ps(int id, const float *c){ (void)id; (void)c; }
void metal_hd_mark_road(unsigned tid, unsigned w, unsigned h){ (void)tid;(void)w;(void)h; }
void metal_hd_vs_info(int a, int b){ (void)a;(void)b; }
void metal_miplevel_report(void){ }

/* --- textures ------------------------------------------------------------ */
unsigned metal_create_texture(unsigned w, unsigned h, unsigned f){ (void)w;(void)h;(void)f; return 0; }
unsigned metal_create_texture_ex(unsigned w, unsigned h, unsigned lv, unsigned f, unsigned rt){
    (void)w;(void)h;(void)lv;(void)f;(void)rt; return 0; }
unsigned metal_create_texture_cube(unsigned w, unsigned f, unsigned lv, unsigned n){
    (void)w;(void)f;(void)lv;(void)n; return 0; }
void metal_free_texture(unsigned id){ (void)id; }
void metal_upload_texture(unsigned a, unsigned b, unsigned c, const void *p, unsigned d, unsigned e){
    (void)a;(void)b;(void)c;(void)p;(void)d;(void)e; }
void metal_upload_texture_face(unsigned a, unsigned face, unsigned lv, const void *p,
                               unsigned c, unsigned d, unsigned e, unsigned f){
    (void)a;(void)face;(void)lv;(void)p;(void)c;(void)d;(void)e;(void)f; }
int  metal_read_texture(unsigned id, void *dst, unsigned a, unsigned b){ (void)id;(void)dst;(void)a;(void)b; return 0; }
void metal_tex_size(unsigned id, unsigned *w, unsigned *h){ (void)id; if (w) *w = 0; if (h) *h = 0; }
unsigned metal_level_pitch(unsigned w, unsigned level, unsigned d3dfmt){
    (void)level; (void)d3dfmt; return w ? w * 4u : 0u; }
unsigned metal_level_rows(unsigned h, unsigned level, unsigned d3dfmt){
    (void)level; (void)d3dfmt; return h; }
int  metal_tex_is_cube(unsigned id){ (void)id; return 0; }
long metal_tex_created(void){ return 0; }
unsigned long metal_tex_released(void){ return 0ul; }
long metal_tex_uploaded(void){ return 0; }
long metal_tris(void){ return 0; }
void metal_raw_overflow(unsigned *n, unsigned *kb){ if (n) *n = 0; if (kb) *kb = 0; }
void metal_pool_cpu(const uint8_t **p, unsigned *n){ if (p) *p = 0; if (n) *n = 0; }

/* --- draws: the CPU path in com.c does the real work in this build ------- */
int metal_draw_raw(const void *v, unsigned n, unsigned stride, unsigned a,
                   unsigned b, int c, const float *m, unsigned d){
    (void)v;(void)n;(void)stride;(void)a;(void)b;(void)c;(void)m;(void)d; return 0; }
int metal_draw_ix(unsigned vbo, unsigned stride, unsigned ibo, unsigned isz, unsigned n,
                  int base, unsigned tex, int gid, const float *m, unsigned nk, unsigned long long gh){
    (void)vbo;(void)stride;(void)ibo;(void)isz;(void)n;(void)base;(void)tex;(void)gid;
    (void)m;(void)nk;(void)gh; return 0; }
void metal_draw_tv(const void *v, unsigned n, unsigned stride, unsigned tex){
    (void)v;(void)n;(void)stride;(void)tex; }

/* --- NFSU2 widescreen.c ------------------------------------------------- */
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
