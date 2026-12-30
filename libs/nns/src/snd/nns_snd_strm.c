// NitroSystem sound library: PCM stream (NNSSndStrm).
#include <nnsys/private/nns_snd_arc.h>

extern u32 data_022142e4;             // list initialised flag
extern NNSFndList data_022142e8;      // active streams
extern SndStrmChan sStrmChannel[16]; // per hardware channel buffer address
extern void *data_022142f4[16];       // callback buffer pointers


u32 data_022142e4;
NNSFndList data_022142e8;
void *data_022142f4[16];
SndStrmChan sStrmChannel[16];

void InitSndStrm(SndStrm *s) { // stream init; also run by cri_file.c's func_02049b20 on each free pool slot it finds
    if (data_022142e4 == 0) {
        NNS_FndInitList(&data_022142e8, 0);
        data_022142e4 = 1;
    }
    s->cbA.func = (void (*)(void *)) SndStrmPmPreCallback;
    s->cbA.arg = s;
    s->cbB.func = (void (*)(void *)) SndStrmPmPostCallback;
    s->cbB.arg = s;
    s->chMask = 0;
    s->chCount = 0;
    s->active = 0;
    s->registered = 0;
}

int ReserveSndStrmChannels(SndStrm *s, int count, u8 *chans) { // reserve channels
    u32 mask = 0;
    int i;
    for (i = 0; i < count; i++) {
        s->chan[i] = chans[i];
        mask |= 1 << chans[i];
    }
    if (NNS_SndLockChannel(mask) == 0) {
        return 0;
    }
    s->chCount = count;
    s->chMask = mask;
    return 1;
}

void NNS_SndStrmFreeChannel(SndStrm *s) { // release channels
    if (s->chMask == 0) {
        return;
    }
    NNS_SndUnlockChannel(s->chMask);
    s->chMask = 0;
    s->chCount = 0;
}

int SetupSndStrm(SndStrm *s, int fmt, void *buf, u32 size, u32 timer, s32 frames, SndStrmCallback cb,
                 void *cbArg) { // setup
    int i;
    u32 alarmPeriod;
    u32 q;
    u32 n;
    if (s->active) {
        NNS_SndStrmStop(s);
    }
    q = size / (s->chCount * (frames << 5));
    n = q * frames;
    s->bufSize = n << 5;
    {
        u32 half = s->bufSize;
        if (fmt == 1) {
            half >>= 1;
        }
        alarmPeriod = timer * half / frames;
    }
    s->slot = NNS_SndAllocAlarm();
    if (s->slot < 0) {
        return 0;
    }
    for (i = 0; i < s->chCount; i++) {
        u32 ch = s->chan[i];
        sStrmChannel[ch].addr = (u8 *) buf + s->bufSize * i;
        sStrmChannel[ch].off = 0;
        SND_SetupChannelPcm(ch, fmt, sStrmChannel[ch].addr, 1, 0, s->bufSize >> 2, 127, 0, timer << 5, 64);
    }
    SND_SetupAlarm(s->slot, alarmPeriod, alarmPeriod, (void (*)(void *)) StrmAlarmCallback, s);
    NNS_FndAppendListObject(&data_022142e8, s);
    s->fmt = fmt;
    s->frames = frames;
    s->cb = cb;
    s->cbArg = cbArg;
    s->pos = 0;
    s->offset = 0;
    s->active = 1;
    {
        u32 irq = OS_DisableInterrupts();
        s->frames = 1;
        RunSndStrmCallback(s, 0);
        s->frames = frames;
        OS_RestoreInterrupts(irq);
    }
    return 1;
}

void NNS_SndStrmStart(SndStrm *s) { // start
    SND_StartTimer(s->chMask, 0, 1 << s->slot, 0);
    if (s->registered) {
        return;
    }
    PM_PrependPreSleepCallback(&s->cbA);
    PM_AppendPostSleepCallback(&s->cbB);
    s->registered = 1;
}

void NNS_SndStrmStop(SndStrm *s) { // stop if running
    if (!s->active) {
        return;
    }
    StopSndStrm(s);
}

void NNS_SndStrmSetVolume(SndStrm *s, int pos) { // volume of every channel
    u32 ch;
    int i;
    s->offset = pos;
    for (i = 0; i < s->chCount; i++) {
        s32 v;
        ch = s->chan[i];
        v = SND_CalcChannelVolume(s->offset + sStrmChannel[ch].off);
        SND_SetChannelVolume(1 << ch, v & 0xff, v >> 8);
    }
}

void SetSndStrmChannelVolume(SndStrm *s, int idx, u32 off) { // volume of one channel
    s32 v;
    if (idx > s->chCount - 1) {
        return;
    }
    idx = s->chan[idx];
    sStrmChannel[idx].off = off;
    v = SND_CalcChannelVolume(s->offset + sStrmChannel[idx].off);
    SND_SetChannelVolume(1 << idx, v & 0xff, v >> 8);
}

void SetStrmChannelPan(SndStrm *s, int idx, u32 v) {
    if (idx > s->chCount - 1) {
        return;
    }
    SND_SetChannelPan(1 << s->chan[idx], v, v, 1);
}

void StopSndStrm(SndStrm *s) { // stop
    if (s->registered) {
        u32 tag;
        SND_StopTimer(s->chMask, 0, 1 << s->slot, 0);
        PM_DeletePreSleepCallback(&s->cbA);
        PM_DeletePostSleepCallback(&s->cbB);
        s->registered = 0;
        tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
    }
    DeactivateSndStrm(s);
}

void DeactivateSndStrm(SndStrm *s) { // release slot and unlink
    NNS_SndFreeAlarm(s->slot);
    NNS_FndRemoveListObject(&data_022142e8, s);
    s->active = 0;
}

void StrmAlarmCallback(SndStrm *s) {
    RunSndStrmCallback(s, 1);
}

void RunSndStrmCallback(SndStrm *s, int phase) { // fill callback
    u32 size = s->bufSize / s->frames;
    u32 off = size * s->pos;
    u32 base;
    int i;
    for (i = 0; i < s->chCount; i++) {
        base = (u32) sStrmChannel[s->chan[i]].addr;
        data_022142f4[i] = (void *) (base + off);
    }
    s->cb(phase, s->chCount, data_022142f4, size, s->fmt, s->cbArg);
    s->pos++;
    if (s->pos >= s->frames) {
        s->pos = 0;
    }
}

void SndStrmPmPreCallback(SndStrm *s) {
    u32 tag;
    if (!s->registered) {
        return;
    }
    SND_StopTimer(s->chMask, 0, 1 << s->slot, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

void SndStrmPmPostCallback(SndStrm *s) {
    if (!s->registered) {
        return;
    }
    while (s->pos != 0) {
        u32 irq = OS_DisableInterrupts();
        RunSndStrmCallback(s, 1);
        OS_RestoreInterrupts(irq);
    }
    SND_StartTimer(s->chMask, 0, 1 << s->slot, 0);
}
