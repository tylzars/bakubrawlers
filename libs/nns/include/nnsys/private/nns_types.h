#ifndef NNS_TYPES_H
#define NNS_TYPES_H
#include "types.h"
#include <nitro/mi.h>
#include <nitro/os.h>
typedef struct {
    void *prev;
    void *next;
} NNSFndLink;
typedef struct {
    void *head;
    void *tail;
    u16 count;
    u16 offset;
} NNSFndList;
typedef struct {
    u32 magic;
    NNSFndLink sibling;
    NNSFndList children;
    void *start;
    void *end;
    u32 opts;
} NNSFndHeapHead;
extern void NNS_FndInitList(NNSFndList *list, u16 offset);
extern void NNS_FndAppendListObject(NNSFndList *list, void *obj);
extern void NNS_FndPrependListObject(NNSFndList *list, void *obj);
extern void NNS_FndInsertListObject(NNSFndList *list, void *target, void *obj);
extern void NNS_FndRemoveListObject(NNSFndList *list, void *obj);
extern void *NNS_FndGetNextListObject(NNSFndList *list, void *obj);
extern void *NNS_FndGetPrevListObject(NNSFndList *list, void *obj);

// Frame heap.
typedef struct FrmState { u32 tag; void *head; void *tail; struct FrmState *next; } FrmState;
typedef struct { void *head; void *tail; FrmState *state; } FrmBody;
typedef struct { NNSFndHeapHead head; FrmBody body; } FrmHeap;

extern FrmHeap *NNS_FndCreateFrmHeapEx(void *where, u32 size, u16 opt);
extern void NNS_FndDestroyFrmHeap(FrmHeap *heap);
extern void *NNS_FndAllocFromFrmHeapEx(FrmHeap *heap, u32 size, s32 align);
extern void NNS_FndFreeToFrmHeap(FrmHeap *heap, u32 mode);
extern BOOL NNS_FndRecordStateForFrmHeap(FrmHeap *heap, u32 tag);
extern BOOL NNS_FndFreeByStateToFrmHeap(FrmHeap *heap, u32 tag);

typedef struct {
    u32 lockedMask;          // 0x00
    u32 usedBits;            // 0x04
    u32 reservedMask;        // 0x08
} SndRes;


// Gfd link-list VRAM manager: region nodes and a list of them (free regions, or unused nodes).
typedef struct GfdRegion { u32 start; u32 size; struct GfdRegion *prev; struct GfdRegion *next; } GfdRegion;
typedef struct { GfdRegion *head; } GfdRegionList;
extern int MergeAdjacentFreeRegions(GfdRegionList *man, GfdRegionList *pool, u32 *range);
extern void NNSi_GfdInitLnkVramMan(GfdRegionList *man);
extern GfdRegion *NNSi_GfdInitLnkVramBlockPool(GfdRegion *mem, u32 n);
extern int NNSi_GfdAddNewFreeBlock(GfdRegionList *man, GfdRegionList *pool, u32 start, u32 size);
extern int NNSi_GfdAllocLnkVramAligned(GfdRegionList *man, GfdRegionList *pool, u32 *out, u32 size, u32 align);
extern void MergeAllFreeRegions(GfdRegionList *man, GfdRegionList *pool);
extern int NNSi_GfdFreeLnkVram(GfdRegionList *man, GfdRegionList *pool, u32 start, u32 size);
#endif
