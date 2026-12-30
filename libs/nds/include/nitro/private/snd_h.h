#pragma once
#include <nitro/private/os_types.h>

typedef struct SNDCommand SNDCommand;
struct SNDCommand {
    SNDCommand *next;   // 0x00
    u32 id;             // 0x04
    u32 arg[4];         // 0x08
};                      // 0x18


typedef struct SNDLink SNDLink;
typedef struct SNDWaveArc SNDWaveArc;

struct SNDLink {
    SNDWaveArc *arc;   // 0x00
    SNDLink *next;     // 0x04
};

struct SNDWaveArc {
    u8 pad[0x18];
    SNDLink *list;     // 0x18
    u8 pad1c[0x1c];
    u32 count;         // 0x38
    u32 entry[1];      // 0x3c: 0 = not loaded, below 0x2000000 an offset from the archive, else a pointer
};

typedef struct {
    u8 pad[0x18];
    SNDLink link[4];   // 0x18
    u32 count;         // 0x38
    u32 inst[1];       // 0x3c
} SNDBank;

typedef struct {
    u32 index;
    u32 sub;
} SNDInstPos;

// One instrument record, as GetNextInstData returns it.
typedef struct {
    u8 type;
    u8 pad;
    u16 a;
    u16 b;
    u16 pad6;
    u32 pad8;
} SNDInstData;

extern void LinkBankToWaveArc(SNDBank *bank, int idx, SNDWaveArc *arc);
extern void UnlinkBankFromWaveArcs(SNDBank *bank);
extern void ClearWaveArcLinks(SNDWaveArc *arc);
extern void ClearInstPos(SNDInstPos *pos);
extern BOOL GetNextInstData(SNDBank *bank, SNDInstData *data, SNDInstPos *pos);
extern u32 GetWaveArcEntryCount(SNDWaveArc *arc);
extern void SetWaveArcEntry(SNDWaveArc *arc, int idx, u32 value);
extern void *GetWaveArcEntry(SNDWaveArc *arc, int idx);
extern u16 func_02008bec(int x);
extern void SND_Init(void);

extern void DC_FlushRange(void *ptr, u32 size);   // 0x02005e9c
extern void DC_StoreRange(void *ptr, u32 size);   // 0x02005e80
extern void DC_InvalidateRange(void *ptr, u32 size);   // 0x02005e64

// snd_cmdwrap / snd_command
extern void PushNewCommand(u32 id, u32 a, u32 b, u32 c, u32 d);
extern void func_02007f30(u32 a);
extern void func_02007f50(u32 a, u32 b, u32 c, u32 d);
extern void func_02007f78(u32 a);
extern void func_02007f98(u32 a, u32 b);
extern void func_02007fb0(u32 a, u32 b);
extern void func_02007fc8(u32 a, u32 b, u32 c);
extern void func_02007fe4(u32 a, u32 b, u32 c);
extern void func_0200800c(u32 a, u32 b, u32 c, u32 d);
extern void func_02008034(u32 a, u32 b, u32 c, u32 d);
extern void func_02008098(u32 a, u32 b, u32 c, void (*cb)(void *), void *arg);
extern void func_020080d8(u32 a, u32 b);
extern void func_020080f8(u32 a, u32 b);
extern void func_02008118(u32 a, u32 b, u32 c);
extern void func_02008140(u32 a, u32 b, u32 c, u32 d);
extern void func_02008160(u32 p0, u32 p1, void *addr, u32 p3, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10);
extern void func_020081ac(void *start, void *end);
extern void func_020081cc(void *start, void *end);
extern void func_020081ec(void *start, void *end);
extern void func_0200820c(u32 a);
extern void func_0200822c(u32 a, u32 b, u32 c, u32 d);
extern void func_02008254(u32 a, u32 b, u32 c, u32 d);
extern void func_0200827c(u32 a, u32 b, u32 c, u32 d, u32 e);
extern SNDCommand *SND_AllocCommand(u32 flags);
extern void SND_PushCommand(SNDCommand *cmd);
extern BOOL SND_FlushCommand(u32 flags);
extern SNDCommand *SND_RecvCommandReply(u32 flags);
extern void SND_WaitForCommandProc(u32 tag);
extern BOOL SND_IsFinishedCommandTag(u32 tag);
extern u32 SND_CountFreeCommand(void);
extern u32 SND_CountWaitingCommand(void);
extern u32 func_02008908(void);
extern void SND_CommandInit(void);
extern void SND_LockMutex(void);
extern void SND_UnlockMutex(void);
extern void func_02008948(void);
extern void func_020089a8(void);
extern SNDCommand *PopFreeCommand(void);
extern BOOL func_02008a18(void);
extern void ClearAlarmTable(void);
extern void IncrementAlarmCount(int idx);
extern u32 SetAlarmCallback(int idx, void (*cb)(void *), void *arg);
extern void CallAlarmCallback(u32 data);
extern u32 func_02008b1c(void);
extern u32 func_02008b48(void);
extern void InitSharedWork(void *work);
extern u32 func_02005a60(void);
extern void SndFifoReceive(int tag, u32 data, BOOL err);
