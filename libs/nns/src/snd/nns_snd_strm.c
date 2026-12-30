// NitroSystem sound library: PCM stream (NNSSndStrm).
#include <nnsys/private/nns_snd_arc.h>

extern u32 sStrmListInitialized;             // list initialised flag
extern NNSFndList sStrmList;      // active streams
extern SndStrmChan sStrmChannel[16]; // per hardware channel buffer address
extern void *sStrmBufferPtrs[16];       // callback buffer pointers

u32 sStrmListInitialized;
NNSFndList sStrmList;
void *sStrmBufferPtrs[16];
SndStrmChan sStrmChannel[16];

void InitSndStrm(SndStrm *strm) { // stream init; also run by cri_file.c's SndOutAlloc on each free pool slot it finds
    if (sStrmListInitialized == 0) {
        NNS_FndInitList(&sStrmList, 0);
        sStrmListInitialized = 1;
    }
    strm->cbA.func = (void (*)(void *)) SndStrmPmPreCallback;
    strm->cbA.arg = strm;
    strm->cbB.func = (void (*)(void *)) SndStrmPmPostCallback;
    strm->cbB.arg = strm;
    strm->chMask = 0;
    strm->chCount = 0;
    strm->active = 0;
    strm->registered = 0;
}

int ReserveSndStrmChannels(SndStrm *strm, int count, u8 *chans) { // reserve channels
    u32 mask = 0;
    int i;
    for (i = 0; i < count; i++) {
        strm->chan[i] = chans[i];
        mask |= 1 << chans[i];
    }
    if (NNS_SndLockChannel(mask) == 0) {
        return 0;
    }
    strm->chCount = count;
    strm->chMask = mask;
    return 1;
}

void NNS_SndStrmFreeChannel(SndStrm *strm) { // release channels
    if (strm->chMask == 0) {
        return;
    }
    NNS_SndUnlockChannel(strm->chMask);
    strm->chMask = 0;
    strm->chCount = 0;
}

int SetupSndStrm(SndStrm *strm, int fmt, void *buf, u32 size, u32 timer, s32 frames, SndStrmCallback cb,
                 void *cbArg) { // setup
    int i;
    u32 alarmPeriod;
    u32 q;
    u32 n;
    if (strm->active) {
        NNS_SndStrmStop(strm);
    }
    q = size / (strm->chCount * (frames << 5));
    n = q * frames;
    strm->bufSize = n << 5;
    {
        u32 half = strm->bufSize;
        if (fmt == 1) {
            half >>= 1;
        }
        alarmPeriod = timer * half / frames;
    }
    strm->slot = NNS_SndAllocAlarm();
    if (strm->slot < 0) {
        return 0;
    }
    for (i = 0; i < strm->chCount; i++) {
        u32 ch = strm->chan[i];
        sStrmChannel[ch].addr = (u8 *) buf + strm->bufSize * i;
        sStrmChannel[ch].off = 0;
        SND_SetupChannelPcm(ch, fmt, sStrmChannel[ch].addr, 1, 0, strm->bufSize >> 2, 127, 0, timer << 5, 64);
    }
    SND_SetupAlarm(strm->slot, alarmPeriod, alarmPeriod, (void (*)(void *)) StrmAlarmCallback, strm);
    NNS_FndAppendListObject(&sStrmList, strm);
    strm->fmt = fmt;
    strm->frames = frames;
    strm->cb = cb;
    strm->cbArg = cbArg;
    strm->pos = 0;
    strm->offset = 0;
    strm->active = 1;
    {
        u32 irq = OS_DisableInterrupts();
        strm->frames = 1;
        RunSndStrmCallback(strm, 0);
        strm->frames = frames;
        OS_RestoreInterrupts(irq);
    }
    return 1;
}

void NNS_SndStrmStart(SndStrm *strm) { // start
    SND_StartTimer(strm->chMask, 0, 1 << strm->slot, 0);
    if (strm->registered) {
        return;
    }
    PM_PrependPreSleepCallback(&strm->cbA);
    PM_AppendPostSleepCallback(&strm->cbB);
    strm->registered = 1;
}

void NNS_SndStrmStop(SndStrm *strm) { // stop if running
    if (!strm->active) {
        return;
    }
    StopSndStrm(strm);
}

void NNS_SndStrmSetVolume(SndStrm *strm, int pos) { // volume of every channel
    u32 ch;
    int i;
    strm->offset = pos;
    for (i = 0; i < strm->chCount; i++) {
        s32 v;
        ch = strm->chan[i];
        v = SND_CalcChannelVolume(strm->offset + sStrmChannel[ch].off);
        SND_SetChannelVolume(1 << ch, v & 0xff, v >> 8);
    }
}

void SetSndStrmChannelVolume(SndStrm *strm, int idx, u32 off) { // volume of one channel
    s32 v;
    if (idx > strm->chCount - 1) {
        return;
    }
    idx = strm->chan[idx];
    sStrmChannel[idx].off = off;
    v = SND_CalcChannelVolume(strm->offset + sStrmChannel[idx].off);
    SND_SetChannelVolume(1 << idx, v & 0xff, v >> 8);
}

void SetStrmChannelPan(SndStrm *strm, int idx, u32 pan) {
    if (idx > strm->chCount - 1) {
        return;
    }
    SND_SetChannelPan(1 << strm->chan[idx], pan, pan, 1);
}

void StopSndStrm(SndStrm *strm) { // stop
    if (strm->registered) {
        u32 tag;
        SND_StopTimer(strm->chMask, 0, 1 << strm->slot, 0);
        PM_DeletePreSleepCallback(&strm->cbA);
        PM_DeletePostSleepCallback(&strm->cbB);
        strm->registered = 0;
        tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
    }
    DeactivateSndStrm(strm);
}

void DeactivateSndStrm(SndStrm *strm) { // release slot and unlink
    NNS_SndFreeAlarm(strm->slot);
    NNS_FndRemoveListObject(&sStrmList, strm);
    strm->active = 0;
}

void StrmAlarmCallback(SndStrm *strm) {
    RunSndStrmCallback(strm, 1);
}

void RunSndStrmCallback(SndStrm *strm, int phase) { // fill callback
    u32 size = strm->bufSize / strm->frames;
    u32 off = size * strm->pos;
    u32 base;
    int i;
    for (i = 0; i < strm->chCount; i++) {
        base = (u32) sStrmChannel[strm->chan[i]].addr;
        sStrmBufferPtrs[i] = (void *) (base + off);
    }
    strm->cb(phase, strm->chCount, sStrmBufferPtrs, size, strm->fmt, strm->cbArg);
    strm->pos++;
    if (strm->pos >= strm->frames) {
        strm->pos = 0;
    }
}

void SndStrmPmPreCallback(SndStrm *strm) {
    u32 tag;
    if (!strm->registered) {
        return;
    }
    SND_StopTimer(strm->chMask, 0, 1 << strm->slot, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

void SndStrmPmPostCallback(SndStrm *strm) {
    if (!strm->registered) {
        return;
    }
    while (strm->pos != 0) {
        u32 irq = OS_DisableInterrupts();
        RunSndStrmCallback(strm, 1);
        OS_RestoreInterrupts(irq);
    }
    SND_StartTimer(strm->chMask, 0, 1 << strm->slot, 0);
}
