#include <nitro/private/sdk.h>

static u16 timerReserved;

void OSi_SetTimerReserved(int timerNum) {
    timerReserved |= 1 << timerNum;
}
