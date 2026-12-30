// Interrupt handler table: setting and reading handlers, the DMA/timer callback entries.

#include "registers.h"
#include <nitro/private/os_types.h>
#include <nitro/mi.h>


// One callback slot: function, "stay enabled" flag, argument.
typedef struct {
    void (*fn)(void *);
    u32 keep;
    void *arg;
} IrqSlot;

extern IrqSlot OSi_IrqCallbackInfo[8];   // DMA slots 0-3, timer slots 4-7
extern IrqSlot gTimerIrqCallbackInfo[4];   // timer slots (same storage as OSi_IrqCallbackInfo[4..7])
extern u16 OSi_IrqCallbackInfoIndex[8];       // slot number -> interrupt bit index
extern OSThreadQueue OSi_IrqThreadQueue;

u16 OSi_IrqCallbackInfoIndex[8] = {8, 9, 0xa, 0xb, 3, 4, 5, 6};

// GX_SendFifo48B: copies 12 words from src, three at a time, to the same
// destination address dst (nothing advances dst).
// Not compiled: `ldmia r0!, {r2, r3, ip}` (base written back, data outside r0-r3). In this build's compiled code an
// ldm/stm writes back a base other than sp only in struct copies and fills, which carry the data in r0-r3 (r0-r1 for
// a fill) and never use r0 or r1 as the base. A 12-byte struct copy carries its words in r0-r2 from a base moved off
// r0 and steps on with `add` (no writeback); word-by-word copies stay separate `ldr`/`str`.
// clang-format off
asm void GX_SendFifo48B(const void *src, volatile void *dst) {
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    bx lr
}
// clang-format on

// MI_Send128B: copies 32 words from src, eight at a time, to the single
// destination address dst (nothing advances dst).
// Not compiled: `ldmia r0!, {r2-r8, ip}` (eight registers, base written back), and it saves {r4-r8} without lr and
// returns with `bx lr`. Compiled struct copies move four words at a time through r0-r3 (the 32-byte form here pushed
// {r3-r7, lr}), and every compiled ARM function in this build that saves any of r4-r11 pushes lr with them and,
// unless it is variadic, returns by popping pc.
// clang-format off
asm void MI_Send128B(const void *src, volatile void *dst) {
    stmfd sp!, {r4, r5, r6, r7, r8}
    ldmia r0!, {r2, r3, r4, r5, r6, r7, r8, ip}
    stmia r1, {r2, r3, r4, r5, r6, r7, r8, ip}
    ldmia r0!, {r2, r3, r4, r5, r6, r7, r8, ip}
    stmia r1, {r2, r3, r4, r5, r6, r7, r8, ip}
    ldmia r0!, {r2, r3, r4, r5, r6, r7, r8, ip}
    stmia r1, {r2, r3, r4, r5, r6, r7, r8, ip}
    ldmia r0!, {r2, r3, r4, r5, r6, r7, r8, ip}
    stmia r1, {r2, r3, r4, r5, r6, r7, r8, ip}
    ldmfd sp!, {r4, r5, r6, r7, r8}
    bx lr
}
// clang-format on

// OS_WaitIrq(clear, mask): optionally clears 'mask' in the interrupt-check
// word, then sleeps on a thread queue until any bit of mask is set there.
void OS_WaitIrq(BOOL clear, u32 mask) {
    OSIntrMode e = OS_DisableInterrupts();
    if (clear) {
        OS_IRQ_CHECK_FLAGS &= ~mask;
    }
    OS_RestoreInterrupts(e);
    while ((mask & OS_IRQ_CHECK_FLAGS) == 0) {
        OS_SleepThread(&OSi_IrqThreadQueue);
    }
}

// OS_IrqDummy: empty.
void OS_IrqDummy(void) {}

// OSi_IrqCallback(n): common interrupt trampoline for slot n. Takes the slot's
// callback and clears it, calls the callback with its argument, then marks the
// slot's interrupt bit in the check word, and masks the interrupt again unless
// the slot is flagged to stay enabled.
void OSi_IrqCallback(int index) {
    u32 bit = 1 << OSi_IrqCallbackInfoIndex[index];
    void (*fn)(void *) = OSi_IrqCallbackInfo[index].fn;
    OSi_IrqCallbackInfo[index].fn = 0;
    if (fn != 0) {
        fn(OSi_IrqCallbackInfo[index].arg);
    }
    OS_IRQ_CHECK_FLAGS |= bit;
    if (OSi_IrqCallbackInfo[index].keep == 0) {
        OS_DisableIrqMask(bit);
    }
}

// RunIrqSlot0..7: nothing in the code calls them by name; their addresses sit in the DTCM word table
// (slots 4-7 at +0x0c..+0x18, 0-3 at +0x20..+0x2c; the other words point at OS_IrqDummy).
void RunIrqSlot0(void) {
    OSi_IrqCallback(0);
}
void OSi_IrqDma1(void) {
    OSi_IrqCallback(1);
}
void OSi_IrqDma2(void) {
    OSi_IrqCallback(2);
}
void OSi_IrqDma3(void) {
    OSi_IrqCallback(3);
}
void OSi_IrqTimer0(void) {
    OSi_IrqCallback(4);
}
void OSi_IrqTimer1(void) {
    OSi_IrqCallback(5);
}
void OSi_IrqTimer2(void) {
    OSi_IrqCallback(6);
}
void OSi_IrqTimer3(void) {
    OSi_IrqCallback(7);
}

// OS_InitIrqTable: zeroes two words of the block at OSi_IrqThreadQueue.
void OS_InitIrqTable(void) {
    OSi_IrqThreadQueue.tail = NULL;
    OSi_IrqThreadQueue.head = NULL;
}

// OS_SetIrqFunction(mask, fn): for each interrupt bit set in mask (0..21),
// installs fn: bits 3-6 and 8-11 go to the callback slots (with keep=1,
// arg=0), every other bit goes into the handler table at the fast-memory base.
void OS_SetIrqFunction(u32 mask, void (*fn)(void)) {
    int i;
    IrqSlot *s;
    for (i = 0; i < 22; i++, mask >>= 1) {
        if (mask & 1) {
            s = 0;
            if (i >= 8 && i <= 11) {
                s = &OSi_IrqCallbackInfo[i - 8];
            } else if (i >= 3 && i <= 6) {
                s = &OSi_IrqCallbackInfo[i + 1];
            } else {
                ((void (**)(void)) SDK_AUTOLOAD_DTCM_START)[i] = fn;
            }
            if (s != 0) {
                s->fn = (void (*)(void *)) fn;
                s->arg = 0;
                s->keep = 1;
            }
        }
    }
}

// OS_GetIrqFunction(mask): returns the handler for the lowest interrupt bit set
// in mask (looked up in the slot array for bits 3-6 and 8-11, else in the
// handler table), or 0 if no bit below 22 is set.
void *OS_GetIrqFunction(u32 mask) {
    int i;
    void (**p)(void) = (void (**)(void)) HW_DTCM;
    for (i = 0; i < 22; i++, mask >>= 1, p++) {
        if (mask & 1) {
            if (i >= 8 && i <= 11) {
                return (void *) OSi_IrqCallbackInfo[i - 8].fn;
            }
            if (i >= 3 && i <= 6) {
                return (void *) OSi_IrqCallbackInfo[i + 1].fn;
            }
            return (void *) *p;
        }
    }
    return 0;
}

// OSi_EnterDmaCallback(n, fn, arg): fills DMA slot n (fn, arg), enables the
// DMA-n interrupt, and records in keep whether it was already enabled.
void OSi_EnterDmaCallback(int dmaNo, void (*callback)(void *), void *arg) {
    u32 bit = 1 << (dmaNo + 8);
    OSi_IrqCallbackInfo[dmaNo].fn = callback;
    OSi_IrqCallbackInfo[dmaNo].arg = arg;
    OSi_IrqCallbackInfo[dmaNo].keep = OS_EnableIrqMask(bit) & bit;
}

// OSi_EnterTimerCallback(n, fn, arg): fills timer slot n, enables the timer-n
// interrupt, and marks the slot to stay enabled.
void OSi_EnterTimerCallback(int timerNo, void (*callback)(void *), void *arg) {
    gTimerIrqCallbackInfo[timerNo].fn = callback;
    gTimerIrqCallbackInfo[timerNo].arg = arg;
    OS_EnableIrqMask(1 << (timerNo + 3));
    gTimerIrqCallbackInfo[timerNo].keep = 1;
}

IrqSlot OSi_IrqCallbackInfo[8];
