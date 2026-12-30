// NitroSystem sound library: init, per-frame update and master volume.
#include <nnsys/private/nns_snd_arc.h>

typedef struct {
    s8 mainVolume;           // 0x00
    u8 pad1[3];
    u32 one;                 // 0x04
    u32 pad8;
    u32 initialised;         // 0x0c
    PMCallbackInfo preSleep; // 0x10
    PMCallbackInfo postSleep; // 0x1c
    u8 driverInfo[2][0x11e0] __attribute__((aligned(32))); // 0x40
} SndMain;

SndMain gSndSystemWork __attribute__((aligned(32)));


void NNS_SndInit(void) {
    if (gSndSystemWork.initialised) {
        return;
    }
    gSndSystemWork.initialised = 1;
    SND_Init();
    gSndSystemWork.preSleep.func = SndPmPreCallback;
    gSndSystemWork.preSleep.arg = 0;
    gSndSystemWork.postSleep.func = SndPmPostCallback;
    gSndSystemWork.postSleep.arg = 0;
    PM_PrependPreSleepCallback(&gSndSystemWork.preSleep);
    PM_AppendPostSleepCallback(&gSndSystemWork.postSleep);
    NNSi_SndInitResourceMgr();
    NNSi_SndCaptureInit();
    NNSi_SndPlayerInit();
    gSndSystemWork.mainVolume = -1;
    gSndSystemWork.one = 1;
}

void NNS_SndMain(void) {   // runs every frame (SoundManager::Update)
    int i = 0;
    while (SND_RecvCommandReply(i) != 0) {
    }
    NNSi_SndPlayerMain();
    NNSi_SndCaptureMain();
    NNSi_SndArcStrmMain();
    SND_FlushCommand(0);
}

void NNS_SndSetMasterVolume(u32 volume) {
    SND_SetMasterVolume(volume);
}

void SndPmPreCallback(void *arg) {
    u32 r;
    NNSi_SndCaptureBeginSleep();
    SND_StopTimer(0, 0, 0, 0);
    r = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(r);
}
