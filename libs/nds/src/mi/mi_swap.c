#include <nitro/private/sdk.h>
// Atomic word swap (0x02007cd0), hand-written assembly.

// MI_SwapWord(value, addr): atomically exchanges the word at addr with value
// and returns the old word.
// Not compiled: swp (word swap), which the compiler never emits from C.
asm u32 MI_SwapWord(u32 value, vu32 *addr) {
    swp r0, r0, [r1]
    bx lr
}
