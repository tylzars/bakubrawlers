// NitroSystem sound library: reverb/capture effect.
#include <nnsys/private/nns_snd_arc.h>

// Queue of the messages from the capture alarm.
typedef struct {
    OSMessageQueue queue;
    void *messages[8];
} SndCaptureMsgQueue;

// The capture state, followed by the rest of its block.
typedef struct {
    SndCapture cap;
    u8 pad54[0x560];
} SndCaptureWork;

s32 sCaptureClearedWord[2];
SndCaptureMsgQueue gCaptureMessageQueue;
SndCaptureWork gCaptureWork;


void NNSi_SndCaptureInit(void) {   // init
    sCaptureClearedWord[0] = 0;
    gCaptureWork.cap.active = 0;
}

void NNSi_SndCaptureMain(void) {   // per-frame volume update
    SndCapture *c = &gCaptureWork.cap;
    s32 v;
    if (gCaptureWork.cap.active == 0) {
        return;
    }
    if (c->mode != 0) {
        return;
    }
    NNSi_SndFaderUpdate(&c->ramp);
    if (c->rampOn != 0 && NNSi_SndFaderIsFinished(&c->ramp) != 0) {
        NNSi_SndCaptureStop();
        return;
    }
    v = NNSi_SndFaderGet(&c->ramp) >> 8;
    if (v == c->lastVol) {
        return;
    }
    SND_SetChannelVolume(c->chMask, v, 0);
    c->lastVol = v;
}

void NNSi_SndCaptureStop(void) {   // stop
    SndCapture *c = &gCaptureWork.cap;
    int use;
    u32 mask;
    if (gCaptureWork.cap.active == 0) {
        return;
    }
    use = c->alarm >= 0;
    mask = use ? 1 << c->alarm : 0;
    SND_StopTimer(c->chMask, c->capSlots, mask, 0);
    if (use) {
        u32 tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
        while (OS_ReceiveMessage(&gCaptureMessageQueue.queue, 0, 0) != 0) {
        }
    }
    if (c->capSlots != 0) {
        NNS_SndUnlockCapture(c->capSlots);
    }
    if (c->capMask != 0) {
        NNS_SndUnlockChannel(c->capMask);
    }
    if (use) {
        NNS_SndFreeAlarm(c->alarm);
    }
    if (c->mode == 1) {
        SND_SetOutputSelector(0, 0, 0, 0);
    }
    c->active = 0;
}

void NNSi_SndCaptureBeginSleep(void) {   // pause
    SndCapture *c = &gCaptureWork.cap;
    u32 tag;
    u32 mask;
    if (gCaptureWork.cap.active == 0) {
        return;
    }
    mask = c->alarm >= 0 ? 1 << c->alarm : 0;
    SND_StopTimer(c->chMask, c->capSlots, mask, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

void NNSi_SndCaptureEndSleep(void) {   // clear buffers and restart
    SndCapture *c = &gCaptureWork.cap;
    u32 mask;
    if (gCaptureWork.cap.active == 0) {
        return;
    }
    c->pos = 0;
    MIi_CpuClear32(0, c->buf0, c->size);
    MIi_CpuClear32(0, c->buf1, c->size);
    DC_FlushRange(c->buf0, c->size);
    DC_FlushRange(c->buf1, c->size);
    mask = c->alarm >= 0 ? 1 << c->alarm : 0;
    SND_StartTimer(c->chMask, c->capSlots, mask, 0);
}
