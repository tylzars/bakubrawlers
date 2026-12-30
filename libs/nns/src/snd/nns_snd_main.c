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

SndMain data_02211600 __attribute__((aligned(32)));


void InitSnd(void) {
    if (data_02211600.initialised) {
        return;
    }
    data_02211600.initialised = 1;
    SND_Init();
    data_02211600.preSleep.func = SndPmPreCallback;
    data_02211600.preSleep.arg = 0;
    data_02211600.postSleep.func = SndPmPostCallback;
    data_02211600.postSleep.arg = 0;
    PM_PrependPreSleepCallback(&data_02211600.preSleep);
    PM_AppendPostSleepCallback(&data_02211600.postSleep);
    ClearSndRes();
    InitSndCapture();
    InitSoundsAndPlayers();
    data_02211600.mainVolume = -1;
    data_02211600.one = 1;
}

void UpdateSnd(void) {   // runs every frame (SoundManager::Update)
    int i = 0;
    while (SND_RecvCommandReply(i) != 0) {
    }
    UpdateSounds();
    UpdateSndCapture();
    UpdateWavStrms();
    SND_FlushCommand(0);
}

void func_020367b0(u32 volume) {
    func_0200820c(volume);
}

void SndPmPreCallback(void *arg) {
    u32 r;
    func_02037a14();
    SND_StopTimer(0, 0, 0, 0);
    r = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(r);
}
