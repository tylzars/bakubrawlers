#include <nitro/private/snd_h.h>

typedef struct {
    void (*callback)(void *);
    void *arg;
    u8 count;
} AlarmEntry;


static AlarmEntry alarmTable[8];

void SND_AlarmInit(void) {
    int i;
    for (i = 0; i < 8; i++) {
        alarmTable[i].callback = NULL;
        alarmTable[i].arg = NULL;
        alarmTable[i].count = 0;
    }
}

void SNDi_IncAlarmId(int idx) {
    AlarmEntry *e = &alarmTable[idx];
    e->count++;
}

// Returns the new count, the tag SNDi_CallAlarmHandler checks.
u32 SNDi_SetAlarmHandler(int idx, void (*cb)(void *), void *arg) {
    AlarmEntry *e = &alarmTable[idx];
    e->callback = cb;
    e->arg = arg;
    e->count++;
    return e->count;
}

// data: index in bits 0-7, count in bits 8-15; runs the callback only when that count is the entry's and one is set.
void SNDi_CallAlarmHandler(u32 data) {
    AlarmEntry *e = &alarmTable[data & 0xff];
    if (((int) data >> 8 & 0xff) != e->count) {
        return;
    }
    if (e->callback == NULL) {
        return;
    }
    e->callback(e->arg);
}
