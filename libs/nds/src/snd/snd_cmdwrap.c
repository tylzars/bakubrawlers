#include <nitro/private/snd_h.h>

void SND_StopSeq(u32 playerNo) {
    PushNewCommand(1, playerNo, 0, 0, 0);
}

void SND_PrepareSeq(u32 playerNo, u32 seqData, u32 seqOffset, u32 bankData) {
    PushNewCommand(2, playerNo, seqData, seqOffset, bankData);
}

void SND_StartPreparedSeq(u32 playerNo) {
    PushNewCommand(3, playerNo, 0, 0, 0);
}

void SND_SetPlayerVolume(u32 playerNo, u32 volume) {
    SNDi_SetPlayerParam(playerNo, 6, volume, 2);
}

void SND_SetPlayerChannelPriority(u32 playerNo, u32 priority) {
    SNDi_SetPlayerParam(playerNo, 4, priority, 1);
}

void SND_SetTrackPitch(u32 playerNo, u32 trackMask, u32 pitch) {
    SNDi_SetTrackParam(playerNo, trackMask, 0xc, pitch, 2);
}

void SND_SetTrackAllocatableChannel(u32 playerNo, u32 trackMask, u32 channelMask) {
    PushNewCommand(9, playerNo, trackMask, channelMask, 0);
}

void SND_StartTimer(u32 channelMask, u32 captureMask, u32 alarmMask, u32 flags) {
    PushNewCommand(0xc, channelMask, captureMask, alarmMask, flags);
}

void SND_StopTimer(u32 channelMask, u32 captureMask, u32 alarmMask, u32 flags) {
    int i;
    u32 mask = alarmMask;
    for (i = 0; i < 8 && mask != 0; i++, mask >>= 1) {
        if (mask & 1) {
            SNDi_IncAlarmId(i);
        }
    }
    PushNewCommand(0xd, channelMask, captureMask, alarmMask, flags);
}

void SND_SetupAlarm(u32 alarmNo, u32 tick, u32 period, void (*cb)(void *), void *arg) {
    u32 tag = SNDi_SetAlarmHandler(alarmNo, cb, arg);
    PushNewCommand(0x12, alarmNo, tick, period, tag);
}

void SND_LockChannel(u32 channelMask, u32 flags) {
    PushNewCommand(0x1a, channelMask, flags, 0, 0);
}

void SND_UnlockChannel(u32 channelMask, u32 flags) {
    PushNewCommand(0x1b, channelMask, flags, 0, 0);
}

void SND_SetChannelVolume(u32 channelMask, u32 volume, u32 shift) {
    PushNewCommand(0x14, channelMask, volume, shift, 0);
}

void SND_SetChannelPan(u32 channelMask, u32 pan, u32 unusedArg3, u32 unusedArg4) {
    PushNewCommand(0x15, channelMask, pan, 0, 0);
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

void SND_SetMasterVolume(u32 volume) {
    PushNewCommand(0x17, volume, 0, 0, 0);
}

void SND_SetOutputSelector(u32 a, u32 b, u32 c, u32 d) {
    PushNewCommand(0x19, a, b, c, d);
}

void SNDi_SetPlayerParam(u32 playerNo, u32 paramOffset, u32 value, u32 size) {
    PushNewCommand(6, playerNo, paramOffset, value, size);
}

void SNDi_SetTrackParam(u32 playerNo, u32 trackMask, u32 paramOffset, u32 value, u32 size) {
    PushNewCommand(7, playerNo | (size << 24), trackMask, paramOffset, value);
}

void PushNewCommand(u32 id, u32 arg0, u32 arg1, u32 arg2, u32 arg3) {
    SNDCommand *cmd = SND_AllocCommand(1);
    if (cmd == NULL) {
        return;
    }
    cmd->id = id;
    cmd->arg[0] = arg0;
    cmd->arg[1] = arg1;
    cmd->arg[2] = arg2;
    cmd->arg[3] = arg3;
    SND_PushCommand(cmd);
}
