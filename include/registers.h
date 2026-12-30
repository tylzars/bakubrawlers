// Hardware I/O register addresses.
#pragma once

#include "types.h"

#define reg_GX_DISPCNT (*(vu32 *) 0x04000000)
#define reg_GX_VCOUNT (*(vu16 *) 0x04000006)
#define reg_G3X_DISP3DCNT (*(vu16 *) 0x04000060)
#define reg_GX_DISPCAPCNT (*(vu32 *) 0x04000064)
#define reg_MI_DMA0SAD (*(vu32 *) 0x040000b0)
#define reg_PAD_KEYINPUT (*(const vu16 *) 0x04000130)
#define reg_PXI_SUBPINTF (*(vu16 *) 0x04000180)
#define reg_PXI_SUBP_FIFO_CNT (*(vu16 *) 0x04000184)
#define reg_PXI_SEND_FIFO (*(vu32 *) 0x04000188)
#define reg_OS_IME (*(vu16 *) 0x04000208)
#define reg_OS_IF (*(vu32 *) 0x04000214)
#define reg_GX_VRAMCNT_A (*(vu8 *) 0x04000240)
#define reg_GX_VRAMCNT_B (*(vu8 *) 0x04000241)
#define reg_GX_VRAMCNT_C (*(vu8 *) 0x04000242)
#define reg_GX_VRAMCNT_D (*(vu8 *) 0x04000243)
#define reg_GX_VRAMCNT_E (*(vu8 *) 0x04000244)
#define reg_GX_VRAMCNT_G (*(vu8 *) 0x04000246)
#define reg_CP_DIVCNT (*(vu16 *) 0x04000280)
#define reg_CP_DIV_NUMER_L (*(vu32 *) 0x04000290)
#define reg_CP_DIV_NUMER_H (*(vu32 *) 0x04000294)
#define reg_CP_DIV_DENOM_L (*(vu32 *) 0x04000298)
#define reg_CP_DIV_DENOM_H (*(vu32 *) 0x0400029c)
#define reg_CP_DIV_RESULT_L (*(vu32 *) 0x040002a0)
#define reg_CP_DIV_RESULT_H (*(vu32 *) 0x040002a4)
#define reg_CP_SQRTCNT (*(vu16 *) 0x040002b0)
#define reg_CP_SQRT_RESULT (*(vu32 *) 0x040002b4)
#define reg_CP_SQRT_PARAM_L (*(vu32 *) 0x040002b8)
#define reg_CP_SQRT_PARAM_H (*(vu32 *) 0x040002bc)
#define reg_GX_POWCNT (*(vu16 *) 0x04000304)
#define reg_G3X_GXFIFO (*(vu32 *) 0x04000400)
#define reg_G3_MTX_MODE (*(vu32 *) 0x04000440)
#define reg_G3_MTX_STORE (*(vu32 *) 0x0400044c)
#define reg_G3_MTX_RESTORE (*(vu32 *) 0x04000450)
#define reg_G3_MTX_IDENTITY (*(vu32 *) 0x04000454)
#define reg_G3_SWAP_BUFFERS (*(vu32 *) 0x04000540)
#define reg_G3_VIEWPORT (*(vu32 *) 0x04000580)
#define reg_G3X_GXSTAT (*(vu32 *) 0x04000600)
#define reg_GXS_DB_DISPCNT (*(vu32 *) 0x04001000)
#define reg_PXI_RECV_FIFO (*(vu32 *) 0x04100000)
#define HW_BG_PLTT 0x05000000
#define HW_BG_VRAM 0x06000000
#define HW_DB_BG_VRAM 0x06200000
#define HW_LCDC_VRAM_A 0x06800000
#define HW_OAM 0x07000000

// 64-bit views of the divider and the square root unit
#define reg_CP_DIV_NUMER (*(s64 *) 0x04000290)
#define reg_CP_DIV_DENOM (*(s64 *) 0x04000298)
#define reg_CP_DIV_RESULT (*(s64 *) 0x040002a0)
#define reg_CP_SQRT_PARAM (*(s64 *) 0x040002b8)

// Buttons: the pad register, and the word the ARM7 keeps X, Y and the lid in
#define reg_PAD_KEYINPUT (*(vu16 *) 0x04000130)
#define PAD_KEY_EXT_SHARED (*(vu16 *) 0x027fffa8)

// Interrupts that have arrived, kept at the end of the data memory
#define OS_IRQ_CHECK_FLAGS (*(vu32 *) (HW_DTCM + 0x3ff8))
