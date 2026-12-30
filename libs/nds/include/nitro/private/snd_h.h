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
    u32 entry[1];      // 0x3c: 0 = not loaded, below main memory an offset from the archive, else a pointer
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

// One instrument record, as SND_GetNextInstData returns it.
typedef struct {
    u8 type;
    u8 pad;
    u16 a;
    u16 b;
    u16 pad6;
    u32 pad8;
} SNDInstData;

extern void SND_AssignWaveArc(SNDBank *bank, int idx, SNDWaveArc *arc);
extern void SND_DestroyBank(SNDBank *bank);
extern void SND_DestroyWaveArc(SNDWaveArc *arc);
extern void SND_GetFirstInstDataPos(SNDInstPos *pos);
extern BOOL SND_GetNextInstData(SNDBank *bank, SNDInstData *data, SNDInstPos *pos);
extern u32 SND_GetWaveDataCount(SNDWaveArc *arc);
extern void SND_SetWaveDataAddress(SNDWaveArc *arc, int idx, u32 value);
extern void *SND_GetWaveDataAddress(SNDWaveArc *arc, int idx);
extern u16 SND_CalcChannelVolume(int x);
extern void SND_Init(void);

extern void DC_FlushRange(void *ptr, u32 size);
extern void DC_StoreRange(void *ptr, u32 size);
extern void DC_InvalidateRange(void *ptr, u32 size);

// snd_cmdwrap / snd_command
extern void PushNewCommand(u32 id, u32 arg0, u32 arg1, u32 arg2, u32 arg3);
extern void SND_StopSeq(u32 playerNo);
extern void SND_PrepareSeq(u32 playerNo, u32 seqData, u32 seqOffset, u32 bankData);
extern void SND_StartPreparedSeq(u32 playerNo);
extern void SND_SetPlayerVolume(u32 playerNo, u32 volume);
extern void SND_SetPlayerChannelPriority(u32 playerNo, u32 priority);
extern void SND_SetTrackPitch(u32 playerNo, u32 trackMask, u32 pitch);
extern void SND_SetTrackAllocatableChannel(u32 playerNo, u32 trackMask, u32 channelMask);
extern void SND_StartTimer(u32 channelMask, u32 captureMask, u32 alarmMask, u32 flags);
extern void SND_StopTimer(u32 channelMask, u32 captureMask, u32 alarmMask, u32 flags);
extern void SND_SetupAlarm(u32 alarmNo, u32 tick, u32 period, void (*cb)(void *), void *arg);
extern void SND_LockChannel(u32 channelMask, u32 flags);
extern void SND_UnlockChannel(u32 channelMask, u32 flags);
extern void SND_SetChannelVolume(u32 channelMask, u32 volume, u32 shift);
extern void SND_SetChannelPan(u32 channelMask, u32 pan, u32 unusedArg3, u32 unusedArg4);
extern void SND_SetupChannelPcm(u32 p0, u32 p1, void *addr, u32 p3, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10);
extern void SND_InvalidateSeqData(void *start, void *end);
extern void SND_InvalidateBankData(void *start, void *end);
extern void SND_InvalidateWaveData(void *start, void *end);
extern void SND_SetMasterVolume(u32 volume);
extern void SND_SetOutputSelector(u32 a, u32 b, u32 c, u32 d);
extern void SNDi_SetPlayerParam(u32 playerNo, u32 paramOffset, u32 value, u32 size);
extern void SNDi_SetTrackParam(u32 playerNo, u32 trackMask, u32 paramOffset, u32 value, u32 size);
extern SNDCommand *SND_AllocCommand(u32 flags);
extern void SND_PushCommand(SNDCommand *cmd);
extern BOOL SND_FlushCommand(u32 flags);
extern SNDCommand *SND_RecvCommandReply(u32 flags);
extern void SND_WaitForCommandProc(u32 tag);
extern BOOL SND_IsFinishedCommandTag(u32 tag);
extern u32 SND_CountFreeCommand(void);
extern u32 SND_CountReservedCommand(void);
extern u32 SND_CountWaitingCommand(void);
extern void SND_CommandInit(void);
extern void SNDi_LockMutex(void);
extern void SNDi_UnlockMutex(void);
extern void InitPXI(void);
extern void RequestCommandProc(void);
extern SNDCommand *PopFreeCommand(void);
extern BOOL IsCommandAvailable(void);
extern void SND_AlarmInit(void);
extern void SNDi_IncAlarmId(int idx);
extern u32 SNDi_SetAlarmHandler(int idx, void (*cb)(void *), void *arg);
extern void SNDi_CallAlarmHandler(u32 data);
extern u32 SND_GetPlayerStatus(void);
extern u32 SNDi_GetFinishedCommandTag(void);
extern void SNDi_InitSharedWork(void *work);
extern u32 OS_IsRunOnEmulator(void);
extern void SndFifoReceive(int tag, u32 data, BOOL err);
