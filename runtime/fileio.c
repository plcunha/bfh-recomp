/* Guest file I/O -> POSIX.  Maps Windows paths to the game folder and
 * resolves them case-insensitively.                                    */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <time.h>
#include <execinfo.h>
static uint64_t now_ns_io(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts);
    return (uint64_t)ts.tv_sec*1000000000ull + (uint64_t)ts.tv_nsec;
}

void mem_commit(uint32_t,uint32_t);

static char g_root[1024] = ".";
static char g_cwd_rel[512] = "";           /* current directory inside the game */
uint64_t g_file_open=0, g_file_fail=0, g_file_read=0, g_bytes_read=0;
uint64_t g_overlapped_reads=0;
static int g_empty_next = 0;

void fileio_set_root(const char *exe_path){
    strncpy(g_root, exe_path, sizeof g_root - 1);
    char *slash = strrchr(g_root, '/');
    if (slash) *slash = 0; else strcpy(g_root, ".");
    fprintf(stderr,"file: game root folder = %s\n", g_root);
}

/* Turn a Windows path into a real path.
 *   "C:\\NFSU2\\TRACKS\\X.BUN" | "TRACKS\\X.BUN" | ".\\X" -> <root>/TRACKS/X.BUN
 * The virtual game folder is "C:\\NFSU2", so that prefix is dropped.
 * Components are resolved case-insensitively.                          */
/* For opens meant for writing, create the missing parent folders (on Windows
 * the game creates them separately; here the whole path must be ready). */
static void mkparents(const char *path){
    char tmp[1024]; snprintf(tmp, sizeof tmp, "%s", path);
    for (char *q = tmp + 1; *q; q++){
        if (*q != '/') continue;
        *q = 0; mkdir(tmp, 0755); *q = '/';
    }
}

/* Drop "." and empty components and resolve ".." lexically, never above the
 * root: "..\\..\\x" must not reach outside the game folder (or the save
 * overlay), whatever the guest asks for. */
static void rel_normalize(char *rel){
    char tmp[1024]; snprintf(tmp, sizeof tmp, "%s", rel);
    size_t k = 0; char *save = 0;
    for (char *tok = strtok_r(tmp, "/", &save); tok; tok = strtok_r(0, "/", &save)){
        if (!strcmp(tok, ".")) continue;
        if (!strcmp(tok, "..")){
            while (k > 0 && rel[k-1] != '/') k--;
            if (k > 0) k--;
            continue; }
        size_t l = strlen(tok);
        if (k + l + 2 > sizeof tmp) break;
        if (k) rel[k++] = '/';
        memcpy(rel + k, tok, l); k += l;
    }
    rel[k] = 0;
}

/* the guest path relative to the game folder, '/'-separated and normalized */
static void rel_of(const char *win, char *rel, size_t relsz){
    size_t k=0;
    const char *p = win;
    /* Long-path / device prefixes: SHGetFolderPathW legitimately hands out a
     * path the engine can prefix with "\\?\", and the profile code does
     * exactly that ("\\?\C:\...\Battlefield Heroes\General.con").  Left in,
     * the "?" became a directory component and the file could never be found. */
    if ((p[0]=='\\'||p[0]=='/') && (p[1]=='\\'||p[1]=='/') &&
        (p[2]=='?'||p[2]=='.') && (p[3]=='\\'||p[3]=='/')) p += 4;
    if (p[0] && p[1]==':') p += 2;                       /* drive letter   */
    while (*p=='\\' || *p=='/') p++;
    if (!strncasecmp(p,"NFSU2",5) && (p[5]=='\\'||p[5]=='/'||p[5]==0)){
        p += 5; while (*p=='\\'||*p=='/') p++;           /* virtual root   */
    }
    while (p[0]=='.' && (p[1]=='\\'||p[1]=='/')) p += 2;
    for (; *p && k<relsz-1; p++) rel[k++] = (*p=='\\') ? '/' : *p;
    rel[k]=0;
    rel_normalize(rel);
}
static int resolve_in(const char *root, const char *win, char *out, size_t outsz){
    char rel[1024];
    rel_of(win, rel, sizeof rel);
    if (!rel[0]){ snprintf(out,outsz,"%s",root); return 1; }

    snprintf(out, outsz, "%s/%s", root, rel);
    struct stat st;
    if (stat(out, &st)==0) return 1;

    /* component by component, case-insensitive */
    char cur[1024]; snprintf(cur, sizeof cur, "%s", root);
    char tmp[1024]; snprintf(tmp,sizeof tmp,"%s",rel);
    char *save=0; int missing=0;
    for (char *tok=strtok_r(tmp,"/",&save); tok; tok=strtok_r(0,"/",&save)){
        if (missing){ size_t l=strlen(cur); snprintf(cur+l,sizeof cur-l,"/%s",tok); continue; }
        /* Always use opendir+strcasecmp to resolve each component, because a
         * fast-path stat(3) on the lowercased token can match a WRONG-CASE
         * directory entry (e.g. "objects/" when the real dir is "Objects/")
         * that happens to exist alongside the correct one, and without the
         * case-insensitive scan the function follows the empty branch
         * (t_d4301fe5: 22 Objects/*_client/server.zip mounts fail because
         *  objects/ exists but Objects/ has the .zips). */
        char cand[1024]; int found=0;
        DIR *d = opendir(cur);
        if (d){ struct dirent *e;
            while ((e=readdir(d))){
                if (!strcasecmp(e->d_name, tok)){
                    snprintf(cand,sizeof cand,"%s/%s",cur,e->d_name);
                    found=1; break; } }
            closedir(d); }
        if (found) snprintf(cur,sizeof cur,"%s",cand);
        else { snprintf(cand,sizeof cand,"%s/%s",cur,tok);
               snprintf(cur,sizeof cur,"%s",cand); missing=1; }
    }
    snprintf(out,outsz,"%s",cur);
    return !missing;
}

/* --- write root (save overlay) ------------------------------------------
 * The game writes its saves and profiles into ITS OWN folder.  With the data
 * embedded inside the .app, writing there breaks the bundle's signature; the
 * saves would also be wiped when the app is updated.  If a write root is set:
 *   - write / create / delete always go to the write root,
 *   - reads look in the write root first, otherwise in the game root,
 *   - a directory listing is the union of both.
 * If it is not set (from a terminal, or a bundle with its data outside)
 * everything stays in the single root as before. */
static char g_wroot[1024] = "";
void fileio_set_write_root(const char *dir){
    if (!dir || !*dir){ g_wroot[0] = 0; return; }
    snprintf(g_wroot, sizeof g_wroot, "%s", dir);
    mkparents(g_wroot); mkdir(g_wroot, 0755);
    fprintf(stderr,"file: save folder = %s\n", g_wroot);
}
/* runtime/module.c: a file in the game folder itself (never the save
 * overlay), such as server.dll; 0 if it does not exist. */
int fileio_resolve_game(const char *win, char *out, size_t outsz){
    struct stat st;
    return resolve_in(g_root, win, out, outsz) && stat(out, &st) == 0 && S_ISREG(st.st_mode);
}
/* The save overlay holds what the game wrote (its profile folder) and the
 * runtime's own files, yet every read looked there first.  In the browser each
 * step of that is a round trip to the I/O worker and an OPFS call (a stat,
 * then a listing of the overlay root for the case-insensitive match): ~1.5 to
 * 2 ms per open with the guest lock held, and a race streams its track by
 * opening TRACKS\STREAM*.BUN again and again, from the game thread too, which
 * cost it 120 Hz slots.  So whether the overlay root has a folder of the game
 * root (TRACKS, CARS, ...; the runtime makes none of those there) is
 * remembered until the next write-side operation (write_allowed). */
static unsigned g_ov_gen = 1;
#define OVC_N 64
static struct { char name[64]; unsigned gen; signed char game_dir, in_ov; } g_ovc[OVC_N];
static int g_ovc_n;
static uint64_t g_ovc_skips;
static int overlay_cannot_have(const char *win){
    char rel[1024]; rel_of(win, rel, sizeof rel);
    char *sl = strchr(rel, '/');
    if (!sl) return 0;                                   /* a file at the top: always looked up */
    *sl = 0;
    if (!rel[0] || strlen(rel) >= sizeof g_ovc[0].name) return 0;
    int i;
    for (i = 0; i < g_ovc_n && strcasecmp(g_ovc[i].name, rel); i++) {}
    if (i == g_ovc_n){
        if (g_ovc_n == OVC_N) return 0;
        snprintf(g_ovc[i].name, sizeof g_ovc[i].name, "%s", rel);
        char p[1100]; struct stat st;
        snprintf(p, sizeof p, "%s/%s", g_root, rel);
        g_ovc[i].game_dir = stat(p, &st) == 0 && S_ISDIR(st.st_mode);   /* the game folder never changes */
        g_ovc[i].gen = 0; g_ovc_n++;
    }
    if (!g_ovc[i].game_dir) return 0;
    if (g_ovc[i].gen != g_ov_gen){
        char w[1100];
        g_ovc[i].in_ov = (signed char)resolve_in(g_wroot, rel, w, sizeof w);
        g_ovc[i].gen = g_ov_gen;
    }
    if (g_ovc[i].in_ov) return 0;
    g_ovc_skips++;
    return 1;
}
/* --- language pack (runtime/language.c) ---------------------------------
 * LANGPACKS/<language> in the game folder holds the files a language plays
 * with in place of the game folder's: a file there is read instead of the
 * game's file of the same path (case-insensitive), as long as the save
 * overlay has no copy of its own.  Its list is read once, so every other
 * open costs nothing more. */
static char g_lroot[1024];
struct lfile { char *key, *rel; };
struct flist { struct lfile *f; int n, cap; };        /* sorted by key: the path lower-cased */
static struct flist g_lp;
static int lfile_cmp(const void *a, const void *b){
    return strcmp(((const struct lfile *)a)->key, ((const struct lfile *)b)->key);
}
static void lpack_walk(struct flist *l, const char *dir, const char *rel){
    DIR *d = opendir(dir); if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))){
        if (e->d_name[0] == '.') continue;
        char p[1100], r[1024]; struct stat st;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        snprintf(r, sizeof r, "%s%s%s", rel, rel[0] ? "/" : "", e->d_name);
        if (stat(p, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)){ lpack_walk(l, p, r); continue; }
        if (!S_ISREG(st.st_mode)) continue;
        if (l->n == l->cap){
            l->cap = l->cap ? 2*l->cap : 64;
            struct lfile *nf = realloc(l->f, (size_t)l->cap * sizeof *l->f); if (!nf) break;
            l->f = nf;
        }
        l->f[l->n].rel = strdup(r); l->f[l->n].key = strdup(r);
        for (char *k = l->f[l->n].key; *k; k++) *k = (char)tolower((unsigned char)*k);
        l->n++;
    }
    closedir(d);
}
static const struct lfile *flist_find(const struct flist *l, const char *win){
    if (!l->n) return 0;
    char rel[1024]; rel_of(win, rel, sizeof rel);
    for (char *k = rel; *k; k++) *k = (char)tolower((unsigned char)*k);
    struct lfile key = { rel, 0 };
    return bsearch(&key, l->f, (size_t)l->n, sizeof *l->f, lfile_cmp);
}
/* -> how many files the pack has (0: none, or no such folder) */
int fileio_set_language_pack(const char *rel){
    if (!resolve_in(g_root, rel, g_lroot, sizeof g_lroot)) return 0;
    lpack_walk(&g_lp, g_lroot, "");
    qsort(g_lp.f, (size_t)g_lp.n, sizeof *g_lp.f, lfile_cmp);
    return g_lp.n;
}
static int lpack_resolve(const char *win, char *out, size_t outsz){
    const struct lfile *f = flist_find(&g_lp, win);
    if (!f) return 0;
    snprintf(out, outsz, "%s/%s", g_lroot, f->rel);
    return 1;
}

/* --- vinyl packs (tools/vinylpacks.py, runtime/vinylpacks.c) --------------
 * VINYLPACKS/<game path> in the game folder: what the game file gains, the
 * vinyls of the Japanese release in each car's VINYLS.BIN.  A pack is a
 * 32-byte header ('VPAK', version 1, base size, cut, head size, tail size,
 * 0, 0), the head, then the tail; the game reads head, the game file from
 * byte cut to its end, then tail, as one file.  Only for a game file of base
 * size bytes read from the game folder itself (not a copy in the save
 * overlay or a language pack).  Its list is read once, at the first look. */
#define VP_HDR 32u
static char g_vroot[1024];
static struct flist g_vp;
static int g_vp_walked;
static void vpack_walk(void){
    if (g_vp_walked) return;
    g_vp_walked = 1;
    if (!resolve_in(g_root, "VINYLPACKS", g_vroot, sizeof g_vroot)) return;
    lpack_walk(&g_vp, g_vroot, "");
    qsort(g_vp.f, (size_t)g_vp.n, sizeof *g_vp.f, lfile_cmp);
    if (g_vp.n) fprintf(stderr, "file: VINYLPACKS: %d files\n", g_vp.n);
}
/* runtime/vinylpacks.c: how many game files the vinyl packs add to */
int fileio_vinyl_packs(void){ vpack_walk(); return g_vp.n; }

/* --- mod packs (tools/modpacks.py, runtime/modpacks.c) ---------------------
 * MODPACKS/<game path> in the game folder: what community mods add to the
 * game, for every player alike.  A file the game folder does not have (a new
 * rim brand's CARS/WHEELS/GEOMETRY_<BRAND>.BIN) is read from there as the
 * game's own; one it has (CARS/WHEELS/TEXTURES.BIN) gains what the pack adds,
 * a pack as a vinyl pack's (vp_open).  MODPACKS/PARTS.BIN is the parts' list
 * (runtime/modpacks.c reads it).  Its list is read once, at the first look. */
static char g_mroot[1024];
static struct flist g_mp;
static int g_mp_walked;
/* A mod pack of a file whose header the game keeps in a memory file (CARS/WHEELS/TEXTURES.BIN in
 * GLOBAL/GlobalMemoryFile.bin) moves the file's own offsets: the game must read the header from the file, which only
 * the memory file's pack makes it do.  Such a pack says so (its header's 7th word, MP_NEEDS_MEMFILE) and is read
 * only once the memory file's pack was (vp_open). */
#define MP_NEEDS_MEMFILE 1u
#define MP_MEMFILE       "global/globalmemoryfile.bin"
static int g_mp_memfile;
static void mpack_walk(void){
    if (g_mp_walked) return;
    g_mp_walked = 1;
    if (!resolve_in(g_root, "MODPACKS", g_mroot, sizeof g_mroot)){ g_mroot[0] = 0; return; }
    lpack_walk(&g_mp, g_mroot, "");
    qsort(g_mp.f, (size_t)g_mp.n, sizeof *g_mp.f, lfile_cmp);
    if (g_mp.n) fprintf(stderr, "file: MODPACKS: %d files\n", g_mp.n);
}
/* runtime/modpacks.c: MODPACKS/<rel>'s host path; 0 if the mod packs have no such file */
int fileio_mod_pack(const char *rel, char *out, size_t outsz){
    mpack_walk();
    const struct lfile *e = flist_find(&g_mp, rel);
    if (!e) return 0;
    snprintf(out, outsz, "%s/%s", g_mroot, e->rel);
    return 1;
}
/* a game file that the game folder does not have, from the mod packs: 1 if they have it (out: its host path) */
static int mpack_resolve(const char *win, char *out, size_t outsz){
    mpack_walk();
    const struct lfile *e = flist_find(&g_mp, win);
    if (!e) return 0;
    snprintf(out, outsz, "%s/%s", g_mroot, e->rel);
    static int said;
    if (said++ < 8) fprintf(stderr, "  [file] %s: MODPACKS/%s\n", win, e->rel);
    return 1;
}
/* --- game archives: mods/<mod>/*.zip as mounted by ClientArchives.con -----
 * BF2's boot mounts the archives the mod's ClientArchives.con/ServerArchives.con
 * list (`fileManager.mountArchive <archive> <mountpoint>`), and after that
 * every game file may live inside one of them.  This recompiled engine reaches
 * its data through CreateFile/FindFirstFile, so the archives are made visible
 * at the same place the file layer already resolves: a name the game folder
 * does not have is looked up inside the mounted zip, extracted next to where
 * the engine expects it (so a later FindFirstFile over that folder lists it
 * like a real file) and handed back as the ordinary host path.
 *
 * Mount point -> guest prefix:  "Menu_server.zip Menu" in mods/bfheroes means
 *   mods/bfheroes/Menu/<entry>.   The archive itself is mods/bfheroes/<archive>.
 */
#include <zlib.h>

typedef struct { char zip[1024]; char prefix[512]; char moddir[300]; int root; } PMount;
static PMount g_pm[64];
static int g_pm_n = -1;                 /* -1: not read yet */
static unsigned char g_pm_said[64];

static void pm_add(const char *mod_rel, const char *arch, const char *mount, size_t mountlen){
    if (g_pm_n >= (int)(sizeof g_pm / sizeof g_pm[0])) return;
    char zip[1024], pre[512];
    snprintf(zip, sizeof zip, "%s/%s", mod_rel, arch);
    /* the mount point is a Windows-style path relative to the mod folder */
    size_t k = 0;
    for (size_t i = 0; i < mountlen && k + 1 < sizeof pre; i++)
        pre[k++] = (mount[i] == '\\') ? '/' : mount[i];
    pre[k] = 0;
    while (k && (pre[k-1] == '/' || pre[k-1] == ' ')) pre[--k] = 0;
    if (!pre[0]) return;
    char full[1200];
    snprintf(full, sizeof full, "%s/%s", mod_rel, pre);
    for (int i = 0; i < g_pm_n; i++)
        if (!strcmp(g_pm[i].prefix, full) && !strcmp(g_pm[i].zip, zip)) return;
    snprintf(g_pm[g_pm_n].zip, sizeof g_pm[g_pm_n].zip, "%s", zip);
    snprintf(g_pm[g_pm_n].prefix, sizeof g_pm[g_pm_n].prefix, "%s", full);
    g_pm_n++;
}
/* (card t_49baaf1c) PACKLEVEL=<nome>: monta Levels/<nome>/server.zip e
 * client.zip na RAIZ do VFS do mod ("mods/bfheroes"), que e' onde o proprio
 * engine procura o conteudo do nivel.
 *
 * MEDIDO (FMDBG, run R321S): o LevelManager::startLevel monta os dois zips com
 * prefixo "Levels/<nome>" ([mount] archive(0x805922) path="Levels/seaside_
 * skirmish/server.zip" prefix="Levels/seaside_skirmish"), mas o codigo que
 * consome o nivel pede os arquivos SEM esse prefixo:
 *     FileManager::exists("GameModes/gpm_tdm/16/GamePlayObjects.con")  -> 0
 *     FileManager::exists("StaticObjects.con")                         -> 0
 *     FileManager::exists("Levels/seaside_skirmish/StaticObjects.con") -> 1
 * Como o zip tem as entradas relativas a' raiz ("GameModes/...",
 * "Roads/..._compiled.mesh"), com o prefixo do nivel NADA do jogo e' achado: a
 * enumeracao de GameModes/<modo>/<N>/GamePlayObjects.con (laco em 0x5147a3..
 * 0x51485f) sai vazia, nenhum GamePlayObjects.con e' executado e NENHUMA
 * entidade do mundo (ControlPoint/SpawnPoint/ObjectSpawner/Kit/Soldier) e'
 * instanciada -- exatamente o sintoma do card.  Este mount na raiz faz o mesmo
 * zip responder pelos nomes que o engine usa. */
static void pm_add_root(const char *zip_rel){
    if (g_pm_n >= (int)(sizeof g_pm / sizeof g_pm[0])) return;
    char host[1400];
    snprintf(host, sizeof host, "%s/%s", g_root, zip_rel);
    struct stat st;
    if (stat(host, &st) != 0 || !S_ISREG(st.st_mode)) return;
    for (int i = 0; i < g_pm_n; i++)
        if (g_pm[i].root && !strcmp(g_pm[i].zip, zip_rel)) return;
    snprintf(g_pm[g_pm_n].zip, sizeof g_pm[g_pm_n].zip, "%s", zip_rel);
    g_pm[g_pm_n].prefix[0] = 0;
    /* (card t_698a6c10) o diretorio do MOD a que o zip pertence: tudo antes de
     * "/Levels/".  E' para la' que as entradas do nivel sao materializadas,
     * porque o FileManager do engine prefixa os nomes com ele. */
    {
        char lc[1200]; size_t k = 0;
        for (; zip_rel[k] && k + 1 < sizeof lc; k++)
            lc[k] = (zip_rel[k] >= 'A' && zip_rel[k] <= 'Z') ? (char)(zip_rel[k] + 32) : zip_rel[k];
        lc[k] = 0;
        char *lv = strstr(lc, "/levels/");
        size_t ml = lv ? (size_t)(lv - lc) : (size_t)0;
        if (ml >= sizeof g_pm[g_pm_n].moddir) ml = 0;
        memcpy(g_pm[g_pm_n].moddir, zip_rel, ml);
        g_pm[g_pm_n].moddir[ml] = 0;
    }
    g_pm[g_pm_n].root = 1;
    g_pm_n++;
}
static void pack_scan_one(const char *mod_rel, const char *fname){
    char f[1300];
    snprintf(f, sizeof f, "%s/%s", g_root, mod_rel);
    DIR *d = opendir(f);
    if (!d) return;
    /* the archives file, case-insensitively */
    char path[1400] = ""; struct dirent *e;
    while ((e = readdir(d)))
        if (!strcasecmp(e->d_name, fname)){ snprintf(path, sizeof path, "%s/%s", f, e->d_name); break; }
    closedir(d);
    if (!path[0]) return;
    FILE *fp = fopen(path, "rb");
    if (!fp) return;
    char line[1024];
    while (fgets(line, sizeof line, fp)){
        char *p = strstr(line, "mountArchive");
        if (!p) continue;
        p += strlen("mountArchive");
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        char arch[512]; size_t n = 0;
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && n + 1 < sizeof arch)
            arch[n++] = *p++;
        arch[n] = 0;
        while (*p == ' ' || *p == '\t') p++;
        size_t m = 0;
        while (p[m] && p[m] != '\r' && p[m] != '\n') m++;
        if (n && m) pm_add(mod_rel, arch, p, m);
    }
    fclose(fp);
}
static void pack_load(void){
    if (g_pm_n >= 0) return;
    g_pm_n = 0;
    char mods[1100];
    if (!resolve_in(g_root, "mods", mods, sizeof mods)) return;
    DIR *d = opendir(mods);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))){
        if (e->d_name[0] == '.') continue;
        char rel[512];
        snprintf(rel, sizeof rel, "mods/%s", e->d_name);
        pack_scan_one(rel, "ClientArchives.con");
        pack_scan_one(rel, "ServerArchives.con");
    }
    closedir(d);
    /* (card t_49baaf1c) o nivel corrente: os dois zips respondem na raiz */
    { const char *lv = getenv("PACKLEVEL");
      if (lv && *lv){
          char z[600];
          snprintf(z, sizeof z, "mods/bfheroes/Levels/%s/server.zip", lv); pm_add_root(z);
          snprintf(z, sizeof z, "mods/bfheroes/Levels/%s/client.zip", lv); pm_add_root(z);
      } }
    fprintf(stderr, "  [pack] %d archive mount(s) from ClientArchives.con/ServerArchives.con\n", g_pm_n);
    if (getenv("PACKDBG"))
        for (int i = 0; i < g_pm_n; i++)
            fprintf(stderr, "[packdbg] mount[%d] %s <- %s\n", i, g_pm[i].prefix, g_pm[i].zip);
}
/* (card t_698a6c10) NENHUM KNOB: quando o PROPRIO engine abre o zip de um
 * nivel (`Levels/<lvl>/server.zip` / `client.zip`, feito em
 * LevelManager::startLevel 0x51415e via FileManager::mountArchive 0x805922),
 * esse mesmo zip passa a responder TAMBEM na raiz do mod.  E' o que o
 * PACKLEVEL fazia a mao, mas amarrado ao nivel que o engine realmente monta.
 *
 * Por que raiz: medido (FMDBG, R321S) que os dois zips tem todas as entradas
 * relativas a' raiz (`GameModes/gpm_tdm/16/GamePlayObjects.con`,
 * `Roads/*_compiled.mesh`) enquanto o mount do nivel usa prefixo
 * `Levels/<lvl>` -- e o codigo que consome o nivel pede os nomes SEM prefixo
 * (o laco 0x5147aa..0x514819 e o console em 0x51501e).  Com os dois caminhos
 * vivos ao mesmo tempo (prefixo para o Init.con/CompiledRoads.con do proprio
 * nivel, raiz para GameModes/Roads) nenhum dos dois lados quebra. */
static void pm_note_level_zip(const char *win){
    char rel[1024]; rel_of(win, rel, sizeof rel);
    char lc[1024]; size_t k = 0;
    for (; rel[k] && k + 1 < sizeof lc; k++)
        lc[k] = (rel[k] >= 'A' && rel[k] <= 'Z') ? (char)(rel[k] + 32) : rel[k];
    lc[k] = 0;
    size_t n = strlen(lc);
    if (n < 12) return;
    if (strcmp(lc + n - 11, "/server.zip") && strcmp(lc + n - 11, "/client.zip")) return;
    if (!strstr(lc, "levels/")) return;                  /* so' zip de nivel */
    pack_load();                                         /* idempotente */
    char zr[1200];
    snprintf(zr, sizeof zr, "%s", rel);
    struct stat st;
    char host[1400];
    snprintf(host, sizeof host, "%s/%s", g_root, zr);
    if (stat(host, &st) != 0 || !S_ISREG(st.st_mode)){
        /* o engine as vezes pede o nome ja' sem o diretorio do mod */
        char lc2[1200]; snprintf(lc2, sizeof lc2, "%s", zr);
        for (char *q = lc2; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
        if (strncmp(lc2, "mods/", 5)){
            const char *slash = strchr(lc2, '/');
            /* `Levels/<lvl>/…` sem mod: procura o mod que tem esse zip */
            if (slash && !strncmp(lc2, "levels/", 7)){
                char mods[1100]; DIR *d;
                if (resolve_in(g_root, "mods", mods, sizeof mods) && (d = opendir(mods))){
                    struct dirent *e;
                    while ((e = readdir(d))){
                        if (e->d_name[0] == '.') continue;
                        char cand[1400];
                        snprintf(cand, sizeof cand, "mods/%s/%s", e->d_name, zr);
                        snprintf(host, sizeof host, "%s/%s", g_root, cand);
                        if (stat(host, &st) == 0 && S_ISREG(st.st_mode)){
                            snprintf(zr, sizeof zr, "%s", cand); break; }
                    }
                    closedir(d);
                }
            }
        }
        snprintf(host, sizeof host, "%s/%s", g_root, zr);
        if (stat(host, &st) != 0 || !S_ISREG(st.st_mode)) return;
    }
    { int before = g_pm_n; pm_add_root(zr);
      if (g_pm_n != before)
          fprintf(stderr, "  [pack] level zip na RAIZ: %s (moddir=\"%s\")\n",
                  g_pm[g_pm_n-1].zip, g_pm[g_pm_n-1].moddir); }
}
/* Exportado para bfh_easyweb.c: o wrapper do FileManager::mountArchive
 * (0x805922) chama isto com o caminho que o PROPRIO engine monta.  Devolve 1
 * quando o zip passou a responder na raiz do mod. */
int bfh_pack_add_level_root(const char *win){ int before = g_pm_n;
    pm_note_level_zip(win); return g_pm_n != before; }
/* --- the zip reader (central directory) --------------------------------- */
typedef struct { unsigned long off, csize, usize; unsigned method; } ZEnt;
static unsigned rd32(const unsigned char *p){ return (unsigned)p[0] | ((unsigned)p[1]<<8) | ((unsigned)p[2]<<16) | ((unsigned)p[3]<<24); }
static int zip_find(FILE *fp, long fsize, const char *want, ZEnt *out){
    long tailn = fsize < 66000 ? fsize : 66000;
    unsigned char *tail = malloc((size_t)tailn);
    if (!tail) return 0;
    if (fseek(fp, fsize - tailn, SEEK_SET) != 0){ free(tail); return 0; }
    if (fread(tail, 1, (size_t)tailn, fp) != (size_t)tailn){ free(tail); return 0; }
    long eocd = -1;
    for (long i = tailn - 22; i >= 0; i--)
        if (rd32(tail + i) == 0x06054b50u){ eocd = i; break; }
    if (eocd < 0){ free(tail); return 0; }
    unsigned long cd_size = rd32(tail + eocd + 12), cd_off = rd32(tail + eocd + 16);
    free(tail);
    if (cd_off + cd_size > (unsigned long)fsize || cd_size > (32u<<20)) return 0;
    unsigned char *cd = malloc(cd_size ? cd_size : 1);
    if (!cd) return 0;
    if (fseek(fp, (long)cd_off, SEEK_SET) != 0 ||
        fread(cd, 1, cd_size, fp) != cd_size){ free(cd); return 0; }
    size_t wl = strlen(want);
    int found = 0;
    for (unsigned long o = 0; o + 46 <= cd_size; ){
        if (rd32(cd + o) != 0x02014b50u) break;
        unsigned method = *(unsigned short *)(cd + o + 10);
        unsigned long csize = rd32(cd + o + 20), usize = rd32(cd + o + 24);
        unsigned nlen = *(unsigned short *)(cd + o + 28), elen = *(unsigned short *)(cd + o + 30);
        unsigned clen = *(unsigned short *)(cd + o + 32);
        const char *nm = (const char *)(cd + o + 46);
        if (nlen == wl){ size_t k = 0;
            for (; k < wl; k++){ char a = nm[k], b = want[k];
                if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
                if (a != b) break; }
            if (k == wl){ out->off = rd32(cd + o + 42); out->csize = csize;
                          out->usize = usize; out->method = method; found = 1; break; }
        }
        o += 46u + nlen + elen + clen;
    }
    free(cd);
    return found;
}
/* write one archive entry to <g_root>/<guest rel>; 1 on success */
static int zip_extract(FILE *fp, const char *zipname, const ZEnt *e, const char *rel){
    unsigned char lh[30];
    if (fseek(fp, (long)e->off, SEEK_SET) != 0) return 0;
    if (fread(lh, 1, 30, fp) != 30 || rd32(lh) != 0x04034b50u) return 0;
    unsigned nlen = *(unsigned short *)(lh + 26), elen = *(unsigned short *)(lh + 28);
    long data = (long)e->off + 30 + (long)nlen + (long)elen;
    if (e->csize > (256u<<20)) return 0;
    unsigned char *src = malloc(e->csize ? e->csize : 1);
    unsigned char *dst = malloc(e->usize ? e->usize : 1);
    int ok = 0;
    if (src && dst && fseek(fp, data, SEEK_SET) == 0 &&
        fread(src, 1, e->csize, fp) == e->csize){
        if (e->method == 0 && e->csize >= e->usize){ memcpy(dst, src, e->usize); ok = 1; }
        else if (e->method == 8){
            z_stream z; memset(&z, 0, sizeof z);
            if (inflateInit2(&z, -MAX_WBITS) == Z_OK){
                z.next_in = src; z.avail_in = (uInt)e->csize;
                z.next_out = dst; z.avail_out = (uInt)e->usize;
                ok = inflate(&z, Z_FINISH) == Z_STREAM_END && z.total_out == e->usize;
                inflateEnd(&z);
            }
        }
    }
    if (ok){
        char host[1400];
        snprintf(host, sizeof host, "%s/%s", g_root, rel);
        mkparents(host);
        FILE *o = fopen(host, "wb");
        if (o){ ok = fwrite(dst, 1, e->usize, o) == e->usize; fclose(o); }
        else ok = 0;
        if (ok){
            static int said = 0;
            if (getenv("PACKLOG") || said < 12){
                fprintf(stderr, "  [pack] %s: %s (%lu bytes)%s\n", zipname, rel, e->usize,
                        said < 12 ? "" : " ...");
                if (said < 12) said++;
            }
        }
    }
    free(src); free(dst);
    return ok;
}
/* guest path -> host path, from a mounted archive; 0 if no mount has it */
static int pack_resolve(const char *win, char *out, size_t outsz){
    pack_load();
    if (!g_pm_n) return 0;
    char rel[1024]; rel_of(win, rel, sizeof rel);
    char lc[1024]; snprintf(lc, sizeof lc, "%s", rel);
    for (char *q = lc; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
    { static int dbg = -1; if (dbg < 0) dbg = getenv("PACKDBG") ? 1 : 0;
      if (dbg && !strstr(lc, "/levels/")) fprintf(stderr, "[packdbg] resolve rel=%s mounts=%d\n", rel, g_pm_n); }
    for (int i = 0; i < g_pm_n; i++){
        size_t pl = strlen(g_pm[i].prefix);
        char plc[512]; snprintf(plc, sizeof plc, "%s", g_pm[i].prefix);
        for (char *q = plc; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
        const char *entry;
        char xrel[1400];
        if (g_pm[i].root){                                /* (t_49baaf1c/t_698a6c10) raiz do mod */
            size_t ml = strlen(g_pm[i].moddir);
            char mdl[300];
            for (size_t q = 0; q < ml && q + 1 < sizeof mdl; q++){
                char ch = g_pm[i].moddir[q];
                mdl[q] = (ch >= 'A' && ch <= 'Z') ? (char)(ch + 32) : ch;
            }
            mdl[ml] = 0;
            if (ml && !strncmp(lc, mdl, ml) && lc[ml] == '/') entry = lc + ml + 1;
            else entry = lc;
            /* materializa DENTRO do mod: e' o nome que o FileManager do engine
             * pede depois (`mods/<mod>/GameModes/…`), nao o nome cru. */
            if (g_pm[i].moddir[0]) snprintf(xrel, sizeof xrel, "%s/%s", g_pm[i].moddir, entry);
            else                   snprintf(xrel, sizeof xrel, "%s", entry);
        }
        else {
            if (strncmp(lc, plc, pl) || lc[pl] != '/') continue;
            entry = lc + pl + 1;
            snprintf(xrel, sizeof xrel, "%s", rel);
        }
        char host[1400];
        snprintf(host, sizeof host, "%s/%s", g_root, g_pm[i].zip);
        FILE *fp = fopen(host, "rb");
        if (!fp) continue;
        if (!g_pm_said[i]){
            g_pm_said[i] = 1;
            fprintf(stderr, "  [pack] open %s  (mount %s)\n", g_pm[i].zip, g_pm[i].prefix);
        }
        fseek(fp, 0, SEEK_END); long fsize = ftell(fp);
        ZEnt e;
        int hit = zip_find(fp, fsize, entry, &e) && zip_extract(fp, g_pm[i].zip, &e, xrel);
        fclose(fp);
        if (!hit) continue;
        snprintf(out, outsz, "%s/%s", g_root, xrel);
        return 1;
    }
    return 0;
}
/* Extract every archive entry of the mounts that lives under `windir`, so a
 * FindFirstFile over a folder that only exists inside a pack lists it. */
static void pack_materialize(const char *windir){
    pack_load();
    if (!g_pm_n) return;
    char rel[1024]; rel_of(windir, rel, sizeof rel);
    char lc[1024]; snprintf(lc, sizeof lc, "%s", rel);
    for (char *q = lc; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
    for (int i = 0; i < g_pm_n; i++){
        size_t pl = strlen(g_pm[i].prefix);
        char plc[512]; snprintf(plc, sizeof plc, "%s", g_pm[i].prefix);
        for (char *q = plc; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
        const char *sub;
        if (g_pm[i].root){                                /* (t_49baaf1c/t_698a6c10) raiz do mod */
            size_t ml = strlen(g_pm[i].moddir);
            sub = lc;
            if (ml){ char mdl[300]; size_t q;
                for (q = 0; q < ml && q + 1 < sizeof mdl; q++){
                    char ch = g_pm[i].moddir[q];
                    mdl[q] = (ch >= 'A' && ch <= 'Z') ? (char)(ch + 32) : ch; }
                mdl[q] = 0;
                if (!strncmp(lc, mdl, ml) && lc[ml] == '/') sub = lc + ml + 1;
            }
        }
        else {
            if (strncmp(lc, plc, pl) || (lc[pl] != '/' && lc[pl] != 0)) continue;
            sub = lc[pl] ? lc + pl + 1 : "";
        }
        char zpath[1400];
        snprintf(zpath, sizeof zpath, "%s/%s", g_root, g_pm[i].zip);
        FILE *fp = fopen(zpath, "rb");
        if (!fp) continue;
        if (!g_pm_said[i]){
            g_pm_said[i] = 1;
            fprintf(stderr, "  [pack] open %s  (mount %s)\n", g_pm[i].zip, g_pm[i].prefix);
        }
        fseek(fp, 0, SEEK_END); long fsize = ftell(fp);
        /* walk the central directory once, extracting what is under `sub` */
        long tailn = fsize < 66000 ? fsize : 66000;
        unsigned char *tail = malloc((size_t)tailn);
        if (tail && fseek(fp, fsize - tailn, SEEK_SET) == 0 && fread(tail, 1, (size_t)tailn, fp) == (size_t)tailn){
            long eocd = -1;
            for (long k = tailn - 22; k >= 0; k--) if (rd32(tail + k) == 0x06054b50u){ eocd = k; break; }
            unsigned long cd_size = 0, cd_off = 0;
            if (eocd >= 0){ cd_size = rd32(tail + eocd + 12); cd_off = rd32(tail + eocd + 16); }
            if (cd_size && cd_size < (64u<<20) && cd_off + cd_size <= (unsigned long)fsize){
                unsigned char *cd = malloc(cd_size);
                if (cd && fseek(fp, (long)cd_off, SEEK_SET) == 0 && fread(cd, 1, cd_size, fp) == cd_size){
                    size_t sl = strlen(sub);
                    for (unsigned long o = 0; o + 46 <= cd_size; ){
                        if (rd32(cd + o) != 0x02014b50u) break;
                        unsigned nlen = *(unsigned short *)(cd + o + 28), elen = *(unsigned short *)(cd + o + 30);
                        unsigned clen = *(unsigned short *)(cd + o + 32);
                        const char *nm = (const char *)(cd + o + 46);
                        int under = sl == 0;
                        if (!under && nlen > sl){
                            under = 1;
                            for (size_t k = 0; k < sl; k++){ char a = nm[k];
                                if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
                                if (a != sub[k]){ under = 0; break; } }
                            if (under && nm[sl] != '/') under = 0;
                        }
                        if (under && nm[nlen - 1] != '/'){
                            ZEnt e; e.off = rd32(cd + o + 42); e.csize = rd32(cd + o + 20);
                            e.usize = rd32(cd + o + 24); e.method = *(unsigned short *)(cd + o + 10);
                            char erel[1024]; size_t k = 0;
                            const char *pp = g_pm[i].root ? g_pm[i].moddir : g_pm[i].prefix;
                            while (*pp && k + 1 < sizeof erel) erel[k++] = *pp++;
                            if (k && k + 1 < sizeof erel) erel[k++] = '/';
                            for (unsigned j = 0; j < nlen && k + 1 < sizeof erel; j++) erel[k++] = nm[j];
                            erel[k] = 0;
                            zip_extract(fp, g_pm[i].zip, &e, erel);
                        }
                        o += 46u + nlen + elen + clen;
                    }
                    free(cd);
                }
            }
        }
        free(tail);
        fclose(fp);
    }
}

/* Read: the write root if the file is there, then the language pack, otherwise the game root. */
static int resolve(const char *win, char *out, size_t outsz){
    if (g_wroot[0] && !overlay_cannot_have(win)){
        char w[1024];
        if (resolve_in(g_wroot, win, w, sizeof w) && strcmp(w, g_wroot) != 0){
            snprintf(out, outsz, "%s", w); return 1; }
    }
    if (lpack_resolve(win, out, outsz)) return 1;
    if (resolve_in(g_root, win, out, outsz)) return 1;
    char m[1024];                               /* a file only a mod pack has */
    if (mpack_resolve(win, m, sizeof m)){ snprintf(out, outsz, "%s", m); return 1; }
    if (pack_resolve(win, out, outsz)) return 1;  /* a file inside a mounted .zip */
    return 0;
}
/* Write: ALWAYS the write root if there is one. */
static int resolve_w(const char *win, char *out, size_t outsz){
    return resolve_in(g_wroot[0] ? g_wroot : g_root, win, out, outsz);
}
/* runtime/garage.c: a file the game could read, by its guest path */
int fileio_resolve_save(const char *win, char *out, size_t outsz){ return resolve(win, out, outsz); }
/* runtime/mpcredit.c: a file of the save folder to write, by its guest path (the write root's, as the game's own writes) */
int fileio_resolve_save_w(const char *win, char *out, size_t outsz){ return resolve_w(win, out, outsz); }
/* A profile the game saves, "<root>/NFS Underground 2/<NAME>/<NAME>" (any
 * case): garage.c keeps its slots 6-10 in a file beside it. */
void garage_profile_written(const char *path);
void savegame_profile_written(void);          /* savegame.c: the pause menu's Save, for its log */
void garage_profile_deleted(const char *path);
static int is_profile(const char *path){
    static const char dir[] = "NFS Underground 2";
    const char *b = strrchr(path, '/'), *d, *e;
    if (!b || b == path) return 0;
    for (d = b - 1; d > path && *d != '/'; d--) {}
    if (*d != '/' || d == path) return 0;
    size_t n = (size_t)(b - d - 1);
    if (!n || strlen(b + 1) != n || strncasecmp(d + 1, b + 1, n)) return 0;
    for (e = d - 1; e > path && *e != '/'; e--) {}
    return *e == '/' && (size_t)(d - e - 1) == sizeof dir - 1 && !strncasecmp(e + 1, dir, sizeof dir - 1);
}
static int copy_file(const char *a, const char *b){
    FILE *fa = fopen(a, "rb"); if (!fa) return 0;
    mkparents(b);
    FILE *fb = fopen(b, "wb"); if (!fb){ fclose(fa); return 0; }
    char bufr[65536]; size_t k;
    while ((k = fread(bufr, 1, sizeof bufr, fa)) > 0) fwrite(bufr, 1, k, fb);
    fclose(fb); fclose(fa); return 1;
}
/* If a file to be written without truncation exists only in the game root,
 * copy it to the write root first; otherwise the game writes over an empty file. */
static void copy_up(const char *win, const char *wpath){
    if (!g_wroot[0]) return;
    struct stat st; if (stat(wpath, &st) == 0) return;
    char src[1024];
    if (resolve_in(g_root, win, src, sizeof src) && stat(src, &st) == 0 && S_ISREG(st.st_mode))
        copy_file(src, wpath);
}

/* --- write audit and read-only game folder ------------------------------
 * Every write-side operation (write-mode open, delete, mkdir, rmdir,
 * move/copy target, attribute change) is logged as "[write] <op> <guest> -> <host>",
 * so any run shows exactly what the game writes and where.  With
 * fileio_set_readonly_root(1) (the .app, which runs against the user's
 * original install) a write that would land inside the game folder is
 * refused instead, unless it is inside the save overlay. */
static int g_ro_root = 0;
static uint64_t g_wr_ops = 0, g_wr_blocked = 0, g_wr_in_root = 0;
static _Atomic int g_open_wr = 0;          /* write handles still open */
void fileio_set_readonly_root(int on){ g_ro_root = on; }
static int path_under(const char *path, const char *dir){
    size_t l = strlen(dir);
    return l && !strncmp(path, dir, l) && (path[l] == '/' || path[l] == 0);
}

/* --- the game folder's files, opened again and again ----------------------
 * Before each read it queues, the game asks for the file's size the CRT's
 * way (0x57C5B0 -> 0x6F7C54: open, size, close), and its track streamer opens
 * TRACKS\STREAML4RA.BUN again for each section.  A friend's car in free roam
 * is about ten such opens on the game thread (its VINYLS.BIN five times):
 * among a crowd's cars coming and going (tests/scripts/roam_crowd_jumps.txt,
 * 195 cars in 85 s) 1,975 opens on the game thread and 1,304 on the
 * streamer's.  In the browser each step is a round trip to the I/O worker
 * with the guest lock held -- the stat that resolves the path, the open and
 * its fdstat, the size, the close: ~0.7 ms an open, ~7 ms a friend's car on
 * the game thread, 2.6 s of the 85 with the lock held.  The game folder (and
 * a language pack) does not change, so a file of it keeps its path and size
 * here, and a closed handle's descriptor stays open for the next open of the
 * file (GF_FDS at most), its position kept in the handle (ReadFile reads at
 * it).  Any write-side operation (write_allowed) forgets it all, and while a
 * handle is open for writing it is not used: the save overlay may then get a
 * file of such a name.  Web only: a native open takes microseconds. */
#ifdef __wasm__
#define GF_CACHE 1
#endif
#ifdef GF_CACHE
#define GF_N    1024                    /* names (a power of two); 3/4 full: all forgotten */
#define GF_FDS  256                     /* closed handles' descriptors kept open */
static struct { char *win, *real; int64_t size; char *real2; int64_t cut, head, bsize; const char *pk; } g_gf[GF_N];   /* real2: a vinyl pack's */
static int g_gf_n; static unsigned g_gf_gen = 1;
static struct { int fd, fd2, name; uint32_t used; } g_gfd[GF_FDS];
static int g_gfd_n; static uint32_t g_gfd_tick;
static uint64_t g_gf_hits, g_gf_fds;
static int gf_find(const char *win){
    uint32_t h = 2166136261u;
    for (const char *s = win; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    for (uint32_t i = h & (GF_N - 1); g_gf[i].win; i = (i + 1) & (GF_N - 1))
        if (!strcmp(g_gf[i].win, win)) return (int)i;
    return -(int)(h & (GF_N - 1)) - 1;                 /* not there: -(where its probe starts) - 1 */
}
static void gf_forget(void){
    if (!g_gf_n) return;
    for (int i = 0; i < g_gfd_n; i++){ close(g_gfd[i].fd); if (g_gfd[i].fd2 >= 0) close(g_gfd[i].fd2); }
    g_gfd_n = 0;
    for (int i = 0; i < GF_N; i++){ free(g_gf[i].win); free(g_gf[i].real); free(g_gf[i].real2); g_gf[i].win = g_gf[i].real = g_gf[i].real2 = 0; }
    g_gf_n = 0; g_gf_gen++;                              /* handles open now give their descriptors back closed */
}
static int gf_add(const char *win, const char *real, int64_t size){
    if (g_gf_n >= GF_N * 3 / 4) gf_forget();
    int i = gf_find(win);
    if (i >= 0) return i;
    i = -i - 1;
    while (g_gf[i].win) i = (i + 1) & (GF_N - 1);
    if (!(g_gf[i].win = strdup(win)) || !(g_gf[i].real = strdup(real))){ free(g_gf[i].win); g_gf[i].win = 0; return -1; }
    g_gf[i].size = size; g_gf[i].real2 = 0; g_gf[i].pk = 0; g_gf_n++;
    return i;
}
/* a kept descriptor of that file (the latest kept), or -1; *fd2 its vinyl pack's (or -1) */
static int gf_fd_take(int name, int *fd2){
    int best = -1;
    *fd2 = -1;
    for (int i = 0; i < g_gfd_n; i++) if (g_gfd[i].name == name && (best < 0 || g_gfd[i].used > g_gfd[best].used)) best = i;
    if (best < 0) return -1;
    int fd = g_gfd[best].fd;
    *fd2 = g_gfd[best].fd2;
    g_gfd[best] = g_gfd[--g_gfd_n];
    return fd;
}
static void gf_fd_keep(int name, int fd, int fd2){
    int k = g_gfd_n;
    if (k == GF_FDS){                                    /* full: the least recently kept is closed */
        k = 0;
        for (int i = 1; i < g_gfd_n; i++) if (g_gfd[i].used < g_gfd[k].used) k = i;
        close(g_gfd[k].fd);
        if (g_gfd[k].fd2 >= 0) close(g_gfd[k].fd2);
    } else g_gfd_n++;
    g_gfd[k].fd = fd; g_gfd[k].fd2 = fd2; g_gfd[k].name = name; g_gfd[k].used = ++g_gfd_tick;
}
#else
static void gf_forget(void){}
#endif

static int write_allowed(const char *op, const char *win, const char *host){
    int in_root = path_under(host, g_root) && !(g_wroot[0] && path_under(host, g_wroot));
    int blocked = in_root && g_ro_root;
    g_wr_ops++; g_ov_gen++;                  /* the overlay may change: forget what it lacked */
    gf_forget();                             /* and the game folder's files kept (GF_CACHE) */
    if (in_root) g_wr_in_root++;
    if (blocked) g_wr_blocked++;
    if (g_wr_ops <= 2000)
        fprintf(stderr, "[write] %s \"%s\" -> \"%s\"%s\n", op, win, host,
                blocked ? "  BLOCKED (game folder is read-only)" : in_root ? "  (inside game folder)" : "");
    /* HOSTBT=<substr> (card t_fc8f4cc3): the HOST stack for a write whose guest
     * path contains <substr>.  Every lifted guest frame is a C frame, so this
     * names the guest functions (sub_XXXXXXXX, resolved with addr2line) that led
     * to the write -- the only way to see a shutdown path that leaves no log
     * line and no guest frame pointer. */
    { static const char *hb = 0; static int got = 0;
      if (!got){ got = 1; hb = getenv("HOSTBTH"); }
      if (hb && *hb && strstr(win, hb)){
          void *bt[96]; int nb = backtrace(bt, 96);
          fprintf(stderr, "[hostbt] %s \"%s\" (%d host frames):\n", op, win, nb);
          backtrace_symbols_fd(bt, nb, 2); } }
    return !blocked;
}
int fileio_open_writers(void){ return g_open_wr; }

/* --- handle table --- */
#define FH_BASE 0x00900000u
#define FH_MAX  256
typedef struct { int fd; int empty; int used; char path[512]; DIR *dir; char pat[128];
                 DIR *dir2; char path1[512];        /* dir2: game root (while the save overlay is active) */
                 int wr;                            /* wr: opened for writing (g_open_wr) */
                 int gf; unsigned gf_gen; int64_t pos, size;   /* gf: a game folder file's name + 1 (GF_CACHE) */
                 int fd2; int64_t sp_cut, sp_head, sp_bsize;   /* fd2: its vinyl pack (vp_open), or -1 */
                 const char *pk; } FH;              /* pk: the pack it reads from (fd2's, or a pack's own file), or 0 */
static FH g_fh[FH_MAX];
static int g_fh_peak = 0; static uint64_t g_fh_full = 0;   /* v12na: leak check */
static uint32_t fh_new(void){
    for (int i=1;i<FH_MAX;i++) if(!g_fh[i].used){ memset(&g_fh[i],0,sizeof g_fh[i]);
        g_fh[i].used=1; g_fh[i].fd=-1; g_fh[i].fd2=-1;
        { int n = 0; for (int k = 1; k < FH_MAX; k++) n += g_fh[k].used; if (n > g_fh_peak) g_fh_peak = n; }
        return FH_BASE+(uint32_t)i; }
    if (!g_fh_full++) fprintf(stderr, "  [file] WARNING: handle table full (%d)\n", FH_MAX - 1);
    return 0;
}
static FH *fh_get(uint32_t h){
    if (h<FH_BASE || h>=FH_BASE+FH_MAX) return 0;
    FH *f=&g_fh[h-FH_BASE]; return f->used?f:0;
}
int fileio_is_handle(uint32_t h){ return fh_get(h)!=0; }
int fileio_open_handles(void){ int n = 0; for (int k = 1; k < FH_MAX; k++) n += g_fh[k].used; return n; }

/* --- where the packs' bytes went ---------------------------------------------------------------------------------
 * The game's unpacker (runtime/overrides.c sub_00574670) hands a JDLZ block the native unpacker refuses to the game's
 * own loop, which has no bounds: for the game's own data.  A block of a pack must never get there (one made wrong
 * writes past the output, as our first Greek pack's JDLZ did now and then).  So each read keeps where the bytes of a
 * pack went: a splice's head and tail (VINYLPACKS, MODPACKS), a language pack's or a mod pack's own file -- the last
 * PR_N reads, each with the pack file and the offset in it.  fileio_pack_bytes() asks whether a block in guest
 * memory came from one: a kept read holds its first byte (the rest may be the next read's, of the file's next bytes),
 * and its first bytes are still the pack file's bytes there, read again (the memory may have been used again since);
 * when they cannot be read again, it counts as the pack's (a texture left out rather than a read past a block).  The
 * reading again is done with the guest lock let go, as ReadFile's (in the browser it may wait for the network); the
 * rest under it, as the rest of this file's state. */
#define PR_N 256
static struct { uint32_t at, len; int64_t off; const char *pk; } g_pr[PR_N];
static unsigned g_pr_n;
/* the pack file path p as a string kept for good (a few dozen files) */
static const char *pk_name(const char *p){
    static char *names[512]; static int n;
    for (int i = 0; i < n; i++) if (!strcmp(names[i], p)) return names[i];
    if (n == 512 || !(names[n] = strdup(p))) return 0;
    return names[n++];
}
static void pr_add(uint32_t at, int64_t len, int64_t off, const char *pk){
    if (len <= 0) return;
    unsigned k = g_pr_n++ % PR_N;
    g_pr[k].at = at; g_pr[k].len = len > 0xffffffffLL ? 0xffffffffu : (uint32_t)len; g_pr[k].off = off; g_pr[k].pk = pk;
}
/* got bytes read into the guest at buf from f's byte at (a splice's: head + the game file from cut + tail) */
static void pr_note(const FH *f, uint32_t buf, int64_t got, int64_t at){
    if (!f->pk || got <= 0 || at < 0) return;
    if (f->fd2 < 0){ pr_add(buf, got, at, f->pk); return; }         /* a pack's own file */
    int64_t mid = f->sp_head + (f->sp_bsize - f->sp_cut), end = at + got;
    if (at < f->sp_head) pr_add(buf, (end < f->sp_head ? end : f->sp_head) - at, VP_HDR + at, f->pk);
    if (end > mid){ int64_t a = at > mid ? at : mid; pr_add(buf + (uint32_t)(a - at), end - a, VP_HDR + f->sp_head + (a - mid), f->pk); }
}
/* 1 if the n (<= 32) bytes at guest address a came from a pack: the newest kept read that holds the first of them, the
 * pack file's n bytes there the same; -1 if that read holds it but the file cannot be read again (a pack's too); 0 not
 * a pack's.  *pk the pack file, *off where in it */
#ifdef __wasm__
void guest_wait_begin(void); void guest_wait_end(void);
#endif
int fileio_pack_bytes(uint32_t a, uint32_t n, const char **pk, int64_t *off){
    for (unsigned i = 0; i < PR_N && i < g_pr_n; i++){
        unsigned k = (g_pr_n - 1u - i) % PR_N;
        if (a < g_pr[k].at || a - g_pr[k].at >= g_pr[k].len) continue;
        const char *path = g_pr[k].pk;
        int64_t o = g_pr[k].off + (a - g_pr[k].at);
        uint8_t b[32];
        ssize_t got = -1;
        if (n > sizeof b) n = sizeof b;
#ifdef __wasm__
        guest_wait_begin();
#endif
        int fd = open(path, O_RDONLY);
        if (fd >= 0){ got = pread(fd, b, n, (off_t)o); close(fd); }
#ifdef __wasm__
        guest_wait_end();
#endif
        *pk = path; *off = o;
        if (got != (ssize_t)n) return -1;
        return memcmp(b, g_mem + a, n) ? 0 : 1;
    }
    return 0;
}

/* The game file `real` (guest path win, descriptor fd) just opened for reading: with its vinyl pack if it has one
 * that fits it.  Sets f's fd2, sp_* and size (head + the game file from cut + tail); 1 if it did. */
/* the pack of the game file win (a vinyl pack's, else a mod pack's): its host path, and the folder's name */
static int vp_path(const char *win, char *p, size_t psz, const char **dir){
    vpack_walk(); mpack_walk();
    const struct lfile *e = flist_find(&g_vp, win);
    if (e){ snprintf(p, psz, "%s/%s", g_vroot, e->rel); if (dir) *dir = "VINYLPACKS"; return 1; }
    if ((e = flist_find(&g_mp, win))){ snprintf(p, psz, "%s/%s", g_mroot, e->rel); if (dir) *dir = "MODPACKS"; return 1; }
    return 0;
}
static int vp_open(FH *f, const char *win, const char *real, int fd){
    char p[1100]; uint8_t h[VP_HDR]; struct stat st; const char *dir = "";
    if (!vp_path(win, p, sizeof p, &dir)) return 0;
    if (!path_under(real, g_root) || (g_wroot[0] && path_under(real, g_wroot)) || (g_lroot[0] && path_under(real, g_lroot)) ||
        (g_mroot[0] && path_under(real, g_mroot))){                               /* (a mod pack's own file) */
        static int skip;
        if (skip++ < 4 && !(g_mroot[0] && path_under(real, g_mroot)))
            fprintf(stderr, "  [file] %s: not the game folder's (%s): its %s pack not read\n", win, real, dir);
        return 0;
    }
    const char *rel = p + strlen(dir[0] == 'V' ? g_vroot : g_mroot) + 1;
    int fd2 = open(p, O_RDONLY);
    if (fd2 < 0) return 0;
    uint32_t v[8];
    int fits = pread(fd2, h, VP_HDR, 0) == (ssize_t)VP_HDR && fstat(fd, &st) == 0;
    if (fits){ memcpy(v, h, sizeof v); fits = !memcmp(h, "VPAK", 4) && v[1] == 1u && (int64_t)v[2] == (int64_t)st.st_size && v[3] <= v[2]; }
    /* and the pack is as long as its header says (32 + head + tail): one cut short would give the game short reads in
     * its tables or textures (tools/packcheck.py checks the packs before they are copied) */
    struct stat st2;
    int whole = !fits || (fstat(fd2, &st2) == 0 && (uint64_t)st2.st_size == (uint64_t)VP_HDR + v[4] + v[5]);
    if (fits && v[6] == MP_NEEDS_MEMFILE && !g_mp_memfile){
        static int said_n;
        if (said_n++ < 4) fprintf(stderr, "  [file] %s/%s not read: the memory file's pack was not (the game reads its old header)\n", dir, rel);
        close(fd2); return 0;
    }
    static int said_v, said_m, said_no;                   /* (a pack not read: a budget of its own, every pack's) */
    if (!fits){
        if (said_no++ < 32) fprintf(stderr, "  [file] %s/%s does not fit the game's file (%lld bytes): the game's alone\n",
                                    dir, rel, (long long)st.st_size);
        close(fd2); return 0;
    }
    if (!whole){
        if (said_no++ < 32) fprintf(stderr, "  [file] %s/%s is not as long as its header says (32 + %u + %u bytes): the game's file alone\n",
                                    dir, rel, v[4], v[5]);
        close(fd2); return 0;
    }
    int *said_p = dir[0] == 'V' ? &said_v : &said_m, said = (*said_p)++;
    f->pk = pk_name(p);
    f->fd2 = fd2; f->sp_bsize = v[2]; f->sp_cut = v[3]; f->sp_head = v[4];
    if (dir[0] == 'M' && !strcasecmp(rel, MP_MEMFILE)) g_mp_memfile = 1;
    f->size = (int64_t)v[4] + ((int64_t)v[2] - v[3]) + v[5]; f->pos = 0;
    if (said < 4) fprintf(stderr, "  [file] %s: the game's %lld bytes with %s/%s (%u more)\n",
                            win, (long long)st.st_size, dir, rel, (unsigned)(f->size - st.st_size));
    return 1;
}
/* len bytes of a file with a vinyl pack (f->fd2) at off, as one file: the pack's head, the game file from cut, the
 * pack's tail */
static ssize_t vp_pread(FH *f, uint8_t *buf, size_t len, int64_t off){
    size_t done = 0;
    int64_t mid = f->sp_head + (f->sp_bsize - f->sp_cut);         /* where the tail starts */
    while (done < len && off >= 0 && off < f->size){
        int fd; int64_t at, room;
        if (off < f->sp_head){ fd = f->fd2; at = VP_HDR + off; room = f->sp_head - off; }
        else if (off < mid){ fd = f->fd; at = f->sp_cut + (off - f->sp_head); room = mid - off; }
        else { fd = f->fd2; at = VP_HDR + f->sp_head + (off - mid); room = f->size - off; }
        size_t n = (uint64_t)room < len - done ? (size_t)room : len - done;
        ssize_t got = pread(fd, buf + done, n, (off_t)at);
        if (got <= 0) break;
        done += (size_t)got; off += got;
    }
    return (ssize_t)done;
}
/* Per-thread last error for failing calls (win32.c, TEB+0x34). */
void win32_set_last_error(CPU *, uint32_t);
static void set_err(CPU *c, uint32_t e){ win32_set_last_error(c, e); }
static uint32_t errno_to_win(int e){
    switch (e){ case ENOENT: return 2u; case ENOTDIR: return 3u; case EACCES: case EPERM: case EROFS: return 5u;
                case EEXIST: return 80u; case EMFILE: case ENFILE: return 4u; case ENOSPC: return 112u;
                default: return 31u; }                           /* ERROR_GEN_FAILURE */
}

static uint32_t A(CPU *c,int i){ return MR32(c->esp + 4u*(uint32_t)i); }
#define GS(a) ((const char*)(g_mem + (uint32_t)(a)))
#define INVALID_HANDLE 0xFFFFFFFFu

/* ---- the W (UTF-16) variants of the file API -------------------------------
 * bfheroes.exe imports CreateFileW/FindFirstFileW/... and not the A forms, so
 * without these the engine cannot open a single asset: the import table has no
 * handler, the call returns 0 and the load fails.  Paths are converted to UTF-8
 * for the POSIX layer; the names handed back (WIN32_FIND_DATAW.cFileName) are
 * written back as UTF-16.  Arguments that the A code reads from the guest stack
 * are redirected to a scratch path instead of duplicating that code. */
#define PATHS_SCRATCH 0x0F060000u
static void w2a(uint32_t wp, char *out, size_t n){
    size_t k = 0;
    if (!n) return;
    if (wp) for (const uint16_t *w = (const uint16_t *)(g_mem + wp); *w && k + 4 < n; w++){
        unsigned c = *w;
        if (c < 0x80) out[k++] = (char)c;
        else if (c < 0x800){ out[k++] = (char)(0xC0 | (c >> 6)); out[k++] = (char)(0x80 | (c & 0x3F)); }
        else { out[k++] = (char)(0xE0 | (c >> 12)); out[k++] = (char)(0x80 | ((c >> 6) & 0x3F));
               out[k++] = (char)(0x80 | (c & 0x3F)); }
    }
    out[k] = 0;
}
static void a2w(uint32_t wp, const char *s, size_t nchars){
    if (!wp || !nchars) return;
    size_t k = 0;
    for (; s && *s && k + 1 < nchars; s++){
        unsigned char ch = (unsigned char)*s;
        ((uint16_t *)(g_mem + wp))[k++] = (ch < 0x80) ? ch : '?';
    }
    ((uint16_t *)(g_mem + wp))[k] = 0;
}
/* a converted path the A code can read back from the guest stack */
static uint32_t scratch_paths(int idx, const char *s){
    uint32_t a = PATHS_SCRATCH + (uint32_t)idx * 0x400u;
    mem_commit(a, 0x400);
    snprintf((char *)(g_mem + a), 0x3FF, "%s", s ? s : "");
    return a;
}
/* WIN32_FIND_DATAW: the name at +44 is WCHAR[260], so 592 bytes, not 320 */
static int g_find_wide = 0;
static int g_via_w = 0;            /* the current call arrived through a W entry point */

/* Give the next name of a directory scan: the write root first, then the game root. */
/* Windows wildcard matching (* and ?, case-insensitive; "*.*" matches everything). */
static int wild_match(const char *p, const char *s){
    if (!strcmp(p, "*.*") || !strcmp(p, "*")) return 1;
    for (; *p; p++, s++){
        if (*p == '*'){
            while (p[1] == '*') p++;
            if (!p[1]) return 1;
            for (; *s; s++) if (wild_match(p + 1, s)) return 1;
            return wild_match(p + 1, s);
        }
        if (!*s) return 0;
        if (*p != '?' && tolower((unsigned char)*p) != tolower((unsigned char)*s)) return 0;
    }
    return *s == 0;
}
/* v12na: the pattern is now applied and the full path is returned too (for
 * attributes/size).  Every entry used to be returned regardless of the
 * pattern and as a "file"; the game never saw its profile folders
 * (FILE_ATTRIBUTE_DIRECTORY). */
static int find_next(FH *f, char *nm, size_t nsz, char *full, size_t fsz){
    struct dirent *e;
    if (f->dir){
        while ((e = readdir(f->dir))){
            if (e->d_name[0] == '.') continue;
            if (!wild_match(f->pat, e->d_name)) continue;
            snprintf(nm, nsz, "%s", e->d_name);
            snprintf(full, fsz, "%s/%s", f->path1, e->d_name); return 1; }
    }
    if (f->dir2){
        while ((e = readdir(f->dir2))){
            if (e->d_name[0] == '.') continue;
            if (!wild_match(f->pat, e->d_name)) continue;
            if (f->path1[0]){               /* already given from the write root */
                char p[1024]; struct stat st;
                snprintf(p, sizeof p, "%s/%s", f->path1, e->d_name);
                if (stat(p, &st) == 0) continue; }
            snprintf(nm, nsz, "%s", e->d_name);
            snprintf(full, fsz, "%s/%s", f->path, e->d_name); return 1; }
    }
    return 0;
}
/* WIN32_FIND_DATAA: +0 attr, +4/+12/+20 FILETIME, +28 sizeHigh, +32 sizeLow, +44 cFileName */
static void find_fill(uint32_t fd_, const char *nm, const char *full){
    if (!fd_) return;
    uint32_t sz = g_find_wide ? 600u : 320u;
    mem_commit(fd_, sz); memset(g_mem + fd_, 0, sz);
    struct stat st; int ok = stat(full, &st) == 0;
    MR32(fd_) = (ok && S_ISDIR(st.st_mode)) ? 0x10u : 0x80u;
    if (ok){
        uint64_t ft = ((uint64_t)st.st_mtime + 11644473600ull) * 10000000ull;
        for (int k = 0; k < 3; k++){ MR32(fd_ + 4 + 8*k) = (uint32_t)ft; MR32(fd_ + 8 + 8*k) = (uint32_t)(ft >> 32); }
        if (!S_ISDIR(st.st_mode)){ MR32(fd_ + 28) = (uint32_t)((uint64_t)st.st_size >> 32); MR32(fd_ + 32) = (uint32_t)st.st_size; }
    }
    snprintf((char*)(g_mem + fd_ + 44), 260, "%s", nm);
    if (g_find_wide) a2w(fd_ + 44, nm, 260);          /* WCHAR[260] at +44 */
    if (getenv("FILELIST")) fprintf(stderr, "  [file] Find -> \"%s\" attr=0x%x\n", nm, MR32(fd_));
    { static const char *ft = 0; static int got = 0;
      if (!got){ got = 1; ft = getenv("BFH_FINDTRACE"); }
      if (ft && *ft && strstr(full, ft)){
          fprintf(stderr, "  [file] find entry \"%s\" fd=0x%08x (ebp chain):\n", nm, fd_);
          { extern CPU *bfh_cpu_ptr(void); CPU *cc = bfh_cpu_ptr();
            uint32_t fp = cc->ebp;
            for (int i = 0; i < 10 && fp > 0x05000000u && fp < 0x06000000u; i++){
                uint32_t ret = MR32(fp + 4), prev = MR32(fp);
                fprintf(stderr, "      [%2d] ebp=%08x ret=0x%08x\n", i, fp, ret);
                if (prev <= fp) break;
                fp = prev; } } } }
}

/* texrep.m: the file the guest read last (texture categories for the dump) */
static char g_last_read[512];
const char *fileio_last_read(void){ return g_last_read[0] ? g_last_read : 0; }
/* WSTRDBG=1: the raw UTF-16 buffer a W entry point received, plus the return
 * address of the caller.  A path that arrives empty is either a NULL pointer or
 * a buffer whose first unit is 0; this tells which, and who passed it. */
static void wraw(const char *n, uint32_t p, uint32_t ret){
    if (!getenv("WSTRDBG")) return;
    if (!p){ fprintf(stderr, "  [wraw] %s(NULL) from 0x%08x\n", n, ret); return; }
    char hex[5*13+1]; int k = 0; uint32_t len = 0;   /* 12 units * " xxxx" + NUL */
    while (len < 512u && MR16(p + 2u*len)) len++;
    for (uint32_t i = 0; i < 12u && i <= len; i++)
        k += snprintf(hex + k, sizeof hex - (size_t)k, "%s%04x", i ? " " : "", MR16(p + 2u*i));
    fprintf(stderr, "  [wraw] %s(0x%08x len=%u) from 0x%08x: %s\n", n, p, len, ret, hex);
}
/* --- MSVCR90 stdio: the FILE* behind the guest's fopen -------------------
 * A FILE* is a 0x20-byte MSVC9 FILE block in a private guest arena (so the
 * guest may read _ptr/_cnt/_base/_flag/_file without faulting); the bytes
 * behind it are a host FILE* opened on the path this layer's own resolver
 * produces.  Every stdio entry point the exe imports is served here, so the
 * block itself is never dereferenced by the guest. */
#define CRT_FP_BASE 0x0F280000u
#define CRT_FP_N    64
typedef struct { int used; FILE *fp; int fd; } CRTF;
static CRTF g_crtf[CRT_FP_N];
static CRTF *crt_fp_get(uint32_t p){
    if (p < CRT_FP_BASE) return 0;
    uint32_t off = p - CRT_FP_BASE;
    if (off % 0x40u || off / 0x40u >= (uint32_t)CRT_FP_N) return 0;
    CRTF *f = &g_crtf[off / 0x40u];
    return f->used ? f : 0;
}
/* fd -> host FILE*.  A guest descriptor is either the std stream number that
 * our `_iob` block carries (0/1/2) or `3 + slot` from crt_open_path, i.e.
 * exactly what `_fileno` hands out.  `_fstat`/`_lseek`/`_isatty`/`_setmode`
 * all take that descriptor, not a FILE*, and the CPython importer uses them on
 * every module it loads (`fstat(fileno(fp), &st)` is the first thing
 * load_source_module does). */
static FILE *crt_hfile_of_fd(int fd){
    if (fd >= 0 && fd <= 2) return fd == 0 ? stdin : fd == 1 ? stdout : stderr;
    if (fd >= 3 && fd < 3 + CRT_FP_N && g_crtf[fd - 3].used && g_crtf[fd - 3].fp)
        return g_crtf[fd - 3].fp;
    return 0;
}
/* A guest FILE* the table does not own: an MSVC FILE living in the guest's own
 * DLL (dice_py.dll's _iob[] for stdin/stdout/stderr).  CPython 2.3.4 writes
 * through exactly that one -- PySys_WriteStderr/the default sys.stderr is the
 * C `stderr` of MSVCR71 -- so its verbose import trace and every traceback
 * ("PyErr_Print") went to a FILE the stdio layer answered "cannot" for, i.e.
 * to nowhere.  MSVC 7.1's FILE: _ptr +0 _cnt +4 _base +8 _flag +0xc _file +0x10. */
static FILE *crt_fp_or_std(uint32_t p){
    CRTF *f = crt_fp_get(p);
    if (f && f->fp) return f->fp;
    if (p && mem_is_committed(p + 0x14u)){
        int32_t fd = (int32_t)MR32(p + 0x10u);
        if (fd == 1) return stdout;
        if (fd == 2) return stderr;
        if (fd == 0) return stdin;
    }
    { static uint32_t seen[8]; static int n = 0; int known = 0;
      for (int i = 0; i < n; i++) if (seen[i] == p) known = 1;
      if (!known && n < 8){ seen[n++] = p;
          if (getenv("FPDBG")) fprintf(stderr, "[fp] unknown FILE*=0x%08x committed=%d dwords=%08x %08x %08x %08x %08x %08x\n",
              p, p ? (int)mem_is_committed(p + 0x14u) : -1,
              p ? MR32(p) : 0, p ? MR32(p+4) : 0, p ? MR32(p+8) : 0,
              p ? MR32(p+0xc) : 0, p ? MR32(p+0x10) : 0, p ? MR32(p+0x14) : 0); } }
    return 0;
}
/* mode translation: drop MSVC's "t" (no CRLF rewriting: a .con/.tweak must
 * come back byte for byte) and "D" (delete-on-close), keep the rest for the
 * host.  Returns the FILE* or NULL. */
static uint32_t crt_open_path(const char *path, const char *mode){
    if (!path || !path[0] || !mode || !mode[0]) return 0;
    char m[16]; size_t k = 0;
    for (size_t i = 0; mode[i] && k < sizeof m - 1; i++){
        char ch = mode[i];
        if (ch == 't' || ch == 'D' || ch == 'N' || ch == 'c') continue;
        m[k++] = ch; }
    m[k] = 0;
    int wr = strchr(m, 'w') || strchr(m, 'a') || strchr(m, '+');
    char real[1024];
    if (wr){
        if (!resolve_w(path, real, sizeof real)) return 0;
        if (!write_allowed("fopen", path, real)) return 0;
        if (strchr(m, 'w') || strchr(m, 'a')) mkparents(real);
    } else if (!resolve(path, real, sizeof real)) return 0;
    FILE *h = fopen(real, m);
    if (!h && wr && !strchr(m, 'r')){
        /* a 'w' on a path the overlay cannot host: try the plain game root */
        FILE *h2 = 0; char alt[1024];
        if (resolve_in(g_root, path, alt, sizeof alt)) h2 = fopen(alt, m);
        h = h2; }
    if (!h) return 0;
    for (int i = 1; i < CRT_FP_N; i++) if (!g_crtf[i].used){
        g_crtf[i].used = 1; g_crtf[i].fp = h; g_crtf[i].fd = 3 + i;
        uint32_t p = CRT_FP_BASE + (uint32_t)i * 0x40u;
        mem_commit(p, 0x20); memset(g_mem + p, 0, 0x20);
        MR32(p + 0x0cu) = wr ? 0x0002u : 0x0001u;      /* _IOWRITE / _IOREAD */
        MR32(p + 0x10u) = (uint32_t)g_crtf[i].fd;      /* _file */
        g_file_open++;
        return p; }
    fclose(h); return 0;                 /* table full */
}
/* CRTSTEST=1: prove the layer end to end on a file the game itself ships
 * (read-only, so the run is repeatable).  Called from win32_init; prints one
 * line per assertion and returns the number of failures. */
int fileio_crt_selftest(void){
    const char *probe = "mods/bfheroes/Init.con";
    int fails = 0;
    uint32_t p = crt_open_path(probe, "rb");
    CRTF *f = crt_fp_get(p);
    if (!p || !f || !f->fp){
        fprintf(stderr, "[crt] selftest FAIL: cannot open \"%s\"\n", probe);
        return 1; }
    fprintf(stderr, "[crt] selftest: fopen(\"%s\",\"rb\") = %08x\n", probe, p);
    uint32_t buf = 0x0F290000u; mem_commit(buf, 256); memset(g_mem + buf, 0, 256);
    size_t n = fread(g_mem + buf, 1, 64, f->fp);
    fprintf(stderr, "[crt] selftest: fread(64,1) = %zu  first=%.20s\n", n, n ? GS(buf) : "(empty)");
    if (!n) fails++;
    long t = ftell(f->fp);
    if (fseek(f->fp, 0, SEEK_END)) { fprintf(stderr, "[crt] selftest FAIL: fseek(END)\n"); fails++; }
    long e = ftell(f->fp);
    fprintf(stderr, "[crt] selftest: ftell after read=%ld, size=%ld\n", t, e);
    if (e <= 0) fails++;
    if (fseek(f->fp, 0, SEEK_SET)) { fprintf(stderr, "[crt] selftest FAIL: fseek(SET)\n"); fails++; }
    /* a miss must return NULL, not a stale handle */
    uint32_t q = crt_open_path("mods/bfheroes/__no_such_file__.con", "rb");
    fprintf(stderr, "[crt] selftest: missing file -> %08x %s\n", q, q ? "FAIL" : "(NULL, correct)");
    if (q) fails++;
    fclose(f->fp); f->fp = 0; f->used = 0;
    fprintf(stderr, "[crt] selftest: %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails;
}
int fileio_call(CPU *c, const char *n, uint32_t *out){
    uint32_t r = 0;
    /* --- W variants: convert the path(s) and run the A body --- */
    if (!strcmp(n,"CreateFileW")){
        char t[1024]; wraw(n, A(c,0), c->eip); w2a(A(c,0), t, sizeof t);
        pm_note_level_zip(t);            /* t_698a6c10: mount na raiz do nivel */
        /* BFH_FILETRACE=<substr>: name the guest call chain that asks for a
         * path, so a bad name ("mods\b\mod.desc") is traced to the code that
         * built it instead of to the open that failed. */
        { static const char *ft = 0; static int got = 0, shown = 0;
          if (!got){ got = 1; ft = getenv("BFH_FILETRACE"); }
          if (ft && *ft && strstr(t, ft) && shown++ < 3){
              fprintf(stderr, "  [file] trace \"%s\" from 0x%08x (ebp chain):\n", t, c->eip);
              /* the EBP chain is exact, unlike a stack scan: [ebp]=saved ebp,
               * [ebp+4]=return address. */
              uint32_t fp = c->ebp;
              for (int i = 0; i < 14 && fp > 0x05000000u && fp < 0x06000000u; i++){
                  uint32_t ret = MR32(fp + 4), prev = MR32(fp);
                  fprintf(stderr, "      [%2d] ebp=%08x ret=0x%08x\n", i, fp, ret);
                  if (prev <= fp) break;
                  fp = prev;
              } } }
        MR32(c->esp) = scratch_paths(0, t);
        g_via_w = 1;
        goto create_file; }
    if (!strcmp(n,"CreateDirectoryW")){
        char t[1024]; w2a(A(c,0), t, sizeof t);
        MR32(c->esp) = scratch_paths(0, t);
        goto create_dir; }
    if (!strcmp(n,"DeleteFileW")){
        char t[1024]; w2a(A(c,0), t, sizeof t);
        MR32(c->esp) = scratch_paths(0, t);
        goto delete_file; }
    if (!strcmp(n,"MoveFileW")){
        char t[1024], u[1024]; w2a(A(c,0), t, sizeof t); w2a(A(c,1), u, sizeof u);
        MR32(c->esp) = scratch_paths(0, t); MR32(c->esp + 4) = scratch_paths(1, u);
        goto move_file; }
    if (!strcmp(n,"CopyFileW")){
        char t[1024], u[1024]; w2a(A(c,0), t, sizeof t); w2a(A(c,1), u, sizeof u);
        MR32(c->esp) = scratch_paths(0, t); MR32(c->esp + 4) = scratch_paths(1, u);
        goto copy_file; }
    if (!strcmp(n,"GetFileAttributesW")){
        char t[1024]; w2a(A(c,0), t, sizeof t);
        pm_note_level_zip(t);            /* t_698a6c10 */
        MR32(c->esp) = scratch_paths(0, t);
        goto get_attrs; }
    if (!strcmp(n,"FindFirstFileW")){
        char t[1024]; wraw(n, A(c,0), c->eip); w2a(A(c,0), t, sizeof t);
        { static const char *ft = 0; static int got = 0;
          if (!got){ got = 1; ft = getenv("BFH_FINDTRACE"); }
          if (ft && *ft && strstr(t, ft))
              fprintf(stderr, "  [file] FindFirstFileW(\"%s\") from 0x%08x, fd=0x%08x\n", t, c->eip, A(c,1)); }
        MR32(c->esp) = scratch_paths(0, t);
        g_find_wide = 1; g_via_w = 1;
        goto find_first; }
    if (!strcmp(n,"FindNextFileW")){
        g_find_wide = 1; g_via_w = 1;
        goto find_next; }
    if (!strcmp(n,"GetCurrentDirectoryW")){
        const char *s = "C:\\NFSU2"; uint32_t n2 = (uint32_t)strlen(s), buf = A(c,1);
        if (buf && A(c,0) > n2) a2w(buf, s, A(c,0));
        r = n2; goto done; }
    /* The exe's own CRT (recompiled) reaches these two through the MSVCR90
     * import table on the file-open error path: `_getcwd(buf, size)` to build
     * the "cannot open <absolute path>" message and `_mkdir(root)` to make
     * sure the write folder exists.  As a stub, _getcwd returned 0 WITHOUT
     * writing the buffer, and the caller then formatted from an uninitialised
     * -- and once, from an out-of-range -- pointer (SIGSEGV at 0x008a7a45 with
     * esp=0xfffff808 while reporting the missing Menu/MenuSounds.con).  Both
     * are __cdecl, so the lifted call site pops the arguments itself. */
    if (!strcmp(n,"_getcwd") || !strcmp(n,"__getcwd")){
        const char *s = "C:\\NFSU2";
        uint32_t need = (uint32_t)strlen(s) + 1u, buf = A(c,0); int sz = (int)A(c,1);
        if (!buf || sz < (int)need){ set_err(c, 34u); r = 0; }      /* ERANGE */
        else { mem_commit(buf, need); snprintf((char*)(g_mem + buf), need, "%s", s); r = buf; }
        goto done; }
    if (!strcmp(n,"_wgetcwd") || !strcmp(n,"__wgetcwd")){
        const char *s = "C:\\NFSU2";
        uint32_t need = (uint32_t)strlen(s) + 1u, buf = A(c,0); int sz = (int)A(c,1);
        if (!buf || sz < (int)need){ set_err(c, 34u); r = 0; }
        else { mem_commit(buf, 2u * need); a2w(buf, s, (size_t)need); r = buf; }
        goto done; }
    if (!strcmp(n,"_mkdir")){
        /* the game folder is read-only in this runtime: report EEXIST so the
         * caller takes its "already there" branch instead of failing the open */
        set_err(c, 17u); r = 0xFFFFFFFFu; goto done; }
        /* (goto done so an unknown W name never falls into the A chain) */
    if (!strcmp(n,"CreateFileA")){
      create_file:;
        uint32_t pn=A(c,0), access=A(c,1), disp=A(c,4);
        char real[1024];
        int flags;
        if (disp==2 /*CREATE_ALWAYS*/ || disp==1 /*CREATE_NEW*/) flags=O_RDWR|O_CREAT|O_TRUNC;
        else if (disp==4 /*OPEN_ALWAYS*/) flags=O_RDWR|O_CREAT;
        else flags = (access & 0x40000000u) ? O_RDWR : O_RDONLY;
#ifdef GF_CACHE
        if (flags == O_RDONLY && !g_open_wr){
            int i = gf_find(GS(pn));
            if (i >= 0){
                int fd2, fd = gf_fd_take(i, &fd2);
                if (fd >= 0) g_gf_fds++;
                else {
                    fd = open(g_gf[i].real, O_RDONLY);
                    if (fd >= 0 && g_gf[i].real2 && (fd2 = open(g_gf[i].real2, O_RDONLY)) < 0){ close(fd); fd = -1; }
                }
                uint32_t h = fd >= 0 ? fh_new() : 0;
                if (h){
                    FH *f = fh_get(h);
                    f->fd = fd; f->gf = i + 1; f->gf_gen = g_gf_gen; f->size = g_gf[i].size;
                    if (g_gf[i].real2){ f->fd2 = fd2; f->sp_cut = g_gf[i].cut; f->sp_head = g_gf[i].head; f->sp_bsize = g_gf[i].bsize; }
                    f->pk = g_gf[i].pk;
                    snprintf(f->path, sizeof f->path, "%s", g_gf[i].real);
                    g_file_open++; g_gf_hits++;
                    *out = h; return 1;
                }
                if (fd >= 0) close(fd);
                if (fd2 >= 0) close(fd2);
            }
        }
#endif
        int ok, wblock = 0;
        if (flags != O_RDONLY){
            static const char *const dn[] = { "?", "CREATE_NEW", "CREATE_ALWAYS", "OPEN_EXISTING",
                                              "OPEN_ALWAYS", "TRUNCATE_EXISTING" };
            char op[64];
            ok = resolve_w(GS(pn), real, sizeof real);
            snprintf(op, sizeof op, "CreateFileA(%s, 0x%08x)", disp < 6 ? dn[disp] : "?", access);
            wblock = !write_allowed(op, GS(pn), real);
            /* HOSTBT=<substr> (card t_fc8f4cc3): the GUEST stack at the write.
             * Scanning the guest stack for return addresses in .text is the
             * exact call chain, which no log line gives for a silent shutdown:
             * the guest stack still holds every caller's return address even
             * though the CRT's exit() has no frame pointer. */
            { static const char *gb = 0; static int got = 0;
              if (!got){ got = 1; gb = getenv("HOSTBT"); }
              if (gb && *gb && strstr(GS(pn), gb)){ void guest_backtrace(CPU*, int);
                  fprintf(stderr, "[guestbt] %s \"%s\":\n", op, GS(pn));
                  guest_backtrace(c, 32); } }
            if (!wblock && !(flags & O_TRUNC)) copy_up(GS(pn), real);
        } else ok = resolve(GS(pn), real, sizeof real);
        if ((flags & O_CREAT) && !wblock) mkparents(real);
        /* Language suffix fallback: this version has the "_fr.vp6" suffix
         * built into the movie path, but the folder holds "_en" files.  If
         * the requested file is missing, try "_en" and the unsuffixed name. */
        /* (resolve found the path, so it exists: no second stat, which is
         * another round trip to the I/O worker in the browser) */
        struct stat _st;
        if (!(flags & O_CREAT) && !ok){
            char alt[1024]; const char *dot = strrchr(real, '.');
            if (dot && dot - real > 3){
                size_t base = (size_t)(dot - real);
                const char *sfx[] = { "_en", "", "_dn", "_du", "_sw" };
                for (int q = 0; q < 5; q++){
                    /* remove the current language suffix (if any) */
                    size_t cut = base;
                    if (base >= 3 && real[base-3] == '_') cut = base - 3;
                    snprintf(alt, sizeof alt, "%.*s%s%s",
                             (int)cut, real, sfx[q], dot);
                    if (stat(alt, &_st) == 0){
                        if (getenv("VERBOSE") || getenv("FILELIST"))
                            fprintf(stderr,"  [file] language fallback: \"%s\" -> \"%s\"\n",
                                    real, alt);
                        snprintf(real, sizeof real, "%s", alt);
                        break;
                    }
                }
            }
        }
        /* NOMOVIES=1: ignore video files.  There is no VP6 decoder; if the
         * game tries to play the video and waits, it hangs there. */
        int fd;
        { const char *ext = strrchr(real, '.');
          const char *nm2 = getenv("NOMOVIES");
          int movie_mode = (nm2 && *nm2 && *nm2 != '0') ? atoi(nm2) : 0;
          /* mode 3: skip only the "blank" movie (real movies still play) */
          const char *bn2 = strrchr(real, '/'); bn2 = bn2 ? bn2+1 : real;
          if (wblock) fd = -1;
          else if (movie_mode == 3 && !strncasecmp(bn2, "blank", 5)) fd = -1;
          else if (movie_mode == 1 && ext &&
              (!strcasecmp(ext,".vp6") || !strcasecmp(ext,".vp8") ||
               !strcasecmp(ext,".bik") || !strcasecmp(ext,".mpg")))
              fd = -1;
          else if (movie_mode == 3 && !strncasecmp(bn2, "blank", 5)) { }
          else {
              fd = open(real, flags, 0644);
              /* mode 2: open it but make it look empty -> the player reports "done" */
              if (fd >= 0 && movie_mode == 2 && ext &&
                  (!strcasecmp(ext,".vp6") || !strcasecmp(ext,".vp8") ||
                   !strcasecmp(ext,".bik") || !strcasecmp(ext,".mpg")))
                  g_empty_next = 1;
          } }
        /* v1.2 NA (HOODLUM) disc check: if the game folder has an empty
         * "foobar" file, the Disc 2 prompt is skipped (0x57CAC0("foobar")).
         * To leave the data folder alone the file is virtual: /dev/null (empty, EOF). */
        if (fd < 0 && flags == O_RDONLY){
            const char *bn3 = strrchr(real, '/'); bn3 = bn3 ? bn3+1 : real;
            if (!strcasecmp(bn3, "foobar")){
                fd = open("/dev/null", O_RDONLY);
                static int said = 0;
                if (!said++) fprintf(stderr, "  [file] virtual empty \"foobar\" (disk check skipped)\n");
            } }
        { static int shown=0; if ((getenv("VERBOSE")||getenv("FILELIST")) && (shown<200 || flags != O_RDONLY)){ shown++;
            fprintf(stderr,"  [file] CreateFile%s(\"%s\") -> \"%s\"  %s from=0x%08x\n",
                    g_via_w ? "W" : "A", GS(pn), real, fd>=0?"OPEN":"FAILED", c->eip); } }
        /* (card t_49baaf1c) FILEGREP=a,b,c: log EVERY CreateFile whose guest
         * path contains one of the substrings (comma-separated), whatever the
         * depth of the run -- the generic VERBOSE/FILELIST log stops after 200
         * reads and the level load happens minutes after boot.  Answers "did the
         * engine ever open the level's server.zip / Init.con / GamePlayObjects.con?" */
        { static const char *fg = 0; static int gotf = 0;
          if (!gotf){ gotf = 1; fg = getenv("FILEGREP"); }
          if (fg && *fg){
              const char *hit = 0;
              { const char *p = fg; size_t n;
                while (*p){ const char *q = strchr(p, ','); n = q ? (size_t)(q - p) : strlen(p);
                    if (n){ char pat[64]; if (n >= sizeof pat) n = sizeof pat - 1;
                            memcpy(pat, p, n); pat[n] = 0;
                            if (strstr(GS(pn), pat)){ hit = p; break; } }
                    if (!q) break; p = q + 1; } }
              if (hit){
                  fprintf(stderr,"  [fg] CreateFile%s(\"%s\") -> \"%s\"  %s from=0x%08x\n",
                          g_via_w ? "W" : "A", GS(pn), real, fd>=0?"OPEN":"FAILED", c->eip);
                  fflush(stderr); } } }
        if (fd<0){ g_file_fail++; r=INVALID_HANDLE; set_err(c, wblock ? 5u : errno_to_win(errno));
            fprintf(stderr,"  [file] CANNOT OPEN: \"%s\" -> \"%s\" (disp=%u access=0x%x)\n",
                    GS(pn), real, disp, access);
            /* BFH_FILETRACE=<substr>: the EBP chain that asked for this path
             * (the same probe the W path has). */
            { static const char *ft = 0; static int got = 0, shown = 0;
              if (!got){ got = 1; ft = getenv("BFH_FILETRACE"); }
              if (ft && *ft && strstr(GS(pn), ft) && shown++ < 3){
                  fprintf(stderr, "  [file] trace from 0x%08x ebp=%08x:", c->eip, c->ebp);
                  uint32_t fp = c->ebp;
                  for (int i = 0; i < 12 && fp > 0x05000000u && fp < 0x06000000u; i++){
                      uint32_t ret = MR32(fp + 4), prev = MR32(fp);
                      fprintf(stderr, " %08x", ret);
                      if (prev <= fp) break;
                      fp = prev; }
                  fprintf(stderr, "\n"); } } }
        else {
            uint32_t h=fh_new();
            if(!h){ close(fd); r=INVALID_HANDLE; }
            else { FH*f=fh_get(h); f->fd=fd; f->empty = g_empty_next; g_empty_next = 0;
                   snprintf(f->path,sizeof f->path,"%s",real);
                   if (flags != O_RDONLY){ f->wr = 1; g_open_wr++; }
                   else if (ok && !f->empty){
                       vp_open(f, GS(pn), real, fd);
                       /* a language pack's file, or a mod pack's own (a file the game folder lacks): a pack's bytes */
                       if (f->fd2 < 0 && ((g_lroot[0] && path_under(real, g_lroot)) || (g_mroot[0] && path_under(real, g_mroot))))
                           f->pk = pk_name(real);
                   }
#ifdef GF_CACHE
                   /* a file of the game folder or the language pack, not a movie (NOMOVIES may empty those) */
                   const char *ext = strrchr(real, '.');
                   struct stat st;
                   if (flags == O_RDONLY && ok && !f->empty && !g_open_wr &&
                       ((path_under(real, g_root) && !(g_wroot[0] && path_under(real, g_wroot))) ||
                        (g_lroot[0] && path_under(real, g_lroot))) &&
                       !(ext && (!strcasecmp(ext,".vp6") || !strcasecmp(ext,".vp8") || !strcasecmp(ext,".bik") ||
                                 !strcasecmp(ext,".mpg") || !strcasecmp(ext,".ivf") || !strcasecmp(ext,".webm"))) &&
                       fstat(fd, &st) == 0 && S_ISREG(st.st_mode)){
                       int64_t size = f->fd2 >= 0 ? f->size : (int64_t)st.st_size;
                       char p2[1100] = "";
                       if (f->fd2 >= 0 && !vp_path(GS(pn), p2, sizeof p2, 0)) p2[0] = 0;
                       int i = (f->fd2 < 0 || p2[0]) ? gf_add(GS(pn), real, size) : -1;
                       if (i >= 0 && f->fd2 >= 0 && !g_gf[i].real2 && (g_gf[i].real2 = strdup(p2))){
                           g_gf[i].cut = f->sp_cut; g_gf[i].head = f->sp_head; g_gf[i].bsize = f->sp_bsize; }
                       if (i >= 0 && (f->fd2 < 0) == !g_gf[i].real2){ f->gf = i + 1; f->gf_gen = g_gf_gen; f->size = size; g_gf[i].pk = f->pk; }
                   }
#endif
                   g_file_open++; r=h; }
        }
    }
    else if (!strcmp(n,"ReadFile")){
#ifdef __wasm__
        /* In the browser a read of the install folder can wait for the network
         * (a cache miss of the page's I/O worker, web/src/host/io-worker.ts).
         * The guest lock is released meanwhile, as Windows lets the other
         * threads run during a blocking ReadFile: the loader held it for up
         * to 280 ms per read and stalled the game thread and the DirectSound
         * feeder.  The FH table is static, so f stays valid. */
        void guest_wait_begin(void); void guest_wait_end(void);
        /* NFSU2_TEST_READ_MS=N (test aid): every read takes N ms more, a slow
         * PC's disk or file thread (tests/scripts/roam_crowd_stream.txt) */
        static int read_ms = -1;
        if (read_ms < 0){ const char *e = getenv("NFSU2_TEST_READ_MS"); read_ms = e ? atoi(e) : 0; }
        /* hfr_io_*: framerate.c's fast-forward test pacing plays a frame at
         * the content rate while a read is under way */
        void hfr_io_begin(void); void hfr_io_end(void);
#define READ_UNLOCKED(stmt) do { hfr_io_begin(); guest_wait_begin(); if (read_ms > 0) usleep((useconds_t)read_ms * 1000u); stmt; guest_wait_end(); hfr_io_end(); } while (0)
#else
        void hfr_io_begin(void); void hfr_io_end(void);
#define READ_UNLOCKED(stmt) do { hfr_io_begin(); stmt; hfr_io_end(); } while (0)
#endif
        /* (hFile, lpBuffer, nBytes, lpNumberRead, lpOverlapped)
         * With an OVERLAPPED: the offset is taken from the struct, the result
         * is written to it and hEvent is signalled.  Without that the game
         * waits forever for the asynchronous read to finish.              */
        FH*f=fh_get(A(c,0)); uint32_t buf=A(c,1), len=A(c,2), pnr=A(c,3), ov=A(c,4);
        if(!f||f->fd<0){ if(pnr) MR32(pnr)=0; r=0; }
        else { if(len) mem_commit(buf,len);
               ssize_t got;
               uint64_t _rd0 = now_ns_io();
               if (ov && mem_is_committed(ov+19)){
                   uint64_t off = (uint64_t)MR32(ov+8) | ((uint64_t)MR32(ov+12) << 32);
                   if (f->fd2 >= 0) READ_UNLOCKED(got = vp_pread(f, g_mem+buf, len, (int64_t)off));
                   else { int fd = f->fd; READ_UNLOCKED(got = pread(fd, g_mem+buf, len, (off_t)off)); }
                   if(got<0) got=0;
                   pr_note(f, buf, got, (int64_t)off);
                   MR32(ov+0) = 0;                      /* Internal = STATUS_SUCCESS */
                   MR32(ov+4) = (uint32_t)got;          /* InternalHigh = bytes read */
                   uint32_t hev = MR32(ov+16);
                   if (hev){ void win32_signal_event(uint32_t); win32_signal_event(hev); }
                   { const char *mf2 = getenv("MUTEFILE");
                     const char *ms2 = getenv("MUTESIZE");
                     const char *mn2 = getenv("MUTEMIN");
                     long msz2 = ms2 ? atol(ms2) : 0, mmin2 = mn2 ? atol(mn2) : 0;
                     if (mf2 && *mf2 && got > 0 && strstr(f->path, mf2)
                         && (mmin2 ? ((long)len >= mmin2) : (!msz2 || (long)len == msz2)))
                         memset(g_mem+buf, 0, (size_t)got); }
                   g_overlapped_reads++;
               } else if (f->empty){
                   got = 0;                       /* immediate end of file */
               } else if (f->fd2 >= 0){           /* with a vinyl pack: one file of the two, read at the handle's position */
                   READ_UNLOCKED(got = vp_pread(f, g_mem+buf, len, f->pos));
                   if(got<0) got=0;
                   pr_note(f, buf, got, f->pos);
                   f->pos += got;
               } else if (f->gf){                 /* a kept descriptor: the position is the handle's */
                   { int fd = f->fd; off_t at = (off_t)f->pos; READ_UNLOCKED(got = pread(fd, g_mem+buf, len, at)); }
                   if(got<0) got=0;
                   pr_note(f, buf, got, f->pos);
                   f->pos += got;
               } else {
                   { int fd = f->fd; READ_UNLOCKED(got = read(fd, g_mem+buf, len)); }
                   if(got<0) got=0;
                   if (f->pk && got > 0) pr_note(f, buf, got, (int64_t)lseek(f->fd, 0, SEEK_CUR) - got);
               }
               /* MUTEFILE=<part>: fill the reads of the matching file with
                * ZEROS.  To measure objectively whether sound effects remain
                * once the music stream (sdat.viv) is silenced.  We do not
                * return end of file, so the streaming logic keeps running
                * normally -- only the content goes silent. */
               { const char *mf = getenv("MUTEFILE");
                 const char *ms = getenv("MUTESIZE");
                 const char *mn = getenv("MUTEMIN");
                 long msz = ms ? atol(ms) : 0, mmin = mn ? atol(mn) : 0;
                 if (mf && *mf && got > 0 && strstr(f->path, mf)
                     && (mmin ? ((long)len >= mmin) : (!msz || (long)len == msz)))
                     memset(g_mem+buf, 0, (size_t)got); }
               if(pnr) MR32(pnr)=(uint32_t)got;
               /* BFH_READDBG=<substring>: bytes actually handed to the guest
                * for the matching file.  Diagnoses a parser that fails on a
                * file the HLE claims to have opened (encoding, truncation,
                * short reads) without the audio_time() call READLOG makes. */
               { const char *rd = getenv("BFH_READDBG");
                 if (rd && *rd && got > 0 && strstr(f->path, rd)){
                     fprintf(stderr, "  [read] %-30s want=%-8u got=%-8ld at=%-9lld first=",
                             f->path, len, (long)got, (long long)(f->pos - got));
                     for (int i2 = 0; i2 < 8 && i2 < got; i2++) fprintf(stderr, "%02x ", MR8(buf + (uint32_t)i2));
                     fprintf(stderr, "\n"); } }
               if (getenv("READLOG")){
                   const char *bn = strrchr(f->path,'/'); bn = bn?bn+1:f->path;
                   double audio_time(void);
                   fprintf(stderr,"  [read] t=%8.3f %-28s wanted=%-9u got=%-9ld time=%.2f ms\n",
                           audio_time(), bn, len, (long)got,
                           (double)(now_ns_io() - _rd0)/1e6);
               }
               if (got > 0) snprintf(g_last_read, sizeof g_last_read, "%s", f->path);
               g_file_read++; g_bytes_read += (uint64_t)got; r=1; }
    }
    else if (!strcmp(n,"GetOverlappedResult")){
        /* (hFile, lpOverlapped, lpNumberOfBytesTransferred, bWait) */
        uint32_t ov=A(c,1), pn=A(c,2);
        if (ov && pn && mem_is_committed(ov+7)) MR32(pn) = MR32(ov+4);
        r=1; }
    else if (!strcmp(n,"HasOverlappedIoCompleted")){ r=1; }
    else if (!strcmp(n,"WriteFile")){
        FH*f=fh_get(A(c,0)); uint32_t buf=A(c,1), len=A(c,2), pnw=A(c,3);
        if(!f||f->fd<0){
            uint32_t h=A(c,0);
            if(h>=0x10u && h<=0x13u && len){ mem_commit(buf,len);
                /* Whole lines, on stderr: in order with the runtime's own
                 * log (stdout is block-buffered in a log file), one prefix per
                 * line however the CRT splits its writes (server.dll's
                 * LOGFILE is "$stderr"). */
                static char lb[512]; static size_t ln = 0;
                for (uint32_t i = 0; i < len; i++){
                    char ch = (char)MR8(buf + i);
                    if (ch != '\n' && ch != '\r' && ln < sizeof lb - 1){ lb[ln++] = ch; continue; }
                    if (ch == '\r') continue;
                    if (ln){ fprintf(stderr, "[guest] %.*s\n", (int)ln, lb); ln = 0; }
                } }
            if(pnw) MR32(pnw)=len; r=1; }
        else { ssize_t w=write(f->fd, g_mem+buf, len); if(w<0)w=0;
               if(pnw) MR32(pnw)=(uint32_t)w; r=1; }
    }
    else if (!strcmp(n,"SetFilePointer")){
        FH*f=fh_get(A(c,0)); int32_t dist=(int32_t)A(c,1); uint32_t method=A(c,3);
        if(!f||f->fd<0) r=0xFFFFFFFFu;
        else if (f->gf || f->fd2 >= 0){
            int64_t p = (method==1 ? f->pos : method==2 ? f->size : 0) + dist;
            if (p < 0) r=0xFFFFFFFFu; else { f->pos = p; r=(uint32_t)p; }
        }
        else { int wh = method==1?SEEK_CUR : (method==2?SEEK_END:SEEK_SET);
               off_t p = lseek(f->fd, dist, wh);
               r = (p<0)?0xFFFFFFFFu:(uint32_t)p; }
    }
    else if (!strcmp(n,"GetFileSize")){
        FH*f=fh_get(A(c,0)); uint32_t ph=A(c,1);
        if(!f||f->fd<0) r=0xFFFFFFFFu;
        else if (f->gf || f->fd2 >= 0){ r=(uint32_t)f->size; if(ph) MR32(ph)=(uint32_t)((uint64_t)f->size>>32); }
        else { struct stat st; if(fstat(f->fd,&st)==0){ r=(uint32_t)st.st_size;
                 if(ph) MR32(ph)=(uint32_t)(((uint64_t)st.st_size)>>32); } else r=0xFFFFFFFFu; }
    }
    else if (!strcmp(n,"GetFileTime")){         /* (hFile, lpCreation, lpLastAccess, lpLastWrite) */
        /* server.dll stamps its version string with SPEED2.EXE's write time */
        FH*f=fh_get(A(c,0)); struct stat st;
        if(!f||f->fd<0||fstat(f->fd,&st)!=0) r=0;
        else {
#ifdef __wasm__
            /* WASI has no birth time: the status-change time stands in */
            const struct timespec *ts[3] = { &st.st_ctim, &st.st_atim, &st.st_mtim };
#elif defined(__linux__)
            const struct timespec *ts[3] = { &st.st_ctim, &st.st_atim, &st.st_mtim };
#else
            const struct timespec *ts[3] = { &st.st_birthtimespec, &st.st_atimespec, &st.st_mtimespec };
#endif
            for (int k = 0; k < 3; k++){ uint32_t p=A(c,1+k); if(!p) continue;
                uint64_t ft = ((uint64_t)ts[k]->tv_sec + 11644473600ull) * 10000000ull + (uint64_t)ts[k]->tv_nsec / 100u;
                mem_commit(p,8); MR32(p)=(uint32_t)ft; MR32(p+4)=(uint32_t)(ft>>32); }
            r=1; }
    }
    else if (!strcmp(n,"SetEndOfFile")){
        FH*f=fh_get(A(c,0));
        if(f&&f->fd>=0){ off_t p=lseek(f->fd,0,SEEK_CUR); r=(ftruncate(f->fd,p)==0); } else r=0;
    }
    else if (!strcmp(n,"FlushFileBuffers")){ FH*f=fh_get(A(c,0)); if(f&&f->fd>=0) fsync(f->fd); r=1; }
    else if (!strcmp(n,"CloseHandle")){
        FH*f=fh_get(A(c,0));
        if(!f) return 0;                       /* not ours - let the other layer handle it */
#ifdef GF_CACHE
        if(f->fd>=0 && f->gf && f->gf_gen == g_gf_gen && !g_open_wr) gf_fd_keep(f->gf - 1, f->fd, f->fd2);
        else
#endif
        { if(f->fd>=0) close(f->fd); if(f->fd2>=0) close(f->fd2); }
        if(f->dir) closedir(f->dir);
        if(f->wr){ if (f->fd >= 0 && is_profile(f->path)){ garage_profile_written(f->path); savegame_profile_written(); } g_open_wr--; }
        f->used=0; r=1;
    }
    else if (!strcmp(n,"GetFileAttributesA")){
      get_attrs:;
        char real[1024]; resolve(GS(A(c,0)), real, sizeof real);
        struct stat st;
        if(stat(real,&st)!=0){ r=0xFFFFFFFFu; set_err(c, errno_to_win(errno)); }
        else r = S_ISDIR(st.st_mode) ? 0x10u : 0x80u;   /* DIRECTORY / NORMAL */
        /* (card t_49baaf1c) o teste "este arquivo existe" do FileManager
         * ([fm]->vt+0x1c) NAO passa por CreateFile, entao sem isto e' invisivel
         * se o engine chega a perguntar por GamePlayObjects.con / Init.con.
         * FILEGREP=<lista> liga o log destes probes (mesmo filtro do CreateFile). */
        { static const char *fg2 = 0; static int got2 = 0;
          if (!got2){ got2 = 1; fg2 = getenv("FILEGREP"); }
          if (fg2 && *fg2){
              const char *p = fg2;
              while (*p){ const char *q = strchr(p, ','); size_t n2 = q ? (size_t)(q - p) : strlen(p);
                  if (n2){ char pat[64]; const char *hit = 0;
                      if (n2 >= sizeof pat) n2 = sizeof pat - 1;
                      memcpy(pat, p, n2); pat[n2] = 0;
                      if (strstr(GS(A(c,0)), pat)) hit = p;
                      if (hit){
                          fprintf(stderr, "  [fg] exists(\"%s\") -> 0x%x (real \"%s\")\n",
                                  GS(A(c,0)), r, real);
                          fflush(stderr); break; } }
                  if (!q) break; p = q + 1; } } }
        if (getenv("FILELIST")) fprintf(stderr, "  [file] GetFileAttributesA(\"%s\") -> 0x%x\n", GS(A(c,0)), r);
    }
    else if (!strcmp(n,"SetFileAttributesA")){
        /* Accepted and ignored: attributes never reach the host file. */
        fprintf(stderr, "[write] SetFileAttributesA \"%s\" (ignored, nothing written)\n", GS(A(c,0)));
        r=1; }
    else if (!strcmp(n,"DeleteFileA")){
      delete_file:;
        char real[1024]; resolve_w(GS(A(c,0)), real, sizeof real);
        if (!write_allowed("DeleteFileA", GS(A(c,0)), real)){ r = 0; set_err(c, 5u); }   /* ERROR_ACCESS_DENIED */
        else { r = (unlink(real)==0); if (!r) set_err(c, errno_to_win(errno));
               else if (is_profile(real)) garage_profile_deleted(real); }
    }
    else if (!strcmp(n,"GetFullPathNameA")){
        /* (lpFileName, nBufferLength, lpBuffer, lpFilePart)  v12na: was a stub
         * returning 0 with the buffer untouched -> the CRT (_fullpath,
         * 0x75FF1E) handed garbage to the profile code, which then
         * enumerated a garbage path (0xFF bytes, then a "*" pattern) and never
         * saved/found profiles.
         * Current directory is the virtual "C:\NFSU2" (GetCurrentDirectoryA). */
        const char *src = GS(A(c,0)); uint32_t nb = A(c,1), buf = A(c,2), pfp = A(c,3);
        char full[1024];
        int abs_ = (src[0] && src[1] == ':') || src[0] == '\\' || src[0] == '/';
        if (abs_ && src[0] != '\\' && src[0] != '/') snprintf(full, sizeof full, "%s", src);
        else if (abs_) snprintf(full, sizeof full, "C:%s", src);
        else snprintf(full, sizeof full, "C:\\NFSU2\\%s", src);
        for (char *q = full; *q; q++) if (*q == '/') *q = '\\';
        uint32_t len = (uint32_t)strlen(full);
        if (!buf || nb < len + 1) r = len + 1;
        else {
            mem_commit(buf, len + 1); memcpy(g_mem + buf, full, len + 1);
            if (pfp){ const char *ls = strrchr(full, '\\');
                      mem_commit(pfp, 4);
                      MR32(pfp) = (ls && ls[1]) ? buf + (uint32_t)(ls + 1 - full) : 0u; }
            r = len;
        }
        if (getenv("FILELIST")) fprintf(stderr, "  [file] GetFullPathNameA(\"%s\") -> \"%s\"\n", src, full);
    }
    else if (!strcmp(n,"SHGetFolderPathA")){
        /* (hwnd, csidl, hToken, dwFlags, pszPath) -> S_OK
         * We return the virtual root; resolve() maps it to the game folder.
         * If it comes back empty the game cannot find its save/profile folder. */
        uint32_t pp=A(c,4);
        if (pp){ mem_commit(pp, 260); snprintf((char*)(g_mem+pp), 260, "C:\\NFSU2"); }
        r=0; }
    else if (!strcmp(n,"SHGetFolderPathW")){
        /* (hwnd, csidl, hToken, dwFlags, pszPath) -> S_OK
         * The engine asks for CSIDL_PERSONAL (5) once, at 0x8367f8, with the
         * output buffer on its own frame (`lea eax,[ebp]`), and then builds
         * "<that>\\Battlefield Heroes\\General.con" from it.  Left
         * UNIMPLEMENTED the call returned 0 -- "success" -- *without writing
         * the buffer*, so the game composed its user profile path out of
         * stack garbage (measured: 0xff-filled words, the source of the
         * `bad string object ... p=000000ff` copies and of the settings
         * lookups that came back empty).  A successful call must write a
         * valid, NUL-terminated UTF-16 path: the same virtual root the A
         * variant returns, which resolve_w() maps onto the game folder. */
        uint32_t pp = A(c,4);
        const char *root = "C:\\NFSU2";
        if (pp){
            mem_commit(pp, 2u*260u);
            uint32_t i = 0;
            for (; root[i] && i < 259u; i++) MR16(pp + 2u*i) = (uint16_t)(unsigned char)root[i];
            MR16(pp + 2u*i) = 0;
        }
        r = 0;                                    /* S_OK */
        if (getenv("FILELIST")) fprintf(stderr, "  [file] SHGetFolderPathW(csidl=%u) -> \"%s\"\n", A(c,1), root);
    }
    else if (!strcmp(n,"CreateDirectoryA")){
      create_dir:;
        char real[1024]; resolve_w(GS(A(c,0)), real, sizeof real);
        struct stat st;
        if (stat(real, &st) == 0 && S_ISDIR(st.st_mode)) r = 1;      /* nothing to write */
        else if (!write_allowed("CreateDirectoryA", GS(A(c,0)), real)) r = 0;
        else { mkparents(real); r = (mkdir(real,0755)==0 || errno==EEXIST); }
        if (getenv("FILELIST")) fprintf(stderr, "  [file] CreateDirectoryA(\"%s\") -> %u\n", GS(A(c,0)), r);
    }
    else if (!strcmp(n,"RemoveDirectoryA")){
        /* Profile Manager > Delete: DeleteFileA of the save, then this on
         * its folder.  Left unimplemented, the empty folder stayed and the
         * profile came back on the next launch ("Unable to load <NAME>").
         * Only an overlay folder can go (no whiteouts); never a root. */
        char real[1024]; resolve_w(GS(A(c,0)), real, sizeof real);
        if (!strcmp(real, g_wroot[0] ? g_wroot : g_root)){ r = 0; set_err(c, 5u); }
        else if (!write_allowed("RemoveDirectoryA", GS(A(c,0)), real)){ r = 0; set_err(c, 5u); }
        else { r = (rmdir(real)==0);
               if (!r) set_err(c, errno == ENOTEMPTY ? 145u : errno_to_win(errno)); }   /* ERROR_DIR_NOT_EMPTY */
        if (getenv("FILELIST")) fprintf(stderr, "  [file] RemoveDirectoryA(\"%s\") -> %u\n", GS(A(c,0)), r);
    }
    else if (!strcmp(n,"SHFileOperationW")){
        /* (LPSHFILEOPSTRUCTW): the profile code uses FO_DELETE/FO_MOVE on its
         * save folder, and bfheroes.exe imports only the W form.  hwnd +0,
         * wFunc +4, pFrom +8, pTo +12; pFrom is a double-NUL-terminated list. */
        uint32_t op = A(c,0);
        uint32_t fn = op ? MR32(op+4) : 0, from = op ? MR32(op+8) : 0, to = op ? MR32(op+12) : 0;
        int cnt = 0;
        if (from) for (uint32_t fp = from, tp = to; MR16(fp); ){
            char src[1024], dst[1024], a[1024], b[1024];
            w2a(fp, src, sizeof src); dst[0] = 0;
            if (tp && MR16(tp)) w2a(tp, dst, sizeof dst);
            resolve_w(src, a, sizeof a);
            int not_root = strcmp(a, g_root) && (!g_wroot[0] || strcmp(a, g_wroot));
            if (fn == 3){                                   /* FO_DELETE */
                if (not_root && unlink(a) != 0) rmdir(a);
            } else if (dst[0]){                             /* FO_MOVE(1)/FO_COPY(2)/FO_RENAME(4) */
                resolve_w(dst, b, sizeof b); mkparents(b);
                if (fn == 2) copy_file(a, b); else rename(a, b);
            }
            cnt++;
            while (MR16(fp)) fp += 2; fp += 2;
            if (tp){ while (MR16(tp)) tp += 2; tp += 2; }
        }
        r = 0;                                              /* 0 = success */
        if (getenv("FILELIST")) fprintf(stderr, "  [file] SHFileOperationW fn=%u entries=%d\n", fn, cnt);
    }
    else if (!strcmp(n,"MoveFileA")){
      move_file:;
        char a[1024],b[1024]; resolve(GS(A(c,0)),a,sizeof a); resolve_w(GS(A(c,1)),b,sizeof b);
        if (!write_allowed("MoveFileA (target)", GS(A(c,1)), b)) r = 0;
        else {
            mkparents(b);
            /* If the source is in the game root (read-only), copy instead of moving. */
            if ((g_wroot[0] && !path_under(a, g_wroot)) || (g_ro_root && path_under(a, g_root)))
                r = (uint32_t)copy_file(a, b);
            else r = write_allowed("MoveFileA (source)", GS(A(c,0)), a) && rename(a,b)==0;
            if (r && is_profile(b)){ garage_profile_written(b); savegame_profile_written(); }
        }
    }
    else if (!strcmp(n,"CopyFileA")){
      copy_file:;
        char a[1024],b[1024]; resolve(GS(A(c,0)),a,sizeof a); resolve_w(GS(A(c,1)),b,sizeof b);
        r = write_allowed("CopyFileA (target)", GS(A(c,1)), b) ? (uint32_t)copy_file(a, b) : 0;
    }
    /* --- directory scan: WIN32_FIND_DATAA (320 bytes), +0 attr, +44 name --- */
    else if (!strcmp(n,"FindFirstFileA")){
      find_first:;
        const char *spec = GS(A(c,0));
        char win[1024]; snprintf(win,sizeof win,"%s",spec);
        char *bs = strrchr(win,'\\'); char *fs2 = strrchr(win,'/');
        char *sep = bs>fs2?bs:fs2;
        char pat[128]="*";
        if (sep){ snprintf(pat,sizeof pat,"%s",sep+1); *sep=0; } else { snprintf(pat,sizeof pat,"%s",win); win[0]=0; }
        /* With the save overlay active, the folder in the write root is
         * scanned first, then the one in the game root (no name is given twice). */
        char real[1024], wreal[1024]; wreal[0] = 0;
        if (win[0]){
            resolve_in(g_root, win, real, sizeof real);
            struct stat st_;
            if (stat(real, &st_) != 0 || !S_ISDIR(st_.st_mode)){
                pack_materialize(win);                 /* a folder that only exists inside a .zip */
                resolve_in(g_root, win, real, sizeof real); }
        } else snprintf(real,sizeof real,"%s",g_root);
        if (g_wroot[0]){
            if (win[0]) resolve_in(g_wroot, win, wreal, sizeof wreal);
            else snprintf(wreal, sizeof wreal, "%s", g_wroot); }
        DIR *d1 = wreal[0] ? opendir(wreal) : 0;
        DIR *d2 = opendir(real);
        if(!d1 && !d2){ r=INVALID_HANDLE; set_err(c, 3u); }   /* ERROR_PATH_NOT_FOUND */
        else { uint32_t h=fh_new(); FH*f=fh_get(h);
               if(!f){ if(d1) closedir(d1); if(d2) closedir(d2); r=INVALID_HANDLE; }
               else { f->dir=d1; f->dir2=d2; snprintf(f->pat,sizeof f->pat,"%s",pat);
                      snprintf(f->path1,sizeof f->path1,"%s",wreal);
                      snprintf(f->path,sizeof f->path,"%s",real);
                      char nm[260], full[1300];
                      if (!find_next(f, nm, sizeof nm, full, sizeof full)){
                          if(f->dir) closedir(f->dir); if(f->dir2) closedir(f->dir2);
                          f->used=0; r=INVALID_HANDLE; set_err(c, 2u); }   /* ERROR_FILE_NOT_FOUND */
                      else { find_fill(A(c,1), nm, full); r=h; } } }
        if (getenv("FILELIST")) fprintf(stderr, "  [file] FindFirstFile%s(\"%s\") -> %s\n", g_via_w?"W":"A", spec,
                                        r == INVALID_HANDLE ? "NONE" : "found");
    }
    else if (!strcmp(n,"FindNextFileA")){
      find_next:;
        FH*f=fh_get(A(c,0)); r=0; char nm[260], full[1300];
        if(f && (f->dir || f->dir2) && find_next(f, nm, sizeof nm, full, sizeof full)){
            find_fill(A(c,1), nm, full); r=1; }
        else set_err(c, 18u);                                    /* ERROR_NO_MORE_FILES */
    }
    else if (!strcmp(n,"FindClose")){
        FH*f=fh_get(A(c,0));
        if(f){ if(f->dir) closedir(f->dir); if(f->dir2) closedir(f->dir2); f->used=0; } r=1;
    }
    /* ================= MSVCR90 stdio (the CRT file layer) =================
     * The exe's CRT is the recompiled one: it reaches fopen/fread/fgets/
     * fclose/fseek/ftell through the MSVCR90 IAT, and every one of those is
     * __cdecl (win32.c zeroes their `nargs`, so the lifted call site pops the
     * arguments -- correct, and verified against the real msvcr90.dll
     * epilogues, see tools/gen_msvcr_args.py).
     *
     * MODEL: a `FILE*` is a 0x20-byte MSVC9 FILE block in a private guest
     * arena (so the guest may read _ptr/_cnt/_base/_flag/_file without
     * faulting) and the bytes behind it are a real host FILE* opened on the
     * path this file layer already resolves for CreateFileA/W (mods/ layout,
     * case-insensitive components, write overlay).  Reusing the proven
     * resolver is what keeps a .con/.tweak read identical whether it comes
     * through the Win32 API or through the CRT.
     *
     * WHY NOT a guest FILE arena with our own buffering: the exe never
     * dereferences the block (every stdio entry point is an import we serve),
     * so buffering it ourselves would only add a second, weaker I/O path. */
    else if (!strcmp(n,"fopen") || !strcmp(n,"_fsopen")){
        const char *path = A(c,0) ? GS(A(c,0)) : "";
        const char *mode = A(c,1) ? GS(A(c,1)) : "r";
        r = crt_open_path(path, mode);
        if (!r) { g_file_fail++;
            fprintf(stderr, "  [crt] fopen(\"%s\", \"%s\") -> NULL\n", path, mode); }
        else { static int sd=-1; if(sd<0) sd=getenv("STATDBG")?1:0;
               if (sd && strstr(path, ".zip")) fprintf(stderr,"[zipdbg] fopen(\"%s\",\"%s\") -> OK h=0x%08x\n", path, mode, r);
               { static int fd2=-1; if (fd2<0) fd2=getenv("FOPENDBG")?1:0;
                 if (fd2) fprintf(stderr,"[fopen-ok] \"%s\" mode=%s h=0x%08x\n", path, mode, r); } }
    }
    else if (!strcmp(n,"_wfopen")){
        char p[1024], m[64];
        w2a(A(c,0), p, sizeof p); w2a(A(c,1), m, sizeof m);
        r = crt_open_path(p, m[0] ? m : "r");
        if (!r) { g_file_fail++;
            fprintf(stderr, "  [crt] _wfopen(\"%s\", \"%s\") -> NULL\n", p, m); }
    }
    else if (!strcmp(n,"fclose")){
        CRTF *f = crt_fp_get(A(c,0));
        if (!f){ r = 0xFFFFFFFFu; }                  /* EOF */
        else { if (f->fp) fclose(f->fp); f->fp = 0; f->used = 0; r = 0; }
    }
    else if (!strcmp(n,"fread")){
        /* size_t fread(void *buf, size_t sz, size_t cnt, FILE *f) */
        uint32_t buf = A(c,0), sz = A(c,1), cnt = A(c,2);
        CRTF *f = crt_fp_get(A(c,3));
        uint64_t want = (uint64_t)sz * cnt;
        if (!f || !f->fp || !sz || !cnt) r = 0;
        else {
            if (want > 0x4000000ull) want = 0x4000000ull;
            mem_commit(buf, (uint32_t)want);
            r = (uint32_t)fread(g_mem + buf, sz, cnt, f->fp);
            g_file_read++; g_bytes_read += (uint64_t)r * sz;
        } }
    else if (!strcmp(n,"fwrite")){
        uint32_t buf = A(c,0), sz = A(c,1), cnt = A(c,2);
        FILE *hf = crt_fp_or_std(A(c,3));
        if (!hf || !sz || !cnt) r = 0;
        else { mem_commit(buf, (uint32_t)(sz*cnt));
               { static int gd = -1; if (gd < 0) gd = getenv("GSTDERR") ? 1 : 0;
                 if (gd && hf == stderr){
                     char t[1200]; uint32_t k = 0, tot = sz*cnt;
                     for (uint32_t i = 0; i < tot && k < sizeof t - 8u; i++){
                         unsigned char ch = MR8(buf + i);
                         if (ch == '\n'){ t[k++]='\\'; t[k++]='n'; }
                         else if (ch == '\r'){ t[k++]='\\'; t[k++]='r'; }
                         else if (ch < 32 || ch > 126){ k += (uint32_t)snprintf(t+k, sizeof t-k, "\\x%02x", ch); }
                         else t[k++] = (char)ch; }
                     t[k] = 0;
                     fprintf(stderr, "[gstderr] %u: %s\n", tot, t); } }
               r = (uint32_t)fwrite(g_mem + buf, sz, cnt, hf); } }
    else if (!strcmp(n,"fgets")){
        /* char *fgets(char *dst, int n, FILE *f) */
        uint32_t dst = A(c,0), n2 = A(c,1);
        CRTF *f = crt_fp_get(A(c,2));
        if (!f || !f->fp || !n2 || n2 > 0x100000u) r = 0;
        else { static char line[0x100000];
            if (!fgets(line, (int)n2, f->fp)) r = 0;
            else { size_t ln = strlen(line); mem_commit(dst, (uint32_t)ln + 1u);
                   memcpy(g_mem + dst, line, ln + 1u); r = dst; } } }
    else if (!strcmp(n,"fputs")){
        uint32_t sp = A(c,0);
        CRTF *f = crt_fp_get(A(c,1));
        if (!f || !f->fp || !sp || !mem_is_committed(sp)) r = 0xFFFFFFFFu;
        else r = (uint32_t)fputs(GS(sp), f->fp); }
    else if (!strcmp(n,"fprintf")){
        /* int fprintf(FILE *f, const char *fmt, ...): __cdecl, so the format
         * arguments sit on the guest stack after the two pointers.  This is
         * how the engine writes its own log file (call site 0x00403402), which
         * stayed empty while the import fell through to the stub.  The body is
         * formatted with the same guest-vararg formatter the printf family
         * uses (win32_ext.c) into a scratch page outside the path scratch. */
        extern uint32_t guest_vformat(uint32_t,uint32_t,const char*,uint32_t);
        uint32_t fmt = A(c,1);
        FILE *hf = crt_fp_or_std(A(c,0));
        if (!hf || !fmt || !mem_is_committed(fmt)) r = 0xFFFFFFFFu;
        else {
            uint32_t scratch = 0x0F0C0000u;      /* free: paths live in 0x0F06..0x0F0B */
            uint32_t n2 = guest_vformat(scratch, 4096u, GS(fmt), c->esp + 8u);
            r = (uint32_t)fwrite(g_mem + scratch, 1, n2, hf);
        } }
    else if (!strcmp(n,"vfprintf")){
        /* int vfprintf(FILE *f, const char *fmt, va_list ap): CPython 2.3.4
         * prints its verbose import trace and every traceback this way. */
        extern uint32_t guest_vformat(uint32_t,uint32_t,const char*,uint32_t);
        uint32_t fmt = A(c,1), va = A(c,2);
        FILE *hf = crt_fp_or_std(A(c,0));
        if (!hf || !fmt || !mem_is_committed(fmt)) r = 0xFFFFFFFFu;
        else {
            uint32_t scratch = 0x0F0D0000u;
            uint32_t n2 = guest_vformat(scratch, 8192u, GS(fmt), va);
            r = (uint32_t)fwrite(g_mem + scratch, 1, n2, hf);
        } }
    else if (!strcmp(n,"fseek")){
        CRTF *f = crt_fp_get(A(c,0));
        if (!f || !f->fp) r = 0xFFFFFFFFu;
        else { r = (uint32_t)fseek(f->fp, (long)(int32_t)A(c,1), (int)A(c,2));
               { static int sd=-1; if(sd<0) sd=getenv("STATDBG")?1:0;
                 if (sd && (int)A(c,2)!=0) fprintf(stderr,"[zipdbg] fseek(h=%08x off=%d whence=%d) -> %u pos=%ld\n",
                        A(c,0), (int)(int32_t)A(c,1), (int)A(c,2), r, (long)ftell(f->fp)); } } }
    else if (!strcmp(n,"ftell")){
        CRTF *f = crt_fp_get(A(c,0));
        r = (f && f->fp) ? (uint32_t)(int32_t)ftell(f->fp) : 0xFFFFFFFFu; }
    else if (!strcmp(n,"fflush")){
        if (!A(c,0)) r = (uint32_t)fflush(0);
        else { FILE *hf = crt_fp_or_std(A(c,0)); r = hf ? (uint32_t)fflush(hf) : 0; } }
    else if (!strcmp(n,"feof")){
        CRTF *f = crt_fp_get(A(c,0)); r = (f && f->fp) ? (uint32_t)feof(f->fp) : 1u; }
    else if (!strcmp(n,"ferror")){
        CRTF *f = crt_fp_get(A(c,0)); r = (f && f->fp) ? (uint32_t)ferror(f->fp) : 0; }
    else if (!strcmp(n,"fputc") || !strcmp(n,"putc")){
        /* int fputc(int ch, FILE *f): CPython's file objects flush a char
         * at a time onto the C stream they wrap. */
        int ch = (int)A(c,0); FILE *hf = crt_fp_or_std(A(c,1));
        r = hf ? (uint32_t)(int32_t)fputc(ch, hf) : 0xFFFFFFFFu; }
    else if (!strcmp(n,"_fileno")){
        CRTF *f = crt_fp_get(A(c,0));
        if (f) r = (uint32_t)(3 + (uint32_t)(f - g_crtf));
        else if (A(c,0) && mem_is_committed(A(c,0) + 0x14u)) r = MR32(A(c,0) + 0x10u);
        else r = 0xFFFFFFFFu; }
    /* ---- the character-level read path -------------------------------------
     * CPython 2.3.4's tokenizer does NOT use fread/fgets: `tok_underflow_file`
     * pulls one character at a time with `getc()` and pushes back with
     * `ungetc()`, and `PyParser_ASTFromFile`/`file_read` add `rewind`,
     * `setvbuf`, `clearerr`, `fgetpos`/`fsetpos`.  Measured on the very first
     * module it parsed (pylib-2.3.4.zip\warnings.py, 8833 bytes, opened and
     * fstat'ed fine):
     *     UNIMPLEMENTED MSVCR71.dll!getc   (from 0x7088c520)
     *     UNIMPLEMENTED MSVCR71.dll!ungetc (from 0x7088c544)
     * `getc` answered 0 = NUL, so the tokenizer saw a file of NULs and the
     * parser produced an EMPTY module: no sub-import, no exception. */
    else if (!strcmp(n,"getc") || !strcmp(n,"fgetc")){
        FILE *hf = crt_fp_or_std(A(c,0));
        r = hf ? (uint32_t)(int32_t)fgetc(hf) : 0xFFFFFFFFu; }
    else if (!strcmp(n,"ungetc")){
        FILE *hf = crt_fp_or_std(A(c,1));
        r = hf ? (uint32_t)(int32_t)ungetc((int)A(c,0), hf) : 0xFFFFFFFFu; }
    else if (!strcmp(n,"rewind")){
        FILE *hf = crt_fp_or_std(A(c,0));
        if (hf){ rewind(hf); r = 0; } else r = 0xFFFFFFFFu; }
    else if (!strcmp(n,"clearerr")){
        FILE *hf = crt_fp_or_std(A(c,0));
        if (hf) clearerr(hf);
        r = 0; }
    else if (!strcmp(n,"setvbuf")){
        /* int setvbuf(FILE *, char *buf, int mode, size_t size).  The guest's
         * buffer lives in guest memory, so it cannot become the host stream's
         * buffer: accept the request and keep the host buffering.  Answering
         * -1 here makes CPython raise on every file object that asks for a
         * buffer size, and PyFile_SetBufSize asks for every source file. */
        r = crt_fp_or_std(A(c,0)) ? 0u : 0xFFFFFFFFu; }
    else if (!strcmp(n,"fgetpos")){
        /* MSVC fpos_t is a 32-bit long: write the offset the guest can hold. */
        FILE *hf = crt_fp_or_std(A(c,0)); uint32_t pp = A(c,1);
        long t = hf ? ftell(hf) : -1;
        if (!hf || t < 0) r = 0xFFFFFFFFu;
        else { mem_commit(pp, 4); MR32(pp) = (uint32_t)t; r = 0; } }
    else if (!strcmp(n,"fsetpos")){
        FILE *hf = crt_fp_or_std(A(c,0)); uint32_t pp = A(c,1);
        r = (hf && !fseek(hf, (long)(int32_t)MR32(pp), SEEK_SET)) ? 0u : 0xFFFFFFFFu; }
    else if (!strcmp(n,"_lseek") || !strcmp(n,"_lseeki64")){
        /* long _lseek(int fd, long offset, int whence); __int64 for the 64-bit
         * form (EDX:EAX).  The descriptor is ours, so seek the FILE* behind it
         * and keep the guest's 32-bit stream position truthful. */
        int fd = (int)(int32_t)A(c,0);
        FILE *hf = crt_hfile_of_fd(fd);
        if (!hf) r = 0xFFFFFFFFu;
        else {
            int64_t off = (!strcmp(n,"_lseeki64"))
                        ? (int64_t)(((uint64_t)A(c,2) << 32) | (uint64_t)A(c,1))
                        : (int64_t)(int32_t)A(c,1);
            int wh = (!strcmp(n,"_lseeki64")) ? (int)(int32_t)A(c,3) : (int)(int32_t)A(c,2);
            if (fseek(hf, (long)off, wh)) r = 0xFFFFFFFFu;
            else { long p = ftell(hf);
                   if (!strcmp(n,"_lseeki64")) c->edx = (uint32_t)((uint64_t)p >> 32);
                   r = (uint32_t)(int32_t)p; } } }
    else if (!strcmp(n,"_isatty")){
        int fd = (int)(int32_t)A(c,0);
        FILE *hf = crt_hfile_of_fd(fd);
        r = (hf && isatty(fileno(hf))) ? 1u : 0u; }
    else if (!strcmp(n,"_setmode")){
        /* int _setmode(int fd, int mode): answer the mode now in force.  We do
         * no CRLF translation at all, so the file side is always "binary". */
        r = crt_hfile_of_fd((int)(int32_t)A(c,0)) ? 0x8000u : 0xFFFFFFFFu; }
    else if (!strcmp(n,"_getpid")){
        r = (uint32_t)getpid(); }
    else if (!strcmp(n,"_get_osfhandle") || !strcmp(n,"_sopen") || !strcmp(n,"_open")){
        /* no guest fd table is exposed to the engine; these only appear in the
         * CRT startup plumbing, never on a game path (measured in the log). */
        r = 0xFFFFFFFFu; }
    else if (!strcmp(n,"_read") || !strcmp(n,"_write")){
        int is_wr = n[1] == 'w';
        int fd = (int)A(c,0); uint32_t buf = A(c,1), cnt = A(c,2);
        if (fd >= 0 && fd <= 2){                     /* stdio streams */
            if (is_wr){ if (cnt) fwrite(g_mem + buf, 1, cnt, fd ? stderr : stdout); r = cnt; }
            else r = 0xFFFFFFFFu; }
        else {
            CRTF *f = (fd >= 4 && fd < 3 + CRT_FP_N) ? &g_crtf[fd - 3] : 0;
            if (!f || !f->used || !f->fp || !cnt || cnt > 0x4000000u) r = 0xFFFFFFFFu;
            else if (is_wr) r = (uint32_t)fwrite(g_mem + buf, 1, cnt, f->fp);
            else { mem_commit(buf, cnt); r = (uint32_t)fread(g_mem + buf, 1, cnt, f->fp); } } }
    else if (!strcmp(n,"remove") || !strcmp(n,"_unlink")){
        char real[1024];
        const char *p = A(c,0) ? GS(A(c,0)) : "";
        r = (p[0] && resolve_w(p, real, sizeof real) && !unlink(real)) ? 0 : 0xFFFFFFFFu; }
    else if (!strcmp(n,"rename")){
        char a2[1024], b2[1024];
        const char *pa = A(c,0) ? GS(A(c,0)) : "", *pb = A(c,1) ? GS(A(c,1)) : "";
        r = (pa[0] && pb[0] && resolve(pa, a2, sizeof a2) && resolve_w(pb, b2, sizeof b2)
             && !rename(a2, b2)) ? 0 : 0xFFFFFFFFu; }
    else if (!strcmp(n,"_chmod")){
        char real[1024];
        const char *p = A(c,0) ? GS(A(c,0)) : "";
        r = (p[0] && resolve_w(p, real, sizeof real)
             && !chmod(real, (mode_t)(A(c,1) & 0777u))) ? 0 : 0xFFFFFFFFu; }
    else if (!strcmp(n,"_access")){
        char real[1024];
        const char *p = A(c,0) ? GS(A(c,0)) : "";
        r = (p[0] && resolve(p, real, sizeof real)) ? 0 : 0xFFFFFFFFu; }
    else if (!strcmp(n,"_stat") || !strcmp(n,"_fstat")){
        /* struct _stat (MSVC9, 32-bit): +0 _dev, +4 _ino, +6 _mode,
         * +8 _nlink, +0x14 _size(64), +0x1c/+0x24/+0x2c the times. */
        uint32_t pp = A(c,1); struct stat st; int ok = 0;
        if (!strcmp(n,"_fstat")){
            /* int _fstat(int fd, struct _stat *buf) -- the FIRST argument is a
             * file DESCRIPTOR (what `fileno(fp)`/our `_fileno` returned), not a
             * FILE*.  Reading it as a FILE* made every _fstat fail: measured
             * `[stat] _fstat() -> ok=0 ... past[24..34]=... 0f280080` with
             * pp=05fee3bc, called from 0x70826a26 (dice_py's CRT `_fstat`
             * wrapper, two args: +0xc fd, +0x10 buf).
             *
             * That is the whole "package opens, nothing runs" bug: CPython
             * 2.3.4's load_source_module() begins with
             *     if (fstat(fileno(fp), &st) != 0) {
             *         PyErr_Format(PyExc_IOError, "Cannot get file stat ...");
             *         return NULL;
             *     }
             * so bf2\__init__.py was opened, never stat'ed, never parsed --
             * the importer returned NULL and the caller swallowed it: no
             * sub-import and no traceback, exactly the observed symptom. */
            int fd = (int)(int32_t)A(c,0);
            FILE *hf = 0;
            if (fd >= 0 && fd <= 2) hf = fd == 0 ? stdin : fd == 1 ? stdout : stderr;
            else if (fd >= 3 && fd < 3 + CRT_FP_N && g_crtf[fd - 3].used) hf = g_crtf[fd - 3].fp;
            if (hf) ok = !fstat(fileno(hf), &st);
        }
        else { char real[1024]; const char *p = A(c,0) ? GS(A(c,0)) : "";
               if (p[0] && resolve(p, real, sizeof real)) ok = !stat(real, &st); }
        { static int sd=-1; if(sd<0) sd=getenv("STATDBG")?1:0;
          if (sd) fprintf(stderr,"[stat] %s(%s) -> ok=%d size=%lld mode=%04x (gsize=%u) pp=%08x esp=%08x ebp=%08x"
                           " past[24..34]=%08x %08x %08x %08x\n", n, A(c,0)?GS(A(c,0)):"", ok,
                           ok?(long long)st.st_size:-1LL, (unsigned)(S_ISDIR(st.st_mode)?0x4000u:0x8000u)|0x0100u,
                           (unsigned)sizeof(struct stat), pp, c->esp, c->ebp,
                           MR32(pp+0x24), MR32(pp+0x28), MR32(pp+0x2c), MR32(pp+0x30)); }
        /* MSVC 7.1 (the dice_py runtime) declares struct _stat as 0x24 bytes:
         *   +0 _dev(4) +4 _ino(2) +6 _mode(2) +8 _nlink(2) +0x0a _uid(2)
         *   +0x0c _gid(2) +0x10 _rdev(4) +0x14 _size(4) +0x18/_0x1c/_0x20 times.
         * This used to mem_commit+memset 0x34 bytes (a Linux struct stat's size),
         * i.e. 16 bytes PAST the caller's object: measured as the import thread's
         * ebp/esp turning into 0x7/0xffffffff right after a successful
         * _stat("scripts\\bf2\\__init__.py") -- the import machinery keeps the
         * struct in a tight stack frame.  Zero exactly the object. */
        if (ok && pp && mem_is_committed(pp)){ mem_commit(pp, 0x24); memset(g_mem + pp, 0, 0x24);
            MR32(pp + 0x00) = 0; MR16(pp + 0x04) = 0;
            /* MSVC's S_ISREG/S_ISDIR test the _S_IFMT bits (0xF000): _S_IFDIR 0x4000,
             * _S_IFREG 0x8000.  Without them zipimport's S_ISREG(statbuf.st_mode)
             * is false for pylib-2.3.4.zip, so it backs up a path element, decides
             * the archive is "not a Zip file" and NEVER reads it -- measured: the
             * archive was opened by nobody, sys.path_hooks' zipimporter raised, and
             * the import fell back to a directory search of "pylib-2.3.4.zip\\x.py". */
            MR16(pp + 0x06) = (uint16_t)((S_ISDIR(st.st_mode) ? 0x4000u : 0x8000u) | 0x0100u);
            MR16(pp + 0x08) = 1; MR32(pp + 0x14) = (uint32_t)st.st_size;
            r = 0; } else r = 0xFFFFFFFFu; }
    else return 0;
  done:;
    g_find_wide = 0; g_via_w = 0;
    *out = r;
    return 1;
}

void fileio_report(void){
    fprintf(stderr,"  file: %llu write operations, %llu inside the game folder, %llu blocked (read-only)%s\n",
            (unsigned long long)g_wr_ops, (unsigned long long)g_wr_in_root,
            (unsigned long long)g_wr_blocked, g_ro_root ? "" : "  [game folder writable]");
    if (g_overlapped_reads)
        fprintf(stderr,"  file: %llu asynchronous (overlapped) reads\n",
                (unsigned long long)g_overlapped_reads);
    fprintf(stderr,"  file: %llu opened, %llu could not be opened, %llu reads, %.1f MB; %llu save overlay lookups skipped\n",
            (unsigned long long)g_file_open,(unsigned long long)g_file_fail,
            (unsigned long long)g_file_read,(double)g_bytes_read/1048576.0, (unsigned long long)g_ovc_skips);
#ifdef GF_CACHE
    fprintf(stderr,"  file: %llu opens of the game folder's files known already, %llu of them on a kept descriptor (%d names, %d kept)\n",
            (unsigned long long)g_gf_hits, (unsigned long long)g_gf_fds, g_gf_n, g_gfd_n);
#endif
    { int n = 0; for (int k = 1; k < FH_MAX; k++) n += g_fh[k].used;
      fprintf(stderr,"  file: %d handles open now, at most %d (limit %d), table full %llu times\n",
              n, g_fh_peak, FH_MAX - 1, (unsigned long long)g_fh_full); }
}
