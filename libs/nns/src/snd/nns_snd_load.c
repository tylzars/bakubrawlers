// NitroSystem sound library: loading archive files into the sound heap (sequences, banks, wave archives).

#include <nnsys/private/nns_snd_arc.h>

typedef struct {
    u8 pad[0x38];
    u32 count;
} SndWaveHdr;   // 0x3c bytes of wave archive header
extern SndWaveHdr sWaveArcHeader;
extern SndWaveHdr sWaveArcHeaderFields; // same address as sWaveArcHeader (second literal-pool word)

// read file `a` into a new heap block, with `cb` run when the block is freed
void *NNSi_SndArcLoadFile(u32 fileId, void *cb, void *callbackArg1, u32 callbackArg2, SndHeap *heap) {
    u32 size = NNS_SndArcGetFileSize(fileId);
    void *blk;
    if (size == 0) {
        return 0;
    }
    if (heap == 0) {
        return 0;
    }
    blk = NNS_SndHeapAlloc(heap, size + 0x20, cb, callbackArg1, callbackArg2);
    if (blk == 0) {
        return 0;
    }
    if (NNS_SndArcReadFile(fileId, blk, size, 0) != size) {
        return 0;
    }
    DC_StoreRange(blk, size);
    return blk;
}

void *LoadSeq(u32 id, SndHeap *heap, int flag) {
    void *p = NNS_SndArcGetFileAddress(id);
    if (p == 0) {
        SndArc *x = flag != 0 ? NNS_SndArcGetCurrent() : 0;
        p = NNSi_SndArcLoadFile(id, SeqDisposeCallback, x, id, heap);
        if (flag != 0 && p != 0) {
            NNS_SndArcSetFileAddress(id, p);
        }
    }
    return p;
}

void *LoadSeqArc(u32 id, SndHeap *heap, int flag) {
    void *p = NNS_SndArcGetFileAddress(id);
    if (p == 0) {
        SndArc *x = flag != 0 ? NNS_SndArcGetCurrent() : 0;
        p = NNSi_SndArcLoadFile(id, SeqDisposeCallback, x, id, heap);
        if (flag != 0 && p != 0) {
            NNS_SndArcSetFileAddress(id, p);
        }
    }
    return p;
}

void *LoadBankFile(u32 id, SndHeap *heap, int flag) {
    void *p = NNS_SndArcGetFileAddress(id);
    if (p == 0) {
        SndArc *x = flag != 0 ? NNS_SndArcGetCurrent() : 0;
        p = NNSi_SndArcLoadFile(id, BankFileFreeCallback, x, id, heap);
        if (flag != 0 && p != 0) {
            NNS_SndArcSetFileAddress(id, p);
        }
    }
    return p;
}

void *LoadWaveArcFile(u32 id, SndHeap *heap, int flag) {
    void *p = NNS_SndArcGetFileAddress(id);
    if (p == 0) {
        SndArc *x = flag != 0 ? NNS_SndArcGetCurrent() : 0;
        p = NNSi_SndArcLoadFile(id, WaveArcFileFreeCallback, x, id, heap);
        if (flag != 0 && p != 0) {
            NNS_SndArcSetFileAddress(id, p);
        }
    }
    return p;
}

// wave archive stored as separate waves: load the header, keep the offset table
void *LoadSplitWaveArcHeaderAndTable(u32 id, SndHeap *heap, int flag) {
    u32 total;
    void *p = NNS_SndArcGetFileAddress(id);
    u32 tblBytes;
    if (p == 0) {
        SndArc *x;
        int n;
        if (NNS_SndArcReadFile(id, &sWaveArcHeader, 0x3c, 0) != 0x3c) {
            return 0;
        }
        tblBytes = sWaveArcHeaderFields.count * 4;
        total = tblBytes * 2;
        if (heap == 0) {
            return 0;
        }
        x = flag != 0 ? NNS_SndArcGetCurrent() : 0;
        p = NNS_SndHeapAlloc(heap, total + 0x5c, SplitWaveArcFreeCallback, x, id);
        if (p == 0) {
            return 0;
        }
        n = NNS_SndArcReadFile(id, p, tblBytes + 0x3c, 0);
        if (n != tblBytes + 0x3c) {
            return 0;
        }
        MI_CpuCopy8((u8 *) p + 0x3c, (u8 *) p + 0x3c + ((SndWaveHdr *) p)->count * 4, tblBytes);
        MI_CpuFill8((u8 *) p + 0x3c, 0, tblBytes);
        DC_StoreRange(p, total + 0x3c);
        if (flag != 0) {
            NNS_SndArcSetFileAddress(id, p);
        }
    }
    return p;
}

// free callback helper: drop the cache entry if it still points at the freed block
void ClearMatchingFatEntryCache(void *p, SndArc *arc, u32 id) {
    SndArc *old;
    u32 irq;
    if (arc == 0) {
        return;
    }
    irq = OS_DisableInterrupts();
    old = NNS_SndArcSetCurrent(arc);
    if (p == NNS_SndArcGetFileAddress(id)) {
        NNS_SndArcSetFileAddress(id, 0);
    }
    NNS_SndArcSetCurrent(old);
    OS_RestoreInterrupts(irq);
}

void SeqDisposeCallback(void *mem, u32 size, SndArc *arc, u32 id) {
    ClearMatchingFatEntryCache(mem, arc, id);
    SND_InvalidateSeqData(mem, (u8 *) mem + size);
}

void BankFileFreeCallback(void *mem, u32 size, SndArc *arc, u32 id) {
    ClearMatchingFatEntryCache(mem, arc, id);
    SND_InvalidateBankData(mem, (u8 *) mem + size);
    SND_DestroyBank(mem);
}

void WaveArcFileFreeCallback(void *mem, u32 size, SndArc *arc, u32 id) {
    ClearMatchingFatEntryCache(mem, arc, id);
    SND_InvalidateWaveData(mem, (u8 *) mem + size);
    SND_DestroyWaveArc(mem);
}

void SplitWaveArcFreeCallback(void *mem, u32 size, SndArc *arc, u32 id) {
    ClearMatchingFatEntryCache(mem, arc, id);
    SND_DestroyWaveArc(mem);
}

void WaveArcEntryFreeCallback(void *p, u32 size, SNDWaveArc *wave, u32 idx) {   // free callback for a single wave
    if (p == SND_GetWaveDataAddress(wave, idx)) {
        SND_SetWaveDataAddress(wave, idx, 0);
    }
    SND_InvalidateWaveData(p, (u8 *) p + size);
}

int LoadWaveArcEntry(SNDWaveArc *wave, u32 idx, u32 file, SndHeap *heap) {   // load wave `idx` of a wave archive
    u32 *w = (u32 *) wave;
    u32 *ent;
    u32 size, start, end, last;
    u8 *blk;
    if (SND_GetWaveDataAddress(wave, idx) != 0) {
        return 1;
    }
    last = SND_GetWaveDataCount(wave);
    ent = w + (w[0x38 / 4] + idx);
    start = ent[0x3c / 4];
    end = idx < last - 1 ? ent[0x40 / 4] : w[2];
    size = end - start;
    if (heap == 0) {
        return 0;
    }
    blk = NNS_SndHeapAlloc(heap, size + 0x20, WaveArcEntryFreeCallback, wave, idx);
    if (blk == 0) {
        return 0;
    }
    if (size != NNS_SndArcReadFile(file, blk, size, start)) {
        return 0;
    }
    DC_StoreRange(blk, size);
    SND_SetWaveDataAddress(wave, idx, (u32) blk);
    return 1;
}

int LoadBankWaveArcEntries(SNDWaveArc *wave, SNDBank *bank, int idx, u32 file, SndHeap *heap) {
    SNDInstData ent;
    SNDInstPos it1;
    SNDInstPos it0;
    SND_GetFirstInstDataPos(&it0);
    it1 = it0;
    if (bank == 0) {
        return 0;
    }
    while (SND_GetNextInstData(bank, &ent, &it1) != 0) {
        if (ent.type == 1 && idx == ent.b) {
            if (LoadWaveArcEntry(wave, ent.a, file, heap) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

SndWaveHdr sWaveArcHeader;
