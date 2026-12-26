/* The Durability tab, its six lists and their nine parts: which rows go into which of the game's lists. Every row is made from one of the
 * game's own: the bulletproof glass, the bull bars, a metal box. The windows, the tyres and the chassis (level 4 armor)
 * are the game's own parts; they only get a place in the shop and a price. The front bumper, the rear bumper and the panels
 * come in two grades, reinforced and braced: two parts for the same slot, in the same list. */
#pragma once
#include "tables.h"
#include "cars.h"

static uint32_t hashOf(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) { h += (uint8_t)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

#define GLASS_ITEM 0x8E14171Fu
#define GLASS_PART 0xB8F23806u
#define GLASS_CATEGORY 0x91C55B9Eu
#define GLASS_LIST 0x40710D59u     /* the game's shop list with the glass */
#define NAMED_ITEM 0xBF598121u     /* the item whose name row is the pattern */
#define BULL_PART 0xF3877FD2u
#define BULL_SLOT 0x7057084Cu
#define BULL_LIST 0x017D9A0Au      /* the shop list of the front bull bars */
#define REAR_LIST 0x09392BE4u      /* the one after it */
#define METAL_PATTERN 0x59B1883Au
#define CAR_SHOP 0x497F3BBEu

#define METAL_STRENGTH 8.0f        /* reinforced; the plugin tells the grades apart by this number */
#define BRACED_STRENGTH 10.0f      /* braced; the game takes no more than 10 */
#define METAL_SHARE 0.33f          /* of the car's length, from the front or the rear */

enum { FRONT, REAR, PANELS, WINDOWS, TYRES, CHASSIS, TABS, FRONT_BRACED = TABS, REAR_BRACED, PANELS_BRACED, PARTS };   /* the first six have a list, a slot and a category of their own */
#define IS_METAL(q) ((q) <= PANELS || (q) >= FRONT_BRACED)
typedef struct { uint32_t item, part, slot, list, category, fits, name, about, price; } Part;
typedef struct { Part p[PARTS]; uint32_t tab; } Plan;

static Plan makePlan(void) {
    Plan n;
    n.tab = hashOf("durability_tab");
    n.p[FRONT] = (Part){hashOf("vmod_reinforcement_f_01"), hashOf("reinforcement_f_01"), hashOf("reinforcement_f"), hashOf("durability_tab_bumper_f"),
        hashOf("vmod_cat_reinforcement_f"), hashOf("vmod_slot_reinforcement_f"), hashOf("durability_bumper_f"), hashOf("durability_bumper_f_desc"), 15000};
    n.p[REAR] = (Part){hashOf("vmod_reinforcement_r_01"), hashOf("reinforcement_r_01"), hashOf("reinforcement_r"), hashOf("durability_tab_bumper_r"),
        hashOf("vmod_cat_reinforcement_r"), hashOf("vmod_slot_reinforcement_r"), hashOf("durability_bumper_r"), hashOf("durability_bumper_r_desc"), 15000};
    n.p[PANELS] = (Part){hashOf("vmod_reinforcement_s_01"), hashOf("reinforcement_s_01"), hashOf("reinforcement_s"), hashOf("durability_tab_sides"),
        hashOf("vmod_cat_reinforcement_s"), hashOf("vmod_slot_reinforcement_s"), hashOf("durability_sides"), hashOf("durability_sides_desc"), 20000};
    n.p[WINDOWS] = (Part){GLASS_ITEM, GLASS_PART, 0xBF7DCC43, hashOf("durability_tab_windows"),
        GLASS_CATEGORY, hashOf("vmod_slot_reinforced_glass"), hashOf("durability_glass"), hashOf("durability_glass_desc"), 25000};
    n.p[TYRES] = (Part){hashOf("vmod_tyre_armour_01"), 0x814A5969, 0xC496B855, hashOf("durability_tab_tyres"),
        hashOf("vmod_cat_tyre_armour"), hashOf("vmod_slot_tyre_armour"), hashOf("durability_tyres"), hashOf("durability_tyres_desc"), 25000};
    n.p[CHASSIS] = (Part){hashOf("vmod_body_armour_04"), 0x06F8B9A9, 0x76694229, hashOf("durability_tab_armour"),
        hashOf("vmod_cat_body_armour"), hashOf("vmod_slot_body_armour"), hashOf("durability_armour"), hashOf("durability_armour_desc"), 50000};
    static const struct { const char *item, *part, *name, *about; uint32_t price; } BRACED[] = {
        {"vmod_reinforcement_f_02", "reinforcement_f_02", "durability_braced_f", "durability_braced_f_desc", 30000},
        {"vmod_reinforcement_r_02", "reinforcement_r_02", "durability_braced_r", "durability_braced_r_desc", 30000},
        {"vmod_reinforcement_s_02", "reinforcement_s_02", "durability_braced_s", "durability_braced_s_desc", 40000}};
    for (int i = 0; i < 3; i++) {
        Part* p = &n.p[FRONT_BRACED + i];
        *p = n.p[FRONT + i];
        p->item = hashOf(BRACED[i].item); p->part = hashOf(BRACED[i].part);
        p->name = hashOf(BRACED[i].name); p->about = hashOf(BRACED[i].about); p->price = BRACED[i].price;
    }
    return n;
}

/* ---- prices ---- */
typedef struct { uint32_t price; int set; } Price;
static void setPrice(Edit* e, uint32_t shape, uint8_t* bytes, void* data) {
    Price* p = data;
    if (shape != 0x005E3366 || g32(bytes) != 0x7C407083) return;               /* an amount of cash */
    uint8_t* amount = bytes + member(e, need(e, shape), 0x9EA8B8F4)->offset;
    if (g32(amount) == 2500) { p32(amount, p->price); p->set++; }              /* what the game asks for the glass */
}
static void buildPrices(Edit* e, void* data) {
    const Plan* n = data;
    static const uint32_t LISTS[] = {0x77378909, 0x11F28028, 0x6778ED8B, 0x83866ADB};
    int prices = 0;
    for (int i = 0; i < 4; i++) for (int q = 0; q < PARTS; q++) {
        if (q == WINDOWS) continue;
        const Swap swap[] = {{GLASS_ITEM, n->p[q].item}};
        Price price = {n->p[q].price, 0};
        const Rules rules = {swap, 1, setPrice, &price};
        cloneRow(rootOf(e), LISTS[i], GLASS_ITEM, n->p[q].item, &rules);
        prices += price.set;
    }
    if (prices != PARTS - 1) fail(e, "%d prices set instead of %d", prices, PARTS - 1);
    Price price = {n->p[WINDOWS].price, 0};                                    /* the glass itself */
    const Rules rules = {NULL, 0, setPrice, &price};
    replaceRow(rootOf(e), 0x11F28028, GLASS_ITEM, &rules);
    if (price.set != 1) fail(e, "the glass has %d prices", price.set);
}

/* ---- unlocks ---- */
static int hasKey(At a, uint32_t name, uint64_t key) { List l; return listAt(a, name, &l, NULL) && l.size >= 8 && keyIn(&l, key, NULL) >= 0; }
/* where records of kind WANTED lie inside a record of kind S */
static int placesOf(Edit* e, const Shape* s, uint32_t wanted, uint32_t base, uint32_t* out, int count, int level) {
    if (s->name == wanted) { if (count < 8) out[count++] = base; return count; }
    for (int i = 0; i < s->count && level < 6; i++)
        if (s->members[i].name != 0x100 && s->members[i].type == 5) count = placesOf(e, need(e, s->members[i].extra), wanted, base + s->members[i].offset, out, count, level + 1);
    return count;
}
static void buildUnlocks(Edit* e, void* data) {
    const Plan* n = data;
    const uint32_t OWNER = 0x36A33199, LIST = 0xD7010B19;                      /* the list's owner lies inside another record */
    const Shape* owner = need(e, OWNER); const Member* m = member(e, owner, LIST);
    At found = {e, OWNER, -1, 0}; int many = 0;
    for (int s = 0; s < e->t->shapeCount; s++) {
        uint32_t places[8];
        const Shape* outer = &e->t->shapes[s];
        const int inside = outer->size ? placesOf(e, outer, OWNER, 0, places, 0, 0) : 0;
        for (int k = 0; k < inside; k++) EACH_RECORD(e, outer->name, b, o) {
            const At a = {e, OWNER, b, o + places[k]};
            if (isRef(g64(bytesAt(e, b, a.offset + headerAt(m), 8))) && hasKey(a, LIST, GLASS_ITEM)) { found = a; many++; }
        }
    }
    if (many != 1) fail(e, "%d unlock lists have the pattern", many);
    for (int q = 0; q < PARTS; q++) {
        if (q == WINDOWS) continue;
        const Swap swap[] = {{GLASS_ITEM, n->p[q].item}};
        const Rules rules = {swap, 1, NULL, NULL};
        cloneRow(found, LIST, GLASS_ITEM, n->p[q].item, &rules);
    }
}

/* ---- items: the items, what they fit, their names ---- */
#define KIND 0x0C33237Du           /* a category: the slots a car has, or the slots a part goes in */
#define KINDS 0x2DE9C089u
#define HAS 0xE1B6DAA6u
#define GOES 0x8EA5D8A6u
/* puts a row at its place in a list sorted by the first number */
static void insertSorted(At a, uint32_t name, const void* row, uint32_t size) {
    List l; uint32_t place = 0;
    if (!listAt(a, name, &l, NULL) || l.size != size) fail(a.e, "list %08X has rows of %u bytes", name, l.size);
    while (place < l.count && g32(l.data + place * size) < g32(row)) place++;
    if (place < l.count && g32(l.data + place * size) == g32(row)) already(a.e, "our slots are");
    insert(a, name, place, row, 1);
}
static int inList(const uint32_t* list, size_t count, uint32_t id) { for (size_t i = 0; i < count; i++) if (list[i] == id) return 1; return 0; }
static void buildItems(Edit* e, void* data) {
    const Plan* n = data;
    const At root = rootOf(e);
    uint32_t place[8];
    if (placesOf(e, need(e, root.shape), 0xEEE7C663, 0, place, 0, 0) != 1) fail(e, "no item list");
    const At items = {e, 0xEEE7C663, root.block, root.offset + place[0]};
    for (int q = 0; q < PARTS; q++) {
        if (q == WINDOWS) continue;
        const Swap swap[] = {{GLASS_ITEM, n->p[q].item}, {GLASS_PART, n->p[q].part}, {GLASS_CATEGORY, n->p[q].category}};
        const Rules rules = {swap, 3, NULL, NULL};
        cloneRow(items, 0xC53812FF, GLASS_ITEM, n->p[q].item, &rules);
    }
    int cars = 0;
    EACH_RECORD(e, KIND, b, o) {
        const At a = {e, KIND, b, o};
        const uint32_t id = g32(bytesAt(e, b, o, 4));
        const int without = inList(CATS_WITHOUT_GLASS, sizeof CATS_WITHOUT_GLASS / 4, id);
        for (int q = 0; q < TABS; q++) if (q != WINDOWS && id == n->p[q].category) already(e, "our categories are");
        if (id == GLASS_CATEGORY) insertSorted(a, GOES, &n->p[WINDOWS].fits, 4);
        if (!without && !inList(CATS_WITH_GLASS, sizeof CATS_WITH_GLASS / 4, id)) continue;
        for (int q = 0; q < TABS; q++) {
            if (q == WINDOWS && !without) continue;
            const uint32_t row[3] = {n->p[q].fits, 1, 0xffffffffu};
            insertSorted(a, HAS, row, 12);
        }
        cars++;
    }
    if (cars < 100) fail(e, "only %d cars could get the slots", cars);
    const Shape* s = need(e, KIND); const Member* m = member(e, s, GOES);
    for (int q = 0; q < TABS; q++) {
        if (q == WINDOWS) continue;
        List l, goes; uint32_t at = 0;
        if (!listAt(root, KINDS, &l, NULL) || l.shape != KIND) fail(e, "no categories");
        const int like = keyIn(&l, GLASS_CATEGORY, NULL);
        if (like < 0) fail(e, "no glass category");
        if (keyIn(&l, n->p[q].category, &at) >= 0) already(e, "our categories are");
        const At glass = {e, KIND, l.block, l.offset + (uint64_t)(uint32_t)like * l.size};
        if (!listAt(glass, GOES, &goes, NULL) || goes.size != 4) fail(e, "the glass goes nowhere");
        uint8_t row[256] = {0}, header[16];
        if (s->size > sizeof row) fail(e, "big category");
        p32(row, n->p[q].category);
        makeHeader(e, m, append(e, kindOf(e, goes.block), &n->p[q].fits, 4), 1, header);
        memcpy(row + headerAt(m), header, headerSize(m));
        insert(root, KINDS, at, row, 1);
    }
    for (int q = 0; q < PARTS; q++) {
        if (q == WINDOWS && hasKey(root, 0x50B297C8, GLASS_ITEM)) continue;    /* another mod may have named it */
        const Swap swap[] = {{NAMED_ITEM, n->p[q].item}, {0xC0523BFA, n->p[q].name}, {0xDE12FD1C, n->p[q].about}};
        const Rules rules = {swap, 3, NULL, NULL};
        cloneRow(root, 0x50B297C8, NAMED_ITEM, n->p[q].item, &rules);
    }
}

/* ---- the shop's menu ---- */
#define PAGE 0x89140876u
#define PAGES 0x60744126u          /* the pages under a page */
static At child(At a, uint32_t key) {
    List l;
    if (listAt(a, PAGES, &l, NULL))
        for (uint32_t i = 0; i < l.count; i++) {
            At c = {a.e, PAGE, 0, 0};
            unref(g64(l.data + 8 * i), &c.block, &c.offset);
            c.shape = kindOf(a.e, c.block);
            if (g32(bytesAt(a.e, c.block, c.offset, 4)) == key) return c;
        }
    fail(a.e, "no page %08X", key); return a;
}
static uint32_t firstField(Edit* e, uint32_t shape) { const Shape* s = need(e, shape); return s->members[s->count > 1 && s->members[0].name == 0x100 ? 1 : 0].name; }
static void buildShop(Edit* e, void* data) {
    const Plan* n = data;
    const Shape* page = need(e, PAGE); const Member* pages = member(e, page, PAGES);
    const At body = child(child(one(e, 0xA0FDCBA2, firstField(e, 0xA0FDCBA2), CAR_SHOP, 0), 0x3CCEB8F5), 0xBB56EFE1);   /* Bodywork */
    const At bull = child(child(body, 0xC7C5551F), BULL_LIST), glass = child(body, 0x264BBAB3), window = child(glass, GLASS_LIST);
    List l; uint64_t lists[TABS];
    listAt(body, PAGES, &l, NULL);
    for (uint32_t i = 0; i < l.count; i++) { int b; uint64_t o; unref(g64(l.data + 8 * i), &b, &o); if (g32(bytesAt(e, b, o, 4)) == n->tab) already(e, "the tab is"); }
    for (int q = 0; q < TABS; q++) {
        const At like = q == WINDOWS ? window : bull;
        const Swap swap[] = {{q == WINDOWS ? GLASS_LIST : BULL_LIST, n->p[q].list}, {BULL_SLOT, n->p[q].slot}};
        const Rules rules = {swap, q == WINDOWS ? 1 : 2, NULL, NULL};
        lists[q] = copyBelow(e, mkref(like.block, like.offset), &rules, 0);
    }
    List kids; uint8_t row[1024], header[16];
    if (!listAt(glass, PAGES, &kids, NULL) || page->size > sizeof row) fail(e, "no pattern for the tab");
    memcpy(row, bytesAt(e, glass.block, glass.offset, page->size), page->size);
    p32(row, n->tab);
    makeHeader(e, pages, append(e, kindOf(e, kids.block), lists, sizeof lists), TABS, header);
    memcpy(row + headerAt(pages), header, headerSize(pages));
    const uint64_t tab = append(e, PAGE, row, page->size);
    insert(body, PAGES, l.count, &tab, 1);
    /* the shop's own list of what it offers */
    const At offers = one(e, 0xBE8EEB8D, firstField(e, 0xBE8EEB8D), CAR_SHOP, 0);
    static const struct { int part, after; uint32_t group, list; } BESIDE[] = {
        {FRONT, 1, 0x8B16FF0D, BULL_LIST}, {REAR, 0, 0x8B16FF0D, REAR_LIST}, {WINDOWS, 1, 0xBE23CEA5, GLASS_LIST},
        {PANELS, 0, 0x8B16FF0D, REAR_LIST}, {TYRES, 0, 0x8B16FF0D, REAR_LIST}, {CHASSIS, 0, 0x8B16FF0D, REAR_LIST}};
    for (int q = 0; q < TABS; q++) {
        int64_t at = -1;
        if (!listAt(offers, 0xA8A86A60, &l, NULL) || l.size != 8) fail(e, "the shop offers nothing");
        for (uint32_t i = 0; i < l.count && at < 0; i++) if (g32(l.data + 8 * i) == BESIDE[q].group && g32(l.data + 8 * i + 4) == BESIDE[q].list) at = i;
        if (at < 0) fail(e, "the shop has no list %08X", BESIDE[q].list);
        const uint32_t pair[2] = {BESIDE[q].group, n->p[BESIDE[q].part].list};
        insert(offers, 0xA8A86A60, (uint32_t)at + (uint32_t)BESIDE[q].after, pair, 1);
    }
}

/* ---- the parts ---- */
#define ID 0xE6E17F14u
#define PART 0x0CAEF606u
#define SLOT 0x000639E9u
#define METAL 0x910018D2u
#define SOLD_IN 0x5F648F4Fu        /* the shops that sell it, a bit each */
#define SOLD_AS 0x73B59518u        /* its item */
/* a copy of a record's own bytes, to change and add */
static uint32_t takeBytes(At a, uint8_t* out, size_t room) {
    const Shape* s = need(a.e, a.shape);
    if (s->size > room) fail(a.e, "big record");
    memcpy(out, bytesAt(a.e, a.block, a.offset, s->size), s->size);
    return s->size;
}
static void setField(Edit* e, uint32_t shape, uint8_t* bytes, uint32_t field, const void* value, size_t size) { memcpy(bytes + member(e, need(e, shape), field)->offset, value, size); }
static void setNumber(Edit* e, uint32_t shape, uint8_t* bytes, uint32_t field, uint32_t value) { setField(e, shape, bytes, field, &value, 4); }

static void buildParts(Edit* e, void* data) {
    const Plan* n = data;
    static const struct { int part; uint32_t id; uint8_t place; float low[3], high[3]; } BOXES[] = {   /* place: 1 front, 2 rear, 0 a box of its own (meters) */
        {FRONT, 0x7D3A51D0, 1, {0}, {0}}, {REAR, 0x7D3A51D1, 2, {0}, {0}},
        {PANELS, 0x7D3A51D2, 0, {-3, -1, -2}, {-0.5f, 1, 3}}, {PANELS, 0x7D3A51D3, 0, {0.5f, -1, -2}, {3, 1, 3}},
        {FRONT_BRACED, 0x7D3A51D4, 1, {0}, {0}}, {REAR_BRACED, 0x7D3A51D5, 2, {0}, {0}},
        {PANELS_BRACED, 0x7D3A51D6, 0, {-3, -1, -2}, {-0.5f, 1, 3}}, {PANELS_BRACED, 0x7D3A51D7, 0, {0.5f, -1, -2}, {3, 1, 3}}};
    enum { BOX_COUNT = sizeof BOXES / sizeof *BOXES };
    const uint64_t shops = 0x800;                                              /* the mod shops */
    const float share = METAL_SHARE;
    const At slot = one(e, SLOT, ID, BULL_SLOT, 0), like = one(e, PART, ID, BULL_PART, 0), metal = one(e, METAL, ID, METAL_PATTERN, 0), root = rootOf(e);
    uint8_t bytes[1024]; uint64_t add[BOX_COUNT + 3 + 6]; int count = 0;                /* the boxes, three slots, six parts */
    for (int q = 0; q < PARTS; q++) if (IS_METAL(q) && one(e, PART, ID, n->p[q].part, 1).block >= 0) already(e, "our parts are");
    for (int i = 0; i < BOX_COUNT; i++) {
        if (one(e, METAL, ID, BOXES[i].id, 1).block >= 0) fail(e, "the number %08X is taken", BOXES[i].id);
        const uint32_t size = takeBytes(metal, bytes, sizeof bytes);
        const float strength = BOXES[i].part >= FRONT_BRACED ? BRACED_STRENGTH : METAL_STRENGTH;
        setNumber(e, METAL, bytes, ID, BOXES[i].id);
        setField(e, METAL, bytes, 0xFBC129D2, &BOXES[i].place, 1);
        setField(e, METAL, bytes, 0x22C84101, &share, 4);
        setField(e, METAL, bytes, 0xCAFB95BB, &strength, 4);
        if (!BOXES[i].place) {
            const float *a = BOXES[i].low, *b = BOXES[i].high, low[4] = {a[0], a[1], a[2], a[0]}, high[4] = {b[0], b[1], b[2], b[0]};
            setField(e, METAL, bytes, 0xEC9CE049, low, 16);
            setField(e, METAL, bytes, 0x7B92C347, high, 16);
        }
        add[count++] = append(e, METAL, bytes, size);
    }
    for (int q = FRONT; q <= PANELS; q++) {
        if (one(e, SLOT, ID, n->p[q].slot, 1).block >= 0) fail(e, "the slot %08X is taken", n->p[q].slot);
        const uint32_t size = takeBytes(slot, bytes, sizeof bytes);
        setNumber(e, SLOT, bytes, ID, n->p[q].slot);
        add[count++] = append(e, SLOT, bytes, size);
    }
    const Shape* s = need(e, PART); const Member* features = member(e, s, 0x61E1E572);
    for (int q = 0; q < PARTS; q++) {
        if (!IS_METAL(q)) continue;
        const uint32_t size = takeBytes(like, bytes, sizeof bytes);
        const Rules none = {NULL, 0, NULL, NULL};
        copyInside(e, s, bytes, &none, 0);
        setNumber(e, PART, bytes, ID, n->p[q].part);
        setNumber(e, PART, bytes, 0x37A6F9EF, n->p[q].slot);
        setNumber(e, PART, bytes, SOLD_AS, n->p[q].item);
        setField(e, PART, bytes, SOLD_IN, &shops, 8);
        List l; uint8_t header[16]; uint32_t ids[BOX_COUNT], boxes = 0;
        for (int i = 0; i < BOX_COUNT; i++) if (BOXES[i].part == q) ids[boxes++] = BOXES[i].id;
        if (!listOf(e, s, features, bytes + headerAt(features), &l) || l.count != 1 || l.size != 4) fail(e, "the pattern part has changed");
        makeHeader(e, features, append(e, kindOf(e, l.block), ids, 4 * boxes), boxes, header);
        memcpy(bytes + headerAt(features), header, headerSize(features));
        add[count++] = append(e, PART, bytes, size);
    }
    for (int q = WINDOWS; q <= CHASSIS; q++) {                                 /* the game's own parts go on sale */
        const At a = one(e, PART, ID, n->p[q].part, 0);
        const uint64_t in = a.offset + member(e, s, SOLD_IN)->offset, as = a.offset + member(e, s, SOLD_AS)->offset;
        if (g64(bytesAt(e, a.block, in, 8)) || (q != WINDOWS && g32(bytesAt(e, a.block, as, 4)))) fail(e, "part %08X is sold already", n->p[q].part);
        change(e, a.block, in, &shops, 8);
        if (q != WINDOWS) change(e, a.block, as, &n->p[q].item, 4);
    }
    List all; if (!listAt(root, 0xB411FA7E, &all, NULL) || !all.refs) fail(e, "no list of everything");
    insert(root, 0xB411FA7E, all.count, add, (uint32_t)count);
}

/* ---- which cars can take the parts ---- */
static void addMissing(At a, uint32_t name, const uint32_t* wanted, int count) {
    List l; uint32_t add[PARTS], more = 0;
    if (!listAt(a, name, &l, NULL)) return;
    for (int i = 0; i < count; i++) if (!inList((const uint32_t*)(const void*)l.data, l.count, wanted[i])) add[more++] = wanted[i];
    if (more) insert(a, name, l.count, add, more);
}
static void buildCars(Edit* e, void* data) {
    const Plan* n = data;
    const uint32_t KIT = 0x78814510, PARTS_OF = 0x381BAF1B, SLOTS_OF = 0xB6BDF2C1;
    const uint32_t model = member(e, need(e, KIT), 0x9629979A)->offset;
    static const int ORDER[PARTS] = {WINDOWS, FRONT, FRONT_BRACED, REAR, REAR_BRACED, PANELS, PANELS_BRACED, TYRES, CHASSIS}, SLOTS[TABS] = {WINDOWS, FRONT, REAR, PANELS, TYRES, CHASSIS};
    uint32_t parts[PARTS], slots[TABS]; int cars = 0;
    for (int i = 0; i < PARTS; i++) parts[i] = n->p[ORDER[i]].part;
    for (int i = 0; i < TABS; i++) slots[i] = n->p[SLOTS[i]].slot;
    EACH_RECORD(e, KIT, b, o) {
        const uint64_t id = g64(bytesAt(e, b, o + model, 8)); int ours = 0;
        for (size_t i = 0; i < sizeof CAR_MODELS / 8 && !ours; i++) ours = CAR_MODELS[i] == id;
        if (!ours) continue;
        const At a = {e, KIT, b, o}; List l;
        if (!listAt(a, PARTS_OF, &l, NULL)) continue;
        if (inList((const uint32_t*)(const void*)l.data, l.count, n->p[FRONT].part)) already(e, "our parts are");
        addMissing(a, PARTS_OF, parts, PARTS);
        addMissing(a, SLOTS_OF, slots, TABS);
        cars++;
    }
    if (!cars) fail(e, "no cars");
}

/* ---- which file is this? ---- */
enum { PRICES = 1, UNLOCKS = 2, ITEMS = 4, SHOP = 8, PARTS_FILE = 16, CARS = 32, EVERYTHING = 63 };
typedef struct { const char* name; int bit; void (*build)(Edit*, void*); } Job;
static int kindsIn(const Tables* t, uint32_t kind) { for (int i = 0; i < t->blockCount; i++) if (t->blocks[i].kind == kind) return 1; return 0; }
static int jobsFor(const Tables* t, Job out[2]) {
    int block; uint64_t offset;
    if (!t || !t->blocks || !t->shapes || !t->blockCount || !isRef(t->root)) return 0;
    unref(t->root, &block, &offset);
    if (block < 0 || block >= t->blockCount) return 0;
    switch (t->blocks[block].kind) {
        case 0x42162344: out[0] = (Job){"prices", PRICES, buildPrices}; return 1;
        case 0x9D64044E: out[0] = (Job){"unlocks", UNLOCKS, buildUnlocks}; return 1;
        case 0x756E62E7: out[0] = (Job){"items", ITEMS, buildItems}; return 1;
        case 0xCBAF3E8B: out[0] = (Job){"shop menu", SHOP, buildShop}; return 1;
        case 0xD25FFB01: {                          /* vehicle files: there are many, only the two big ones matter */
            int n = 0;
            if (t->blockCount < 100) return 0;
            if (kindsIn(t, PART) && kindsIn(t, SLOT) && kindsIn(t, METAL)) out[n++] = (Job){"parts", PARTS_FILE, buildParts};
            if (kindsIn(t, 0x78814510)) out[n++] = (Job){"cars", CARS, buildCars};
            return n; }
    }
    return 0;
}
