// Shared types for the NNS sound heap / archive loaders.
#ifndef SND_C_H
#define SND_C_H
#include <nnsys/private/nns_snd_types.h>

extern SndArc *sCurrent;

// Sound heap (NNSSndHeap): a frame heap plus a list of save-state blocks.
typedef struct SndHeapBlk {          // allocation header, user data follows at +0x20
    NNSFndLink link;                 // 0x00
    u32 size;                        // 0x08
    void (*cb)(void *ptr, u32 size, void *a, u32 b);   // 0x0c  called when the block is freed
    void *a;                         // 0x10
    u32 b;                           // 0x14
    u32 pad[2];
} SndHeapBlk;
struct SndHeap {
    FrmHeap *heap;                   // 0x00 frame heap
    NNSFndList states;               // 0x04 state blocks (each a NNSFndList of SndHeapBlk), link offset 0xc
};

// INFO sequence record, and the record of a sequence-archive file's table (file is -1 for an empty slot).
typedef struct {
    u32 file;
    u16 bank;
    u8 volA;
    u8 mChannelPriority;
    u8 prio;
    u8 player;
} SndSeqInfo;
// A loaded sequence or sequence-archive file; the table is the archive's.
typedef struct {
    u8 pad[0x18];
    u32 dataOff;
    u32 count;
    SndSeqInfo ent[1];
} SndSeqFile;

// sound archive
extern void NNS_SndArcInit(SndArc *arc, const char *path, SndHeap *heap, u32 flag);
extern int NNS_SndArcSetup(SndArc *arc, SndHeap *heap, u32 flag);
extern SndArc *NNS_SndArcSetCurrent(SndArc *arc);
extern SndArc *NNS_SndArcGetCurrent(void);
extern void *NNS_SndArcGetSeqInfo(int idx);
extern void *NNS_SndArcGetSeqArcInfo(int idx);
extern void *NNS_SndArcGetBankInfo(int idx);
extern void *NNS_SndArcGetWaveArcInfo(int idx);
extern void *GetWavStrmFileInfo(int idx);
extern void *NNS_SndArcGetPlayerInfo(int idx);
extern void *GetWavStrmChannelInfo(int idx);
extern void *NNS_SndArcGetGroupInfo(int idx);
extern u32 GetFatEntryOffset(u32 idx);
extern u32 NNS_SndArcGetFileSize(u32 idx);
extern int NNS_SndArcReadFile(u32 idx, void *dst, int len, u32 off);
extern void GetCurrentArcFileId(FSFileID *out);
extern void *NNS_SndArcGetFileAddress(u32 idx);
extern void NNS_SndArcSetFileAddress(u32 idx, void *v);
extern void SetArcReadChunk(u32 chunk);
extern void ArcInfoFreeCallback(void *p, u32 size, SndArc *arc);
extern void ArcFatFreeCallback(void *p, u32 size, SndArc *arc);
extern void ArcSymbFreeCallback(void *p, u32 size, SndArc *arc);

// sound heap
extern SndHeap *NNS_SndHeapCreate(void *where, u32 size);
extern void NNS_SndHeapDestroy(SndHeap *h);
extern void NNS_SndHeapClear(SndHeap *h);
extern void *NNS_SndHeapAlloc(SndHeap *h, u32 size, void *cb, void *a, u32 b);
extern s32 NNS_SndHeapSaveState(SndHeap *h);
extern void NNS_SndHeapLoadState(SndHeap *h, u32 level);
extern void InitSndHeapBlockList(NNSFndList *list);
extern int InitSndHeap(SndHeap *h, FrmHeap *frm);
extern int AppendSndHeapState(SndHeap *h);
extern void FlushSndCommandsAndWait(void);

// loading
extern void *NNSi_SndArcLoadFile(u32 fileId, void *cb, void *callbackArg1, u32 callbackArg2, SndHeap *heap);
extern void *LoadSeq(u32 id, SndHeap *heap, int flag);
extern void *LoadSeqArc(u32 id, SndHeap *heap, int flag);
extern void *LoadBankFile(u32 id, SndHeap *heap, int flag);
extern void *LoadWaveArcFile(u32 id, SndHeap *heap, int flag);
extern void *LoadSplitWaveArcHeaderAndTable(u32 id, SndHeap *heap, int flag);
extern void ClearMatchingFatEntryCache(void *p, SndArc *arc, u32 id);
extern void SeqDisposeCallback(void *mem, u32 size, SndArc *arc, u32 id);
extern void BankFileFreeCallback(void *mem, u32 size, SndArc *arc, u32 id);
extern void WaveArcFileFreeCallback(void *mem, u32 size, SndArc *arc, u32 id);
extern void SplitWaveArcFreeCallback(void *mem, u32 size, SndArc *arc, u32 id);
extern void WaveArcEntryFreeCallback(void *p, u32 size, SNDWaveArc *wave, u32 idx);
extern int LoadWaveArcEntry(SNDWaveArc *wave, u32 idx, u32 file, SndHeap *heap);
extern int LoadBankWaveArcEntries(SNDWaveArc *wave, SNDBank *bank, int idx, u32 file, SndHeap *heap);
extern int NNS_SndArcLoadGroup(int group, SndHeap *heap);
extern int NNSi_SndArcLoadGroup(int group, SndHeap *heap);
extern int NNSi_SndArcLoadSeq(int id, u32 flags, SndHeap *heap, int flag, void **out);
extern int NNSi_SndArcLoadSeqArc(int id, u32 flags, SndHeap *heap, int flag, void **out);
extern int NNSi_SndArcLoadBank(int id, u32 flags, SndHeap *heap, int flag, void **out);
extern int NNSi_SndArcLoadWaveArc(int id, u32 flags, SndHeap *heap, int flag, void **out);

// player setup and sound start
extern int NNS_SndArcPlayerSetup(SndHeap *heap);
extern int NNS_SndArcPlayerStartSeq(SndHandle *handle, int id);
extern int NNS_SndArcPlayerStartSeqArcEx(SndHandle *handle, int player, int bank, int prio, int seqArc, int index);
#endif
