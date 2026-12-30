#include "System/FrameTask.hpp"

#include <stdio.h>

extern "C" void CriVBlankTick();
extern "C" int CriHdlGetState(void *handle);

struct GameData {
    PAD(0x00, 0x79);
    u8 mLanguage;
};
extern GameData gGameData;

char gChannelPathFormat[24] = "/cridata/%s%03d%d.%s";

void FrameTask::Init() {
    mVolume0 = 1.0f;
    mVolume1 = 1.0f;
    mVolume2 = 1.0f;
}

void FrameTask::OpenHandles() {
    TaskBase::Init();
    SetChannelVolume(0, 4);
    SetChannelVolume(2, 4);
    SetChannelVolume(1, 4);
}

void FrameTask::Update() {
    UpdateHandles();
}

void FrameTask::WaitFrame() {
    Wait();
}

void FrameTask::Run() {
    CriVBlankTick();
}

void FrameTask::CloseHandles() {
    Release();
}

void FrameTask::StartChannel(u32 channel, u32 soundNumber) {
    char path[0x80];
    if (channel >= 3) {
        return;
    }
    u8 variant = 0;
    if (channel == 1) {
        variant = gGameData.mLanguage;
    }
    static u16 sNumberBase[4] = {0, 0xa8, 0x1b, 0};
    static const char *sDirectory[3] = {"bgm", "vo", "se"};
    static const char *sExtension[3] = {"adx", "ahx", "ahx"};
    sprintf(path, gChannelPathFormat, sDirectory[channel], soundNumber - sNumberBase[channel], variant,
            sExtension[channel]);
    switch (channel) {
        case 0:
            Start0(path);
            break;
        case 2:
            Start1(path);
            break;
        case 1:
            Start1(path);
            break;
    }
    SetChannelVolume(channel, 4);
}

extern const float gVolumeScales[10] = {0.0f, 0.1f, 0.3f, 0.5f, 0.7f, 0.8f, 0.85f, 0.9f, 0.95f, 1.0f};

BOOL IsChannelBusy(FrameTask *task, u32 channel) {
    if (channel == 0) {
        if (CriHdlGetState(task->mHandle0) == 2) {
            return TRUE;
        }
    } else {
        if (CriHdlGetState(task->mHandle1) == 2) {
            return TRUE;
        }
    }
    return FALSE;
}

void FrameTask::PauseChannel(u32 channel) {
    if (channel == 1) {
        Pause1();
    }
}

void FrameTask::ResumeChannel(u32 channel) {
    if (channel == 1) {
        Resume1();
    }
}

void FrameTask::StopChannel(u32 channel) {
    if (channel == 0) {
        Stop0();
    } else {
        Stop1();
    }
}

void FrameTask::StopAllChannels() {
    StopChannel(0);
    StopChannel(1);
}

void FrameTask::SetChannelVolume(u32 channel, u32 level) {
    if (level >= 10) {
        return;
    }
    switch (channel) {
        case 0:
            TaskBase::SetVolume0(mVolume0 * gVolumeScales[level]);
            break;
        case 2:
            TaskBase::SetVolume1(mVolume1 * gVolumeScales[level]);
            break;
        case 1:
            TaskBase::SetVolume1(mVolume2 * gVolumeScales[level]);
            break;
    }
}
