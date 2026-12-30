#pragma once
// Declarations shared by the SDK library units in libs/nds/src that the public headers don't have yet.
#include "types.h"
#include <nitro/gx.h>
#include <nitro/mi.h>
#include <nitro/private/sdk.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REG_VRAMCNT(n) ((vu8 *) (0x04000240 + (n)))
#define reg_GX_VRAMCNT_A (*(vu8 *) 0x04000240)
#define reg_GX_VRAMCNT_B (*(vu8 *) 0x04000241)
#define reg_GX_VRAMCNT_C (*(vu8 *) 0x04000242)
#define reg_GX_VRAMCNT_D (*(vu8 *) 0x04000243)
#define reg_GX_VRAMCNT_E (*(vu8 *) 0x04000244)
#define reg_GX_VRAMCNT_F (*(vu8 *) 0x04000245)
#define reg_GX_VRAMCNT_G (*(vu8 *) 0x04000246)
#define reg_GX_VRAMCNT_H (*(vu8 *) 0x04000248)
#define reg_GX_VRAMCNT_I (*(vu8 *) 0x04000249)
#define reg_GXS_DISPCNT (*(vu32 *) 0x04001000)
#define reg_GX_DISPCNT_ (*(vu32 *) 0x04000000)

extern u16 data_020bdc08[]; // VRAM bank assignment state: [0] unassigned banks, then one mask per use
extern u16 data_020bdc04[];
extern u16 data_020bdc06[];

extern s32 data_020a4f24; // GX DMA channel, -1 when unused
void func_02001fb8(int banks);
void GX_InitGXState(void);
u32 GX_DisableBankForBGExtPltt(void);
u32 GX_DisableBankForOBJExtPltt(void);
u32 GX_DisableBankForSubBGExtPltt(void);
u32 GX_DisableBankForSubOBJExtPltt(void);
u32 GX_DisableBankForTex(void);
u32 GX_DisableBankForTexPltt(void);
void ClearMatchingOwnerEntries(u16 banks, u16 prev);

#define HW_BG_VRAM 0x06000000
#define HW_DB_BG_VRAM 0x06200000
#define reg_GX_DISPSTAT (*(vu16 *) 0x04000004)
#define reg_GX_DISP3DCNT (*(vu16 *) 0x04000060)
#define reg_G3X_GXFIFO (*(vu32 *) 0x04000400)
#define reg_G3X_GXSTAT (*(vu32 *) 0x04000600)
#define reg_G3X_END_VTXS (*(vu32 *) 0x04000504)
#define reg_G3X_CLEAR_COLOR (*(vu32 *) 0x04000350)
void G3X_ClearFifo(void);
void G3X_InitMtxStack(void);
void G3X_InitTable(void);
#define reg_G3X_MTX_MODE (*(vu32 *) 0x04000440)
#define reg_G3X_MTX_POP (*(vu32 *) 0x04000448)
#define reg_G3X_MTX_IDENTITY (*(vu32 *) 0x04000454)
int G3X_GetMtxStackLevelPV(u32 *level);
int G3X_GetMtxStackLevelPJ(u32 *level);
void MIi_CpuCopy16(const void *src, void *dst, u32 size);
void MIi_CpuCopy32(const void *src, void *dst, u32 size);
void GX_SetBankForBGExtPltt(int); void GX_SetBankForOBJExtPltt(int); void GX_SetBankForSubBGExtPltt(int); void GX_SetBankForSubOBJExtPltt(int); void GX_SetBankForTex(int); void GX_SetBankForTexPltt(int);

#ifdef __cplusplus
}
#endif
