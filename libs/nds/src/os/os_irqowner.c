#include <nitro/private/os_types.h>

extern u32 OS_CountLeadingZeros(u32 x);   // (asm)

// bitmask: u16 table
static u32 irqOwnerMask;
static u16 OSi_vramLockId[9];

void OSi_InitVramExclusive(void) {
    int i;
    irqOwnerMask = 0;
    for (i = 0; i < 9; i++) {
        OSi_vramLockId[i] = 0;
    }
}

// Clears the entries of mask whose stored id equals tag, and their mask bits. Only OSi_InitVramExclusive (0) and this
// function write irqOwnerMask, so in this build nothing is ever cleared.
void OSi_UnlockVram(u16 mask, u16 tag) {
    u32 bits;
    int i;
    OSIntrMode e = OS_DisableInterrupts();
    bits = mask & irqOwnerMask & 0x1ff;
    while (1) {
        i = 31 - OS_CountLeadingZeros(bits);
        if (i < 0) {
            break;
        }
        {
            u32 clr = ~(1 << i);
            bits &= clr;
            if (tag == OSi_vramLockId[i]) {
                OSi_vramLockId[i] = 0;
                irqOwnerMask &= clr;
            }
        }
    }
    OS_RestoreInterrupts(e);
}
