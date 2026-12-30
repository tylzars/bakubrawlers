#include "registers.h"
#include <nitro/private/os_types.h>

extern void OS_Halt(void);
extern OSIntrMode OS_EnableInterrupts(void);


void HaltUntilIrq(BOOL clear, u32 irqFlags) {
    OSIntrMode e = OS_DisableInterrupts();
    u16 ime = REG_IME;
    REG_IME = 1;
    if (clear) {
        OS_IRQ_CHECK_FLAGS &= ~irqFlags;
    }
    while ((irqFlags & OS_IRQ_CHECK_FLAGS) == 0) {
        OS_Halt();
        OS_EnableInterrupts();
        OS_DisableInterrupts();
    }
    OS_IRQ_CHECK_FLAGS &= ~irqFlags;
    (void) REG_IME;
    REG_IME = ime;
    OS_RestoreInterrupts(e);
}
