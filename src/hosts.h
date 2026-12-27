/* Who runs this plugin, and who makes its hooks.
 *
 * ViceHook.dll is there in two kinds: the real one, and the one VISE brings, which has the same functions but makes no hooks
 * (its hookInstall always answers 0). Whichever is loaded first is the one plugins get, so which one it is depends on what
 * the player installed, and in what order. VISE makes hooks too, but only for a plugin in its own plugins folder: that one
 * gets VISE's functions through vise_plugin_init. So this file is installed twice, in the mods folder and in VISE's plugins
 * folder, also when VISE isn't there yet:
 *
 *   the real ViceHook    either copy makes the hooks with hookInstall
 *   VISE's ViceHook      the copy VISE loaded makes them with VISE's register_hook; the other one stays quiet
 *
 * Only one copy takes charge (takeCharge). Nothing here is linked to ViceHook.dll: Windows would refuse to load a copy that
 * comes before it, and VISE's installer would take this plugin for one that needs VISE's ViceHook.dll. */
#include "vise.h"

#define VICEHOOK(X) X(scriptRegister) X(scriptUnregister) X(scriptWait) X(logLine) X(memRead) X(getGameImage) X(hookInstall) \
    X(hookRemove) X(textLabelSet) X(textLabelGet) X(hudHint) X(showNotification) X(shopItems)
#define POINTER(name) __typeof__(&name) name;
static struct { VICEHOOK(POINTER) } g_vh;
#undef POINTER

enum { NONE, REAL, VISES };                                  /* whose ViceHook.dll it is */
static volatile LONG g_kind;
static HMODULE g_module, g_vhModule;
static const vise_host_api_v1* volatile g_vise;              /* VISE's functions, if VISE loaded this copy */
static volatile LONG g_stopped;                              /* VISE has ended this copy */

static vise_str_view_t view(const char* text) { vise_str_view_t v = {0}; v.data = text; v.len = (uint32_t)strlen(text); return v; }
static HMODULE moduleOf(const void* at) {
    HMODULE m = NULL;
    return GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)at, &m) ? m : NULL;
}

/* takes the functions from the ViceHook.dll that is loaded; 0 if there is none yet, or it is too old to have them all */
static int bindViceHook(void) {
    HMODULE m = NULL;
    if (g_kind) return 1;
    if (!GetModuleHandleExW(0, L"ViceHook.dll", &m)) return 0;  /* counted: it stays loaded as long as this plugin uses it */
    int all = 1;
#define TAKE(name) all &= (*(FARPROC*)(void*)&g_vh.name = GetProcAddress(m, #name)) != NULL;
    VICEHOOK(TAKE)
#undef TAKE
    if (!all) { FreeLibrary(m); return 0; }
    g_vhModule = m;
    MemoryBarrier();
    g_kind = GetProcAddress(m, "vise_compat_vicehook_init") ? VISES : REAL;
    return 1;
}
#define scriptRegister g_vh.scriptRegister
#define scriptUnregister g_vh.scriptUnregister
#define scriptWait g_vh.scriptWait
#define logLine g_vh.logLine
#define memRead g_vh.memRead
#define getGameImage g_vh.getGameImage
#define hookInstall g_vh.hookInstall
#define hookRemove g_vh.hookRemove
#define textLabelSet g_vh.textLabelSet
#define textLabelGet g_vh.textLabelGet
#define hudHint g_vh.hudHint
#define showNotification g_vh.showNotification
#define shopItems g_vh.shopItems

static void say(const char* f, ...) {
    char line[400]; va_list a; va_start(a, f); vsnprintf(line, sizeof line, f, a); va_end(a);
    const vise_host_api_v1* vise = g_vise;
    if (g_kind) logLine(line);
    else if (vise) vise->log(vise->ctx, VISE_LOG_INFO, view(line));
}
/* the file say writes to */
static const char* logName(void) { return g_kind == VISES ? "vise.log" : "ViceHook.log"; }

/* one hook: a number above 0 when it is made. 0: not now, or never; asking again costs nothing */
static vise_handle_t g_viseHook;                             /* the last one VISE made */
static int makeHook(char* game, uint32_t rva, const void* detour, void* original, const uint8_t* bytes, int size) {
    if (g_kind == REAL) return hookInstall(g_module, game + rva, (void*)(uintptr_t)detour, (void**)original, bytes, size);
    static uint32_t never[16]; static int nevers;            /* VISE writes a line for each refusal, so it is asked once */
    const vise_host_api_v1* vise = g_vise;
    if (g_kind != VISES || !vise || g_stopped) return 0;
    for (int i = 0; i < nevers; i++) if (never[i] == rva) return 0;
    vise_hook_desc_v1 d = {0};
    d.size = sizeof d; d.target_rva = rva; d.detour = (void*)(uintptr_t)detour; d.original = (void**)original;
    d.expected = bytes; d.expected_len = size < (int)VISE_HOOK_MAX_EXPECTED_BYTES ? (uint32_t)size : VISE_HOOK_MAX_EXPECTED_BYTES;
    vise_status_t st = VISE_ERR_UNAVAILABLE;
    for (int tries = 0; st == VISE_ERR_UNAVAILABLE && tries < 100 && !g_stopped; tries++) {  /* the game is just running that code */
        vise_handle_t made = {0};
        if (tries) Sleep(1);
        st = vise->register_hook(vise->ctx, &d, &made);
        if (st == VISE_OK) { g_viseHook = made; return 1; }
    }
    if (st != VISE_ERR_UNAVAILABLE && nevers < 16) {
        never[nevers++] = rva;
        say("vise: the hook at game+%X was refused (%s)", (unsigned)rva, vise_status_name(st));
    }
    return 0;
}
/* takes back the hook made last */
static void undoHook(int id) {
    const vise_host_api_v1* vise = g_vise;
    if (g_kind == REAL) hookRemove(id);
    else if (vise) vise->unregister_hook(vise->ctx, g_viseHook);
}

/* The names, when VISE's ViceHook.dll is the one in use. Its textLabelSet only changes texts the game has already, and says
 * yes to all others too, although they are never shown. New texts go through text_set in VISE's table of game UI functions
 * (docs/ui/c-abi.md there). It has to be called from a script. The table only ever gets longer at its end; this is where
 * text_set is in VISE 0.9.9 to 1.0.1. */
enum { UI_VERSION = 4, UI_CONTEXT = 16, UI_TEXT_SET = 616, UI_NEEDED = UI_TEXT_SET + 8 };
static vise_status_t viseText(uint32_t label, const char* text) {
    static vise_status_t (VISE_CALL* set)(void* ctx, uint32_t label, const char* text);
    static void* ctx;
    if (!set) {
        static _Alignas(8) uint8_t table[UI_NEEDED];
        uint32_t size = 0, version = 0;
        HMODULE core = GetModuleHandleW(L"vise_core.dll");
        int (VISE_CALL* get)(void* out, uint32_t size) = core ? (int (VISE_CALL*)(void*, uint32_t))(void*)GetProcAddress(core, "vise_core_get_gameui_api") : NULL;
        if (!get) return VISE_ERR_NOT_SUPPORTED;
        if (!get(table, sizeof table)) return VISE_ERR_UNAVAILABLE;  /* not ready yet */
        memcpy(&size, table, 4); memcpy(&version, table + UI_VERSION, 4);
        if (version != 1 || size < UI_NEEDED) return VISE_ERR_NOT_SUPPORTED;
        memcpy(&ctx, table + UI_CONTEXT, 8); memcpy(&set, table + UI_TEXT_SET, 8);
        if (!set) return VISE_ERR_NOT_SUPPORTED;
    }
    return set(ctx, label, text);
}
