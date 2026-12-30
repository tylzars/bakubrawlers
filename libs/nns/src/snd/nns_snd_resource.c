// NitroSystem sound library: channel, capture and alarm reservation.
#include <nnsys/private/nns_snd_arc.h>


SndRes data_02213a00;

void SndPmPostCallback(void *arg) {
    func_02037a74();
}

int ReserveChannels(u32 mask) {
    if (mask == 0) {
        return 1;
    }
    if (mask & data_02213a00.reservedMask) {
        return 0;
    }
    SND_LockChannel(mask, 0);
    data_02213a00.reservedMask |= mask;
    return 1;
}

void UnreserveChannels(u32 mask) {
    if (mask == 0) {
        return;
    }
    SND_UnlockChannel(mask, 0);
    data_02213a00.reservedMask &= ~mask;
}

void func_02036878(u32 mask) {
    data_02213a00.lockedMask &= ~mask;
}

int AllocSndResBitIndex(void) {   // take the lowest free slot of 8
    u32 bit = 1;
    int i;
    for (i = 0; i < 8; i++, bit <<= 1) {
        if (!(data_02213a00.usedBits & bit)) {
            data_02213a00.usedBits |= bit;
            return i;
        }
    }
    return -1;
}

void FreeSndResBitIndex(int slot) {   // free a slot
    data_02213a00.usedBits &= ~(1 << slot);
}

void ClearSndRes(void) {
    data_02213a00.reservedMask = 0;
    data_02213a00.lockedMask = 0;
    data_02213a00.usedBits = 0;
}
