/* Reinforced Metal: makes the strength of a car's metal count for the dents that stay.
 *
 * The game bends a car's body as about 30 blocks. After each physics step it adds to every block's permanent bend
 * (rva 10720B0). Strength only makes a block stiffer, so on many cars the dent stays as big. Here the game does its own
 * step first, and then, only for blocks stronger than normal, part of what that step added is taken back.
 * It also gives the mod's tab and parts their names in the mod shop.
 * Nothing is repaired: a bend that is there stays. Reads and writes only the block rows the game hands to the step. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"

#define STEP_RVA 0x10720B0u
#define MOST 40            /* a car has 30 blocks; anything bigger is left alone */
#define ROW 0x80
#define FIRST 0x0C         /* the bend: volume at +0C, then 7 x 4 floats at +10..+7F */
#define FLOATS 29
#define NORMAL 0.13f      /* only strength 8, which is ours: the game's own parts go up to 2.5 */
#define SHARE 0.5f       /* how much of each new bend stays */

static const uint8_t EXPECTED[64] = {
    0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xEC,0x58,0xC5,0xF8,0x29,0x74,0x24,0x40,0x48,0x8B,0x41,0x40,0x4C,0x8B,0x49,0x08,0x48,0x8B,0x11,0x4C,0x8B,
    0x79,0x38,0x4C,0x8B,0x61,0x28,0x4C,0x89,0xC6,0xC5,0xF8,0x28,0xF1,0x4C,0x8D,0x71,0x48,0x48,0x8B,0x38,0x48,0x8D,0x41,0x10,0x4D,0x85,0xC9,0x4C,0x0F,0x44,0xC8,0x66};

typedef void (*Step)(char* metal, float dt, void* corners);
Step g_original;
volatile float g_share = SHARE;  /* how much of each new bend stays in a reinforced block; 1 = the game's own */
volatile float g_cap = 0.0f;    /* the most a reinforced block may bend for good; 0 = no limit of ours */
/* what the crashes did, for the log: in millionths, added up from the physics steps until the script writes the line */
static volatile LONG64 g_wanted, g_kept, g_other, g_lastBend;
static volatile LONG g_ours, g_blocks;
static HMODULE g_module;

/* how much one step bent a block: the largest change of its corners */
static float newBend(const float* before, const float* now) {
    float most = 0.0f;
    for (int f = 1; f < FLOATS; f++) { const float d = fabsf(now[f] - before[f]); if (d > most && d < 10.0f) most = d; }
    return most;
}

void crumpleStep(char* metal, float dt, void* corners) {
    const float share = g_share, cap = g_cap;
    const int count = metal ? *(const int*)(metal + 0x24) : 0;
    char* rows = metal ? *(char**)(metal + 0x28) : NULL;
    if ((share >= 1.0f && cap <= 0.0f) || !rows || count < 1 || count > MOST) { g_original(metal, dt, corners); return; }
    float before[MOST][FLOATS];
    uint64_t mine = 0;
    int ours = 0;
    for (int i = 0; i < count; i++) {
        const char* row = rows + (size_t)i * ROW;
        const float soft = *(const float*)(row + 4);         /* 1 / strength */
        memcpy(before[i], row + FIRST, sizeof before[i]);
        if (!(soft > 0.0f && soft < NORMAL)) continue;       /* not ours */
        ours++;
        if (!(row[0] & 5)) mine |= 1ull << i;                /* not locked or fading */
    }
    g_original(metal, dt, corners);
    double wanted = 0, kept = 0, other = 0;
    for (int i = 0; i < count; i++) {
        const float bend = newBend(before[i], (const float*)(rows + (size_t)i * ROW + FIRST));
        if (!(mine >> i & 1)) { other += bend; continue; }
        wanted += bend;
        float* now = (float*)(rows + (size_t)i * ROW + FIRST);
        for (int f = 0; f < FLOATS; f++) {
            const float was = before[i][f];
            float v = was + (now[f] - was) * share;
            if (cap > 0.0f && fabsf(v) > cap && fabsf(v) > fabsf(was)) v = fabsf(was) > cap ? was : (v > 0 ? cap : -cap);
            if (isfinite(v)) now[f] = v;
        }
        kept += newBend(before[i], now);
    }
    if (wanted + other < 1e-5) return;
    InterlockedExchangeAdd64(&g_wanted, (LONG64)(wanted * 1e6));
    InterlockedExchangeAdd64(&g_kept, (LONG64)(kept * 1e6));
    InterlockedExchangeAdd64(&g_other, (LONG64)(other * 1e6));
    InterlockedExchange(&g_ours, ours);
    InterlockedExchange(&g_blocks, count);
    InterlockedExchange64(&g_lastBend, (LONG64)GetTickCount64());
}

/* ---- the names of the Durability tab and its parts -------------------------------------------------------------------
 * The tab and the parts are in the changed game files, which know only the labels of their names. The names come from
 * here. If the car shop's list doesn't have the parts, the game didn't load those files, and the player is told once. */

static uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) { h += (uint8_t)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

static const struct { const char *label, *text; } TEXTS[] = {
    {"durability_tab", "Durability"},
    {"durability_tab_bumper_f", "Reinforced Front Bumper"},
    {"durability_tab_bumper_r", "Reinforced Rear Bumper"},
    {"durability_tab_sides", "Reinforced Panels"},
    {"durability_tab_windows", "Bulletproof Windows"},
    {"durability_tab_tyres", "Bulletproof Tyres"},
    {"durability_tab_armour", "Reinforced Chassis"},
    {"durability_bumper_f", "Reinforced Front Bumper"},
    {"durability_bumper_f_desc", "Stronger metal in the front third of the car. Less crumpling and wheel bending in front-end crashes."},
    {"durability_bumper_r", "Reinforced Rear Bumper"},
    {"durability_bumper_r_desc", "Stronger metal in the rear third of the car. Less crumpling and wheel bending in rear-end crashes."},
    {"durability_sides", "Reinforced Panels"},
    {"durability_sides_desc", "Stronger metal along both sides, around the doors. Less crumpling in side impacts."},
    {"durability_glass", "Bulletproof Windows"},
    {"durability_glass_desc", "Bulletproof glass. Gunfire does little or no damage to the windows."},
    {"durability_tyres", "Bulletproof Tyres"},
    {"durability_tyres_desc", "Bulletproof tyres. Gunfire does little or no damage to the tyres."},
    {"durability_armour", "Reinforced Chassis"},
    {"durability_armour_desc", "Much less engine damage in crashes. Also protects the body, engine and fuel tank from gunfire. Doesn't reduce crumpling."},
};
enum { TEXT_COUNT = sizeof TEXTS / sizeof *TEXTS };

#define CAR_SHOP 0x497F3BBEu
static const struct { uint32_t list; const char* name; } TABS[] = {
    {0x17ED67BFu, "front bumper"}, {0xC4AEC157u, "rear bumper"}, {0x6FE50413u, "panels"},
    {0xE87A3760u, "windows"}, {0x4BB00B3Cu, "tyres"}, {0x1069EF36u, "chassis"},
};
enum { TAB_COUNT = sizeof TABS / sizeof *TABS, SHOP_CAP = 4096 };

/* sets the names that aren't there, and returns how many couldn't be set */
static int giveNames(int* given) {
    char now[512];
    int failed = 0;
    for (int i = 0; i < TEXT_COUNT; i++) {
        const uint32_t label = joaat(TEXTS[i].label);
        now[0] = 0;
        if (textLabelGet(label, now, (int)sizeof now) > 0 && !strcmp(now, TEXTS[i].text)) continue;
        if (textLabelSet(label, TEXTS[i].text)) ++*given; else failed++;
    }
    return failed;
}

/* how many of the six lists the car shop has; -1 while the game can't say */
static int tabsInShop(char* missing, size_t size) {
    static uint32_t pairs[SHOP_CAP * 2];
    int count = shopItems(CAR_SHOP, pairs, SHOP_CAP), there = 0;
    if (count < 0) return -1;
    if (count > SHOP_CAP) count = SHOP_CAP;
    missing[0] = 0;
    for (int t = 0; t < TAB_COUNT; t++) {
        int found = 0;
        for (int i = 0; i < count && !found; i++) found = pairs[i * 2 + 1] == TABS[t].list;
        there += found;
        if (!found) { strncat(missing, missing[0] ? ", " : "", size - strlen(missing) - 1); strncat(missing, TABS[t].name, size - strlen(missing) - 1); }
    }
    return there;
}

/* one line in the log for each crash, so a player can see whether the reinforced parts took part in it */
static void logCrash(void) {
    static int lines;
    const LONG64 last = g_lastBend;
    if (!last || (LONG64)GetTickCount64() - last < 1500 || lines >= 200) return;
    g_lastBend = 0;
    const double wanted = InterlockedExchange64(&g_wanted, 0) / 1e6, kept = InterlockedExchange64(&g_kept, 0) / 1e6, other = InterlockedExchange64(&g_other, 0) / 1e6;
    if (wanted + other < 0.05) return;                       /* a scratch */
    char line[200];
    if (g_ours) snprintf(line, sizeof line, "crumple: crash, %d of the car's %d metal blocks are reinforced: they bent %.2f instead of %.2f, the others %.2f", (int)g_ours, (int)g_blocks, kept, wanted, other);
    else snprintf(line, sizeof line, "crumple: crash of a car without reinforced metal: bent %.2f", other);
    logLine(line);
    lines++;
}

/* Installs the hook, once per game. ViceHook calls ViceHookOnLoad only in the plugins it loads itself. Some launchers
 * (larp, LMB) load the files in the mods folder too: then ViceHook leaves this one alone and the script gets here first,
 * or there are two copies, and the second one stays quiet. */
static HANDLE g_charge;
static void takeCharge(void) {
    char name[64];
    snprintf(name, sizeof name, "Local\\vi-reinforced-parts-%lu", (unsigned long)GetCurrentProcessId());
    HANDLE charge = CreateEventA(NULL, TRUE, FALSE, name);
    if (!charge || GetLastError() == ERROR_ALREADY_EXISTS) { if (charge) CloseHandle(charge); return; }
    g_charge = charge;
    size_t size = 0;
    char* game = (char*)getGameImage(&size);
    int id = 0;
    if (game && size > STEP_RVA + sizeof EXPECTED)
        id = hookInstall(g_module, game + STEP_RVA, (void*)crumpleStep, (void**)&g_original, EXPECTED, (int)sizeof EXPECTED);
    logLine(id > 0 ? "crumple: ready, half of each new dent stays in reinforced metal" : "crumple: this game build is not the one I know, so nothing is changed");
}

static void scriptMain(void) {
    if (!g_charge) takeCharge();
    if (!g_charge) for (;;) scriptWait(60000);
    char line[256], missing[128];
    int named = 0, complained = 0, looks = 0, tell = 0;
    for (;;) {
        int given = 0;
        const int failed = giveNames(&given);
        if (!failed && given) { snprintf(line, sizeof line, "durability: %d names %s", given, named ? "were gone and are set again" : "set"); logLine(line); }
        if (!failed) named = 1;
        else if (!complained && looks >= 15) {
            complained = 1;
            snprintf(line, sizeof line, "durability: %d names could not be set, so they are blank in the shop. Too many mods may set texts; a newer ViceHook takes more", failed);
            logLine(line);
        }
        if (looks >= 0 && ++looks > 2) {   /* the first seconds are the game's own start */
            const int there = tabsInShop(missing, sizeof missing);
            if (there == TAB_COUNT) { logLine("durability: the car shop has all six parts"); looks = -1; }
            else if (there >= 0) {
                snprintf(line, sizeof line, "durability: MISSING in the car shop: %s. The game did not load this mod's files", missing);
                logLine(line);
                looks = -1; tell = 1;
            } else if (looks > 90) { logLine("durability: the car shop's list was not readable"); looks = -1; }
        }
        if (tell && hudHint("Reinforced Vehicle Parts", "The Durability tab is missing: the game didn't load this mod's files. Run the mod's install.bat again. Another mod that changes the shops can cause this too.", 20.0f)) tell = 0;
        logCrash();
        scriptWait(2000);
    }
}

__declspec(dllexport) void ViceHookOnLoad(void) { takeCharge(); }

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) g_module = module;
    if (reason == DLL_PROCESS_ATTACH) scriptRegister(module, scriptMain);
    else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
        if (g_charge) CloseHandle(g_charge);                 /* so the copy after a plugin reload can take over */
    }
    return TRUE;
}
