#include <nitro/private/sdk.h>

static u16 OSi_TimerReserved;

void OSi_SetTimerReserved(int timerNum) {
    OSi_TimerReserved |= 1 << timerNum;
}
