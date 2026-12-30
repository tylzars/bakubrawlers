// Types for the NNS sound file-stream player (streams ADPCM/PCM wave data from a file).
#ifndef NNS_SND_WAVSTRM_H
#define NNS_SND_WAVSTRM_H
#include <nnsys/private/nns_snd_arc.h>

typedef struct { s16 pred; u16 index; } SndAdpcmState;   // index is used as a byte

typedef void (*WavStrmFillCb)(int phase, int channels, u8 **bufs, u32 size, int is16bit, void *arg);
typedef struct WavStrm WavStrm;
typedef struct { u32 slot, id; } WavStrmNextIn;
typedef struct { u32 id, extra; } WavStrmNextOut;
typedef int (*WavStrmNextFn)(int zero, WavStrmNextIn *in, WavStrmNextOut *out, u32 arg);
typedef int (*WavStrmOpenFn)(WavStrm *s, u32 id);
typedef int (*WavStrmCloseFn)(WavStrm *s);
typedef int (*WavStrmReadFn)(WavStrm *s, void *dst, u32 len, u32 off);
typedef int (*WavStrmDoneFn)(WavStrm *s);

struct WavStrm {                 // stride 0x174, 4 of them at sStrmPlayer
    SndStrm strm;                // 0x00
    FSFile file;                 // 0x5c
    u32 dataBase;                // 0xa4 file offset of the stream data
    u8 hdrPad[0x18];             // 0xa8 stream header copy (0x40 bytes to 0xe8)
    u8 format;                   // 0xc0 0 PCM8, 1 PCM16, 2 ADPCM
    u8 loop;                     // 0xc1
    u8 channels;                 // 0xc2
    u8 pad_c3;
    u16 sampleRate;              // 0xc4
    u16 pad_c6;
    u32 loopStart;               // 0xc8
    u32 pad_cc;
    u32 dataOff;                 // 0xd0
    u32 blocks;                  // 0xd4
    u32 blockSize;               // 0xd8
    u32 blockSamples;            // 0xdc
    u32 lastBlockSize;           // 0xe0
    u32 lastBlockSamples;        // 0xe4
    SndRamp pan;                 // 0xe8 ramp in the NNS_SndStrmSetVolume sum (via gVolumeDecibelTable), not a pan
    SndAdpcmState adpcm[2];      // 0xf8
    u8 pad100[0x10];
    s32 active : 1, mPlayFlag : 1, mStartFlag : 1, mFadeOutFlag : 1, mSkipPending : 1, mEndFlag : 1,
        mMonoFlag : 1; // 0x110 flags
    volatile s32 delay;          // 0x114
    s32 mPrepareFlag; // 0x118
    s32 queued;                  // 0x11c
    s32 mAllocChannelCount; // 0x120
    u8 chCount;                  // 0x124
    u8 pad125;
    u8 chan[6];                  // 0x126
    void *buf;                   // 0x12c
    u32 bufSize;                 // 0x130
    WavStrmFillCb fillCb;        // 0x134 called after each buffer is produced
    void *fillArg;               // 0x138
    WavStrmNextFn next;   // 0x13c
    u32 mNextStrmArg; // 0x140
    u32 mStrmNo; // 0x144 file id being played
    u32 slot;                    // 0x148
    u32 *mHandle; // 0x14c
    u32 f150;                    // 0x150
    u32 mInitVolume; // 0x154
    u32 mVolume; // 0x158
    s32 mAppliedVolume; // 0x15c
    u32 pos;                     // 0x160
    WavStrmOpenFn open;          // 0x164
    WavStrmCloseFn close;        // 0x168
    WavStrmReadFn read;          // 0x16c
    WavStrmDoneFn done;          // 0x170
};

// Command node queued to the stream thread (0x30 bytes, 8 of them at sCommandPool).
typedef struct {
    NNSFndLink link;             // 0x00
    WavStrm *strm;               // 0x08
    s32 phase;                   // 0x0c
    s32 channels;                // 0x10
    u8 *buf[6];                  // 0x14 per-channel output buffers
    u32 size;                    // 0x2c bytes to produce
} WavStrmCmd;

// Stream thread manager (sStrmThread).
typedef struct {
    OSThread thread;             // 0x000
    u8 stack[0x400];             // 0x0c0
    OSThreadQueue sleepQueue;    // 0x4c0
    OSMutex mutex;               // 0x4c8
    NNSFndList cmds;             // 0x4e0
} WavStrmMgr;

typedef struct {
    int init;
    WavStrmMgr *mgr;
    u8 *adpcmBuf;
} WavStrmGlobals; // gStreamWork

extern WavStrm sStrmPlayer[4];
extern WavStrmGlobals gStreamWork;
extern OSMutex sDecodeMutex;
extern NNSFndList sFreeCommandList;
extern WavStrmCmd sCommandPool[8];
extern WavStrmMgr sStrmThread;
extern u8 sDecodeBufferStorage[];

extern int StartSeqSound(SndHandle *handle, u32 player, int bank, u32 prio, SndSeqInfo *info, u32 id);
extern int StartSeqArc(SndHandle *handle, u32 player, int bank, u32 prio, SndSeqInfo *info, SndSeqFile *file, u32 idA,
                         u32 idB);
extern void InitWavStrms(u32 prio, SndHeap *heap);
extern int SetupWavStrmBuffers(SndHeap *heap);
extern void FreePlayer(WavStrm *strm);
extern void StopWavStrm(WavStrm *strm);
extern void CloseWavStrm(WavStrm *strm);
extern void ReleaseWavStrmChannelRef(WavStrm *strm);
extern void CreateWavStrmThread(WavStrmMgr *mgr, u32 prio);
extern void RemoveWavStrmCmds(NNSFndList *list, WavStrm *owner);
extern WavStrmCmd *PopWavStrmCmd(NNSFndList *list);
extern void FreeWavStrmCmd(WavStrmCmd *cmd);
extern void WavStrmBufferFreeCallback(void *ptr, u32 size, WavStrm *strm);
extern void OpenNextWavStrmFile(WavStrm *strm);
extern void FillWavStrmBuffers(WavStrmCmd *cmd);
extern void SetWavStrmAccessFns(WavStrm *strm, u32 id);
extern int OpenWavStrmFromFile(WavStrm *strm, u32 id);
extern int CloseWavStrmFile(WavStrm *strm);
extern int ReadWavStrmFile(WavStrm *strm, void *dst, u32 len, u32 off);
extern int CancelWavStrmFile(WavStrm *strm);
extern int OpenWavStrmFromMemory(WavStrm *strm, u32 id);
extern void NopCloseMemoryStrm(WavStrm *strm);
extern int ReadWavStrmMemory(WavStrm *strm, void *dst, u32 len, u32 off);
extern void NopStopMemoryStrm(WavStrm *strm);
extern void WavStrmThreadLoop(void *arg);
extern SndSeqInfo *NNSi_SndSeqArcGetSeqInfo(SndSeqFile *seqFile, int idx);
#endif
