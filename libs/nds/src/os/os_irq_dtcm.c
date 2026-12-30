#include <nitro/private/os_types.h>

extern void func_0200489c(void);
extern void RunIrqSlot0(void);
extern void RunIrqSlot1(void);
extern void RunIrqSlot2(void);
extern void RunIrqSlot3(void);
extern void RunIrqSlot4(void);
extern void RunIrqSlot5(void);
extern void RunIrqSlot6(void);
extern void RunIrqSlot7(void);

// Interrupt handler table at the start of data TCM, one entry per interrupt bit (0-21); the dispatcher in ITCM
// jumps through it and OS_SetIrqFunction fills it. The timer bits (3-6) start on the timer callback slots, the DMA
// bits (8-11) on the DMA callback slots, every other bit on the empty handler.
void (*OS_IRQTable[22])(void) = {
    func_0200489c, func_0200489c, func_0200489c, RunIrqSlot4,   RunIrqSlot5,   RunIrqSlot6,
    RunIrqSlot7,   func_0200489c, RunIrqSlot0,   RunIrqSlot1,   RunIrqSlot2,   RunIrqSlot3,
    func_0200489c, func_0200489c, func_0200489c, func_0200489c, func_0200489c, func_0200489c,
    func_0200489c, func_0200489c, func_0200489c, func_0200489c,
};

// Thread queue OS_WaitIrq sleeps on; the interrupt return path in ITCM wakes it.
OSThreadQueue OSi_IrqThreadQueue;
