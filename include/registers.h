// Hardware I/O register addresses.
#pragma once

#include "types.h"

#define reg_GX_DISPCNT (*(vu32 *) 0x04000000)
#define reg_GX_VCOUNT (*(vu16 *) 0x04000006)
#define reg_G3X_DISP3DCNT (*(vu16 *) 0x04000060)
#define reg_GX_DISPCAPCNT (*(vu32 *) 0x04000064)
#define reg_OS_IME (*(vu16 *) 0x04000208)
#define reg_OS_IF (*(vu32 *) 0x04000214)
#define reg_GX_VRAMCNT_A (*(vu8 *) 0x04000240)
#define reg_GX_VRAMCNT_B (*(vu8 *) 0x04000241)
#define reg_GX_VRAMCNT_C (*(vu8 *) 0x04000242)
#define reg_GX_VRAMCNT_D (*(vu8 *) 0x04000243)
#define reg_GX_VRAMCNT_E (*(vu8 *) 0x04000244)
#define reg_GX_VRAMCNT_G (*(vu8 *) 0x04000246)
#define reg_GX_POWCNT (*(vu16 *) 0x04000304)
#define reg_G3X_GXFIFO (*(vu32 *) 0x04000400)
#define reg_G3_MTX_MODE (*(vu32 *) 0x04000440)
#define reg_G3_MTX_STORE (*(vu32 *) 0x0400044c)
#define reg_G3_MTX_RESTORE (*(vu32 *) 0x04000450)
#define reg_G3_MTX_IDENTITY (*(vu32 *) 0x04000454)
#define reg_G3_SWAP_BUFFERS (*(vu32 *) 0x04000540)
#define reg_G3_VIEWPORT (*(vu32 *) 0x04000580)
#define reg_GXS_DB_DISPCNT (*(vu32 *) 0x04001000)
#define HW_BG_PLTT 0x05000000
#define HW_LCDC_VRAM_A 0x06800000
#define HW_OAM 0x07000000

// Interrupts that have arrived, kept at the end of the data memory.
#define OS_IRQ_CHECK_FLAGS (*(vu32 *) (HW_DTCM + 0x3ff8))
