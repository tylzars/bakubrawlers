// Boot-time card/ROM loader helpers in ITCM (OSi_DoBoot and OSi_CpuClear32 are hand assembly).
#include <nitro/internal.h>

extern char SDK_AUTOLOAD_DTCM_START[];
extern struct { vu16 state; u16 initialized; } resetState;   // os_reset.c
void DC_StoreAll(void);
void InvalidateEntireDataCache(void);
void IC_InvalidateAll(void);
void DC_WaitWriteBufferEmpty(void);
void OSi_DoBoot(void);
void OSi_CpuClear32(u32 v, u32 *dst, u32 size);
void ReadHeaderAndTwoRegionsFromCard(void);
void ReadCardBlocksToBuffer(u32 rom, void *dst, u32 size);

void WaitForResetThenReadCardAndBoot(void) {
    while (resetState.state == 0) {
    }
    *(vu16 *) 0x04000208 = 0;
    ReadHeaderAndTwoRegionsFromCard();
    OSi_DoBoot();
}

typedef struct {
    u32 arm9Rom, arm9Entry, arm9Ram, arm9Size;
    u32 arm7Rom, arm7Entry, arm7Ram, arm7Size;
} BootHdr;

// Not compiled: a register interface no C calling convention gives. It keeps r0 (the fill value) and r3 across its
// calls to OSi_CpuClear32, relying on that routine not touching them, uses r4 and r11 without saving them, and ends by
// loading r0-r10 in one ldmia from shared memory and jumping through ip with lr set to the same address; a C call passes
// at most r0-r3 in registers and sets lr to its own return address.
asm void OSi_DoBoot(void) {
    mov ip, #0x4000000
    str ip, [ip, #0x208]
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    add r1, r1, #0x3fc0
    add r1, r1, #0x3c
    mov r0, #0
    str r0, [r1]
    ldr r1, =0x4000180
L1:
    ldrh r0, [r1]
    and r0, r0, #0xf
    cmp r0, #1
    bne L1
    mov r0, #0x100
    strh r0, [r1]
    mov r0, #0
    ldr r3, =0x27ffd9c
    ldr r4, [r3]
    ldr r1, =0x27ffd80
    mov r2, #0x80
    bl OSi_CpuClear32
    str r4, [r3]
    ldr r1, =0x27fff80
    mov r2, #0x18
    bl OSi_CpuClear32
    ldr r1, =0x27fff98
    strh r0, [r1]
    ldr r1, =0x27fff9c
    mov r2, #0x64
    bl OSi_CpuClear32
    ldr r1, =0x4000180
L2:
    ldrh r0, [r1]
    and r0, r0, #0xf
    cmp r0, #1
    beq L2
    mov r0, #0
    strh r0, [r1]
    ldr r3, =0x27ffe00
    ldr ip, [r3, #0x24]
    mov lr, ip
    ldr r11, =0x27fff80
    ldmia r11, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10}
    mov r11, #0
    bx ip
}

// Not compiled: stores with `stmia r1!, {r0}` (one register, base written back), reached through a `blt` over a lone
// `b` that skips it. In this build's compiled code an ldm/stm writes back a base other than sp only in struct copies
// and fills, which carry the data in r0-r3 (r0-r1 for a fill) and never use r0 or r1 as the base. A plain
// `*dst++ = v` loop gives `str r0, [r1], #4` (with `bxge lr` or a conditional `strlt` at -O4). No compiled function
// in this build has a conditional branch over a lone `b` that nothing else reaches, and none of the forms tried
// produced one at any level from -O0 to -O4.
asm void OSi_CpuClear32(u32 v, u32 *dst, u32 size) {
    add ip, r1, r2
L1:
    cmp r1, ip
    blt L2
    b L3
L2:
    stmia r1!, {r0}
L3:
    blt L1
    bx lr
}

void ReadHeaderAndTwoRegionsFromCard(void) {
    u32 off = *(u32 *) 0x027ffc2c;
    BootHdr *h = (BootHdr *) 0x027ffe20;
    u32 a9Rom, a9Ram, a9Size, a7Rom, a7Ram, a7Size;
    u32 irq;
    if (off >= 0x8000) {
        ReadCardBlocksToBuffer(off, (void *) 0x027ffe00, 0x160);
    }
    a9Rom = h->arm9Rom;
    a9Ram = h->arm9Ram;
    a9Size = h->arm9Size;
    a7Rom = h->arm7Rom;
    a7Ram = h->arm7Ram;
    a7Size = h->arm7Size;
    irq = OS_DisableInterrupts();
    DC_StoreAll();
    InvalidateEntireDataCache();
    OS_RestoreInterrupts(irq);
    IC_InvalidateAll();
    DC_WaitWriteBufferEmpty();
    a9Rom += off;
    if (a9Rom < 0x8000) {
        u32 d = 0x8000 - a9Rom;
        a9Ram += d;
        a9Size -= d;
        a9Rom = 0x8000;
    }
    ReadCardBlocksToBuffer(a9Rom, (void *) a9Ram, a9Size);
    ReadCardBlocksToBuffer(a7Rom + off, (void *) a7Ram, a7Size);
}

void ReadCardBlocksToBuffer(u32 rom, void *dst, u32 size) {
    u32 ctl = (*(u32 *) 0x027ffe60 & ~0x07000000) | 0xa1000000;
    s32 pos = -(s32) (rom & 0x1ff);
    u32 st;
    u32 hi;
    while (*(vu32 *) 0x040001a4 & 0x80000000) {
    }
    *(vu8 *) 0x040001a1 = 0x80;
    rom += pos;
    if (pos >= (s32) size) {
        return;
    }
    hi = rom >> 8;
    do {
        *(vu8 *) 0x040001a8 = 0xb7;
        *(vu8 *) 0x040001a9 = rom >> 24;
        *(vu8 *) 0x040001aa = rom >> 16;
        *(vu8 *) 0x040001ab = hi;
        *(vu8 *) 0x040001ac = rom;
        *(vu8 *) 0x040001ad = 0;
        *(vu8 *) 0x040001ae = 0;
        *(vu8 *) 0x040001af = 0;
        *(vu32 *) 0x040001a4 = ctl;
        do {
            st = *(vu32 *) 0x040001a4;
            if (st & 0x800000) {
                u32 w = *(vu32 *) 0x04100010;
                if (pos >= 0 && pos < (s32) size) {
                    *(u32 *) ((u32) dst + pos) = w;
                }
                pos += 4;
            }
        } while (st & 0x80000000);
        hi += 2;
        rom += 0x200;
    } while (pos < (s32) size);
}
