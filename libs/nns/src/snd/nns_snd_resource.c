// NitroSystem sound library: channel, capture and alarm reservation.
#include <nnsys/private/nns_snd_arc.h>


SndRes sCaptureLock;

void SndPmPostCallback(void *arg) {
    NNSi_SndCaptureEndSleep();
}

int NNS_SndLockChannel(u32 mask) {
    if (mask == 0) {
        return 1;
    }
    if (mask & sCaptureLock.reservedMask) {
        return 0;
    }
    SND_LockChannel(mask, 0);
    sCaptureLock.reservedMask |= mask;
    return 1;
}

void NNS_SndUnlockChannel(u32 mask) {
    if (mask == 0) {
        return;
    }
    SND_UnlockChannel(mask, 0);
    sCaptureLock.reservedMask &= ~mask;
}

void NNS_SndUnlockCapture(u32 mask) {
    sCaptureLock.lockedMask &= ~mask;
}

int NNS_SndAllocAlarm(void) {   // take the lowest free slot of 8
    u32 bit = 1;
    int i;
    for (i = 0; i < 8; i++, bit <<= 1) {
        if (!(sCaptureLock.usedBits & bit)) {
            sCaptureLock.usedBits |= bit;
            return i;
        }
    }
    return -1;
}

void NNS_SndFreeAlarm(int slot) {   // free a slot
    sCaptureLock.usedBits &= ~(1 << slot);
}

void NNSi_SndInitResourceMgr(void) {
    sCaptureLock.reservedMask = 0;
    sCaptureLock.lockedMask = 0;
    sCaptureLock.usedBits = 0;
}
