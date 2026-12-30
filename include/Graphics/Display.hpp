#pragma once

#include "types.h"

extern "C" void GX_SetGraphicsMode(u32 dispMode, u32 bgMode, u32 bg0_2d3d);
extern "C" void GXS_SetGraphicsMode(u32 mode);

extern "C" void WriteBG0Offset(s32 offset);

extern "C" void
GXx_SetMasterBrightness_(vu16 *reg,
                         int value); // master brightness of the engine whose DISPCNT block starts at reg - 0x6c
extern "C" void GXS_LoadBG0Scr(void *data, u32 offset, u32 size);
extern "C" void GXS_LoadBG0Char(void *data, u32 offset, u32 size);
extern "C" void GXS_BeginLoadBGExtPltt();
extern "C" void GXS_LoadBGExtPltt(void *data, u32 offset, u32 size);
extern "C" void GXS_EndLoadBGExtPltt();
