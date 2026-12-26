/* Adds rows to the game's own tables while the game loads them. No file is changed.
 *
 * The game reads its shop lists and vehicle parts from files that hold a table of blocks: {kind, size, address}. Each
 * block is a row of records of one kind, and a reference is (block number, offset). Before the game turns references into
 * addresses (rva 4E95360), this code adds its rows: new blocks beside the game's, and in the game's own blocks only the
 * "where is this list, how long is it" of the lists that grew. Everything is prepared first; if anything is not as
 * expected nothing is changed. Works on any copy of the files, also one another mod made. */
#pragma once
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t kind, size; uint8_t* at; } Block;
typedef struct { uint32_t name, offset; uint8_t type, sub; uint16_t element; uint32_t extra; } Member;
typedef struct { uint32_t name, r1; uint64_t r2; Member* members; uint32_t size; uint16_t r3, count; } Shape;
typedef struct {                       /* the header both kinds of file have in memory, 0x60 bytes */
    uint8_t r1[0x20]; uint64_t root; Shape* shapes; void* enums; Block* blocks; void* r2; uint16_t shapeCount, enumCount, blockCount, r3;
} Tables;

typedef struct { uint32_t kind; uint8_t* data; size_t size, room; } Grown;
typedef struct { uint8_t* where; uint8_t bytes[16]; uint8_t size; } Change;
typedef struct {
    Tables* t;
    Grown grown[64]; int grownCount;
    Change* changes; int changeCount, changeRoom;
    jmp_buf fail; char why[160]; int already;
} Edit;
typedef struct { Edit* e; uint32_t shape; int block; uint64_t offset; } At;            /* a record */
typedef struct { int block; uint64_t offset; uint32_t count; uint32_t shape; uint32_t size; int refs; uint8_t* data; } List;

static void fail(Edit* e, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(e->why, sizeof e->why, f, a); va_end(a); longjmp(e->fail, 1); }
/* our rows are there: the files of an older version of this mod */
static void already(Edit* e, const char* what) { e->already = 1; fail(e, "%s there already", what); }
static uint32_t g32(const void* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t g64(const void* p) { uint64_t v; memcpy(&v, p, 8); return v; }
static void p32(void* p, uint32_t v) { memcpy(p, &v, 4); }
static uint64_t mkref(int block, uint64_t offset) { return (offset << 20) | (uint32_t)(block + 1); }

static const Shape* shapeOf(Edit* e, uint32_t name) {
    for (int i = 0; i < e->t->shapeCount; i++) if (e->t->shapes[i].name == name) return &e->t->shapes[i];
    return NULL;
}
static const Shape* need(Edit* e, uint32_t name) { const Shape* s = shapeOf(e, name); if (!s) fail(e, "no records of kind %08X", name); return s; }
static const Member* member(Edit* e, const Shape* s, uint32_t name) {
    for (int i = 0; i < s->count; i++) if (s->members[i].name == name) return &s->members[i];
    fail(e, "kind %08X has no field %08X", s->name, name); return NULL;
}
static uint32_t plainSize(int type) {
    switch (type) {
        case 48: case 7: case 66: case 8: case 79: case 12: case 22: case 23: return 8;
        case 49: case 51: case 52: return 16; case 50: return 12; case 53: return 48; case 54: return 64;
        case 1: case 16: case 17: case 98: return 1; case 18: case 19: case 32: case 97: return 2;
        case 20: case 21: case 33: case 74: case 75: case 77: case 96: return 4;
    }
    return 0;
}
/* the bytes at a reference: in the game's blocks, or in the ones being made */
static uint8_t* bytesAt(Edit* e, int block, uint64_t offset, uint64_t size) {
    if (block >= 0 && block < e->t->blockCount) {
        const Block* b = &e->t->blocks[block];
        if (offset + size <= b->size && b->at) return b->at + offset;
    } else if (block >= e->t->blockCount && block < e->t->blockCount + e->grownCount) {
        const Grown* g = &e->grown[block - e->t->blockCount];
        if (offset + size <= g->size) return g->data + offset;
    }
    fail(e, "a reference leads outside its block (%d+%llX)", block, (unsigned long long)offset); return NULL;
}
static uint32_t kindOf(Edit* e, int block) { return block < e->t->blockCount ? e->t->blocks[block].kind : e->grown[block - e->t->blockCount].kind; }
static int isRef(uint64_t v) { return (v & 0x00ffffffffffffffull) != 0; }
static void unref(uint64_t v, int* block, uint64_t* offset) { *block = (int)(v & 0xfffff) - 1; *offset = v >> 20 & 0xfffffffffull; }

/* new bytes of a kind, after the ones made before; gives their reference. DATA may be NULL (zeros). */
static uint64_t append(Edit* e, uint32_t kind, const void* data, size_t size) {
    int i = 0;
    while (i < e->grownCount && e->grown[i].kind != kind) i++;
    if (i == e->grownCount) { if (i == 64) fail(e, "too many kinds"); memset(&e->grown[i], 0, sizeof(Grown)); e->grown[i].kind = kind; e->grownCount++; }
    Grown* g = &e->grown[i];
    uint8_t* copy = NULL;                            /* DATA may point into the block that is about to move */
    if (data) { copy = malloc(size + 1); if (!copy) fail(e, "no memory"); memcpy(copy, data, size); }
    if (g->size + size > g->room) {
        const size_t room = (g->size + size) * 2 + 4096;
        uint8_t* bigger = realloc(g->data, room);
        if (!bigger) { free(copy); fail(e, "no memory"); }
        g->data = bigger; g->room = room;
    }
    if (copy) memcpy(g->data + g->size, copy, size); else memset(g->data + g->size, 0, size);
    free(copy);
    const uint64_t at = g->size;
    g->size += size;
    return mkref(e->t->blockCount + i, at);
}
/* new bytes at a place in the game's blocks: written only at the end. In a block of our own: now. */
static void change(Edit* e, int block, uint64_t offset, const void* bytes, uint8_t size) {
    uint8_t* where = bytesAt(e, block, offset, size);
    if (block >= e->t->blockCount) { memcpy(where, bytes, size); return; }
    if (size > 16) fail(e, "change too long");
    for (int i = 0; i < e->changeCount; i++) if (e->changes[i].where == where && e->changes[i].size == size) { memcpy(e->changes[i].bytes, bytes, size); return; }
    if (e->changeCount == e->changeRoom) {
        const int room = e->changeRoom * 2 + 256;
        Change* more = realloc(e->changes, room * sizeof(Change));
        if (!more) fail(e, "no memory");
        e->changes = more; e->changeRoom = room;
    }
    Change* c = &e->changes[e->changeCount++];
    c->where = where; c->size = size; memcpy(c->bytes, bytes, size);
}
/* bytes as they will be: the changes that wait count too */
static void readNow(Edit* e, const uint8_t* where, uint8_t* out, size_t size) {
    memcpy(out, where, size);
    for (int i = 0; i < e->changeCount; i++) {
        const Change* c = &e->changes[i];
        if (c->where >= where && c->where + c->size <= where + size) memcpy(out + (c->where - where), c->bytes, c->size);
        else if (c->where < where + size && c->where + c->size > where) fail(e, "a change crosses the edge of a record");
    }
}

/* ---- lists ---- */
static int isList(int type) { return type == 82 || type == 92 || type == 113; }
static uint32_t headerAt(const Member* m) { return m->offset + (m->type == 113 ? 8 : 0); }
static uint8_t headerSize(const Member* m) { return m->type == 92 ? 16 : 12; }
static void makeHeader(Edit* e, const Member* m, uint64_t ref, uint32_t count, uint8_t out[16]) {
    if (m->type == 92) { p32(out, count); p32(out + 4, count); memcpy(out + 8, &ref, 8); return; }
    if (count > 65535) fail(e, "list %08X is full", m->name);
    const uint16_t n = (uint16_t)count;
    memcpy(out, &ref, 8); memcpy(out + 8, &n, 2); memcpy(out + 10, &n, 2);
}
/* list M of a record whose header bytes are HEADER; 0 when it is empty */
static int listOf(Edit* e, const Shape* s, const Member* m, const uint8_t* header, List* l) {
    memset(l, 0, sizeof *l);
    const uint64_t ref = g64(header + (m->type == 92 ? 8 : 0));
    uint16_t n16; memcpy(&n16, header + 8, 2);
    l->count = m->type == 92 ? g32(header) : n16;
    if (!isRef(ref)) return 0;
    unref(ref, &l->block, &l->offset);
    if (m->type == 113) {
        l->shape = kindOf(e, l->block);
        l->size = need(e, l->shape)->size;
    } else {
        if (m->element >= s->count) fail(e, "list %08X has no element", m->name);
        const Member* x = &s->members[m->element];
        l->refs = x->type == 7 || x->type == 66;
        if (x->type == 5) { l->shape = x->extra; l->size = need(e, l->shape)->size; } else l->size = plainSize(x->type);
    }
#ifdef CHECKING                                     /* only the offline check may look past lists of lists */
    if (!l->size && m->element < s->count && isList(s->members[m->element].type)) l->size = 16;
#endif
    if (!l->size) fail(e, "list %08X has elements I don't know (type %d)", m->name, m->element < s->count ? s->members[m->element].type : -1);
    l->data = l->count ? bytesAt(e, l->block, l->offset, (uint64_t)l->count * l->size) : NULL;
    return l->count != 0;
}
static int listAt(At a, uint32_t name, List* l, const Member** member_) {
    const Shape* s = need(a.e, a.shape); const Member* m = member(a.e, s, name);
    if (!isList(m->type)) fail(a.e, "%08X is not a list", name);
    uint8_t header[16];
    readNow(a.e, bytesAt(a.e, a.block, a.offset + headerAt(m), headerSize(m)), header, headerSize(m));
    if (member_) *member_ = m;
    return listOf(a.e, s, m, header, l);
}
/* puts COUNT elements at INDEX of the list: a new, longer list, and its header. ELEMENTS are not in one of our blocks. */
static void insert(At a, uint32_t name, uint32_t index, const void* elements, uint32_t count) {
    List l; const Member* m;
    if (!listAt(a, name, &l, &m)) fail(a.e, "list %08X is empty", name);
    if (index > l.count) fail(a.e, "list %08X is too short", name);
    const size_t old = (size_t)l.count * l.size, before = (size_t)index * l.size, more = (size_t)count * l.size;
    uint8_t header[16];
    if (l.block >= a.e->t->blockCount) {                 /* moved before, and the last thing in its block: it can grow there */
        Grown* g = &a.e->grown[l.block - a.e->t->blockCount];
        if (l.offset + old == g->size) {
            append(a.e, g->kind, NULL, more);
            uint8_t* row = g->data + l.offset + before;
            memmove(row + more, row, old - before); memcpy(row, elements, more);
            makeHeader(a.e, m, mkref(l.block, l.offset), l.count + count, header);
            change(a.e, a.block, a.offset + headerAt(m), header, headerSize(m));
            return;
        }
    }
    uint8_t* all = malloc(old + more);
    if (!all) fail(a.e, "no memory");
    readNow(a.e, l.data, all, before); memcpy(all + before, elements, more); readNow(a.e, l.data + before, all + before + more, old - before);
    const uint64_t ref = append(a.e, kindOf(a.e, l.block), all, old + more);
    free(all);
    makeHeader(a.e, m, ref, l.count + count, header);
    change(a.e, a.block, a.offset + headerAt(m), header, headerSize(m));
}

/* ---- copies with everything below them ---- */
typedef struct { uint32_t from, to; } Swap;
typedef struct Rules {
    const Swap* swaps; int swapCount;                              /* every 32-bit word FROM becomes TO */
    void (*each)(Edit* e, uint32_t shape, uint8_t* bytes, void* data); void* data;   /* SHAPE 0: a list of plain values */
} Rules;
static void applyRules(Edit* e, uint32_t shape, uint8_t* bytes, size_t size, const Rules* r) {
    for (int i = 0; i < r->swapCount; i++)
        for (size_t p = 0; p + 4 <= size; p += 4) if (g32(bytes + p) == r->swaps[i].from) p32(bytes + p, r->swaps[i].to);
    if (r->each) r->each(e, shape, bytes, r->data);
}
static uint64_t copyBelow(Edit* e, uint64_t ref, const Rules* r, int level);
static void copyInside(Edit* e, const Shape* s, uint8_t* bytes, const Rules* r, int level) {
    if (level > 20) fail(e, "too deep");
    for (int i = 0; i < s->count; i++) {
        const Member* m = &s->members[i];
        if (m->name == 0x100) continue;
        uint8_t* at = bytes + m->offset;
        if (m->type == 5) copyInside(e, need(e, m->extra), at, r, level + 1);
        else if (m->type == 7) { const uint64_t v = copyBelow(e, g64(at), r, level); memcpy(at, &v, 8); }
        else if (isList(m->type)) {
            List l; uint8_t* header = bytes + headerAt(m);
            if (!listOf(e, s, m, header, &l)) continue;
            uint8_t* all = malloc((size_t)l.count * l.size);
            if (!all) fail(e, "no memory");
            readNow(e, l.data, all, (size_t)l.count * l.size);
            if (l.shape) for (uint32_t k = 0; k < l.count; k++) copyInside(e, need(e, l.shape), all + (size_t)k * l.size, r, level + 1);
            else if (l.refs) for (uint32_t k = 0; k < l.count; k++) { const uint64_t v = copyBelow(e, g64(all + 8 * k), r, level); memcpy(all + 8 * k, &v, 8); }
            else applyRules(e, 0, all, (size_t)l.count * l.size, r);
            const uint64_t ref = append(e, kindOf(e, l.block), all, (size_t)l.count * l.size);
            free(all);
            makeHeader(e, m, ref, l.count, header);
        } else {
            const int wide = m->type == 68 || (m->type >= 115 && m->type <= 119) ? 16 : m->type == 12 || m->type == 66 || m->type == 90 ? 8 : 0;
            int used = 0;
            for (int k = 0; k < wide; k++) used |= at[k];
            if (used && !(m->type == 68 && (at[15] & 0x80))) fail(e, "field %08X of %08X holds something that can't be shared", m->name, s->name);
        }
    }
    applyRules(e, s->name, bytes, s->size, r);
}
static uint64_t copyBelow(Edit* e, uint64_t ref, const Rules* r, int level) {
    if (!isRef(ref)) return ref;
    int block; uint64_t offset; unref(ref, &block, &offset);
    const uint32_t kind = kindOf(e, block); const Shape* s = shapeOf(e, kind);
    if (!s) return ref;
    uint8_t* copy = malloc(s->size);
    if (!copy) fail(e, "no memory");
    readNow(e, bytesAt(e, block, offset, s->size), copy, s->size);
    copyInside(e, s, copy, r, level + 1);
    const uint64_t made = append(e, kind, copy, s->size);
    free(copy);
    return made;
}

/* ---- finding things ---- */
/* every record of kind SHAPE that has a block of its own */
#define EACH_RECORD(e, wanted, b, o) \
    for (int b = 0; b < (e)->t->blockCount; b++) if ((e)->t->blocks[b].kind == (wanted)) \
        for (uint64_t o = 0, z_ = need(e, wanted)->size; o + z_ <= (e)->t->blocks[b].size; o += z_)
static At one(Edit* e, uint32_t shape, uint32_t field, uint32_t id, int optional) {
    const Shape* s = shapeOf(e, shape); At a = {e, shape, -1, 0}; int found = 0;
    if (s) {
        const uint32_t at = member(e, s, field)->offset;
        EACH_RECORD(e, shape, b, o) if (g32(bytesAt(e, b, o + at, 4)) == id) { a.block = b; a.offset = o; found++; }
    }
    if (found > 1 || (!found && !optional)) fail(e, "%d records %08X of kind %08X", found, id, shape);
    return a;
}
/* index of the element whose first 8 bytes are KEY; -1 when there is none. PLACE: where it belongs in the sorted list */
static int keyIn(const List* l, uint64_t key, uint32_t* place) {
    uint32_t low = 0, high = l->count;
    while (low < high) { const uint32_t mid = (low + high) / 2; if (g64(l->data + (size_t)mid * l->size) < key) low = mid + 1; else high = mid; }
    if (place) *place = low;
    return low < l->count && g64(l->data + (size_t)low * l->size) == key ? (int)low : -1;
}
/* in a sorted list: a copy of element FROM as element TO */
static void cloneRow(At a, uint32_t name, uint64_t from, uint64_t to, const Rules* r) {
    List l; uint32_t place;
    if (!listAt(a, name, &l, NULL) || !l.shape) fail(a.e, "list %08X is empty", name);
    const int like = keyIn(&l, from, NULL);
    if (like < 0) fail(a.e, "list %08X has no %08X", name, (uint32_t)from);
    if (keyIn(&l, to, &place) >= 0) already(a.e, "our rows are");
    uint8_t* copy = malloc(l.size);
    if (!copy) fail(a.e, "no memory");
    readNow(a.e, l.data + (size_t)like * l.size, copy, l.size);
    copyInside(a.e, need(a.e, l.shape), copy, r, 0);
    insert(a, name, place, copy, 1);
    free(copy);
}
/* changes element KEY of a sorted list, and has copies made of everything below it */
static void replaceRow(At a, uint32_t name, uint64_t key, const Rules* r) {
    List l;
    if (!listAt(a, name, &l, NULL) || !l.shape) fail(a.e, "list %08X is empty", name);
    const int at = keyIn(&l, key, NULL);
    uint8_t row[256];
    if (at < 0 || l.size > sizeof row) fail(a.e, "list %08X has no %08X", name, (uint32_t)key);
    const uint64_t offset = l.offset + (uint64_t)(uint32_t)at * l.size;
    readNow(a.e, l.data + (size_t)at * l.size, row, l.size);
    copyInside(a.e, need(a.e, l.shape), row, r, 0);
    for (uint32_t p = 0; p < l.size; p += 16) change(a.e, l.block, offset + p, row + p, (uint8_t)(l.size - p < 16 ? l.size - p : 16));
}
static At rootOf(Edit* e) {
    At a = {e, 0, 0, 0};
    if (!isRef(e->t->root)) fail(e, "no root");
    unref(e->t->root, &a.block, &a.offset);
    a.shape = kindOf(e, a.block);
    return a;
}

/* ---- from start to end ---- */
typedef struct { Tables* t; Block* old; uint16_t oldCount; Block* blocks; Change* undo; int undoCount; } Added;
/* BUILD prepares the changes. Returns 1 when rows were added, -1 when they were there already, 0 when it couldn't be done.
 * In the last two cases nothing is changed, and WHY says the reason. */
static int addRows(Tables* t, void (*build)(Edit*, void*), void* data, Added* added, char* why, size_t whySize, void* (*memory)(size_t)) {
    Edit* e = calloc(1, sizeof *e);
    volatile int done = 0;
    memset(added, 0, sizeof *added);
    if (!e) return 0;
    e->t = t;
    if (!setjmp(e->fail)) {
        build(e, data);
        if (!e->grownCount) fail(e, "nothing to add");
        const int count = t->blockCount + e->grownCount;
        if (count > 65535) fail(e, "too many blocks");
        size_t size = ((size_t)count * sizeof(Block) + 63) & ~(size_t)63, at = size;
        for (int i = 0; i < e->grownCount; i++) size += (e->grown[i].size + 79) & ~(size_t)63;
        const size_t undoAt = size;
        size += (size_t)e->changeCount * sizeof(Change);
        uint8_t* keep = memory(size);
        if (!keep) fail(e, "no memory");
        Block* blocks = (Block*)keep;
        memcpy(blocks, t->blocks, t->blockCount * sizeof(Block));
        for (int i = 0; i < e->grownCount; i++) {
            const Grown* g = &e->grown[i];
            memcpy(keep + at, g->data, g->size);
            blocks[t->blockCount + i] = (Block){g->kind, (uint32_t)g->size, keep + at};
            at += (g->size + 79) & ~(size_t)63;
        }
        added->undo = (Change*)(keep + undoAt); added->undoCount = e->changeCount;
        for (int i = 0; i < e->changeCount; i++) {
            const Change* c = &e->changes[i];
            added->undo[i] = *c;
            memcpy(added->undo[i].bytes, c->where, c->size);
            memcpy(c->where, c->bytes, c->size);
        }
        added->t = t; added->old = t->blocks; added->oldCount = t->blockCount; added->blocks = blocks;
        t->blocks = blocks; t->blockCount = (uint16_t)count;
        done = 1;
        snprintf(why, whySize, "%d new blocks, %d lists moved, %zu KB", e->grownCount, e->changeCount, size / 1024);
    } else { done = e->already ? -1 : 0; snprintf(why, whySize, "%s", e->why); }
    for (int i = 0; i < e->grownCount; i++) free(e->grown[i].data);
    free(e->changes); free(e);
    return done;
}
/* The game's own block table back (its owner frees or adjusts it). ROWS: the lists too, for when the game only copied from
 * the blocks; not when it has turned the references in them into addresses. */
static void putBack(const Added* a, int rows) {
    if (!a->t || a->t->blocks != a->blocks) return;
    if (rows) for (int i = 0; i < a->undoCount; i++) memcpy(a->undo[i].where, a->undo[i].bytes, a->undo[i].size);
    a->t->blocks = a->old; a->t->blockCount = a->oldCount;
}
