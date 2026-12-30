// NitroSystem foundation heaps: expanded heap, frame heap, unit heap, allocators.
#include <nnsys/private/nns_types.h>

typedef struct MBlock {
    u16 magic;
    u16 attr;
    u32 size;
    struct MBlock *prev;
    struct MBlock *next;
} MBlock;
typedef struct { MBlock *head; MBlock *tail; } MBList;
typedef struct { u32 start; u32 end; } MBRegion;
typedef struct { MBList freeList; MBList usedList; u16 group; u16 flags; } ExpBody;
typedef struct { NNSFndHeapHead head; ExpBody body; } ExpHeap;
#define HEAD_OF(b) ((NNSFndHeapHead *)((u8 *)(b) - 0x24))

static inline u16 GetAlign(MBlock *block) {
    return (block->attr >> 8) & 0x7f;
}
static inline void SetDir(MBlock *block, u16 dir) {
    block->attr &= ~0x8000;
    block->attr |= (u16) (dir << 15);
}
static inline void SetAlign(MBlock *block, u16 alignment) {
    block->attr &= ~0x7f00;
    block->attr |= (alignment & 0x7f) << 8;
}
static inline void SetGroup(MBlock *block, u8 groupId) {
    block->attr &= ~0xff;
    block->attr |= groupId & 0xff;
}

static inline u16 GetAllocMode(ExpHeap *heap) {
    return heap->body.flags & 1;
}
static inline u16 GetOpt(NNSFndHeapHead *heapHead) {
    return heapHead->opts & 0xff;
}
// Not run in this build: the expanded heap (GetMBlockRegion .. NNS_FndFreeToExpHeap) and the unit heap (PopFreeNode ..
// UnitHeapFree) are reached only through the allocator table, which nothing references.
void GetMBlockRegion(MBRegion *mbRegion, MBlock *mBlock) {   // block's region incl. alignment padding
    mbRegion->start = (u32) mBlock - GetAlign(mBlock);
    mbRegion->end = mBlock->size + ((u32) mBlock + 0x10);
}
MBlock *UnlinkMBlock(MBList *list, MBlock *block) {   // unlink, returns previous
    MBlock *prev = block->prev;
    MBlock *next = block->next;
    if (prev) {
        prev->next = next;
    } else {
        list->head = next;
    }
    if (next) {
        next->prev = prev;
    } else {
        list->tail = prev;
    }
    return prev;
}
MBlock *LinkMBlockAfter(MBList *list, MBlock *block, MBlock *prev) {   // link after prev
    MBlock *next;
    block->prev = prev;
    if (prev) {
        next = prev->next;
        prev->next = block;
    } else {
        next = list->head;
        list->head = block;
    }
    block->next = next;
    if (next) {
        next->prev = block;
    } else {
        list->tail = block;
    }
    return block;
}
MBlock *InitMBlockAtRegionStart(MBRegion *mbRegion, u16 sig) {   // make a block header at the start of a region
    MBlock *b = (MBlock *) mbRegion->start;
    b->magic = sig;
    b->attr = 0;
    b->size = mbRegion->end - ((u32) b + 0x10);
    b->prev = 0;
    b->next = 0;
    return b;
}
u32 CarveUsedMBlock(ExpBody *body, MBlock *freeBlk, u32 mem, u32 size, u16 dir) {
    MBRegion front, rear, used;
    MBlock *prev, *b;
    u32 head;
    u32 tail;
    u32 rearEnd;
    GetMBlockRegion(&front, freeBlk);
    head = mem - 0x10;
    tail = size + mem;
    rearEnd = front.end;
    front.end = head;
    rear.end = rearEnd;
    rear.start = tail;
    prev = UnlinkMBlock(&body->freeList, freeBlk);
    if (front.end - front.start < 0x14) front.end = front.start;
    else {
        prev = LinkMBlockAfter(&body->freeList, InitMBlockAtRegionStart(&front, 0x4652), prev);
    }
    if (rear.end - rear.start < 0x14) rear.start = rear.end;
    else {
        LinkMBlockAfter(&body->freeList, InitMBlockAtRegionStart(&rear, 0x4652), prev);
    }
    {
        void *clr = (void *)front.end;
        u32 n = rear.start - front.end;
        if (GetOpt(HEAD_OF(body)) & 1) {
            MIi_CpuClear32(0, clr, n);
        }
    }
    used.start = head;
    used.end = rear.start;
    b = InitMBlockAtRegionStart(&used, 0x5544);
    SetDir(b, dir);
    SetAlign(b, (u32)b - front.end);
    SetGroup(b, body->group);
    LinkMBlockAfter(&body->usedList, b, body->usedList.tail);
    return mem;
}

void *AllocFromExpFreeListHead(ExpHeap *heap, u32 size, u32 align) {   // allocate from the head end
    MBlock *b;
    BOOL firstFit = GetAllocMode(heap) == 0;
    MBlock *best = 0;
    u32 bestSize = 0xffffffff;
    u32 bestAddr = 0;
    for (b = heap->body.freeList.head; b; b = b->next) {
        u32 start = (u32)b + 0x10;
        u32 addr = (align - 1 + start) & ~(align - 1);
        if (b->size < size + (addr - start)) continue;
        if (bestSize > b->size) {
            best = b; bestSize = b->size; bestAddr = addr;
            if (firstFit) break;
            if (b->size == size) break;
        }
    }
    if (!best) return 0;
    return (void *) CarveUsedMBlock(&heap->body, best, bestAddr, size, 0);
}
void *AllocFromExpFreeListTail(ExpHeap *heap, u32 size, u32 align) {   // allocate from the tail end
    MBlock *b;
    BOOL firstFit = GetAllocMode(heap) == 0;
    MBlock *best = 0;
    u32 bestSize = 0xffffffff;
    u32 mask;
    u32 bestAddr = 0;
    for (b = heap->body.freeList.tail; b; b = b->prev) {
        u32 start = (u32)b + 0x10;
        u32 addr = (b->size + start - size) & ~(align - 1);
        if ((int)(addr - start) < 0) continue;
        if (bestSize > b->size) {
            best = b; bestSize = b->size; bestAddr = addr;
            if (firstFit) break;
            if (b->size == size) break;
        }
    }
    if (!best) return 0;
    return (void *) CarveUsedMBlock(&heap->body, best, bestAddr, size, 1);
}

// The merged neighbours are unlinked even when the result is under 0x10 bytes and 0 is returned.
BOOL MergeRegionIntoFreeList(ExpBody *body,
                             MBRegion *mbRegion) {   // give a region back to the free list, merging neighbours
    MBRegion reg = *mbRegion;
    MBlock *prev = 0;
    MBlock *b;
    for (b = body->freeList.head; b; b = b->next) {
        if ((u32) b < mbRegion->start) {
            prev = b;
            continue;
        }
        if ((u32) b == mbRegion->end) {
            reg.end = b->size + ((u32)b + 0x10);
            UnlinkMBlock(&body->freeList, b);
        }
        break;
    }
    if (prev) {
        u32 pe = prev->size + ((u32)prev + 0x10);
        if (pe == mbRegion->start) {
            reg.start = (u32)prev;
            prev = UnlinkMBlock(&body->freeList, prev);
        }
    }
    if (reg.end - reg.start < 0x10) return 0;
    LinkMBlockAfter(&body->freeList, InitMBlockAtRegionStart(&reg, 0x4652), prev);
    return 1;
}
void *NNS_FndAllocFromExpHeapEx(ExpHeap *heap, u32 size, s32 align) {
    if (size == 0) size = 1;
    size = (size + 3) & ~3;
    if (align >= 0) {
        return AllocFromExpFreeListHead(heap, size, align);
    }
    return AllocFromExpFreeListTail(heap, size, -align);
}
void NNS_FndFreeToExpHeap(ExpHeap *heap, void *memBlock) {
    MBlock *b = (MBlock *) ((u8 *) memBlock - 0x10);
    MBRegion reg;
    GetMBlockRegion(&reg, b);
    UnlinkMBlock(&heap->body.usedList, b);
    MergeRegionIntoFreeList(&heap->body, &reg);
}

FrmHeap *InitFrmHeapAt(FrmHeap *frmHeap, void *end, u16 opt) {   // create a frame heap over [h, end)
    NNSi_FndInitHeapHead(&frmHeap->head, 0x46524d48, (u8 *) frmHeap + 0x30, end, opt);
    frmHeap->body.head = frmHeap->head.start;
    frmHeap->body.tail = frmHeap->head.end;
    frmHeap->body.state = 0;
    return frmHeap;
}
void *AllocAtFrmHead(FrmBody *body, u32 size, u32 align) {   // allocate from the head end
    u32 oldHead = (u32) body->head;
    u32 start = (align - 1 + oldHead) & ~(align - 1);
    u32 newHead = size + start;
    u32 n;
    if (newHead > (u32) body->tail) {
        return 0;
    }
    n = newHead - oldHead;
    if (GetOpt((NNSFndHeapHead *) ((u8 *) body - 0x24)) & 1) {
        MIi_CpuClear32(0, (void *) oldHead, n);
    }
    body->head = (void *) newHead;
    return (void *)start;
}
void *AllocAtFrmTail(FrmBody *body, u32 size, u32 align) {   // allocate from the tail end
    u32 tail = (u32) body->tail;
    u32 start = (tail - size) & ~(align - 1);
    u32 n;
    if (start < (u32) body->head) {
        return 0;
    }
    n = tail - start;
    if (GetOpt((NNSFndHeapHead *) ((u8 *) body - 0x24)) & 1) {
        MIi_CpuClear32(0, (void *) start, n);
    }
    body->tail = (void *) start;
    return (void *)start;
}
void ResetFrmHeadAndStates(FrmHeap *heap) {   // free the head end
    heap->body.head = heap->head.start;
    heap->body.state = 0;
}
void ResetFrmTailAndStateTails(FrmHeap *heap) {   // free the tail end
    FrmState *s;
    for (s = heap->body.state; s; s = s->next) {
        s->tail = heap->head.end;
    }
    heap->body.tail = heap->head.end;
}
FrmHeap *NNS_FndCreateFrmHeapEx(void *where, u32 size, u16 opt) {
    u32 end = (size + (u32) where) & ~3;
    u32 start = ((u32) where + 3) & ~3;
    if (start > end || end - start < 0x30) return 0;
    return InitFrmHeapAt((FrmHeap *)start, (void *)end, opt);
}
void NNS_FndDestroyFrmHeap(FrmHeap *heap) {
    NNSi_FndFinalizeHeap(&heap->head);
}   // destroy
void *NNS_FndAllocFromFrmHeapEx(FrmHeap *heap, u32 size, s32 align) {
    if (size == 0) size = 1;
    size = (size + 3) & ~3;
    if (align >= 0) {
        return AllocAtFrmHead(&heap->body, size, align);
    }
    return AllocAtFrmTail(&heap->body, size, -align);
}
void NNS_FndFreeToFrmHeap(FrmHeap *heap, u32 mode) {
    if (mode & 1) {
        ResetFrmHeadAndStates(heap);
    }
    if (mode & 2) {
        ResetFrmTailAndStateTails(heap);
    }
}
BOOL NNS_FndRecordStateForFrmHeap(FrmHeap *heap, u32 tag) {
    void *oldHead = heap->body.head;
    FrmState *stateBlock = AllocAtFrmHead(&heap->body, 0x10, 4);
    if (!stateBlock) {
        return 0;
    }
    stateBlock->tag = tag;
    stateBlock->head = oldHead;
    stateBlock->tail = heap->body.tail;
    stateBlock->next = heap->body.state;
    heap->body.state = stateBlock;
    return 1;
}
BOOL NNS_FndFreeByStateToFrmHeap(FrmHeap *heap, u32 tag) {
    FrmState *s = heap->body.state;
    if (tag != 0 && s != 0) {
        do {
            if (s->tag == tag) break;
            s = s->next;
        } while (s != 0);
    }
    if (!s) return 0;
    heap->body.head = s->head;
    heap->body.tail = s->tail;
    heap->body.state = s->next;
    return 1;
}

typedef struct { NNSFndHeapHead head; void *freeList; u32 unitSize; } UnitHeap;
void *PopFreeNode(void **list) {   // pop a unit from the free list
    void *n = *list;
    if (n) *list = *(void **)n;
    return n;
}
void *UnitHeapAlloc(UnitHeap *heap) {
    void *n;
    n = PopFreeNode(&heap->freeList);
    if (n) {
        u32 sz = heap->unitSize;
        if (GetOpt(&heap->head) & 1) {
            MIi_CpuClear32(0, n, sz);
        }
    }
    return n;
}
void UnitHeapFree(UnitHeap *heap, void *blk) {
    *(void **) blk = heap->freeList;
    heap->freeList = blk;
}

typedef struct NNSFndAllocatorFunc NNSFndAllocatorFunc;
typedef struct { const NNSFndAllocatorFunc *func; void *heap; s32 param1; s32 param2; } NNSFndAllocator;
// Nothing uses the Exp, Frm and Unit tables, so their functions never run.
void *ExpAllocatorAlloc(NNSFndAllocator *allocator, u32 size) {
    return NNS_FndAllocFromExpHeapEx(allocator->heap, size, allocator->param1);
}
void ExpAllocatorFree(NNSFndAllocator *allocator, void *memBlock) {
    NNS_FndFreeToExpHeap(allocator->heap, memBlock);
}
void *FrmAllocatorAlloc(NNSFndAllocator *allocator, u32 size) {
    return NNS_FndAllocFromFrmHeapEx(allocator->heap, size, allocator->param1);
}
void FrmAllocatorFree(void) {}
void *UnitAllocatorAlloc(NNSFndAllocator *allocator, u32 size) {
    UnitHeap *h = allocator->heap;
    if (size > h->unitSize) return 0;
    return UnitHeapAlloc(h);
}
void UnitAllocatorFree(NNSFndAllocator *allocator, void *memBlock) {
    UnitHeapFree(allocator->heap, memBlock);
}
void *OSHeapAllocatorAlloc(NNSFndAllocator *allocator, u32 size) {
    return OS_AllocFromHeap(allocator->param1, (int) allocator->heap, size);
}
void OSHeapAllocatorFree(NNSFndAllocator *allocator, void *memBlock) {
    OS_FreeToHeap(allocator->param1, (int) allocator->heap, memBlock);
}
struct NNSFndAllocatorFunc {
    void *(*alloc)(NNSFndAllocator *a, u32 size);
    void (*free)(NNSFndAllocator *a, void *p);
};
extern const NNSFndAllocatorFunc gExpHeapAllocatorFuncs = {ExpAllocatorAlloc, ExpAllocatorFree};
extern const NNSFndAllocatorFunc gFrmHeapAllocatorFuncs = {FrmAllocatorAlloc,
                                                           (void (*)(NNSFndAllocator *, void *)) FrmAllocatorFree};
extern const NNSFndAllocatorFunc gUnitHeapAllocatorFuncs = {UnitAllocatorAlloc, UnitAllocatorFree};
extern const NNSFndAllocatorFunc gOSHeapAllocatorFuncs = {OSHeapAllocatorAlloc, OSHeapAllocatorFree};
void InitOSHeapAllocator(NNSFndAllocator *fndAllocator, s32 arena, void *heap) {   // allocator over an OS heap
    fndAllocator->func = &gOSHeapAllocatorFuncs;
    fndAllocator->heap = heap;
    fndAllocator->param1 = arena;
    fndAllocator->param2 = 0;
}
