#include <nitro/private/os_types.h>

extern u32 OS_DisableIrqMask(u32 mask);


static struct {
    u16 initialized;
    u32 mPreviousVCount;
    u32 mVFrameCount;
    u32 mHead;
    u32 mTail;
} valarmState;

void OS_InitVAlarm(void) {
    if (valarmState.initialized) {
        return;
    }
    valarmState.initialized = TRUE;
    valarmState.mHead = 0;
    valarmState.mTail = 0;
    OS_DisableIrqMask(4);
    valarmState.mVFrameCount = 0;
    valarmState.mPreviousVCount = 0;
}
