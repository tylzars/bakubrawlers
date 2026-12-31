// NitroSystem sound library: wave file streaming (up to four streams read from a file or memory, decoded by a thread).
// In this build no WavStrm is ever made active (the only writes of `active` store 0) and
// gStreamWork.mgr is never written, so NNSi_SndArcStrmMain skips every stream, StopWavStrm never calls s->done
// (CancelWavStrmFile or NopStopMemoryStrm) and the stream paths past InitWavStrms do not run.
#include <nnsys/private/nns_snd_arc.h>
#include <nnsys/private/nns_snd_wavstrm.h>

extern int FS_CancelFile(FSFile *file);
extern const s16 gVolumeDecibelTable[];

// Sample format passed to the fill callback.
enum StrmFormat { STRM_FORMAT_PCM8, STRM_FORMAT_PCM16 };

WavStrmGlobals gStreamWork;
WavStrmCmd sCommandPool[8];
WavStrmMgr sStrmThread;
u8 sDecodeBufferStorage[512] __attribute__((aligned(32)));

static inline u32 SeqData(SndSeqFile *seqFile) {
    return (u32) seqFile + seqFile->dataOff;
}

// start a stream: sequence + bank + wave setup, returns 1 on success
int StartSeqSound(SndHandle *handle, u32 player, int bankId, u32 prio, SndSeqInfo *seqInfo, u32 seqNo) {
    void *out2;
    void *out1;
    SndSound *sound;
    SndHeap *heap;
    sound = NNSi_SndPlayerAllocSeqPlayer(handle, player, prio);
    if (sound == 0) {
        return 0;
    }
    heap = NNSi_SndPlayerAllocHeap(player, sound);
    if (NNSi_SndArcLoadBank(bankId, 6, heap, 0, &out1) != 0) {
        NNSi_SndPlayerFreeSeqPlayer(sound);
        return 0;
    }
    if (NNSi_SndArcLoadSeq(seqNo, 1, heap, 0, &out2) != 0) {
        NNSi_SndPlayerFreeSeqPlayer(sound);
        return 0;
    }
    NNSi_SndPlayerStartSeq(sound, SeqData(out2), 0, out1);
    NNS_SndPlayerSetInitialVolume(handle, seqInfo->volA);
    NNS_SndPlayerSetChannelPriority(handle, seqInfo->mChannelPriority);
    NNS_SndPlayerSetSeqNo(handle, seqNo);
    return 1;
}

int StartSeqArc(SndHandle *handle, u32 player, int bankId, u32 prio, SndSeqInfo *seqInfo, SndSeqFile *seqFile, u32 g,
                u32 h) {
    void *out;
    SndSound *sound;
    sound = NNSi_SndPlayerAllocSeqPlayer(handle, player, prio);
    if (sound == 0) {
        return 0;
    }
    if (NNSi_SndArcLoadBank(bankId, 6, NNSi_SndPlayerAllocHeap(player, sound), 0, &out) != 0) {
        NNSi_SndPlayerFreeSeqPlayer(sound);
        return 0;
    }
    NNSi_SndPlayerStartSeq(sound, SeqData(seqFile), seqInfo->file, out);
    NNS_SndPlayerSetInitialVolume(handle, seqInfo->volA);
    NNS_SndPlayerSetChannelPriority(handle, seqInfo->mChannelPriority);
    NNS_SndPlayerSetSeqArcNo(handle, g, h);
    return 1;
}

#pragma optimization_level 2
void InitWavStrms(u32 prio, SndHeap *heap) {   // initialise the stream player
    int i;
    int j;
    WavStrm *s;
    if (gStreamWork.init != 0) {
        SetupWavStrmBuffers(heap);
        return;
    }
    gStreamWork.init = 1;
    NNS_FndInitList(&sFreeCommandList, 0);
    for (i = 0; i < 8; i++) {
        NNS_FndAppendListObject(&sFreeCommandList, &sCommandPool[i]);
    }
    OS_InitMutex(&sDecodeMutex);
    gStreamWork.adpcmBuf = sDecodeBufferStorage;
    for (j = 0; j < 4; j++) {
        s = &sStrmPlayer[j];
        s->active = 0;
        FS_InitFile(&s->file);
        InitSndStrm(&s->strm);
        s->slot = j;
        s->chCount = 0;
        s->buf = 0;
        s->bufSize = 0;
        s->mAllocChannelCount = 0;
    }
    SetupWavStrmBuffers(heap);
    CreateWavStrmThread(&sStrmThread, prio);
}

#pragma optimization_level reset
int SetupWavStrmBuffers(SndHeap *heap) {   // reserve each stream's decode buffer from the sound heap
    int i;
    u32 size;
    WavStrm *s = sStrmPlayer;
    u8 *info;
    void *buf;
    int j;
    for (i = 0; i < 4; i++, s++) {
        info = GetWavStrmChannelInfo(i);
        if (info != 0) {
            s->chCount = info[0];
            for (j = 0; j < info[0]; j++) {
                s->chan[j] = info[1 + j];
            }
            if (heap != 0) {
                size = s->chCount << 11;
                buf = NNS_SndHeapAlloc(heap, size, WavStrmBufferFreeCallback, s, 0);
                if (buf == 0) {
                    return 0;
                }
                StopWavStrm(s);
                s->buf = buf;
                s->bufSize = size;
            }
        }
    }
    return 1;
}

void NNSi_SndArcStrmMain(void) {   // per-frame update of all streams
    int i;
    s16 v;
    s32 sum;
    WavStrm *s = sStrmPlayer;
    for (i = 0; i < 4; i++, s++) {
        if (!s->active) {
            continue;
        }
        if (s->delay == 0) {
            StopWavStrm(s);
            continue;
        }
        if (s->mStartFlag && s->mPrepareFlag != 0) {
            NNS_SndStrmStart(&s->strm);
            s->mPlayFlag = 1;
            s->mStartFlag = 0;
        }
        if (s->mPlayFlag) {
            NNSi_SndFaderUpdate(&s->pan);
            v = gVolumeDecibelTable[s->mInitVolume];
            sum = gVolumeDecibelTable[NNSi_SndFaderGet(&s->pan) >> 8] - -v + gVolumeDecibelTable[s->mVolume];
            if (sum != s->mAppliedVolume) {
                NNS_SndStrmSetVolume(&s->strm, sum);
                s->mAppliedVolume = sum;
            }
            if (s->mFadeOutFlag && NNSi_SndFaderIsFinished(&s->pan)) {
                StopWavStrm(s);
            }
        }
    }
}

void FreePlayer(WavStrm *strm) {
    if (strm->mHandle != 0) {
        *strm->mHandle = 0;
        strm->mHandle = 0;
    }
    strm->active = 0;
    strm->mStartFlag = 0;
    strm->mPlayFlag = 0;
}

void StopWavStrm(WavStrm *strm) { // stop a stream
    OS_LockMutex(&sStrmThread.mutex);
    if (gStreamWork.mgr != 0) {
        OS_LockMutex(&gStreamWork.mgr->mutex);
    }
    if (strm->mPlayFlag) {
        NNS_SndStrmStop(&strm->strm);
    }
    if (strm->active) {
        strm->done(strm);
    }
    CloseWavStrm(strm);
    OS_UnlockMutex(&sStrmThread.mutex);
    if (gStreamWork.mgr != 0) {
        OS_UnlockMutex(&gStreamWork.mgr->mutex);
    }
}

void CloseWavStrm(WavStrm *strm) {
    if (!strm->active) {
        return;
    }
    ReleaseWavStrmChannelRef(strm);
    strm->close(strm);
    RemoveWavStrmCmds(&sStrmThread.cmds, strm);
    if (gStreamWork.mgr != 0) {
        RemoveWavStrmCmds(&gStreamWork.mgr->cmds, strm);
    }
    FreePlayer(strm);
}

void ReleaseWavStrmChannelRef(WavStrm *strm) {
    if (strm->mAllocChannelCount == 0) {
        return;
    }
    if (--strm->mAllocChannelCount != 0) {
        return;
    }
    NNS_SndStrmFreeChannel(&strm->strm);
}

void CreateWavStrmThread(WavStrmMgr *mgr, u32 prio) { // create the decode thread
    OS_CreateThread(&mgr->thread, WavStrmThreadLoop, mgr, mgr->stack + 0x400, 0x400, prio);
    NNS_FndInitList(&mgr->cmds, 0);
    OS_InitMutex(&mgr->mutex);
    mgr->sleepQueue.tail = 0;
    mgr->sleepQueue.head = 0;
    OS_WakeupThreadDirect(&mgr->thread);
}

void RemoveWavStrmCmds(NNSFndList *list, WavStrm *owner) { // drop every queued command of a stream
    u32 irq = OS_DisableInterrupts();
    WavStrmCmd *n = NNS_FndGetNextListObject(list, 0);
    WavStrmCmd *next;
    while (n != 0) {
        next = NNS_FndGetNextListObject(list, n);
        if (n->strm == owner) {
            NNS_FndRemoveListObject(list, n);
            FreeWavStrmCmd(n);
        }
        n = next;
    }
    OS_RestoreInterrupts(irq);
}

WavStrmCmd *PopWavStrmCmd(NNSFndList *list) { // pop the next queued command
    u32 irq = OS_DisableInterrupts();
    WavStrmCmd *n = NNS_FndGetNextListObject(list, 0);
    if (n != 0) {
        NNS_FndRemoveListObject(list, n);
        n->strm->queued--;
    }
    OS_RestoreInterrupts(irq);
    return n;
}

void FreeWavStrmCmd(WavStrmCmd *cmd) { // return a command node to the free list
    u32 irq = OS_DisableInterrupts();
    NNS_FndAppendListObject(&sFreeCommandList, cmd);
    OS_RestoreInterrupts(irq);
}

void WavStrmBufferFreeCallback(void *ptr, u32 size, WavStrm *strm) { // sound-heap free callback of a stream buffer
    if (ptr != strm->buf) {
        return;
    }
    OS_LockMutex(&sStrmThread.mutex);
    if (gStreamWork.mgr != 0) {
        OS_LockMutex(&gStreamWork.mgr->mutex);
    }
    StopWavStrm(strm);
    strm->buf = 0;
    strm->bufSize = 0;
    strm->chCount = 0;
    if (strm->mAllocChannelCount > 0) {
        NNS_SndStrmFreeChannel(&strm->strm);
        strm->mAllocChannelCount = 0;
    }
    OS_UnlockMutex(&sStrmThread.mutex);
    if (gStreamWork.mgr != 0) {
        OS_UnlockMutex(&gStreamWork.mgr->mutex);
    }
}

void OpenNextWavStrmFile(WavStrm *strm) { // switch a stream over to its next file
    WavStrmNextIn in;
    WavStrmNextOut out;
    u32 *info;
    u8 fmt;
    u16 rate;
    in.slot = strm->slot;
    in.id = strm->mStrmNo;
    out.id = strm->mStrmNo;
    out.extra = 0;
    if (strm->next(0, &in, &out, strm->mNextStrmArg) == 0) {
        return;
    }
    info = GetWavStrmFileInfo(out.id);
    if (info == 0) {
        return;
    }
    fmt = strm->format;
    rate = strm->sampleRate;
    strm->close(strm);
    SetWavStrmAccessFns(strm, *info);
    if (strm->open(strm, *info) == 0) {
        return;
    }
    if (rate != strm->sampleRate) {
        return;
    }
    if (fmt == 0) {
        if (strm->format != 0) {
            return;
        }
    }
    if (fmt != 0) {
        if (strm->format == 0) {
            return;
        }
    }
    strm->mStrmNo = out.id;
    strm->pos = (u32) (((unsigned long long) strm->sampleRate * out.extra) / 1000);
    if (strm->pos != 0 && strm->format == 2) {
        strm->mSkipPending = 1;
    } else {
        strm->mSkipPending = 0;
    }
    strm->mEndFlag = 0;
}

// ADPCM index adjustment per 4-bit code (sign bit ignored).
static const s8 sAdpcmIndexAdjust[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
// ADPCM step sizes, indexed by the running index (0..88).
static const s16 sAdpcmDiffScale[89] = {
    7,    8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,   34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,  143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,  598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272, 2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};

#define ADPCM_STEP(st, x, dst)                                                                                         \
    {                                                                                                                  \
        s32 step_;                                                                                                     \
        s32 pred_;                                                                                                     \
        s32 idx_;                                                                                                      \
        s32 diff_;                                                                                                     \
        u32 n_;                                                                                                        \
        pred_ = (st)->pred;                                                                                            \
        idx_ = *(u8 *) &(st)->index;                                                                                   \
        step_ = sAdpcmDiffScale[idx_];                                                                                 \
        n_ = (x) & 0xf;                                                                                                \
        diff_ = step_ >> 3;                                                                                            \
        if (n_ & 4)                                                                                                    \
            diff_ += step_;                                                                                            \
        if (n_ & 2)                                                                                                    \
            diff_ += step_ >> 1;                                                                                       \
        if (n_ & 1)                                                                                                    \
            diff_ += step_ >> 2;                                                                                       \
        if (n_ & 8) {                                                                                                  \
            pred_ -= diff_;                                                                                            \
            if (pred_ < -0x8000)                                                                                       \
                pred_ = -0x8000;                                                                                       \
        } else {                                                                                                       \
            pred_ += diff_;                                                                                            \
            if (pred_ > 0x7fff)                                                                                        \
                pred_ = 0x7fff;                                                                                        \
        }                                                                                                              \
        idx_ += sAdpcmIndexAdjust[n_];                                                                                 \
        if (idx_ < 0)                                                                                                  \
            idx_ = 0;                                                                                                  \
        else if (idx_ > 0x58)                                                                                          \
            idx_ = 0x58;                                                                                               \
        (st)->pred = (s16) pred_;                                                                                      \
        *(u8 *) &(st)->index = idx_;                                                                                   \
        *(dst) = (s16) pred_;                                                                                          \
    }

static inline void AdpcmStep(SndAdpcmState *st, u32 x, s16 *dst) {
    u32 n;
    s32 diff;
    s32 idx;
    s32 pred;
    s32 step;
    pred = st->pred;
    idx = *(u8 *) &st->index;
    step = sAdpcmDiffScale[idx];
    n = x & 0xf;
    diff = step >> 3;
    if (n & 4) {
        diff += step;
    }
    if (n & 2) {
        diff += step >> 1;
    }
    if (n & 1) {
        diff += step >> 2;
    }
    if (n & 8) {
        pred -= diff;
        if (pred < -0x8000) {
            pred = -0x8000;
        }
    } else {
        pred += diff;
        if (pred > 0x7fff) {
            pred = 0x7fff;
        }
    }
    idx += sAdpcmIndexAdjust[n];
    if (idx < 0) {
        idx = 0;
    } else if (idx > 0x58) {
        idx = 0x58;
    }
    st->pred = (s16) pred;
    *(u8 *) &st->index = idx;
    *dst = (s16) pred;
}

static inline void DecodeAdpcm(u32 startSample, u32 sampleCount, s16 *dst, u8 *src, SndAdpcmState *st) {
    u32 endSample = startSample + sampleCount;
    if (startSample & 1) {
        ADPCM_STEP(st, *src >> 4, dst++);
        startSample++;
        src++;
    }
    while (startSample < (endSample & ~1)) {
        AdpcmStep(st, *src, dst++);
        ADPCM_STEP(st, *src >> 4, dst++);
        startSample += 2;
        src++;
    }
    if (startSample < endSample) {
        AdpcmStep(st, *src, dst);
    }
}
// ADPCM_STEP evaluates its dst argument exactly once, so `dst++` there is safe.
void FillWavStrmBuffers(WavStrmCmd *cmd) { // fill one decode buffer of a stream
    WavStrm *s;
    int loopNow;
    unsigned long offset;
    u32 remaining;
    u32 blockBytes;
    u32 startSample;
    u32 readPos;
    u32 samples;
    u32 outBytes;
    u32 readBytes;
    int ch;
    u32 blk;
    u32 blockSamples;
    u32 i;
    u8 *src;
    s16 *dst;
    SndAdpcmState *st;
    u32 got;
    s = cmd->strm;
    if (s->mEndFlag && s->delay > 0) {
        s->delay--;
    }
    remaining = cmd->size;
    offset = 0;
    if (remaining != 0) {
        do {
            if (s->mEndFlag) {
                for (ch = 0; ch < cmd->channels; ch++) {
                    MI_CpuFill8(cmd->buf[ch] + offset, 0, remaining);
                }
                break;
            }
            blockSamples = s->blockSamples;
            blk = s->pos / blockSamples;
            if (blk < s->blocks - 1) {
                blockBytes = s->blockSize;
                i = blockSamples;
            } else {
                blockBytes = s->lastBlockSize;
                i = s->lastBlockSamples;
            }
            startSample = s->pos - blk * blockSamples;
            samples = remaining;
            if (s->format != 0) {
                samples = remaining >> 1;
            }
            if (s->mSkipPending) {
                if (startSample == 0) {
                    s->mSkipPending = 0;
                } else {
                    samples = startSample;
                    startSample = 0;
                }
            }
            loopNow = 0;
            if (startSample + samples >= i) {
                samples = i - startSample;
                if (blk >= s->blocks - 1) {
                    if (s->loop != 0) {
                        loopNow = 1;
                    } else {
                        s->mEndFlag = 1;
                    }
                }
            }
            i = startSample;
            outBytes = samples;
            switch (s->format) {
                case 0:
                    readBytes = samples;
                    break;
                case 1:
                    outBytes *= 2;
                    readBytes = outBytes;
                    i = startSample * 2;
                    break;
                case 2:
                    readBytes = ((startSample + samples + 1) >> 1) - (startSample >> 1);
                    i = startSample >> 1;
                    if (startSample == 0) {
                        readBytes += 4;
                    } else {
                        i += 4;
                    }
                    outBytes *= 2;
                    break;
            }
            readPos = s->channels * (blk * s->blockSize) + i;
            readPos += s->dataOff;
            ch = 0;
            if (cmd->channels > 0) {
                do {
                    st = &s->adpcm[ch];
                    src = cmd->buf[ch] + offset;
                    dst = (s16 *) src;
                    if (ch < s->channels) {
                        if (s->format == 2) {
                            OS_LockMutex(&sDecodeMutex);
                            src = (u8 *) gStreamWork.adpcmBuf;
                        }
                        got = s->read(s, src, readBytes, readPos + ch * blockBytes);
                        if (got != readBytes) {
                            outBytes = 0;
                            s->mEndFlag = 1;
                            samples = 0;
                            loopNow = 0;
                            if (s->format == 2) {
                                OS_UnlockMutex(&sDecodeMutex);
                            }
                            break;
                        }
                        if (s->format == 2) {
                            {
                                SndAdpcmState *h = (SndAdpcmState *) gStreamWork.adpcmBuf;
                                src = (u8 *) h;
                                if (startSample == 0) {
                                    src = (u8 *) (h + 1);
                                    *st = *h;
                                }
                            }
                            DecodeAdpcm(startSample, samples, dst, src, st);
                            OS_UnlockMutex(&sDecodeMutex);
                        }
                    } else if (s->mMonoFlag) {
                        MI_CpuFill8(dst, 0, outBytes);
                    } else {
                        MI_CpuCopy8(cmd->buf[0] + offset, dst, outBytes);
                    }
                } while (++ch < cmd->channels);
            }
            if (s->mSkipPending) {
                s->mSkipPending = 0;
            } else {
                if (loopNow != 0) {
                    s->pos = s->loopStart;
                } else {
                    s->pos = s->pos + samples;
                }
                offset += outBytes;
                remaining -= outBytes;
                if (s->mEndFlag && s->next != 0) {
                    OpenNextWavStrmFile(s);
                }
            }
        } while (remaining != 0);
    }
    if (s->fillCb != 0) {
        s->fillCb(cmd->phase, cmd->channels, cmd->buf, cmd->size, s->format == 0 ? STRM_FORMAT_PCM8 : STRM_FORMAT_PCM16,
                  s->fillArg);
    }
    for (ch = 0; ch < cmd->channels; ch++) {
        DC_FlushRange(cmd->buf[ch], cmd->size);
    }
    if (cmd->phase == 0) {
        s->mPrepareFlag = 1;
    }
}

void SetWavStrmAccessFns(WavStrm *strm, u32 id) { // choose file or memory access functions
    if (NNS_SndArcGetFileAddress(id) == 0) {
        strm->open = (WavStrmOpenFn) OpenWavStrmFromFile;
        strm->close = (WavStrmCloseFn) CloseWavStrmFile;
        strm->read = (WavStrmReadFn) ReadWavStrmFile;
        strm->done = (WavStrmDoneFn) CancelWavStrmFile;
    } else {
        strm->open = (WavStrmOpenFn) OpenWavStrmFromMemory;
        strm->close = (WavStrmCloseFn) NopCloseMemoryStrm;
        strm->read = (WavStrmReadFn) ReadWavStrmMemory;
        strm->done = (WavStrmDoneFn) NopStopMemoryStrm;
    }
}

int OpenWavStrmFromFile(WavStrm *strm, u32 id) { // open from file
    FSFileID fid;
    if (NNS_SndArcReadFile(id, strm->hdrPad, 0x40, 0) != 0x40) {
        return 0;
    }
    GetCurrentArcFileId(&fid);
    if (FS_OpenFileFast(&strm->file, fid) == 0) {
        return 0;
    }
    strm->dataBase = GetFatEntryOffset(id);
    return 1;
}

int CloseWavStrmFile(WavStrm *strm) {
    return FS_CloseFile(&strm->file);
}

int ReadWavStrmFile(WavStrm *strm, void *dst, u32 len, u32 off) {
    FS_SeekFile(&strm->file, strm->dataBase + off, 0);
    return FS_ReadFile(&strm->file, dst, len);
}

int CancelWavStrmFile(WavStrm *strm) {
    return FS_CancelFile(&strm->file);
}

int OpenWavStrmFromMemory(WavStrm *strm, u32 id) { // open from memory
    strm->dataBase = (u32) NNS_SndArcGetFileAddress(id);
    MI_CpuCopy8((void *) strm->dataBase, strm->hdrPad, 0x40);
    return 1;
}

void NopCloseMemoryStrm(WavStrm *strm) {}

int ReadWavStrmMemory(WavStrm *strm, void *dst, u32 len, u32 off) {
    MI_CpuCopy8((u8 *) strm->dataBase + off, dst, len);
    return len;
}

void NopStopMemoryStrm(WavStrm *strm) {}

void WavStrmThreadLoop(void *arg) { // decode thread
    WavStrmMgr *m = arg;
    WavStrmCmd *c;
    for (;;) {
        OS_SleepThread(&m->sleepQueue);
        for (;;) {
            OS_LockMutex(&m->mutex);
            c = PopWavStrmCmd(&m->cmds);
            if (c == 0) {
                OS_UnlockMutex(&m->mutex);
                break;
            }
            FillWavStrmBuffers(c);
            FreeWavStrmCmd(c);
            OS_UnlockMutex(&m->mutex);
        }
    }
}

// The record table inside a loaded sequence-archive file: NNS_SndArcPlayerStartSeqArcEx (nns_snd_player_init.c) looks
// up the file of an INFO sequence archive record and takes record idx from it.
SndSeqInfo *NNSi_SndSeqArcGetSeqInfo(SndSeqFile *seqFile, int idx) {
    if (idx < 0) {
        return 0;
    }
    if (idx >= seqFile->count) {
        return 0;
    }
    if (seqFile->ent[idx].file == -1) {
        return 0;
    }
    return &seqFile->ent[idx];
}

void NNSi_SndFaderInit(SndRamp *fader) { // reset a ramp
    fader->target = 0;
    fader->cur = 0;
    fader->len = 0;
    fader->pos = 0;
}

void NNSi_SndFaderSet(SndRamp *fader, s32 target, s32 len) { // start a ramp from the current value
    fader->cur = NNSi_SndFaderGet(fader);
    fader->target = target;
    fader->len = len;
    fader->pos = 0;
}

s32 NNSi_SndFaderGet(SndRamp *fader) { // current ramp value
    s32 from;
    if (fader->pos >= fader->len) {
        return fader->target;
    }
    from = fader->cur;
    return from + (fader->target - from) * fader->pos / fader->len;
}

void NNSi_SndFaderUpdate(SndRamp *fader) { // advance a ramp
    if (fader->pos < fader->len) {
        fader->pos++;
    }
}

int NNSi_SndFaderIsFinished(SndRamp *fader) { // has the ramp finished
    return fader->pos >= fader->len;
}

NNSFndList sFreeCommandList;
OSMutex sDecodeMutex;
WavStrm sStrmPlayer[4];
