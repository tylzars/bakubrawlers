// NitroSystem Gfd: frame-texture VRAM state save/restore and the link-list VRAM region manager (free-list helpers).
#include <nnsys/private/nns_types.h>

typedef struct { u32 start; u32 end; u32 enabled; u32 mapped; u32 pad[2]; } TexSlot;   // as gfd_vram.c (unused here)

int NNS_GfdFreeFrmTexVram(u32 key) {
    return 0;
}

typedef struct {
    u32 mStart, mEnd, c[4];
} Ent; // vramRegions_ seen as here: the start and end of each TexSlot
extern Ent vramRegions_[5];
void SaveTexSlotRanges(u32 *out) {
    int i;
    for (i = 0; i < 5; i++) {
        out[i * 2] = vramRegions_[i].mStart;
        out[i * 2 + 1] = vramRegions_[i].mEnd;
    }
}

void RestoreTexSlotRanges(u32 *in) {
    int i;
    for (i = 0; i < 5; i++) {
        vramRegions_[i].mStart = in[i * 2];
        vramRegions_[i].mEnd = in[i * 2 + 1];
    }
}

#define UNLINK(man, n) \
    { GfdRegion *nx; GfdRegion *pv; pv = (n)->prev; nx = (n)->next; \
      if (pv) pv->next = nx; else (man)->head = nx; \
      if (nx) nx->prev = pv; }
#define PUSH(list, n) \
    { if ((list)->head) (list)->head->prev = (n); (n)->next = (list)->head; (n)->prev = 0; (list)->head = (n); }

int MergeAdjacentFreeRegions(GfdRegionList *man, GfdRegionList *pool, u32 *range) {
    GfdRegion *n = man->head;
    GfdRegion *next;
    int ret = 0;
    while (n) {
        next = n->next;
        if (n->start == range[1]) {
            ret |= 1;
            range[1] = n->start + n->size;
            UNLINK(man, n);
            PUSH(pool, n);
        }
        if (range[0] == n->start + n->size) {
            range[0] = n->start;
            UNLINK(man, n);
            ret |= 1;
            PUSH(pool, n);
        }
        n = next;
    }
    return ret;
}

void NNSi_GfdInitLnkVramMan(GfdRegionList *man) { man->head = 0; }

GfdRegion *NNSi_GfdInitLnkVramBlockPool(GfdRegion *mem, u32 n) {
    u32 i;
    GfdRegion *prev;
    for (i = 0; i < n - 1; i++) {
        mem[i].next = &mem[i + 1];
        mem[i + 1].prev = &mem[i];
    }
    mem[0].prev = 0;
    (mem + n)[-1].next = 0;
    return mem;
}

int NNSi_GfdAddNewFreeBlock(GfdRegionList *man, GfdRegionList *pool, u32 start, u32 size) {
    GfdRegion *n = pool->head;
    if (n) pool->head = n->next;
    if (n != 0) {
        n->start = start;
        n->size = size;
        n->prev = 0;
        n->next = 0;
        PUSH(man, n);
        return 1;
    }
    return 0;
}

int NNSi_GfdAllocLnkVramAligned(GfdRegionList *man, GfdRegionList *pool, u32 *out, u32 size, u32 align) {
    u32 start;
    u32 need;
    u32 pad;
    GfdRegion *best = 0;
    GfdRegion *n = man->head;
    for (; n; n = n->next) {
        if (align > 1) {
            start = (n->start + (align - 1)) & ~(align - 1);
            pad = start - n->start;
            need = size + pad;
        } else {
            start = n->start;
            pad = 0;
            need = size;
        }
        if (n->size >= need) {
            best = n;
            break;
        }
    }
    if (best == 0) goto fail;
    if (pad != 0) {
        GfdRegion *a = pool->head;
        if (a) pool->head = a->next;
        if (a == 0) goto fail;
        a->start = best->start;
        a->size = pad;
        a->prev = 0;
        a->next = 0;
        PUSH(man, a);
    }
    best->size -= need;
    best->start += need;
    if (best->size == 0) {
        UNLINK(man, best);
        PUSH(pool, best);
    }
    *out = start;
    return 1;
fail:
    *out = 0;
    return 0;
}

void MergeAllFreeRegions(GfdRegionList *man, GfdRegionList *pool) {
    u32 r[2];
    GfdRegion *n = man->head;
    if (n == 0) return;
    do {
        r[0] = n->start;
        r[1] = n->start + n->size;
        if (MergeAdjacentFreeRegions(man, pool, r) == 0) {
            n = n->next;
        } else {
            n->start = r[0];
            n->size = r[1] - r[0];
            n = man->head;
        }
    } while (n);
}

int NNSi_GfdFreeLnkVram(GfdRegionList *man, GfdRegionList *pool, u32 start, u32 size) {
    u32 r[2];
    GfdRegion *n;
    r[0] = start;
    r[1] = start + size;
    MergeAdjacentFreeRegions(man, pool, r);
    n = pool->head;
    if (n) pool->head = n->next;
    if (n == 0) return 0;
    n->start = r[0];
    n->size = r[1] - r[0];
    n->prev = 0;
    n->next = 0;
    PUSH(man, n);
    return 1;
}
