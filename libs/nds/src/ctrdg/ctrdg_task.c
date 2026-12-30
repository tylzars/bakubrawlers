#include <nitro/private/ctrdg_dev.h>

typedef struct {
    void *work;
    u8 f04[0x24]; // a CTRDGTask; its byte 0x22 is cleared when a request is done
} CTRDGGlobal;

CTRDGGlobal data_020c1368;
// Stack of the cartridge thread.
u8 data_020c1390[0x400];

void CreateCtrdgTaskThread(CtrdgThread *p) {
    u32 e = OS_DisableInterrupts();
    if (data_020c1368.work == 0) {
        data_020c1368.work = p;
        func_020121ac(p->task);
        func_020121ac(data_020c1368.f04);
        p->busy = 0;
        OS_CreateThread(&p->thread, CtrdgTaskThread, p, data_020c1390 + 0x400, 0x400, 0x14);
        OS_WakeupThreadDirect(&p->thread);
    }
    OS_RestoreInterrupts(e);
}

void func_020121ac(void *p) {
    MI_CpuFill8(p, 0, 0x24);
}

void CtrdgTaskThread(void *arg) {
    u32 *w = arg;
    CTRDGTask t;
    u32 e;
    void (*cb)(CTRDGTask *);
    for (;;) {
        MI_CpuFill8(&t, 0, 0x24);
        e = OS_DisableInterrupts();
        while (((vu32 *) w)[0x30] == 0) {
            OS_SleepThread(0);
        }
        t = *(CTRDGTask *) w[0x30];
        OS_RestoreInterrupts(e);
        if (t.func) {
            t.result = ((u32(*)(CTRDGTask *)) t.func)(&t);
        }
        e = OS_DisableInterrupts();
        cb = t.cb;
        data_020c1368.f04[0x22] = 0;
        if (cb) {
            cb(&t);
        }
        if (data_020c1368.work == 0) {
            break;
        }
        w[0x30] = 0;
        OS_RestoreInterrupts(e);
    }
    OS_ExitThread();
}
