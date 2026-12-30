// NitroSystem sound library: sound heap (NNSSndHeap).
#include <nnsys/private/nns_snd_arc.h>


SndHeap *NNS_SndHeapCreate(void *where, u32 size) {
    u8 *end = (u8 *)where + size;
    u8 *start = (u8 *)(((u32)where + 3) & ~3);
    FrmHeap *frm;
    u32 avail;
    if (start > end) return 0;
    avail = end - start;
    if (avail < 0x10) return 0;
    frm = NNS_FndCreateFrmHeapEx(start + 0x10, avail - 0x10, 0);
    if (frm == 0) return 0;
    if (InitSndHeap((SndHeap *)start, frm) == 0) {
        NNS_FndDestroyFrmHeap(frm);
        return 0;
    }
    return (SndHeap *)start;
}

// NNS_SndHeapClear and NNS_FndDestroyFrmHeap; h->heap is left set.
void NNS_SndHeapDestroy(SndHeap *h) {
    NNS_SndHeapClear(h);
    NNS_FndDestroyFrmHeap(h->heap);
}

void NNS_SndHeapClear(SndHeap *h) {   // free every block, running the free callbacks
    NNSFndList *st;
    int called = 0;
    for (st = NNS_FndGetPrevListObject(&h->states, 0); st != 0; st = NNS_FndGetPrevListObject(&h->states, 0)) {
        SndHeapBlk *b;
        for (b = NNS_FndGetPrevListObject(st, 0); b != 0; b = NNS_FndGetPrevListObject(st, b)) {
            if (b->cb != 0) {
                b->cb((u8 *)b + 0x20, b->size, b->a, b->b);
                called = 1;
            }
        }
        NNS_FndRemoveListObject(&h->states, st);
    }
    NNS_FndFreeToFrmHeap(h->heap, 3);
    if (called != 0) FlushSndCommandsAndWait();
    AppendSndHeapState(h);
}

void *NNS_SndHeapAlloc(SndHeap *h, u32 size, void *cb, void *a, u32 b) {
    SndHeapBlk *blk = NNS_FndAllocFromFrmHeapEx(h->heap, ((size + 0x1f) & ~0x1f) + 0x20, 0x20);
    NNSFndList *last;
    if (blk == 0) return 0;
    last = NNS_FndGetPrevListObject(&h->states, 0);
    blk->size = size;
    blk->cb = cb;
    blk->a = a;
    blk->b = b;
    NNS_FndAppendListObject(last, blk);
    return (u8 *)blk + 0x20;
}

s32 NNS_SndHeapSaveState(SndHeap *h) {
    if (NNS_FndRecordStateForFrmHeap(h->heap, h->states.count) == 0) return -1;
    if (AppendSndHeapState(h) != 0) return h->states.count - 1;
    NNS_FndFreeByStateToFrmHeap(h->heap, 0);
    return -1;
}

// level 0 is NNS_SndHeapClear. Else drops the states above level (running their blocks' free callbacks; none when
// level >= states.count), NNS_FndFreeByStateToFrmHeap, then pushes a new state as NNS_SndHeapSaveState does.
void NNS_SndHeapLoadState(SndHeap *h, u32 level) {
    NNSFndList *st;
    int called;
    SndHeapBlk *b;
    b = 0;
    called = 0;
    if (level == 0) {
        NNS_SndHeapClear(h);
        return;
    }
    if ((s32)level < h->states.count) {
        do {
            st = NNS_FndGetPrevListObject(&h->states, 0);
            for (b = NNS_FndGetPrevListObject(st, b); b != 0; b = NNS_FndGetPrevListObject(st, b)) {
                if (b->cb != 0) {
                    b->cb((u8 *)b + 0x20, b->size, b->a, b->b);
                    called = 1;
                }
            }
            NNS_FndRemoveListObject(&h->states, st);
        } while ((s32)level < h->states.count);
    }
    NNS_FndFreeByStateToFrmHeap(h->heap, level);
    if (called != 0) FlushSndCommandsAndWait();
    NNS_FndRecordStateForFrmHeap(h->heap, h->states.count);
    AppendSndHeapState(h);
}

void InitSndHeapBlockList(NNSFndList *list) {   // init a callback list
    NNS_FndInitList(list, 0);
}

int InitSndHeap(SndHeap *h, FrmHeap *frm) {   // init heap header
    NNS_FndInitList(&h->states, 0xc);
    h->heap = frm;
    return AppendSndHeapState(h) != 0 ? 1 : 0;
}

int AppendSndHeapState(SndHeap *h) {   // push a new state block
    NNSFndList *st = NNS_FndAllocFromFrmHeapEx(h->heap, 0x14, 4);
    if (st == 0) return 0;
    InitSndHeapBlockList(st);
    NNS_FndAppendListObject(&h->states, st);
    return 1;
}

void FlushSndCommandsAndWait(void) {   // flush after callbacks
    u32 tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}
