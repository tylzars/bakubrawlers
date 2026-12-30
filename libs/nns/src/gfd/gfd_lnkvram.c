// NitroSystem Gfd: link-list texture/palette VRAM manager entry points (continues gfd_vram.c).
#include <nnsys/private/nns_types.h>

typedef struct {
    GfdRegionList freeList; // 0x00 free regions in address order
    GfdRegionList nodePool; // 0x04 unused region nodes
    u32 vramSize;
    GfdRegion *mem;
    u32 memSize;
} GfdLnkMan;
GfdLnkMan gPlttVramManager;
extern u32 (*NNS_GfdDefaultFuncAllocPlttVram)(u32 size, int is4pltt, u32 opt);
extern int (*NNS_GfdDefaultFuncFreePlttVram)(u32 key);


u32 NNS_GfdAllocLnkPlttVram(u32 size, int is4x4, u32 opt);
int NNS_GfdFreeLnkPlttVram(u32 key);
void NNS_GfdResetLnkPlttVramState(void);

void NNS_GfdInitLnkPlttVramManager(u32 vramSize, void *mem, u32 memSize,
                     u32 install) { // initialise the link-list VRAM manager, optionally hook it as the allocator
    gPlttVramManager.vramSize = vramSize;
    gPlttVramManager.mem = mem;
    gPlttVramManager.memSize = memSize;
    NNS_GfdResetLnkPlttVramState();
    if (install) {
        NNS_GfdDefaultFuncAllocPlttVram = NNS_GfdAllocLnkPlttVram;
        NNS_GfdDefaultFuncFreePlttVram = NNS_GfdFreeLnkPlttVram;
    }
}

u32 NNS_GfdAllocLnkPlttVram(u32 size, int is4x4, u32 opt) { // allocate a texture / palette block, returns packed key
    u32 pos;
    u32 sz;
    int ok;
    if (size == 0) {
        sz = 8;
    } else {
        sz = (size + 7) & ~7;
    }
    if (sz >= 0x7fff8) {
        return 0;
    }
    if (is4x4) {
        ok = NNSi_GfdAllocLnkVramAligned(&gPlttVramManager.freeList, &gPlttVramManager.nodePool, &pos, sz, 8);
        if (pos + sz > 0x10000) {
            NNSi_GfdFreeLnkVram(&gPlttVramManager.freeList, &gPlttVramManager.nodePool, pos, sz);
            return 0;
        }
    } else {
        ok = NNSi_GfdAllocLnkVramAligned(&gPlttVramManager.freeList, &gPlttVramManager.nodePool, &pos, sz, 16);
    }
    if (ok == 0) {
        return 0;
    }
    return ((sz >> 3) << 16) | ((pos << 13) >> 16);
}

int NNS_GfdFreeLnkPlttVram(u32 key) { // free by key
    u32 sz = (key & 0xffff0000) >> 16;
    u32 pos = key << 16;
    return NNSi_GfdFreeLnkVram(&gPlttVramManager.freeList, &gPlttVramManager.nodePool, pos >> 13, sz << 3) == 0;
}

void NNS_GfdResetLnkPlttVramState(void) { // reset
    gPlttVramManager.nodePool.head = NNSi_GfdInitLnkVramBlockPool(gPlttVramManager.mem, gPlttVramManager.memSize >> 4);
    NNSi_GfdInitLnkVramMan(&gPlttVramManager.freeList);
    NNSi_GfdAddNewFreeBlock(&gPlttVramManager.freeList, &gPlttVramManager.nodePool, 0, gPlttVramManager.vramSize);
    MergeAllFreeRegions(&gPlttVramManager.freeList, &gPlttVramManager.nodePool);
}
