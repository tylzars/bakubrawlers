#include "types.h"
#include <nitro/mi.h>
extern void MIi_CheckAnotherAutoDMA(int dmaNo, u32 mode);
extern void MIi_CheckDma0SourceAddress(int dmaNo, u32 src, u32 size, u32 dir);
void MIi_CardDmaCopy32(int dmaNo, const void *src, void *dest, u32 size) {
    vu32 *dmaCntp;
    MIi_CheckAnotherAutoDMA(dmaNo, 0xffffffff);
    MIi_CheckDma0SourceAddress(dmaNo, (u32) src, size, 0x1000000);
    if (size == 0) {
        return;
    }
    dmaCntp = (vu32 *) (0x4000000 + (dmaNo * 3 + 2) * 4 + 0xb0);
    while (*dmaCntp & 0x80000000) {
    }
    MIi_DmaSetParams(dmaNo, src, dest, 0xaf000001);
}
