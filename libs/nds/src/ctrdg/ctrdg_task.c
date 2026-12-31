#include <nitro/private/ctrdg_dev.h>

typedef struct {
    void *work;
    u8 mTask[0x24]; // a CTRDGTask; its byte 0x22 is cleared when a request is done
} CTRDGGlobal;

CTRDGGlobal gCtrdgGlobal;
// Stack of the cartridge thread.
u8 gExitState[0x400];

void CTRDGi_InitTaskThread(CtrdgThread *thread) {
    u32 e = OS_DisableInterrupts();
    if (gCtrdgGlobal.work == 0) {
        gCtrdgGlobal.work = thread;
        CTRDGi_InitTaskInfo(thread->task);
        CTRDGi_InitTaskInfo(gCtrdgGlobal.mTask);
        thread->busy = 0;
        OS_CreateThread(&thread->thread, CTRDGi_TaskThread, thread, gExitState + 0x400, 0x400, 0x14);
        OS_WakeupThreadDirect(&thread->thread);
    }
    OS_RestoreInterrupts(e);
}

void CTRDGi_InitTaskInfo(void *task) {
    MI_CpuFill8(task, 0, 0x24);
}

void CTRDGi_TaskThread(void *arg) {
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
        gCtrdgGlobal.mTask[0x22] = 0;
        if (cb) {
            cb(&t);
        }
        if (gCtrdgGlobal.work == 0) {
            break;
        }
        w[0x30] = 0;
        OS_RestoreInterrupts(e);
    }
    OS_ExitThread();
}
