/* Reinforced Vehicle Parts: the Durability tab in the car shop, its nine parts, and metal whose strength counts.
 *
 * 1. The tab and the parts. The game reads its shop lists, items, prices and vehicle parts from files when it starts. While
 *    it does, this plugin adds the mod's rows to them in memory (tables.h does the work, parts.h says which rows). No game
 *    file is changed or replaced, and other mods' changes to the same lists stay.
 * 2. The dents. The game bends a car's body as about 30 blocks. After each physics step it adds to every block's permanent
 *    bend (rva 10720B0). Strength only makes a block stiffer, so on many cars the dent stays as big. Here the game does its
 *    own step first, and then, only for blocks stronger than normal, part of what that step added is taken back: half in
 *    reinforced metal, three quarters in braced metal. Nothing is repaired: a bend that is there stays.
 * 3. The names of the tab and the parts, in the player's language (lang.h).
 * 4. Bulletproof windows stay whole in crashes and keep people in the car (glass.h). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "hosts.h"
#include "tables.h"
#include "parts.h"

#define VERSION "0.13.3"
#define STEP_RVA 0x10720B0u
#define FIX_RVA 0x4E95360u   /* turns the references of a file that was read into addresses, in place */
#define COPY_RVA 0x1B164C0u  /* the same for a file with another layout: reads it into new memory */
#define TEXT_RVA 0x37580D0u  /* finds the text of a label */
#define MOST 40            /* a car has 30 blocks; anything bigger is left alone */
#define ROW 0x80
#define FIRST 0x0C         /* the bend: volume at +0C, then 7 x 4 floats at +10..+7F */
#define FLOATS 29
/* A block's softness is 1 / the strength of the last part that covers it, at most 10. The game's own parts go up to 2.5. */
#define NORMAL 0.13f      /* softer: not ours */
#define BRACED 0.112f     /* between 8, reinforced, and 10, braced */
#define SHARE 0.5f        /* how much of each new bend stays in reinforced metal */
#define BRACED_SHARE 0.25f

static const uint8_t EXPECTED[64] = {
    0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xEC,0x58,0xC5,0xF8,0x29,0x74,0x24,0x40,0x48,0x8B,0x41,0x40,0x4C,0x8B,0x49,0x08,0x48,0x8B,0x11,0x4C,0x8B,
    0x79,0x38,0x4C,0x8B,0x61,0x28,0x4C,0x89,0xC6,0xC5,0xF8,0x28,0xF1,0x4C,0x8D,0x71,0x48,0x48,0x8B,0x38,0x48,0x8D,0x41,0x10,0x4D,0x85,0xC9,0x4C,0x0F,0x44,0xC8,0x66};

typedef void (*Step)(char* metal, float dt, void* corners);
static Step g_original;
/* what the crashes did, for the log: in millionths, added up from the physics steps until the script writes the line */
static volatile LONG64 g_wanted, g_kept, g_other, g_lastBend;
static volatile LONG g_ours, g_braced, g_blocks;

/* how much one step bent a block: the largest change of its corners */
static float newBend(const float* before, const float* now) {
    float most = 0.0f;
    for (int f = 1; f < FLOATS; f++) { const float d = fabsf(now[f] - before[f]); if (d > most && d < 10.0f) most = d; }
    return most;
}

void crumpleStep(char* metal, float dt, void* corners) {
    const int count = metal ? *(const int*)(metal + 0x24) : 0;
    char* rows = metal ? *(char**)(metal + 0x28) : NULL;
    if (!rows || count < 1 || count > MOST) { g_original(metal, dt, corners); return; }
    float before[MOST][FLOATS];
    uint64_t mine = 0, strong = 0;
    int ours = 0, braced = 0;
    for (int i = 0; i < count; i++) {
        const char* row = rows + (size_t)i * ROW;
        const float soft = *(const float*)(row + 4);         /* 1 / strength */
        memcpy(before[i], row + FIRST, sizeof before[i]);
        if (!(soft > 0.0f && soft < NORMAL)) continue;       /* not ours */
        ours++;
        if (soft < BRACED) { braced++; strong |= 1ull << i; }
        if (!(row[0] & 5)) mine |= 1ull << i;                /* not locked or fading */
    }
    g_original(metal, dt, corners);
    double wanted = 0, kept = 0, other = 0;
    for (int i = 0; i < count; i++) {
        const float bend = newBend(before[i], (const float*)(rows + (size_t)i * ROW + FIRST));
        if (!(mine >> i & 1)) { other += bend; continue; }
        wanted += bend;
        const float share = strong >> i & 1 ? BRACED_SHARE : SHARE;
        float* now = (float*)(rows + (size_t)i * ROW + FIRST);
        for (int f = 0; f < FLOATS; f++) {
            const float was = before[i][f];
            const float v = was + (now[f] - was) * share;
            if (isfinite(v)) now[f] = v;
        }
        kept += newBend(before[i], now);
    }
    if (wanted + other < 1e-5) return;
    InterlockedExchangeAdd64(&g_wanted, (LONG64)(wanted * 1e6));
    InterlockedExchangeAdd64(&g_kept, (LONG64)(kept * 1e6));
    InterlockedExchangeAdd64(&g_other, (LONG64)(other * 1e6));
    InterlockedExchange(&g_ours, ours);
    InterlockedExchange(&g_braced, braced);
    InterlockedExchange(&g_blocks, count);
    InterlockedExchange64(&g_lastBend, (LONG64)GetTickCount64());
}

/* ---- the tab and the parts: rows for the lists the game is reading ---------------------------------------------------- */
static const uint8_t FIX_BYTES[] = {
    0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x58,0x48,0x89,0xCE,0x48,0x8B,0x09,0x48,0x89,0x54,0x24,0x38,0x44,0x88,0x44,0x24,0x2F,
    0x66,0x83,0x79,0x4C,0x00,0x0F,0x84,0xB1,0x00,0x00,0x00,0x31,0xED,0x4C,0x8D,0x74,0x24,0x30,0x4C,0x8D,0x7C,0x24,0x40,0x48,0x8B,0x41,0x38,0x48,0x89,0xEA,0x48,0xC1};
static const uint8_t COPY_BYTES[] = {
    0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xEC,0x48,0x48,0x89,0xC8,0x48,0x8B,0x09,0x4C,0x8D,0x0D,0xAE,0x06,0xE9,0x07,0x48,0x8B,0x79,0x20,0x4C,0x89,
    0x4C,0x24,0x28,0x48,0xC7,0x44,0x24,0x30,0x00,0x00,0x00,0x00,0x48,0x89,0x44,0x24,0x38,0x48,0x89,0xF8,0x48,0xC1,0xE0,0x08,0x74,0x6C,0x4C,0x8B,0x61,0x38,0x41,0x89};

typedef uint64_t (*Reader)(Tables** file, void* out, uint64_t flag);
static Reader g_fix, g_copy;
static volatile LONG g_added, g_there, g_failed;   /* which files got their rows, had them already, or were not as expected */

static void* keepMemory(size_t size) { return VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); }   /* the game keeps using it */

/* the rows go in, the game reads the file, and its own block table goes back */
static uint64_t readWith(Reader original, int inPlace, Tables** file, void* out, uint64_t flag) {
    Tables* t = file ? *file : NULL;
    Job jobs[2]; Added added[2]; int made = 0;
    const int count = jobsFor(t, jobs);
    if (!count) return original(file, out, flag);
    Plan plan = makePlan();
    for (int i = 0; i < count; i++) {
        char why[200];
        const int result = addRows(t, jobs[i].build, &plan, &added[made], why, sizeof why, keepMemory);
        if (result == 1) made++;
        InterlockedOr(result == 1 ? &g_added : result < 0 ? &g_there : &g_failed, jobs[i].bit);
        say("durability: %s: %s (%s)", jobs[i].name, result == 1 ? "added" : result < 0 ? "nothing to do" : "NOT ADDED", why);
    }
    const uint64_t result = original(file, out, flag);
    if (!inPlace || *file == t)                              /* the game may have thrown the table away after reading in place */
        for (int i = made; i-- > 0;) putBack(&added[i], !inPlace);
    return result;
}
static uint64_t fixAndAdd(Tables** file, void* out, uint64_t flag) { return readWith(g_fix, 1, file, out, flag); }
static uint64_t copyAndAdd(Tables** file, void* out, uint64_t flag) { return readWith(g_copy, 0, file, out, flag); }

/* the names of the files in BITS, for the log */
static const char* filesIn(LONG bits, char* out, size_t size) {
    static const char* const NAMES[] = {"prices", "unlocks", "items", "shop menu", "parts", "cars"};
    out[0] = 0;
    for (int i = 0; i < 6; i++) if (bits >> i & 1) snprintf(out + strlen(out), size - strlen(out), "%s%s", out[0] ? ", " : "", NAMES[i]);
    return out;
}

/* is the game's code at this place still as I know it? */
static int intact(const char* at, const uint8_t* bytes, size_t size) {
    uint8_t have[64];
    return size <= sizeof have && memRead(at, have, size) && !memcmp(have, bytes, size);
}
static int hookOne(char* game, uint32_t rva, const void* detour, void* original, const uint8_t* bytes, int size) {
    return makeHook(game, rva, detour, original, bytes, size);
}
#include "glass.h"

/* ---- the names of the Durability tab and its parts ------------------------------------------------------------------- */
/* The label is also the text's name in a language file, so it can't change without changing crumple-lang too. */
typedef struct { const char *label, *text; } Text;
static const Text TEXTS[] = {
    {"durability_tab", "Durability"},
    {"durability_tab_bumper_f", "Front Bumper"},
    {"durability_tab_bumper_r", "Rear Bumper"},
    {"durability_tab_sides", "Panels"},
    {"durability_tab_windows", "Bulletproof Windows"},
    {"durability_tab_tyres", "Bulletproof Tyres"},
    {"durability_tab_armour", "Reinforced Chassis"},
    {"durability_bumper_f", "Reinforced Front Bumper"},
    {"durability_bumper_f_desc", "Stronger metal in the front third of the car. Less crumpling and wheel bending in front-end crashes."},
    {"durability_bumper_r", "Reinforced Rear Bumper"},
    {"durability_bumper_r_desc", "Stronger metal in the rear third of the car. Less crumpling and wheel bending in rear-end crashes."},
    {"durability_sides", "Reinforced Panels"},
    {"durability_sides_desc", "Stronger metal along both sides, around the doors. Less crumpling in side impacts."},
    {"durability_braced_f", "Braced Front Bumper"},
    {"durability_braced_f_desc", "Braced metal in the front third of the car. Far less crumpling and wheel bending in front-end crashes."},
    {"durability_braced_r", "Braced Rear Bumper"},
    {"durability_braced_r_desc", "Braced metal in the rear third of the car. Far less crumpling and wheel bending in rear-end crashes."},
    {"durability_braced_s", "Braced Panels"},
    {"durability_braced_s_desc", "Braced metal along both sides, around the doors. Far less crumpling in side impacts."},
    {"durability_glass", "Bulletproof Windows"},
    {"durability_glass_desc", "Bulletproof glass. Gunfire does little or no damage to the windows, and they stay whole in crashes."},
    {"durability_tyres", "Bulletproof Tyres"},
    {"durability_tyres_desc", "Bulletproof tyres. Gunfire does little or no damage to the tyres."},
    {"durability_armour", "Reinforced Chassis"},
    {"durability_armour_desc", "Much less engine damage in crashes. Also protects the body, engine and fuel tank from gunfire. Doesn't reduce crumpling."},
};
enum { TEXT_COUNT = sizeof TEXTS / sizeof *TEXTS };
/* what the mod says on the screen itself; {log} becomes the name of the log */
enum { PARTS_MISSING, TAB_INCOMPLETE, NOT_IN_VISE, NO_VICEHOOK, MESSAGE_COUNT };
static const Text MESSAGES[MESSAGE_COUNT] = {
    [PARTS_MISSING] = {"message_parts_missing", "Some of the Durability parts could not be added. {log} says more."},
    [TAB_INCOMPLETE] = {"message_tab_incomplete", "The Durability tab is not complete. {log} says more."},
    [NOT_IN_VISE] = {"message_not_in_vise", "VISE needs its own copy of this mod. Close the game and run the mod's installer again."},
    [NO_VICEHOOK] = {"message_no_vicehook", "ViceHook is missing or too old, so this mod does nothing. This can happen after VISE is removed. Close the game and run the mod's installer again."},
};
#include "lang.h"

/* Names without ViceHook. LMB 0.9 starts the game's text lookup with a jump to code of its own, and then ViceHook does not
 * know the function and sets no texts. Everything else about it is as before, so this plugin can answer for its own labels. */
static const uint8_t TEXT_BYTES[64] = {
    0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x78,0xC5,0xF9,0x7F,0x74,0x24,0x60,0x4C,0x89,0xCE,0x44,0x89,0xC5,0x89,0xD3,0x48,0x89,
    0xCF,0x4D,0x85,0xC9,0x74,0x08,0x48,0x89,0xF1,0xE8,0xB2,0xB0,0x25,0xFD,0x44,0x8B,0x37,0x44,0x8B,0x7F,0x04,0x44,0x89,0xF1,0x44,0x89,0xFA,0xE8,0x90,0x1D,0xC9,0x01};
typedef struct { const void* const* calls; const char* text; } TextEntry;
typedef void* (*Lookup)(uint64_t* table, uint32_t label, uint8_t exact, uint64_t* found);
static Lookup g_lookup;
static uint32_t g_labels[TEXT_COUNT];
static TextEntry g_entries[TEXT_COUNT];
static volatile LONG g_ownNames;                             /* 1: this plugin answers for its labels itself */

static int64_t entryNo(const TextEntry* self, int what, char* record) { (void)self; (void)what; (void)record; return 0; }
static int64_t entryText(const TextEntry* self, int what, char* record) { (void)what; *(const char**)(record + 0x18) = self->text; return 1; }
static void* findText(uint64_t* table, uint32_t label, uint8_t exact, uint64_t* found) {
    for (int i = 0; i < TEXT_COUNT; i++) if (g_labels[i] == label) {
        if (table) *table = 0xFFFFFFFEA5B67FD4ull;           /* the game's "any table" */
        if (found) *found = 0xFFFFFFFEA5B67FD4ull;
        return &g_entries[i];
    }
    return g_lookup(table, label, exact, found);
}
/* Is another program's jump at the start, and the rest the function I know? The jump is 5 bytes (LMB 0.9) or 14 (VISE, which also
 * fills up to the end of the 16 bytes it moves, or leaves those two as they were). */
static int jumpedOver(const uint8_t* have, size_t size) {
    static const uint8_t FAR_JUMP[6] = {0xFF,0x25,0,0,0,0};
    if (have[0] == 0xE9) return !memcmp(have + 5, TEXT_BYTES + 5, size - 5);
    if (memcmp(have, FAR_JUMP, sizeof FAR_JUMP) || memcmp(have + 16, TEXT_BYTES + 16, size - 16)) return 0;
    return (have[14] == 0x90 && have[15] == 0x90) || !memcmp(have + 14, TEXT_BYTES + 14, 2);
}
/* only there; refused if ViceHook has it already */
static int hookNames(char* game) {
    static const void* calls[16];
    uint8_t have[64];
    if (g_ownNames) return 1;
    if (!memRead(game + TEXT_RVA, have, sizeof have)) return 0;
    /* VISE's hooks can't go on top of another jump. It sets the names itself then, so this is only for when it doesn't hook the function */
    if (g_kind == VISES ? memcmp(have, TEXT_BYTES, sizeof have) != 0 : !jumpedOver(have, sizeof have)) return 0;
    for (int i = 0; i < 16; i++) calls[i] = (const void*)(uintptr_t)(i == 1 ? entryText : entryNo);
    for (int i = 0; i < TEXT_COUNT; i++) {
        const size_t n = strlen(textOf(i)) + 1;
        char* text = g_entries[i].text ? NULL : HeapAlloc(GetProcessHeap(), 0, n);  /* never freed: the game may still show it after a reload */
        if (text) { memcpy(text, textOf(i), n); g_entries[i].text = text; }
        if (!g_entries[i].text) return 0;
        g_entries[i].calls = calls;
        g_labels[i] = hashOf(TEXTS[i].label);
    }
    if (makeHook(game, TEXT_RVA, (const void*)findText, &g_lookup, have, (int)sizeof have) <= 0) return 0;
    InterlockedExchange(&g_ownNames, 1);
    say("durability: %s can't set names in this launcher, so this plugin does it itself", g_kind == VISES ? "VISE" : "ViceHook");
    return 1;
}

/* Does the game get this text for this label? Asks the way the game does. Only for a label that a hook answers for: the game's
 * own part of the function wants a lock first. */
static int gameReads(uint32_t label, const char* text) {
    size_t size = 0; char* game = (char*)getGameImage(&size);
    uint8_t first = 0;
    if (!game || size <= TEXT_RVA + sizeof TEXT_BYTES || !memRead(game + TEXT_RVA, &first, 1) || (first != 0xE9 && first != 0xFF)) return 0;
    uint64_t table = 0xFFFFFFFEA5B67FD4ull, found = 0;
    _Alignas(16) char record[64] = {0};
    const TextEntry* entry = ((Lookup)(void*)(game + TEXT_RVA))(&table, label, 1, &found);
    if (!entry) return 0;
    ((int64_t (*)(const TextEntry*, int, char*))(uintptr_t)entry->calls[1])(entry, 0, record);
    const char* got = *(const char**)(record + 0x18);
    return got && !strcmp(got, text);
}
/* the same as giveNames, when VISE's ViceHook.dll is the one in use */
static vise_status_t g_textStatus;                           /* VISE's last answer to a name that couldn't be set */
static int giveNamesVise(int* given) {
    static char ours[TEXT_COUNT];                            /* VISE answers for these labels */
    int failed = 0;
    for (int i = 0; i < TEXT_COUNT; i++) {
        const uint32_t label = hashOf(TEXTS[i].label);
        if ((g_ownNames || ours[i]) && gameReads(label, textOf(i))) continue;
        if (g_ownNames) { failed++; continue; }
        const vise_status_t st = viseText(label, textOf(i));
        if (st == VISE_OK) ours[i] = 1;
        if (st == VISE_OK && gameReads(label, textOf(i))) ++*given;
        else { failed++; g_textStatus = st; }
    }
    return failed;
}

/* sets the names that aren't there, and returns how many couldn't be set */
static int giveNames(int* given) {
    char now[512];
    int failed = 0;
    if (g_kind == VISES) return giveNamesVise(given);
    for (int i = 0; i < TEXT_COUNT; i++) {
        const uint32_t label = hashOf(TEXTS[i].label);
        now[0] = 0;
        if (textLabelGet(label, now, (int)sizeof now) > 0 && !strcmp(now, textOf(i))) continue;
        if (g_ownNames) { failed++; continue; }              /* the game doesn't read ours */
        if (textLabelSet(label, textOf(i))) ++*given; else failed++;
    }
    return failed;
}

/* how many of the six lists the car shop has; -1 while the game can't say */
enum { SHOP_CAP = 4096 };
static int listsInShop(void) {
    static uint32_t pairs[SHOP_CAP * 2];
    const Plan plan = makePlan();
    int count = shopItems(CAR_SHOP, pairs, SHOP_CAP), there = 0;
    if (count <= 0) return -1;
    if (count > SHOP_CAP) count = SHOP_CAP;
    for (int q = 0; q < TABS; q++)
        for (int i = 0; i < count; i++) if (pairs[i * 2 + 1] == plan.p[q].list) { there++; break; }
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
    if (g_ours) snprintf(line, sizeof line, "crumple: crash, %d of the car's %d metal blocks are reinforced and %d braced: they bent %.2f instead of %.2f, the others %.2f", (int)(g_ours - g_braced), (int)g_blocks, (int)g_braced, kept, wanted, other);
    else snprintf(line, sizeof line, "crumple: crash of a car without reinforced metal: bent %.2f", other);
    logLine(line);
    lines++;
}

/* ---- start ------------------------------------------------------------------------------------------------------------
 * The hooks have to be there before the game reads its lists, about a minute before the first script runs. So a thread
 * makes them as soon as this plugin has what it needs (tryStart). There can be more than one copy of it: some launchers
 * (larp, LMB) load the files in the mods folder too, and VISE loads the one in its plugins folder. The first one that can
 * make hooks takes charge and the others stay quiet. */
static HANDLE g_charge;
static void hookGame(void) {
    size_t size = 0; char* game = NULL;
    const ULONGLONG loaded = GetTickCount64();
    while (GetTickCount64() - loaded < 60000) {              /* up to a minute, for launchers that load the game later */
        game = (char*)getGameImage(&size);
        /* one place is enough to know the game: another mod may have changed the others */
        if (game && size > FIX_RVA + sizeof FIX_BYTES && (intact(game + FIX_RVA, FIX_BYTES, sizeof FIX_BYTES) || intact(game + COPY_RVA, COPY_BYTES, sizeof COPY_BYTES) || intact(game + STEP_RVA, EXPECTED, sizeof EXPECTED))) break;
        game = NULL;
        Sleep(10);
    }
    if (!game) { say("durability: this game build is not the one I know (1.0.2.1), so nothing is added"); return; }
    /* A launcher that loads the mods folder itself starts this plugin together with ViceHook, and ViceHook refuses every
     * hook until its own start is done: about 3 seconds in LMB. So this asks again until it is taken. The game reads its
     * lists more than 10 seconds later. */
    int tab = 0, dents = 0, glass = 0;                                  /* 0 not yet, 1 hooked, -1 it can't be */
    const ULONGLONG start = GetTickCount64();
    while ((!tab || !dents || !glass) && !g_stopped) {
        if (!tab && intact(game + COPY_RVA, COPY_BYTES, sizeof COPY_BYTES) && intact(game + FIX_RVA, FIX_BYTES, sizeof FIX_BYTES)) {
            /* the copying reader first: files are only read once both are known */
            const int copy = hookOne(game, COPY_RVA, (const void*)copyAndAdd, &g_copy, COPY_BYTES, (int)sizeof COPY_BYTES);
            if (copy > 0) {
                tab = hookOne(game, FIX_RVA, (const void*)fixAndAdd, &g_fix, FIX_BYTES, (int)sizeof FIX_BYTES) > 0 ? 1 : -1;
                if (tab > 0) { say("durability: version " VERSION " is ready after %d ms, waiting for the game's lists", (int)(GetTickCount64() - start)); if (g_kind == REAL) hookNames(game); }
                else undoHook(copy);
            }
        }
        if (!dents && intact(game + STEP_RVA, EXPECTED, sizeof EXPECTED) && hookOne(game, STEP_RVA, (const void*)crumpleStep, &g_original, EXPECTED, (int)sizeof EXPECTED) > 0) {
            dents = 1;
            say("crumple: ready, half of each new dent stays in reinforced metal and a quarter in braced metal");
        }
        if (!glass && hookGlass(game)) { glass = 1; say("glass: ready, bulletproof windows stay whole in crashes and keep people in the car"); }
        if (GetTickCount64() - start > 60000) break;
        if (!tab || !dents || !glass) Sleep(10);
    }
    if (tab <= 0) say("durability: the game could not be hooked, so the tab is not added. Another mod may use the same place");
    if (!dents) say("crumple: the game could not be hooked, so dents are the game's own");
    if (!glass) reportGlass();
}
/* starts a thread; the plugin stays loaded as long as it runs, from now on */
static void startThread(LPTHREAD_START_ROUTINE run) {
    HMODULE self = NULL;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCSTR)(uintptr_t)run, &self)) return;
    HANDLE thread = CreateThread(NULL, 0, run, self, 0, NULL);
    if (thread) CloseHandle(thread); else FreeLibrary(self);
}
static DWORD WINAPI hookThread(LPVOID self) {
    hookGame();
    FreeLibraryAndExitThread((HMODULE)self, 0);
}
static const char* chargeName(void) {
    static char name[64];
    snprintf(name, sizeof name, "Local\\vi-reinforced-parts-%lu", (unsigned long)GetCurrentProcessId());
    return name;
}
static void takeCharge(void) {
    const char* name = chargeName();
    HANDLE charge = CreateEventA(NULL, TRUE, FALSE, name);
    if (!charge || GetLastError() == ERROR_ALREADY_EXISTS) { if (charge) CloseHandle(charge); return; }
    g_charge = charge;
    startThread(hookThread);
}

/* called whenever something is new: this file was loaded, ViceHook.dll is there, or VISE gave its functions */
static void scriptMain(void);
static SRWLOCK g_door = SRWLOCK_INIT;
static void tryStart(void) {
    static int registered;
    AcquireSRWLockExclusive(&g_door);
    if (!g_stopped && bindViceHook()) {
        if (!registered) { registered = 1; scriptRegister(g_module, scriptMain); }
        if (!g_charge && (g_kind == REAL || g_vise)) takeCharge();
    }
    ReleaseSRWLockExclusive(&g_door);
}
/* Without ViceHook nothing can be shown in the game or written in a log, so this is a window of Windows. One is enough when more
 * than one copy of the plugin was loaded. */
static DWORD WINAPI warnThread(LPVOID self) {
    char name[64], text[256]; wchar_t wide[256];
    snprintf(name, sizeof name, "%s-told", chargeName());
    HANDLE told = CreateEventA(NULL, TRUE, FALSE, name);
    if (told && GetLastError() != ERROR_ALREADY_EXISTS) {
        messageOf(NO_VICEHOOK, text, sizeof text);
        if (MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, sizeof wide / sizeof *wide))
            MessageBoxW(NULL, wide, L"VI - Reinforced Vehicle Parts", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST);
    }
    else if (told) CloseHandle(told);                        /* the copy that tells keeps its own open, so it is told once */
    FreeLibraryAndExitThread((HMODULE)self, 0);
}
/* VISE's ViceHook.dll does nothing without VISE */
static int hasHost(void) { return g_kind == REAL || (g_kind == VISES && GetModuleHandleW(L"vise_core.dll")); }
static DWORD WINAPI waitForViceHook(LPVOID self) {
    const ULONGLONG start = GetTickCount64();
    int warned = 0;
    while (!hasHost() && !g_stopped && GetTickCount64() - start < 120000) {
        Sleep(5);
        tryStart();
        if (!warned && !hasHost() && !g_stopped && GetTickCount64() - start >= 60000) { warned = 1; startThread(warnThread); }
    }
    if (!g_kind) say("durability: ViceHook was not loaded or is too old, so this mod does nothing. Run its installer again");  /* in vise.log, if at all */
    FreeLibraryAndExitThread((HMODULE)self, 0);
}

/* VISE loads the plugins in its plugins folder and gives each one its functions here. ViceHook does the same for the plugins
 * it loads, with functions of its own; those aren't needed. */
VISE_PLUGIN_EXPORT vise_status_t VISE_CALL vise_plugin_init(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!host || !info || host->abi_major != 1) return VISE_ERR_ABI_MISMATCH;
    memset(info, 0, sizeof *info);
    info->size = sizeof *info; info->abi_major = 1;
    info->abi_minor = host->abi_minor < 6 ? host->abi_minor : 6;
    info->name = view("Reinforced Vehicle Parts"); info->version = view(VERSION); info->author = view("maltyjava");
    HMODULE from = moduleOf((const void*)(uintptr_t)host->log), viceHook = GetModuleHandleW(L"ViceHook.dll");
    if (from && from == viceHook) return VISE_OK;
    int32_t hooks = 0;
    if (host->abi_minor < 6 || host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(void*)
        || host->query_capability(host->ctx, view("hooks"), &hooks) != VISE_OK || !hooks) {
        host->log(host->ctx, VISE_LOG_ERROR, view("Reinforced Vehicle Parts: this VISE can't make hooks. Update VISE"));
        return VISE_ERR_NOT_SUPPORTED;
    }
    g_vise = host;
    tryStart();
    return VISE_OK;
}
/* VISE ends this copy: the game is closing, or a new copy takes over. VISE has taken its hooks back; hooks of the real ViceHook
 * stay, and so does this copy then. The file stays loaded either way, because the game may still use what it made. */
VISE_PLUGIN_EXPORT void VISE_CALL vise_plugin_shutdown(const vise_host_api_v1* host) {
    HMODULE self;
    if (!host || host != g_vise) return;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCSTR)(uintptr_t)scriptMain, &self);
    AcquireSRWLockExclusive(&g_door);
    if (!(g_kind == REAL && g_charge)) {
        g_stopped = 1;
        if (g_kind) scriptUnregister(g_module);
        if (g_charge) { CloseHandle(g_charge); g_charge = NULL; }
    }
    g_vise = NULL;
    ReleaseSRWLockExclusive(&g_door);
}

/* a message on the screen; 0 while the game can't show it */
static int tell(const char* text) {
    static int asked;
    if (hudHint("Reinforced Vehicle Parts", text, 20.0f)) return 1;
    if (++asked < 3) return 0;                               /* the game's own message box may not be there yet */
    char line[300];
    snprintf(line, sizeof line, "Reinforced Vehicle Parts: %s", text);
    showNotification(line);                                  /* in some launchers it never is: then ViceHook's own message */
    return 1;
}
/* says once in the log, and if something is missing also on the screen, how it went; 0 while the game can't say */
static int report(void) {
    static char problem[256];
    static int told;
    if (!told) {
        const int lists = listsInShop();
        char files[128];
        const int seen = __builtin_popcount((unsigned)(g_added | g_there));
        if (lists < 0 && g_kind != VISES) return 0;          /* VISE's ViceHook can't look in the shop: then what the game has read counts */
        told = 1;
        if (g_failed) { say("durability: NOT COMPLETE, these lists were not as expected: %s", filesIn(g_failed, files, sizeof files)); messageOf(PARTS_MISSING, problem, sizeof problem); }
        if (g_there) say("durability: %s had the rows already: files of an older version of this mod are still in the mods folder. They are not needed any more", filesIn(g_there, files, sizeof files));
        if (lists == TABS) say("durability: the car shop has all six lists");
        else if (lists < 0 && seen == TABS) say("durability: the game has read all six lists with the mod's rows");
        else if (lists < 0) { say("durability: the game has read %d of the six lists with the mod's rows", seen); messageOf(TAB_INCOMPLETE, problem, sizeof problem); }
        else { say("durability: the car shop has %d of the six lists", lists); messageOf(TAB_INCOMPLETE, problem, sizeof problem); }
    }
    return !problem[0] || tell(problem);
}

/* this copy can't make hooks: another one should be in charge. If none is after a while, the player gets to know why */
static void standBy(void) {
    for (int waited = 0; !g_charge; waited++) {
        if (waited >= 60 && waited < 90 && g_kind == VISES) {
            HANDLE other = OpenEventA(SYNCHRONIZE, FALSE, chargeName());
            if (other) { CloseHandle(other); waited = 90; }
            else {
                if (waited == 60) say("durability: VISE runs in this launcher, but this mod is not in VISE's plugins folder, so it does nothing");
                char text[256];
                messageOf(NOT_IN_VISE, text, sizeof text);
                if (tell(text)) waited = 90;
            }
        }
        scriptWait(waited < 90 ? 1000 : 60000);
        tryStart();
    }
}

static void scriptMain(void) {
    if (!g_charge) tryStart();                               /* after a reload of the plugins the old copy is gone by now */
    if (!g_charge) standBy();
    int named = 0, complained = 0, reported = 0;
    for (int looks = 0;; looks++) {
        int given = 0;
        const int failed = giveNames(&given);
        if (failed && !g_ownNames && looks >= 2) {           /* a launcher may have changed the function after the start */
            size_t size = 0; char* game = (char*)getGameImage(&size);
            if (game && size > TEXT_RVA + sizeof TEXT_BYTES && hookNames(game)) { scriptWait(100); continue; }
        }
        if (!failed && !named && (g_ownNames || g_kind == VISES)) say("durability: the game reads all %d names", (int)TEXT_COUNT);
        else if (!failed && given) say("durability: %d names %s", given, named ? "were gone and are set again" : "set");
        if (!failed) named = 1;
        else if (!complained && looks >= 15) {
            complained = 1;
            if (g_kind == VISES) say("durability: %d names could not be set through VISE (%s), so they are blank in the shop", failed, vise_status_name(g_textStatus));
            else say("durability: %d names could not be set, so they are blank in the shop. Too many mods may set texts; a newer ViceHook takes more", failed);
        }
        if (!reported && looks > 2) reported = report();     /* the first seconds are the game's own start */
        logCrash();
        logGlass();
        scriptWait(2000);
    }
}

__declspec(dllexport) void ViceHookOnLoad(void) {}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        tryStart();
        if (!hasHost()) startThread(waitForViceHook);        /* it comes later, or not at all */
    }
    else if (reason == DLL_PROCESS_DETACH && !reserved) {    /* not when the game closes: ViceHook may be gone already */
        if (g_kind && !g_stopped) scriptUnregister(module);
        if (g_charge) CloseHandle(g_charge);                 /* so the copy after a plugin reload can take over */
        if (g_inCrash != TLS_OUT_OF_INDEXES) TlsFree(g_inCrash);
    }
    return TRUE;
}
