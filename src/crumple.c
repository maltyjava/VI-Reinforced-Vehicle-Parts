/* Reinforced Metal: makes the strength of a car's metal count for the dents that stay.
 *
 * The game bends a car's body as about 30 blocks. After each physics step it adds to every block's permanent bend
 * (rva 10720B0). Strength only makes a block stiffer, so on many cars the dent stays as big. Here the game does its own
 * step first, and then, only for blocks stronger than normal, part of what that step added is taken back.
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
#ifdef TEST_KEYS
#define LABEL "crumple_test"
#define NORMAL 0.99f      /* everything stronger than normal metal */
#define SHARE 1.0f
#else
#define NORMAL 0.13f      /* only strength 8, which is ours: the game's own parts go up to 2.5 */
#define SHARE 0.5f
#endif

static const uint8_t EXPECTED[64] = {
    0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xEC,0x58,0xC5,0xF8,0x29,0x74,0x24,0x40,0x48,0x8B,0x41,0x40,0x4C,0x8B,0x49,0x08,0x48,0x8B,0x11,0x4C,0x8B,
    0x79,0x38,0x4C,0x8B,0x61,0x28,0x4C,0x89,0xC6,0xC5,0xF8,0x28,0xF1,0x4C,0x8D,0x71,0x48,0x48,0x8B,0x38,0x48,0x8D,0x41,0x10,0x4D,0x85,0xC9,0x4C,0x0F,0x44,0xC8,0x66};

typedef void (*Step)(char* metal, float dt, void* corners);
Step g_original;
volatile float g_share = SHARE;  /* how much of each new bend stays in a reinforced block; 1 = the game's own */
volatile float g_cap = 0.0f;    /* the most a reinforced block may bend for good; 0 = no limit of ours */
static volatile LONG g_steps;
static HMODULE g_module;

void crumpleStep(char* metal, float dt, void* corners) {
    const float share = g_share, cap = g_cap;
    const int count = metal ? *(const int*)(metal + 0x24) : 0;
    char* rows = metal ? *(char**)(metal + 0x28) : NULL;
    if ((share >= 1.0f && cap <= 0.0f) || !rows || count < 1 || count > MOST) { g_original(metal, dt, corners); return; }
    float before[MOST][FLOATS];
    uint64_t mine = 0;
    for (int i = 0; i < count; i++) {
        const char* row = rows + (size_t)i * ROW;
        const float soft = *(const float*)(row + 4);         /* 1 / strength */
        if ((row[0] & 5) || !(soft > 0.0f && soft < NORMAL)) continue;  /* locked, fading or not ours */
        memcpy(before[i], row + FIRST, sizeof before[i]);
        mine |= 1ull << i;
    }
    g_original(metal, dt, corners);
    if (!mine) return;
    for (int i = 0; i < count; i++) {
        if (!(mine >> i & 1)) continue;
        float* now = (float*)(rows + (size_t)i * ROW + FIRST);
        for (int f = 0; f < FLOATS; f++) {
            const float was = before[i][f];
            float v = was + (now[f] - was) * share;
            if (cap > 0.0f && fabsf(v) > cap && fabsf(v) > fabsf(was)) v = fabsf(was) > cap ? was : (v > 0 ? cap : -cap);
            if (isfinite(v)) now[f] = v;
        }
    }
    InterlockedIncrement(&g_steps);
}

#ifdef TEST_KEYS
static uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) { h += (uint8_t)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

/* the test keys (the Durability script) hand over "share cap" through a text label */
static void scriptMain(void) {
    char text[64], line[128];
    const uint32_t label = joaat(LABEL);
    LONG told = 0;
    for (;;) {
        text[0] = 0;
        if (textLabelGet(label, text, (int)sizeof text) > 0) {
            char* rest = NULL;
            const float share = strtof(text, &rest), cap = rest && *rest ? strtof(rest, NULL) : 0.0f;
            if (rest != text && share >= 0.0f && share <= 1.0f && cap >= 0.0f && cap <= 2.0f && (share != g_share || cap != g_cap)) {
                g_share = share; g_cap = cap;
                snprintf(line, sizeof line, "crumple: share %.2f, limit %.2f", share, cap);
                logLine(line);
            }
        }
        const LONG steps = g_steps;
        if (steps != told) { snprintf(line, sizeof line, "crumple: %ld steps scaled", (long)(steps - told)); logLine(line); told = steps; }
        scriptWait(1000);
    }
}
#endif

__declspec(dllexport) void ViceHookOnLoad(void) {
    size_t size = 0;
    char* game = (char*)getGameImage(&size);
    int id = 0;
    if (game && size > STEP_RVA + sizeof EXPECTED)
        id = hookInstall(g_module, game + STEP_RVA, (void*)crumpleStep, (void**)&g_original, EXPECTED, (int)sizeof EXPECTED);
    logLine(id > 0 ? "crumple: ready, half of each new dent stays in reinforced metal" : "crumple: this game build is not the one I know, so nothing is changed");
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) g_module = module;
#ifdef TEST_KEYS
    if (reason == DLL_PROCESS_ATTACH) scriptRegister(module, scriptMain);
    else if (reason == DLL_PROCESS_DETACH) scriptUnregister(module);
#endif
    return TRUE;
}
