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

s32 data_022143b4[2];
SndCaptureMsgQueue data_022143bc;
SndCaptureWork data_022143fc;


void InitSndCapture(void) {   // init
    data_022143b4[0] = 0;
    data_022143fc.cap.active = 0;
}

void UpdateSndCapture(void) {   // per-frame volume update
    SndCapture *c = &data_022143fc.cap;
    s32 v;
    if (data_022143fc.cap.active == 0) {
        return;
    }
    if (c->mode != 0) {
        return;
    }
    AdvanceRamp(&c->ramp);
    if (c->rampOn != 0 && IsRampDone(&c->ramp) != 0) {
        StopSndCapture();
        return;
    }
    v = GetRampValue(&c->ramp) >> 8;
    if (v == c->lastVol) {
        return;
    }
    SND_SetChannelVolume(c->chMask, v, 0);
    c->lastVol = v;
}

void StopSndCapture(void) {   // stop
    SndCapture *c = &data_022143fc.cap;
    int use;
    u32 mask;
    if (data_022143fc.cap.active == 0) {
        return;
    }
    use = c->alarm >= 0;
    mask = use ? 1 << c->alarm : 0;
    SND_StopTimer(c->chMask, c->capSlots, mask, 0);
    if (use) {
        u32 tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
        while (OS_ReceiveMessage(&data_022143bc.queue, 0, 0) != 0) {
        }
    }
    if (c->capSlots != 0) {
        func_02036878(c->capSlots);
    }
    if (c->capMask != 0) {
        UnreserveChannels(c->capMask);
    }
    if (use) {
        FreeSndResBitIndex(c->alarm);
    }
    if (c->mode == 1) {
        SND_SetOutputSelector(0, 0, 0, 0);
    }
    c->active = 0;
}

void func_02037a14(void) {   // pause
    SndCapture *c = &data_022143fc.cap;
    u32 tag;
    u32 mask;
    if (data_022143fc.cap.active == 0) {
        return;
    }
    mask = c->alarm >= 0 ? 1 << c->alarm : 0;
    SND_StopTimer(c->chMask, c->capSlots, mask, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

void func_02037a74(void) {   // clear buffers and restart
    SndCapture *c = &data_022143fc.cap;
    u32 mask;
    if (data_022143fc.cap.active == 0) {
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
