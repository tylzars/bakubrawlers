// Shared types for the NNS sound heap / archive loaders.
#ifndef SND_C_H
#define SND_C_H
#include <nnsys/private/nns_snd_types.h>

extern SndArc *data_022149b0;

// Sound heap (NNSSndHeap): a frame heap plus a list of save-state blocks.
typedef struct SndHeapBlk {          // allocation header, user data follows at +0x20
    NNSFndLink link;                 // 0x00
    u32 size;                        // 0x08
    void (*cb)(void *ptr, u32 size, u32 a, u32 b);   // 0x0c  called when the block is freed
    u32 a;                           // 0x10
    u32 b;                           // 0x14
    u32 pad[2];
} SndHeapBlk;
typedef struct SndHeap {
    void *heap;                      // 0x00 frame heap
    NNSFndList states;               // 0x04 state blocks (each a NNSFndList of SndHeapBlk), link offset 0xc
} SndHeap;

extern void *NNS_FndGetPrevListObject(void *list, void *obj);
extern void NNS_FndAppendListObject(void *list, void *obj);
extern void NNS_FndRemoveListObject(void *list, void *obj);
extern void NNS_FndInitList(void *list, u16 off);
extern void *CreateFrmHeapInRange(void *start, u32 size, u16 opt);
extern void UnlinkFrmHeap(void *h);
extern void *FrmHeapAlloc(void *h, u32 size, s32 align);
extern void ResetFrmHeapByMask(void *h, u32 mode);
extern int PushFrmState(void *h, u32 tag);
extern int RestoreFrmState(void *h, u32 tag);
extern SndArc *SetCurrentSndArc(SndArc *arc);
extern SndArc *GetCurrentSndArc(void);
extern void *GetSeqInfo(int idx);
extern void *func_02037ddc(int idx);
extern void *GetBankInfo(int idx);
extern void *GetWaveArcInfo(int idx);
extern void *GetPlayerInfo(int idx);
extern void *GetGroupInfo(int idx);
extern u32 GetFatEntrySize(u32 idx);
extern int ReadFatEntryData(u32 idx, void *dst, int len, u32 off);
extern void *AllocSndHeapBlock(SndHeap *h, u32 size, void *cb, u32 a, u32 b);
extern int AppendSndHeapState(SndHeap *h);
extern void FlushSndCommandsAndWait(void);
extern void ResetSndHeap(SndHeap *h);
extern void InitSndHeapBlockList(void *list);
extern int InitSndHeap(SndHeap *h, void *frm);
extern u32 GetFatEntryCache(u32 idx);
extern void SetFatEntryCache(u32 idx, u32 v);
#endif
