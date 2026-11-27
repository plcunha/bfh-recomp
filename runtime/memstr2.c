/* memstr2: dump SENTENCE-LIKE printable strings from a live process' memory.
 *
 * The BFH guest runs as lifted C inside the host process, so every string the
 * game, the movie and SwiffPlayer build is in this address space.  This dumps
 * only runs that look like prose (>=2 spaces, mostly letters) so the output is
 * reviewable instead of a dump.
 *
 * usage: memstr2 <pid> <out.txt>
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

static FILE *out;

static int prose(const unsigned char *s, size_t n, int wide){
    int spaces = 0, letters = 0, ok = 0;
    for (size_t i = 0; i < n; i++){
        unsigned char ch = s[i * (wide ? 2 : 1)];
        if (ch == ' ') spaces++;
        else if (isalpha(ch)) letters++;
        else if (isdigit(ch) || strchr(".,:;!?'\"()-_/\\%<>[]{}@#$&*+=|~^`", ch)) ok++;
        else return 0;
    }
    (void)ok;
    return spaces >= 2 && letters >= 8 && letters * 10 >= (int)(n * 5);
}

int main(int argc, char **argv){
    if (argc < 3){ fprintf(stderr, "usage: memstr2 <pid> <out>\n"); return 2; }
    char mp[64], mm[64];
    snprintf(mp, sizeof mp, "/proc/%s/maps", argv[1]);
    snprintf(mm, sizeof mm, "/proc/%s/mem", argv[1]);
    out = fopen(argv[2], "w");
    if (!out){ perror("out"); return 1; }
    FILE *f = fopen(mp, "r");
    if (!f){ perror("maps"); return 1; }
    FILE *mem = fopen(mm, "rb");
    if (!mem){ perror("mem"); return 1; }

    static unsigned char buf[8 << 20];
    static char seen[200000][80];
    int nseen = 0;
    char line[512];
    long regions = 0;
    while (fgets(line, sizeof line, f)){
        unsigned long a, b;
        char perms[8], rest[400];
        rest[0] = 0;
        if (sscanf(line, "%lx-%lx %7s %*s %*s %*s %399[^\n]", &a, &b, perms, rest) < 3) continue;
        if (perms[0] != 'r') continue;
        if (strstr(rest, ".so") || strstr(rest, "/usr/") || strstr(rest, "/lib")) continue;
        regions++;
        unsigned long off = 0, size = b - a;
        while (off < size){
            size_t want = size - off > sizeof buf ? sizeof buf : (size_t)(size - off);
            if (fseeko(mem, (off_t)(a + off), SEEK_SET) != 0) break;
            size_t got = fread(buf, 1, want, mem);
            if (!got) break;
            for (size_t i = 0; i < got; ){
                unsigned char ch = buf[i];
                if (ch >= 0x20 && ch < 0x7f){
                    size_t j = i;
                    while (j < got && buf[j] >= 0x20 && buf[j] < 0x7f) j++;
                    size_t n = j - i;
                    if (n >= 14 && n < 400 && prose(buf + i, n, 0)){
                        char key[80]; snprintf(key, sizeof key, "%.70s", (char*)(buf + i));
                        int dup = 0;
                        for (int k = 0; k < nseen && k < 200000; k++) if (!strcmp(seen[k], key)){ dup = 1; break; }
                        if (!dup){
                            if (nseen < 200000) snprintf(seen[nseen++], 80, "%s", key);
                            fprintf(out, "A %08lx %s\n", a + off + i, (char*)(buf + i));
                        }
                    }
                    i = j;
                } else i++;
            }
            /* UTF-16LE pass */
            for (size_t i = 0; i + 3 < got; ){
                if ((buf[i] >= 0x20 && buf[i] < 0x7f) && buf[i+1] == 0){
                    size_t j = i, n = 0;
                    while (j + 1 < got && buf[j] >= 0x20 && buf[j] < 0x7f && buf[j+1] == 0){ j += 2; n++; }
                    if (n >= 14 && n < 400 && prose(buf + i, n, 1)){
                        char tmp[400]; size_t k2 = 0;
                        for (; k2 < n; k2++) tmp[k2] = (char)buf[i + k2*2];
                        tmp[k2] = 0;
                        char key[80]; snprintf(key, sizeof key, "%.70s", tmp);
                        int dup = 0;
                        for (int k = 0; k < nseen && k < 200000; k++) if (!strcmp(seen[k], key)){ dup = 1; break; }
                        if (!dup){
                            if (nseen < 200000) snprintf(seen[nseen++], 80, "%s", key);
                            fprintf(out, "W %08lx %s\n", a + off + i, tmp);
                        }
                    }
                    i = j;
                } else i++;
            }
            off += got;
        }
    }
    fprintf(stderr, "regions=%ld strings=%d\n", regions, nseen);
    fclose(out); fclose(f); fclose(mem);
    return 0;
}
