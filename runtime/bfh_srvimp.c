/* BFH has no lifted server.dll module (the nfsu2 project lifts SPEED2 server.dll
 * separately); define the server import table as empty so win32_init's
 * g_imp_count + g_srv_imp_count math and its memcpy stay valid. */
#include <stdint.h>
typedef struct { uint32_t iat; const char*dll; const char*name; int nargs; } ImpEnt;
const ImpEnt g_srv_imp[1] = {{0,0,0,0}};
const uint32_t g_srv_imp_count = 0;
/* empty identity: module.c reads info->name[0] to tell "not lifted" */
#include "module.h"
const ModInfo g_srv_modinfo = { "", "", 0, 0, 0, 0, 0, 0, 0 };
