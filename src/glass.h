/* Bulletproof windows and crashes.
 *
 * The game marks a car with bulletproof windows (one bit), and a bullet then only leaves a mark. A crash still counts as a
 * hit on the window, though, and three things go wrong:
 *  - Every window near the crash is swapped for a cracked one, so for the game it is no longer whole.
 *  - A crash hits a window as a whole (its place is FLT_MAX) and sets a bit on the cracked glass. With that bit the game
 *    drops every later hit. Normal glass falls out in a crash, so nobody sees it, but on glass that stays, bullets leave no
 *    marks any more.
 *  - The people in the car are thrown out through the windscreen if the crash is hard enough. The game never looks whether
 *    the windscreen would let them through.
 * So here a crash can't hit bulletproof windows, bullets leave marks whatever happened before, and nobody is thrown out while
 * the car's bulletproof windscreen is in its place. Cars with normal windows are left alone, and so is glass that isn't a
 * window (lights, mirrors). */
#pragma once
#include <float.h>

#define HIT_RVA 0xF81230u      /* takes one hit from the list of hits on glass */
#define MAY_RVA 0xF82720u      /* can this piece of the car be hit? */
#define GLASS_RVA 0xF81CA0u    /* a piece of cracked glass takes a hit */
#define THROWN_RVA 0x3854650u  /* is this person thrown out of the car by this crash? */
static const uint8_t HIT_BYTES[64] = {
    0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x58,0xC5,0xF8,0x29,0x74,0x24,0x40,0x8B,0x41,0x74,0x48,0x89,0xCE,0x48,0x89,0xC1,0x48,
    0x81,0xE1,0xFF,0xFF,0x01,0x00,0x48,0x81,0xF9,0xFF,0xFF,0x01,0x00,0x0F,0x84,0x82,0x04,0x00,0x00,0xBA,0x11,0x05,0x00,0x00,0x4C,0x8D,0x05,0x51,0xD5,0xC3,0x09,0xC4};
static const uint8_t MAY_BYTES[64] = {
    0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x20,0x80,0x79,0x30,0x02,0x40,0xB6,0x01,0x0F,0x85,0x3A,0x01,0x00,0x00,0x4C,0x89,0xCF,0x89,0xD5,0x48,0x89,0xCB,0x45,
    0x89,0xC6,0xE8,0xA9,0x31,0xEA,0x03,0x48,0x85,0xC0,0x0F,0x84,0xE8,0x01,0x00,0x00,0x48,0x8B,0x88,0xA8,0x01,0x00,0x00,0xC6,0x07,0x00,0x48,0x85,0xC9,0x0F,0x84,0xC9};
static const uint8_t GLASS_BYTES[64] = {
    0x56,0x57,0x48,0x83,0xEC,0x28,0x48,0x89,0xCE,0x8B,0x89,0xC0,0x00,0x00,0x00,0x45,0x89,0xC1,0x49,0x89,0xD2,0x48,0x89,0xC8,0x48,0x25,0xFF,0xFF,0x01,0x00,0x48,0x3D,
    0xFF,0xFF,0x01,0x00,0x0F,0x84,0x73,0x02,0x00,0x00,0xBA,0x11,0x05,0x00,0x00,0x4C,0x8D,0x05,0xEA,0xCA,0xC3,0x09,0xC4,0xE2,0x68,0xF7,0xD1,0x49,0x8B,0x14,0xD0,0x48};
static const uint8_t THROWN_BYTES[64] = {
    0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0xF8,0x00,0x00,0x00,0xC5,0x78,0x29,0x9C,0x24,0xE0,0x00,0x00,0x00,0xC5,0x78,0x29,0x94,0x24,0xD0,0x00,0x00,
    0x00,0xC5,0x78,0x29,0x8C,0x24,0xC0,0x00,0x00,0x00,0xC5,0x78,0x29,0x84,0x24,0xB0,0x00,0x00,0x00,0xC5,0xF8,0x29,0xBC,0x24,0xA0,0x00,0x00,0x00,0xC5,0xF8,0x29,0xB4};

/* the game's own small functions that this asks */
static const struct { uint32_t rva; uint8_t bytes[16]; } ASKED[] = {
    {0x502B780, {0x89,0xC8,0x25,0x00,0x00,0x3E,0x00,0x3D,0x00,0x00,0x04,0x00,0x75,0x3A,0x81,0xE1}},  /* a car's state, from its number */
    {0x4E258F0, {0x56,0x48,0x83,0xEC,0x20,0x0F,0xB6,0x41,0x30,0x48,0x89,0xCE,0x24,0xFE,0x3C,0x02}},  /* a car's pieces */
    {0x010A630, {0x56,0x57,0x48,0x83,0xEC,0x28,0x89,0xD6,0x48,0x89,0xCF,0xE8,0x60,0xDF,0xE3,0x04}},  /* the bone of a piece */
    {0x4E25990, {0xB8,0x11,0x05,0x00,0x00,0x48,0x8D,0x15,0x14,0x9A,0xD9,0x05,0xC4,0xE2,0x78,0xF7}},  /* a car's pieces, as the next one wants them */
    {0x4EC0F30, {0x56,0x57,0x48,0x83,0xEC,0x28,0x66,0xBF,0xFF,0xFF,0x83,0xFA,0xFF,0x74,0x76,0x48}},  /* the piece that is a window */
    {0x4ECA4E0, {0x56,0x48,0x83,0xEC,0x20,0x89,0xD6,0xE8,0x94,0x12,0x1F,0x00,0x48,0x85,0xC0,0x74}},  /* is that piece gone? */
};
enum { STATE_OF, PIECES_OF, BONE_OF, PIECES_FOR, WINDOW_PIECE, PIECE_GONE, ASKED_COUNT };
static char* g_game;
#define ASK(which, type) ((type)(void*)(g_game + ASKED[which].rva))

enum { WINDSCREEN = 0x51, LAST_WINDOW = 0x5E };              /* the game's numbers for a car's windows */
enum { NUMBER = 0x9C, KIND_OF = 0x30, A_CAR = 2 };           /* in a thing's own record: its number and what it is */

static uint8_t* ptrAt(const uint8_t* p) { return p ? *(uint8_t* const*)(const void*)p : NULL; }
static uint32_t numberAt(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }

static int bulletproof(uint32_t car) {
    const uint8_t* state = ASK(STATE_OF, uint8_t* (*)(uint32_t))(car);
    return state && numberAt(state + 0x254) >> 15 & 1;
}
/* the windscreen is there, whole or with marks */
static int hasWindscreen(uint32_t car) {
    void* pieces = ASK(PIECES_FOR, void* (*)(uint32_t))(car);
    const uint16_t piece = pieces ? (uint16_t)ASK(WINDOW_PIECE, uint32_t (*)(void*, int))(pieces, WINDSCREEN) : 0xFFFF;
    return piece != 0xFFFF && !(ASK(PIECE_GONE, uint32_t (*)(uint32_t, uint32_t))(car, piece) & 0xFF);
}
/* is this piece of the car one of its windows? The same question as the game's own, in F82720 */
static int isWindow(uint8_t* car, int piece) {
    uint8_t* pieces = ASK(PIECES_OF, uint8_t* (*)(uint8_t*))(car);
    const uint8_t* all = pieces ? ptrAt(pieces + 0x1A8) : NULL;
    const uint8_t* rows = all ? ptrAt(all + 0x20) : NULL;
    const uint8_t* model = ptrAt(car + 0x20);
    const uint8_t* bones = model ? ptrAt(ptrAt(model + 0xF8)) : NULL;
    int16_t bone;
    if (!rows || !bones || piece < 0 || piece >= *(const uint16_t*)(const void*)(all + 0x34)) return 0;
    const int mine = ASK(BONE_OF, int (*)(uint8_t*, uint32_t))(pieces, numberAt(rows + (size_t)piece * 0x70 + 8));
    for (int w = WINDSCREEN; mine >= 0 && w <= LAST_WINDOW; w++) { memcpy(&bone, bones + 2 * w, 2); if (bone == mine) return 1; }
    return 0;
}

/* Bullets, fists and explosions say who or what they are. A crash, and a body that is pushed against the glass, leave all of it empty. */
static int isCrash(const uint8_t* hit) {
    return (numberAt(hit + 0x70) & 0x1FFFF) == 0x1FFFF       /* nobody did it */
        && numberAt(hit + 0x90) == 0xFFFFFFFFu && numberAt(hit + 0xA0) == 0 && numberAt(hit + 0xAC) == 0;
}

typedef void (*Hit)(uint8_t* hit);
typedef uint32_t (*May)(uint8_t* car, int piece, uint32_t evenOpen, uint8_t* open);
typedef uint32_t (*GlassHit)(uint8_t* piece, const float* hit, uint32_t closeBy);
typedef uint32_t (*Thrown)(uint8_t* person, uint8_t* car, void* hit, float force, float limit, uint32_t always);
static Hit g_hit;
static May g_may;
static GlassHit g_glassHit;
static Thrown g_thrown;
static DWORD g_inCrash = TLS_OUT_OF_INDEXES;                 /* set while this thread handles a crash's hit on a car with bulletproof windows */
static volatile LONG g_spared, g_freed, g_heldIn, g_thrownOut;   /* for the log */

static void takeHit(uint8_t* hit) {
    if (!hit || !isCrash(hit) || !bulletproof(numberAt(hit + 0x74))) { g_hit(hit); return; }
    TlsSetValue(g_inCrash, (void*)1);
    g_hit(hit);
    TlsSetValue(g_inCrash, NULL);
}
static uint32_t mayBeHit(uint8_t* car, int piece, uint32_t evenOpen, uint8_t* open) {
    const DWORD error = GetLastError();                      /* TlsGetValue changes it */
    const uint32_t may = g_may(car, piece, evenOpen, open);
    const int inCrash = TlsGetValue(g_inCrash) != NULL;
    SetLastError(error);
    if (!inCrash || !(may & 0xFF) || !car || car[KIND_OF] != A_CAR || !isWindow(car, (int16_t)piece)) return may;
    InterlockedIncrement(&g_spared);
    return 0;
}

/* a hit with a place comes to glass that was hit as a whole before (by an explosion, say): it leaves its mark too */
enum { GLASS_FLAGS = 0xEC, GLASS_KIND = 0xED, CRASHED = 0x20, CLOSING = 0x80, UNBREAKABLE = 0x01 };
static uint32_t glassHit(uint8_t* piece, const float* hit, uint32_t closeBy) {
    if (piece && hit && (piece[GLASS_FLAGS] & (CRASHED | CLOSING)) == CRASHED && piece[GLASS_KIND] & UNBREAKABLE
        && !(hit[0] == FLT_MAX && hit[1] == FLT_MAX && hit[2] == FLT_MAX)) {
        piece[GLASS_FLAGS] &= (uint8_t)~CRASHED;
        InterlockedIncrement(&g_freed);
    }
    return g_glassHit(piece, hit, closeBy);
}

/* the game decides first; only its yes for a car with a bulletproof windscreen becomes a no. The person then stays in the seat, hurt as in any crash */
static uint32_t thrownOut(uint8_t* person, uint8_t* car, void* hit, float force, float limit, uint32_t always) {
    const uint32_t out = g_thrown(person, car, hit, force, limit, always);
    if (!(out & 0xFF)) return out;
    if (car && car[KIND_OF] == A_CAR && bulletproof(numberAt(car + NUMBER)) && hasWindscreen(numberAt(car + NUMBER))) { InterlockedIncrement(&g_heldIn); return 0; }
    InterlockedIncrement(&g_thrownOut);
    return out;
}

/* hooks what isn't hooked yet; 1 when all is done. The places are independent, except the first two */
static int g_glassDone[4];
static int hookGlass(char* game) {
    if (!g_game) {
        for (int i = 0; i < ASKED_COUNT; i++) if (!intact(game + ASKED[i].rva, ASKED[i].bytes, 16)) return 0;
        g_game = game;
    }
    if (g_inCrash == TLS_OUT_OF_INDEXES && (g_inCrash = TlsAlloc()) == TLS_OUT_OF_INDEXES) return 0;
#define PLACE(n, rva, detour, original, bytes) if (!g_glassDone[n] && intact(game + (rva), bytes, 64)) g_glassDone[n] = hookOne(game, rva, (const void*)(detour), original, bytes, 64) > 0
    PLACE(0, MAY_RVA, mayBeHit, &g_may, MAY_BYTES);          /* does nothing by itself, so it goes first */
    if (g_glassDone[0]) PLACE(1, HIT_RVA, takeHit, &g_hit, HIT_BYTES);
    PLACE(2, GLASS_RVA, glassHit, &g_glassHit, GLASS_BYTES);
    PLACE(3, THROWN_RVA, thrownOut, &g_thrown, THROWN_BYTES);
#undef PLACE
    return g_glassDone[0] && g_glassDone[1] && g_glassDone[2] && g_glassDone[3];
}
/* what is missing, for the log */
static void reportGlass(void) {
    if (!g_glassDone[0] || !g_glassDone[1]) say("glass: the game could not be hooked, so crashes still crack bulletproof windows");
    if (!g_glassDone[2]) say("glass: the game could not be hooked, so after an explosion bullets may leave no marks on bulletproof windows");
    if (!g_glassDone[3]) say("glass: the game could not be hooked, so people can still be thrown out through a bulletproof windscreen");
}
/* what happened since the last look, at most 100 lines */
static void logGlass(void) {
    static LONG spared, freed, heldIn, out; static int lines;
    const LONG a = g_spared, b = g_freed, c = g_heldIn, d = g_thrownOut;
    if (lines < 100 && a != spared) { say("glass: a crash left the bulletproof windows whole (%d hits kept off)", (int)(a - spared)); lines++; }
    if (lines < 100 && b != freed) { say("glass: %d windows show bullet marks again", (int)(b - freed)); lines++; }
    if (lines < 100 && c != heldIn) { say("glass: the bulletproof windscreen kept someone in the car"); lines++; }
    if (lines < 100 && d != out) { say("glass: someone was thrown out of a car without a bulletproof windscreen"); lines++; }
    spared = a; freed = b; heldIn = c; out = d;
}
