/* user32 for the portable host. There is no real window: the milestone this host has to reach is the call the
 * engine makes to create its window, so CreateWindowExA records the class, title and size and the host stops at the
 * message loop with the boot log already written. */
#include "port.h"
#include <stdlib.h>

int g_window_created;
uint32_t g_window_hwnd;
static int g_stop_at_loop;

typedef struct { uint32_t hwnd; char cls[64]; char title[256]; int x, y, w, h; uint32_t style; } Window;
static Window windows[16];
static int window_count;
static uint32_t next_hwnd = 0x00010000u;
static uint32_t next_atom = 0xC000u;

static Window* win_find(uint32_t h) {
    for (int i = 0; i < window_count; i++) if (windows[i].hwnd == h) return &windows[i];
    return 0;
}

static void hle_RegisterClassExA(CPU* c) {
    uint32_t p = ARG(0);
    uint32_t style = H32(p + 0);
    uint32_t wndproc = H32(p + 4);
    const char* name = (const char*)(uintptr_t)H32(p + 36);
    (void)style;
    port_note("RegisterClassExA(\"%s\", wndproc=%08x) = atom %04x", name ? name : "?", wndproc, next_atom);
    c->eax = next_atom++;
}
static void hle_RegisterClassA(CPU* c) { hle_RegisterClassExA(c); }
static void hle_UnregisterClassA(CPU* c) { c->eax = 1; }

static void hle_CreateWindowExA(CPU* c) {
    const char* cls = GSTR(ARG(1));
    const char* title = GSTR(ARG(2));
    int x = (int)ARG(4), y = (int)ARG(5), w = (int)ARG(6), h = (int)ARG(7);
    uint32_t hwnd = next_hwnd;
    next_hwnd += 0x100;
    Window* win = &windows[window_count < 16 ? window_count++ : 15];
    memset(win, 0, sizeof *win);
    win->hwnd = hwnd;
    snprintf(win->cls, sizeof win->cls, "%s", cls ? cls : "?");
    snprintf(win->title, sizeof win->title, "%s", title ? title : "?");
    win->x = x; win->y = y; win->w = w; win->h = h;
    win->style = ARG(3);
    g_window_created = 1;
    g_window_hwnd = hwnd;
    port_note("CreateWindowExA class=\"%s\" title=\"%s\" pos=%d,%d size=%dx%d style=%08x -> hwnd %08x",
              win->cls, win->title, x, y, w, h, win->style, hwnd);
    port_note("MILESTONE: the engine created its window (hwnd %08x, \"%s\")", hwnd, win->title);
    c->eax = hwnd;
}

static void hle_DefWindowProcA(CPU* c) { c->eax = 0; }
static void hle_SendMessageA(CPU* c) { c->eax = 0; }
static void hle_PostMessageA(CPU* c) { c->eax = 1; }
static void hle_DestroyWindow(CPU* c) { port_note("DestroyWindow(%08x)", ARG(0)); c->eax = 1; }
static void hle_ShowWindow(CPU* c) {
    Window* w = win_find(ARG(0));
    port_note("ShowWindow(%08x, %u)%s", ARG(0), ARG(1), w ? "" : " (unknown hwnd)");
    c->eax = 1;
}
static void hle_UpdateWindow(CPU* c) { c->eax = 1; }
static void hle_MoveWindow(CPU* c) { c->eax = 1; }
static void hle_SetWindowPos(CPU* c) { c->eax = 1; }
static void hle_SetWindowTextA(CPU* c) {
    Window* w = win_find(ARG(0));
    if (w) snprintf(w->title, sizeof w->title, "%s", GSTR(ARG(1)));
    c->eax = 1;
}
static void hle_SetWindowLongA(CPU* c) { c->eax = 0; }
static void hle_GetWindowLongA(CPU* c) { c->eax = 0; }
static void hle_GetClientRect(CPU* c) {
    uint32_t p = ARG(1);
    Window* w = win_find(ARG(0));
    H32(p + 0) = 0; H32(p + 4) = 0;
    H32(p + 8) = (uint32_t)(w ? w->w : 1280);
    H32(p + 12) = (uint32_t)(w ? w->h : 720);
    c->eax = 1;
}
static void hle_GetWindowRect(CPU* c) {
    uint32_t p = ARG(1);
    Window* w = win_find(ARG(0));
    H32(p + 0) = (uint32_t)(w ? w->x : 0); H32(p + 4) = (uint32_t)(w ? w->y : 0);
    H32(p + 8) = (uint32_t)(w ? w->x + w->w : 1280);
    H32(p + 12) = (uint32_t)(w ? w->y + w->h : 720);
    c->eax = 1;
}
static void hle_GetSystemMetrics(CPU* c) {
    static const int v[32] = { 1280, 720, 1, 1280, 720, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    c->eax = (uint32_t)(ARG(0) < 16 ? v[ARG(0)] : 0);
}
static void hle_BeginPaint(CPU* c) { uint32_t p = ARG(1); if (p) { memset((void*)(uintptr_t)p, 0, 64); H32(p) = 0x1000; } c->eax = 0x1000; }
static void hle_EndPaint(CPU* c) { c->eax = 1; }
static void hle_MessageBoxA(CPU* c) { port_note("MessageBoxA(\"%s\", \"%s\")", GSTR(ARG(1)), GSTR(ARG(2))); c->eax = 1; }
static void hle_LoadCursorA(CPU* c) { c->eax = 0x2000; }
static void hle_LoadCursorFromFileA(CPU* c) { c->eax = 0x2000; }
static void hle_SetCursor(CPU* c) { c->eax = 0x2000; }
static void hle_ShowCursor(CPU* c) { c->eax = 0; }
static void hle_SetCursorPos(CPU* c) { c->eax = 1; }
static void hle_LoadIconA(CPU* c) { c->eax = 0x2001; }
static void hle_LoadImageA(CPU* c) { c->eax = 0x2002; }
static void hle_SetWindowRgn(CPU* c) { c->eax = 1; }
static void hle_SetFocus(CPU* c) { c->eax = 1; }
static void hle_GetFocus(CPU* c) { c->eax = g_window_hwnd; }
static void hle_SetForegroundWindow(CPU* c) { c->eax = 1; }
static void hle_SetCapture(CPU* c) { c->eax = 1; }
static void hle_ReleaseCapture(CPU* c) { c->eax = 1; }
static void hle_OpenIcon(CPU* c) { c->eax = 1; }
static void hle_CloseWindow(CPU* c) { c->eax = 1; }
static void hle_IsIconic(CPU* c) { c->eax = 0; }
static void hle_PtInRect(CPU* c) {
    int x = (int)ARG(1), y = (int)ARG(2);
    int l = (int)H32(ARG(0)), t = (int)H32(ARG(0) + 4), r = (int)H32(ARG(0) + 8), b = (int)H32(ARG(0) + 12);
    c->eax = (x >= l && x < r && y >= t && y < b);
}
static void hle_PostQuitMessage(CPU* c) { (void)c; port_note("PostQuitMessage"); }
static void hle_RegisterWindowMessageA(CPU* c) { c->eax = 0xC100; }

/* Message pump. Reaching the loop after the window exists is where the boot log stops: everything before it has
 * already been written, which is what the milestone asks for. */
static void hle_GetMessageA(CPU* c) {
    if (g_window_created) {
        port_note("MILESTONE: entering the message loop with window %08x (boot complete up to window creation)", g_window_hwnd);
        port_note("BOOT-LOG-COMPLETE");
        exit(0);
    }
    c->eax = 0;
}
static void hle_PeekMessageA(CPU* c) { c->eax = 0; }
static void hle_TranslateMessage(CPU* c) { c->eax = 0; }
static void hle_DispatchMessageA(CPU* c) { c->eax = 0; }

static void hle_GetAsyncKeyState(CPU* c) { c->eax = 0; }
static void hle_GetKeyState(CPU* c) { c->eax = 0; }
static void hle_GetKeyboardState(CPU* c) { memset((void*)(uintptr_t)ARG(0), 0, 256); c->eax = 1; }
static void hle_MapVirtualKeyExA(CPU* c) { c->eax = ARG(0); }
static void hle_ToAsciiEx(CPU* c) { c->eax = 0; }
static void hle_GetKeyboardLayout(CPU* c) { c->eax = 0x0409; }
static void hle_SendInput(CPU* c) { c->eax = ARG(1); }
static void hle_ClipCursor(CPU* c) { c->eax = 1; }
static void hle_OpenClipboard(CPU* c) { c->eax = 1; }
static void hle_CloseClipboard(CPU* c) { c->eax = 1; }
static void hle_EmptyClipboard(CPU* c) { c->eax = 1; }
static void hle_SetClipboardData(CPU* c) { c->eax = 1; }
static void hle_GetClipboardData(CPU* c) { c->eax = 0; }
static void hle_IsClipboardFormatAvailable(CPU* c) { c->eax = 0; }
static void hle_SystemParametersInfoA(CPU* c) { c->eax = 1; }
static void hle_FindWindowExA(CPU* c) { c->eax = g_window_hwnd; }
static void hle_wsprintfW(CPU* c) { (void)c; }
static void hle_wsprintfA(CPU* c) { (void)c; }

static const Hle u32[] = {
    { "USER32.dll", "RegisterClassExA", 1, hle_RegisterClassExA },
    { "USER32.dll", "RegisterClassA", 1, hle_RegisterClassA },
    { "USER32.dll", "UnregisterClassA", 2, hle_UnregisterClassA },
    { "USER32.dll", "CreateWindowExA", 12, hle_CreateWindowExA },
    { "USER32.dll", "DefWindowProcA", 4, hle_DefWindowProcA },
    { "USER32.dll", "SendMessageA", 4, hle_SendMessageA },
    { "USER32.dll", "PostMessageA", 4, hle_PostMessageA },
    { "USER32.dll", "DestroyWindow", 1, hle_DestroyWindow },
    { "USER32.dll", "ShowWindow", 2, hle_ShowWindow },
    { "USER32.dll", "UpdateWindow", 1, hle_UpdateWindow },
    { "USER32.dll", "MoveWindow", 6, hle_MoveWindow },
    { "USER32.dll", "SetWindowPos", 7, hle_SetWindowPos },
    { "USER32.dll", "SetWindowTextA", 2, hle_SetWindowTextA },
    { "USER32.dll", "SetWindowLongA", 3, hle_SetWindowLongA },
    { "USER32.dll", "GetWindowLongA", 2, hle_GetWindowLongA },
    { "USER32.dll", "GetClientRect", 2, hle_GetClientRect },
    { "USER32.dll", "GetWindowRect", 2, hle_GetWindowRect },
    { "USER32.dll", "GetSystemMetrics", 1, hle_GetSystemMetrics },
    { "USER32.dll", "BeginPaint", 2, hle_BeginPaint },
    { "USER32.dll", "EndPaint", 2, hle_EndPaint },
    { "USER32.dll", "MessageBoxA", 4, hle_MessageBoxA },
    { "USER32.dll", "LoadCursorA", 2, hle_LoadCursorA },
    { "USER32.dll", "LoadCursorFromFileA", 1, hle_LoadCursorFromFileA },
    { "USER32.dll", "SetCursor", 1, hle_SetCursor },
    { "USER32.dll", "ShowCursor", 1, hle_ShowCursor },
    { "USER32.dll", "SetCursorPos", 2, hle_SetCursorPos },
    { "USER32.dll", "LoadIconA", 2, hle_LoadIconA },
    { "USER32.dll", "LoadImageA", 6, hle_LoadImageA },
    { "USER32.dll", "SetWindowRgn", 3, hle_SetWindowRgn },
    { "USER32.dll", "SetFocus", 1, hle_SetFocus },
    { "USER32.dll", "GetFocus", 0, hle_GetFocus },
    { "USER32.dll", "SetForegroundWindow", 1, hle_SetForegroundWindow },
    { "USER32.dll", "SetCapture", 1, hle_SetCapture },
    { "USER32.dll", "ReleaseCapture", 0, hle_ReleaseCapture },
    { "USER32.dll", "OpenIcon", 1, hle_OpenIcon },
    { "USER32.dll", "CloseWindow", 1, hle_CloseWindow },
    { "USER32.dll", "IsIconic", 1, hle_IsIconic },
    { "USER32.dll", "PtInRect", 3, hle_PtInRect },
    { "USER32.dll", "PostQuitMessage", 1, hle_PostQuitMessage },
    { "USER32.dll", "RegisterWindowMessageA", 1, hle_RegisterWindowMessageA },
    { "USER32.dll", "GetMessageA", 4, hle_GetMessageA },
    { "USER32.dll", "PeekMessageA", 5, hle_PeekMessageA },
    { "USER32.dll", "TranslateMessage", 1, hle_TranslateMessage },
    { "USER32.dll", "DispatchMessageA", 1, hle_DispatchMessageA },
    { "USER32.dll", "GetAsyncKeyState", 1, hle_GetAsyncKeyState },
    { "USER32.dll", "GetKeyState", 1, hle_GetKeyState },
    { "USER32.dll", "GetKeyboardState", 1, hle_GetKeyboardState },
    { "USER32.dll", "MapVirtualKeyExA", 3, hle_MapVirtualKeyExA },
    { "USER32.dll", "ToAsciiEx", 6, hle_ToAsciiEx },
    { "USER32.dll", "GetKeyboardLayout", 1, hle_GetKeyboardLayout },
    { "USER32.dll", "SendInput", 3, hle_SendInput },
    { "USER32.dll", "ClipCursor", 1, hle_ClipCursor },
    { "USER32.dll", "OpenClipboard", 1, hle_OpenClipboard },
    { "USER32.dll", "CloseClipboard", 0, hle_CloseClipboard },
    { "USER32.dll", "EmptyClipboard", 0, hle_EmptyClipboard },
    { "USER32.dll", "SetClipboardData", 2, hle_SetClipboardData },
    { "USER32.dll", "GetClipboardData", 1, hle_GetClipboardData },
    { "USER32.dll", "IsClipboardFormatAvailable", 1, hle_IsClipboardFormatAvailable },
    { "USER32.dll", "SystemParametersInfoA", 4, hle_SystemParametersInfoA },
    { "USER32.dll", "FindWindowExA", 4, hle_FindWindowExA },
    { "USER32.dll", "wsprintfW", CDECL_ARGS, hle_wsprintfW },
    { "USER32.dll", "wsprintfA", CDECL_ARGS, hle_wsprintfA },
};

void hle_user32_register(void) { hle_register(u32, (int)(sizeof u32 / sizeof u32[0])); }
