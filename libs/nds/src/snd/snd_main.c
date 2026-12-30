#include <nitro/private/snd_h.h>

static BOOL sndInitialized;
static OSMutex sndMutex;

void SND_Init(void) {
    if (sndInitialized != 0) {
        return;
    }
    sndInitialized = TRUE;
    OS_InitMutex(&sndMutex);
    SND_CommandInit();
    SND_AlarmInit();
}

void SNDi_LockMutex(void) {
    OS_LockMutex(&sndMutex);
}

void SNDi_UnlockMutex(void) {
    OS_UnlockMutex(&sndMutex);
}

