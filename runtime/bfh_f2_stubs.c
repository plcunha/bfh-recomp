/* BFH F2: the NFSU2 subsystems that hang off Present() and off the texture
 * path do not exist in this harness.
 *
 * bfh-runtime links the D3D9/COM/win32 layers (plus bfh_metal_stubs.c, which
 * does the same job for the Metal back end).  The NFSU2-only extras -
 * watchdog, Discord presence, texture replacement, perflog, the HFR clock -
 * are not compiled here.  With the linker's --unresolved-symbols=ignore-all an
 * undefined *call* is NOT an error: it becomes a jump to whatever follows the
 * previous PLT entry.  Measured: the frame's Present handler called
 * watchdog_on_present() (com.c) and the host died with SIGSEGV addr=nil,
 * segment right after the fwrite@plt slot - i.e. "call into padding".
 *
 * Everything below is deliberately inert.  The F2 gate is the renderer's own
 * path (CreateDevice -> BeginScene -> ... -> CreateAdditionalSwapChain ->
 * Present); none of these subsystems contributes to it.  Real versions live in
 * the NFSU2 build; when BFH gets its own audio/UI layers they replace this
 * file, not the other way round.
 */
#include <stdint.h>

/* --- perflog (perflog.h): disabled, so com.c's hook is dead code ---------- */
int g_perflog = 0;
void perflog_guest_frame(void){ }

/* --- watchdog (watchdog.c): no watchdog thread in this harness ------------ */
void watchdog_on_present(void){ }

/* --- discord.c: no presence thread --------------------------------------- */
void discord_on_present(void){ }
void discord_shutdown(void){ }

/* --- texrep (texrep.h): no texture replacement --------------------------- */
void texrep_frame(void){ }
void texrep_report(void){ }
void texrep_set_shown(int on){ (void)on; }
int  texrep_status(void){ return 0; }
void texrep_surface_written(unsigned mid){ (void)mid; }
void texrep_released(unsigned mid){ (void)mid; }
void texrep_created(unsigned id, unsigned w, unsigned h, unsigned lv,
                    unsigned fmt, unsigned usage, unsigned pool){
    (void)id; (void)w; (void)h; (void)lv; (void)fmt; (void)usage; (void)pool;
}
void texrep_uploaded(unsigned id, unsigned level, const void *p,
                     unsigned pitch, unsigned rows){
    (void)id; (void)level; (void)p; (void)pitch; (void)rows;
}

/* --- HFR clock hooks (framerate.c) ---------------------------------------
 * framerate.c is macOS-only (clock_gettime_nsec_np/CLOCK_UPTIME_RAW) and is
 * not part of this link; vclock_tick() and the pacer ask it for the frame
 * budget.  60 Hz fixed budget, no acceleration, pacer never sleeps. */
int      hfr_fast(void){ return 0; }
uint64_t hfr_fast_frame_us(void){ return 16667u; }
uint64_t hfr_vclock_floor_us(void){ return 0u; }
uint64_t hfr_paced_sleep_us(void){ return 0u; }
int      hfr_display_live(void){ return 0; }
int      hfr_mode_off(void){ return 1; }
double   hfr_sim_ms(void){ return 0.0; }
double   hfr_race_start_ms(void){ return -1.0; }
void     hfr_set_display_hz(int hz){ (void)hz; }
void     hfr_io_begin(void){ }
void     hfr_io_end(void){ }
void     hfr_rain_update(void *c){ (void)c; }
void     hfr_after_present(void){ }
