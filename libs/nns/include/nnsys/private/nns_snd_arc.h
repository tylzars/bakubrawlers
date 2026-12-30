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
typedef struct { u32 file; u16 bank; u8 volA; u8 b7; u8 prio; u8 player; } SndSeqInfo;
// A loaded sequence or sequence-archive file; the table is the archive's.
typedef struct {
    u8 pad[0x18];
    u32 dataOff;
    u32 count;
    SndSeqInfo ent[1];
} SndSeqFile;

// sound archive
extern void OpenSndArc(SndArc *arc, const char *path, SndHeap *heap, u32 flag);
extern int LoadSndArcBlocks(SndArc *arc, SndHeap *heap, u32 flag);
extern SndArc *SetCurrentSndArc(SndArc *arc);
extern SndArc *GetCurrentSndArc(void);
extern void *GetSeqInfo(int idx);
extern void *func_02037ddc(int idx);
extern void *GetBankInfo(int idx);
extern void *GetWaveArcInfo(int idx);
extern void *GetWavStrmFileInfo(int idx);
extern void *GetPlayerInfo(int idx);
extern void *GetWavStrmChannelInfo(int idx);
extern void *GetGroupInfo(int idx);
extern u32 GetFatEntryOffset(u32 idx);
extern u32 GetFatEntrySize(u32 idx);
extern int ReadFatEntryData(u32 idx, void *dst, int len, u32 off);
extern void GetCurrentArcFileId(FSFileID *out);
extern void *GetFatEntryCache(u32 idx);
extern void SetFatEntryCache(u32 idx, void *v);
extern void SetArcReadChunk(u32 chunk);
extern void ArcInfoFreeCallback(void *p, u32 size, SndArc *arc);
extern void ArcFatFreeCallback(void *p, u32 size, SndArc *arc);
extern void ArcSymbFreeCallback(void *p, u32 size, SndArc *arc);

// sound heap
extern SndHeap *CreateSndHeap(void *where, u32 size);
extern void ReleaseSndHeap(SndHeap *h);
extern void ResetSndHeap(SndHeap *h);
extern void *AllocSndHeapBlock(SndHeap *h, u32 size, void *cb, void *a, u32 b);
extern s32 RecordSndHeapState(SndHeap *h);
extern void RestoreSndHeapState(SndHeap *h, u32 level);
extern void InitSndHeapBlockList(NNSFndList *list);
extern int InitSndHeap(SndHeap *h, FrmHeap *frm);
extern int AppendSndHeapState(SndHeap *h);
extern void FlushSndCommandsAndWait(void);

// loading
extern void *LoadFatEntryToHeap(u32 a, void *cb, void *c, u32 d, SndHeap *heap);
extern void *func_02038a24(u32 id, SndHeap *heap, int flag);
extern void *func_02038a90(u32 id, SndHeap *heap, int flag);
extern void *LoadBankFile(u32 id, SndHeap *heap, int flag);
extern void *LoadWaveArcFile(u32 id, SndHeap *heap, int flag);
extern void *LoadSplitWaveArcHeaderAndTable(u32 id, SndHeap *heap, int flag);
extern void ClearMatchingFatEntryCache(void *p, SndArc *arc, u32 id);
extern void func_02038d34(void *p, u32 size, SndArc *arc, u32 id);
extern void BankFileFreeCallback(void *p, u32 size, SndArc *arc, u32 id);
extern void WaveArcFileFreeCallback(void *p, u32 size, SndArc *arc, u32 id);
extern void SplitWaveArcFreeCallback(void *p, u32 size, SndArc *arc, u32 id);
extern void WaveArcEntryFreeCallback(void *p, u32 size, SNDWaveArc *wave, u32 idx);
extern int LoadWaveArcEntry(SNDWaveArc *wave, u32 idx, u32 file, SndHeap *heap);
extern int LoadBankWaveArcEntries(SNDWaveArc *wave, SNDBank *bank, int idx, u32 file, SndHeap *heap);
extern int LoadGroup(int group, SndHeap *heap);
extern int LoadGroupEntries(int group, SndHeap *heap);
extern int LoadSeqAndBank(int id, u32 flags, SndHeap *heap, int flag, void **out);
extern int func_02038758(int id, u32 flags, SndHeap *heap, int flag, void **out);
extern int LoadBankAndWaveArcs(int id, u32 flags, SndHeap *heap, int flag, void **out);
extern int LoadWaveArc(int id, u32 flags, SndHeap *heap, int flag, void **out);

// player setup and sound start
extern int InitPlayersFromArc(SndHeap *heap);
extern int StartSeqFromInfo(SndHandle *h, int id);
extern int func_02039090(SndHandle *h, int player, int bank, int prio, int seqArc, int index);
#endif
