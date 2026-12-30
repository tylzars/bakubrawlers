#include <nitro/private/snd_h.h>

void SND_StopSeq(u32 a) {
    PushNewCommand(1, a, 0, 0, 0);
}

void SND_PrepareSeq(u32 a, u32 b, u32 c, u32 d) {
    PushNewCommand(2, a, b, c, d);
}

void SND_StartPreparedSeq(u32 a) {
    PushNewCommand(3, a, 0, 0, 0);
}

void SND_SetPlayerVolume(u32 a, u32 b) {
    SNDi_SetPlayerParam(a, 6, b, 2);
}

void SND_SetPlayerChannelPriority(u32 a, u32 b) {
    SNDi_SetPlayerParam(a, 4, b, 1);
}

void SND_SetTrackPitch(u32 a, u32 b, u32 c) {
    SNDi_SetTrackParam(a, b, 0xc, c, 2);
}

void SND_SetTrackAllocatableChannel(u32 a, u32 b, u32 c) {
    PushNewCommand(9, a, b, c, 0);
}

void SND_StartTimer(u32 a, u32 b, u32 c, u32 d) {
    PushNewCommand(0xc, a, b, c, d);
}

void SND_StopTimer(u32 a, u32 b, u32 c, u32 d) {
    int i;
    u32 mask = c;
    for (i = 0; i < 8 && mask != 0; i++, mask >>= 1) {
        if (mask & 1) {
            SNDi_IncAlarmId(i);
        }
    }
    PushNewCommand(0xd, a, b, c, d);
}

void SND_SetupAlarm(u32 a, u32 b, u32 c, void (*cb)(void *), void *arg) {
    u32 tag = SNDi_SetAlarmHandler(a, cb, arg);
    PushNewCommand(0x12, a, b, c, tag);
}

void SND_LockChannel(u32 a, u32 b) {
    PushNewCommand(0x1a, a, b, 0, 0);
}

void SND_UnlockChannel(u32 a, u32 b) {
    PushNewCommand(0x1b, a, b, 0, 0);
}

void SND_SetChannelVolume(u32 a, u32 b, u32 c) {
    PushNewCommand(0x14, a, b, c, 0);
}

void SND_SetChannelPan(u32 a, u32 b, u32 c, u32 d) {
    PushNewCommand(0x15, a, b, 0, 0);
}

void SND_SetupChannelPcm(u32 p0, u32 p1, void *addr, u32 p3, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10) {
    PushNewCommand(0xe, p0 | (a9 << 16), (u32) addr, (a7 << 24) | (a8 << 22) | a6, (p3 << 26) | (p1 << 24) | (a10 << 16) | a5);
}

void SND_InvalidateSeqData(void *start, void *end) {
    PushNewCommand(0x1e, (u32) start, (u32) end, 0, 0);
}

void SND_InvalidateBankData(void *start, void *end) {
    PushNewCommand(0x1f, (u32) start, (u32) end, 0, 0);
}

void SND_InvalidateWaveData(void *start, void *end) {
    PushNewCommand(0x20, (u32) start, (u32) end, 0, 0);
}

void func_0200820c(u32 a) {
    PushNewCommand(0x17, a, 0, 0, 0);
}

void SND_SetOutputSelector(u32 a, u32 b, u32 c, u32 d) {
    PushNewCommand(0x19, a, b, c, d);
}

void SNDi_SetPlayerParam(u32 a, u32 b, u32 c, u32 d) {
    PushNewCommand(6, a, b, c, d);
}

void SNDi_SetTrackParam(u32 a, u32 b, u32 c, u32 d, u32 e) {
    PushNewCommand(7, a | (e << 24), b, c, d);
}

void PushNewCommand(u32 id, u32 a, u32 b, u32 c, u32 d) {
    SNDCommand *cmd = SND_AllocCommand(1);
    if (cmd == NULL) {
        return;
    }
    cmd->id = id;
    cmd->arg[0] = a;
    cmd->arg[1] = b;
    cmd->arg[2] = c;
    cmd->arg[3] = d;
    SND_PushCommand(cmd);
}
