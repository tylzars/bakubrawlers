// Shared NitroSystem sound library structs (players, sound slots, streams, capture, sound archive).
#ifndef SND_TYPES_H
#define SND_TYPES_H
#include <nnsys/private/nns_types.h>
#include <nitro/private/snd_h.h>
#include <nitro/private/sdk_tp.h>
#include <nitro/private/fs_dev.h>

typedef struct SndHandle SndHandle;
typedef struct SndHeap SndHeap;
typedef struct { s32 cur, target, pos, len; } SndRamp;     // linear ramp: cur..target over len steps

typedef struct SndPlayer {
    NNSFndList sounds;       // 0x00 active sounds, ordered by priority (link offset 0xc)
    NNSFndList heaps;        // 0x0c player heaps (link offset 0)
    u32 maxSounds;           // 0x18
    u32 heapSize;            // 0x1c set from SndPlayerInfo.channels (NNS_SndPlayerSetAllocatableChannel), not the heap size
    u8 volume;               // 0x20
    u8 pad[3];
} SndPlayer;                 // stride 0x24

typedef struct SndPlayerHeapBlk SndPlayerHeapBlk;
typedef struct SndSound {
    SndHandle *handle;          // 0x00
    SndPlayer *player;          // 0x04
    SndPlayerHeapBlk *heapBlk;  // 0x08
    u32 padc;                   // 0x0c
    u32 pad10;                  // 0x10
    NNSFndLink link;            // 0x14
    SndRamp ramp;               // 0x1c
    u8 status;                  // 0x2c  0 free, 1 playing, 2 fading out
    u8 started;                 // 0x2d
    u8 pad2e;
    u8 pending;                 // 0x2f
    u32 tick;                   // 0x30
    u16 kind;                   // 0x34
    u16 pad36;
    u16 idA;                    // 0x38
    u16 idB;                    // 0x3a
    u8 channel;                 // 0x3c
    u8 priority;                // 0x3d
    s16 volume;                 // 0x3e
    u8 volA;                    // 0x40
    u8 volB;                    // 0x41
    u16 pad42;
} SndSound;                     // stride 0x44

struct SndHandle { struct SndSound * volatile sound; };
struct SndPlayerHeapBlk { u32 pad0; u32 pad4; SndHeap *heap; SndSound *owner; u32 player; };

// PCM stream (NNSSndStrm). Registered in sStrmList.
typedef void (*SndStrmCallback)(int phase, int chCount, void **bufs, u32 size, int fmt, void *arg);
typedef struct SndStrm {
    u32 pad0[2];
    PMCallbackInfo cbA;      // 0x08 pm pre-list node: SndStrmPmPreCallback
    PMCallbackInfo cbB;      // 0x14 drain callback
    u32 fmt;                 // 0x20
    s32 active:1;            // 0x24 bit 0
    s32 registered:1;        // 0x24 bit 1
    u32 bufSize;             // 0x28 bytes per channel
    s32 frames;              // 0x2c buffer divisions per loop
    SndStrmCallback cb;      // 0x30
    void *cbArg;             // 0x34
    s32 pos;                 // 0x38 division being filled
    u32 offset;              // 0x3c volume part NNS_SndStrmSetVolume adds to each channel's off for SND_CalcChannelVolume
    s32 slot;                // 0x40 timer slot
    u32 chMask;              // 0x44
    s32 chCount;             // 0x48
    u8 chan[16];             // 0x4c
} SndStrm;
typedef struct { void *addr; u32 off; } SndStrmChan;   // sStrmChannel, per hardware channel; off: its volume part

// Reverb/capture state (gCaptureWork)
typedef struct {
    s32 active;              // 0x00
    s32 mode;                // 0x04
    u32 pad8;
    void *buf0;              // 0x0c
    void *buf1;              // 0x10
    u32 size;                // 0x14
    u32 pad18;
    u32 pos;                 // 0x1c
    u32 capMask;             // 0x20 locked channels
    u32 chMask;              // 0x24
    u32 capSlots;            // 0x28
    s32 alarm;               // 0x2c
    u32 pad30[3];
    SndRamp ramp;            // 0x3c
    s32 rampOn;              // 0x4c
    s32 lastVol;             // 0x50
} SndCapture;

// Sound archive (SDAT) state
typedef struct { u32 count; u32 off[1]; } SndArcTable;
typedef struct { u32 offset, size; void *cache; u32 b; } SndArcFatEnt;   // cache: loaded copy of the file (0 if none)
typedef struct { u32 pad; u32 pad4; u32 count; SndArcFatEnt ent[1]; } SndArcFat;
typedef struct SndArc {
    u32 hdr0[4];             // 0x00 file header
    u32 symbOff, symbSize;   // 0x10
    u32 infoOff, infoSize;   // 0x18
    u32 fatOff, fatSize;     // 0x20
    u32 pad28[2];
    u32 opened;              // 0x30
    FSFile file;             // 0x34
    FSFileID fileId;         // 0x7c
    SndArcFat *fat;          // 0x84
    void *symb;              // 0x88
    u8 *info;                // 0x8c
    u32 chunk;               // 0x90
} SndArc;

// players and sound slots
extern void NNS_SndPlayerSetPlayableSeqCount(int player, int count);
extern void NNS_SndPlayerSetAllocatableChannel(int player, int size);
extern int NNS_SndPlayerCreateHeap(int player, SndHeap *heap, u32 size);
extern void StopHandleSound(SndHandle *handle, u32 fade);
extern void StopPlayerSounds(u32 player, u32 fade);
extern void StopSoundsWithIdPair(int idA, int idB, u32 fade);
extern void NNS_SndHandleInit(SndHandle *handle);
extern void NNS_SndHandleReleaseSeq(SndHandle *handle);
extern int CountSoundsWithIdPair(int idA, int idB);
extern void NNS_SndPlayerSetVolume(SndHandle *handle, u8 volume);
extern void NNS_SndPlayerSetInitialVolume(SndHandle *handle, u8 volume);
extern void NNS_SndPlayerSetChannelPriority(SndHandle *handle, u32 priority);
extern void NNS_SndPlayerSetTrackPitch(SndHandle *handle, u32 trackMask, int pitch);
extern void NNS_SndPlayerSetSeqNo(SndHandle *handle, u32 id);
extern void NNS_SndPlayerSetSeqArcNo(SndHandle *handle, u32 seqArcNo, u32 index);
extern void NNSi_SndPlayerInit(void);
extern void NNSi_SndPlayerMain(void);
extern SndSound *NNSi_SndPlayerAllocSeqPlayer(SndHandle *sndHandle, u32 player, int prio);
extern void NNSi_SndPlayerFreeSeqPlayer(SndSound *sound);
extern void NNSi_SndPlayerStartSeq(SndSound *sndSound, u32 data, u32 offset, u32 bank);
extern void NNSi_SndPlayerStopSeq(SndSound *sndSound, u32 fade);
extern SndHeap *NNSi_SndPlayerAllocHeap(u32 player, SndSound *sound);
extern void ResetSound(SndSound *sound);
extern void InsertSoundIntoPlayer(SndPlayer *sndPlayer, SndSound *sound);
extern void InsertSoundIntoUsedList(SndSound *sound);
extern void ForceStopSeq(SndSound *s);
extern SndSound *AllocSound(int prio);
extern void ReleaseSound(SndSound *s);
extern void PlayerHeapFreeCallback(SndPlayerHeapBlk *b);
extern void SetSoundPriority(SndSound *s, u32 prio);

// volume ramps
extern void NNSi_SndFaderInit(SndRamp *fader);
extern void NNSi_SndFaderSet(SndRamp *fader, s32 target, s32 len);
extern s32 NNSi_SndFaderGet(SndRamp *fader);
extern void NNSi_SndFaderUpdate(SndRamp *fader);
extern int NNSi_SndFaderIsFinished(SndRamp *fader);

// init and per-frame update
extern void NNS_SndInit(void);
extern void NNS_SndMain(void);
extern void NNS_SndSetMasterVolume(u32 volume);
extern void SndPmPreCallback(void *arg);
extern void SndPmPostCallback(void *arg);

// capture
extern void NNSi_SndCaptureInit(void);
extern void NNSi_SndCaptureMain(void);
extern void NNSi_SndCaptureStop(void);
extern void NNSi_SndCaptureBeginSleep(void);
extern void NNSi_SndCaptureEndSleep(void);

// channel, capture slot and alarm reservation
extern int NNS_SndLockChannel(u32 mask);
extern void NNS_SndUnlockChannel(u32 mask);
extern void NNS_SndUnlockCapture(u32 mask);
extern int NNS_SndAllocAlarm(void);
extern void NNS_SndFreeAlarm(int slot);
extern void NNSi_SndInitResourceMgr(void);

// PCM stream
extern void InitSndStrm(SndStrm *strm);
extern int ReserveSndStrmChannels(SndStrm *strm, int count, u8 *chans);
extern void NNS_SndStrmFreeChannel(SndStrm *strm);
extern int SetupSndStrm(SndStrm *strm, int fmt, void *buf, u32 size, u32 timer, s32 frames, SndStrmCallback cb,
                        void *cbArg);
extern void NNS_SndStrmStart(SndStrm *strm);
extern void NNS_SndStrmStop(SndStrm *strm);
extern void NNS_SndStrmSetVolume(SndStrm *strm, int pos);
extern void SetSndStrmChannelVolume(SndStrm *strm, int idx, u32 off);
extern void SetStrmChannelPan(SndStrm *strm, int idx, u32 pan);
extern void StopSndStrm(SndStrm *strm);
extern void DeactivateSndStrm(SndStrm *strm);
extern void StrmAlarmCallback(SndStrm *strm);
extern void RunSndStrmCallback(SndStrm *strm, int phase);
extern void SndStrmPmPreCallback(SndStrm *strm);
extern void SndStrmPmPostCallback(SndStrm *strm);
extern void NNSi_SndArcStrmMain(void);
#endif
