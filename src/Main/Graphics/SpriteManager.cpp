#include "Graphics/Camera.hpp"
#include "Graphics/ModelInternal.hpp"
#include <nitro/fx.h>
#include "Graphics/Display.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FrameUpdate.hpp"
#include "Unknown/UnkFunctions.hpp"

#include <nitro/gx.h>
#include <nitro/mi.h>
#include "registers.h"

// SDK matrix helpers (ITCM / main).
void MTX_Identity22_(MtxFx22 *mtx);
extern "C" void MTX_Identity33_(MtxFx33 *mtx); // MTX_Identity33_
extern "C" void MTX_Identity43_(MtxFx43 *mtx); // MTX_Identity43_
extern "C" void MTX_Identity44_(MtxFx44 *mtx); // MTX_Identity44_

extern "C" u16 FX_Atan2Idx(fx32 x, fx32 y);                         // atan2 (16-bit angle)
extern "C" u16 FX_AsinIdx(fx32 y);                                 // asin (16-bit angle)
extern "C" void MTX_RotY33_(MtxFx33 *mtx, fx32 sin, fx32 cos);      // MTX_RotY33_
extern "C" void MTX_RotX33_(MtxFx33 *mtx, fx32 sin, fx32 cos);      // MTX_RotX33_
extern "C" void MTX_Concat33(MtxFx33 *a, MtxFx33 *b, MtxFx33 *out);  // MTX_Concat33
extern "C" void MTX_MultVec33(VecFx32 *v, MtxFx33 *m, VecFx32 *out);  // MTX_MultVec33

extern "C" s64 FX_DivFx64c(fx32 a, fx32 b); // 64-bit fixed-point division (32 fraction bits)
extern "C" fx32 FX_Modf(fx32 value, fx32 *integer); // splits into integer part and fraction

// MTX_Perspective
extern "C" void MTX_Perspective(fx32 sin, fx32 cos, fx32 aspect, fx32 nearPlane, fx32 farPlane, fx32 scale,
                                MtxFx44 *mtx);
// builds a perspective (frustum) matrix
extern "C" void MTX_Frustum(fx32 top, fx32 bottom, fx32 left, fx32 right, fx32 nearPlane, fx32 farPlane, fx32 scale,
                            MtxFx44 *mtx);
extern "C" void FlushFifoCommandBuffer();
extern MtxFx33 data_02211430; // G3dGlb base rotation

void UpdateSpriteFade();
void EndFrameCallback(void *arg);

// VRAM bank mapping and engine setup (NitroSDK GX_SetBankFor* and related).
extern "C" void GX_SetBankForBG(u32 banks);
extern "C" void GX_SetBankForTex(u32 banks);
extern "C" void GX_SetBankForOBJ(u32 banks);
extern "C" void GX_SetBankForBGExtPltt(u32 banks);
extern "C" void GX_SetBankForOBJExtPltt(u32 banks);
extern "C" void GX_SetBankForTexPltt(u32 banks);
extern "C" void GX_SetBankForLCDC(u32 banks);
extern "C" void GX_SetBankForSubBG(u32 banks);
extern "C" void GX_SetBankForSubOBJ(u32 banks);
extern "C" void GX_SetBankForSubBGExtPltt(u32 banks);
extern "C" void GX_SetBankForSubOBJExtPltt(u32 banks);
extern "C" void GX_ResetBankForBG();
extern "C" void GX_ResetBankForOBJ();
extern "C" void GX_ResetBankForBGExtPltt();
extern "C" void GX_ResetBankForOBJExtPltt();
extern "C" void GX_ResetBankForTex();
extern "C" void GX_ResetBankForTexPltt();
extern "C" void GX_ResetBankForSubBG();
extern "C" void GX_ResetBankForSubOBJ();
extern "C" void GX_ResetBankForLCDC();
extern "C" void func_02002dec();
extern "C" void func_02002e00();
extern "C" void GX_ResetBankForSubBGExtPltt();
extern "C" void GX_ResetBankForSubOBJExtPltt();
extern "C" void MI_DmaFill32(u32 dmaNo, void *dest, u32 data, u32 size);
s32 GetGameHeapHandle();
extern "C" void InitOSHeapAllocator(void *obj, u32 unk2, s32 heap);
extern "C" void SetupTexSlots(u32 unk1, u32 unk2);
extern "C" void SetupPlttLnkMan(u32 unk1, void *buffer, u32 size, u32 unk4);
extern "C" void ResetTexSlots();
extern "C" void SaveTexSlotRanges(TexSlotRanges *slot);
extern "C" void RestoreTexSlotRanges(TexSlotRanges *slot);
extern "C" void InitG3d();
extern "C" void G3X_InitMtxStack();
extern "C" void G3X_SetToonTable(const void *unk1);
extern "C" void G3X_SetEdgeColorTable(const void *unk1);
extern "C" void G3X_SetClearColor(int rgb, int alpha, int depth, int polygonId, BOOL fog); // G3X_SetClearColor
extern "C" void G3_Shininess(const void *unk1);

struct UnkStruct_020c2acc {
    u32 mAttr;
    u16 mPos;
};
static u8 sBuffer_0220e900[0x800] __attribute__((aligned(32)));

#define REG_G3_DISP3DCNT (reg_G3X_DISP3DCNT)
#define REG_G3_SWAP_BUFFERS (reg_G3_SWAP_BUFFERS)

extern const u32 gPlttLnkBufferSize = 0x800;
extern const u16 gEdgeColorTable[8] = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};
extern const u16 gToonTable[32] = {
    0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6,
    0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x5ad6, 0x7fff, 0x7fff, 0x7fff,
    0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff,
};
extern const u8 gShininessTable[128] __attribute__((aligned(32))) = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x10, 0x12, 0x15, 0x17, 0x1a,
    0x1c, 0x1f, 0x21, 0x24, 0x26, 0x29, 0x2b, 0x2e, 0x30, 0x33, 0x37, 0x3a, 0x3e, 0x41, 0x45, 0x48, 0x4b, 0x4f, 0x52,
    0x56, 0x59, 0x5c, 0x60, 0x63, 0x67, 0x6a, 0x6e, 0x72, 0x76, 0x7a, 0x7e, 0x82, 0x86, 0x8a, 0x8f, 0x93, 0x97, 0x9b,
    0x9f, 0xa3, 0xa7, 0xab, 0xaf, 0xb3, 0xb8, 0xbc, 0xc0, 0xc5, 0xc9, 0xce, 0xd2, 0xd6, 0xdb, 0xdf, 0xe3, 0xe6, 0xea,
    0xee, 0xf1, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};

#define INT_TO_FX(n) ((fx32) ((n) > 0 ? (float) ((n) << 12) + 0.5f : (float) ((n) << 12) - 0.5f))

static inline fx32 SinIdx(int idx) {
    return FX_SinCosTable_[(idx >> 4) * 2];
}
static inline fx32 CosIdx(int idx) {
    return FX_SinCosTable_[(idx >> 4) * 2 + 1];
}

extern "C" fx32 FX_Div(fx32 a, fx32 b); // FX_Div

// UpdateSpriteFade, CameraManager::UpdateMode, then FlushOam of both screens.
void EndFrameCallback(void *arg) {
    SpriteManager *self = (SpriteManager *) arg;
    UpdateSpriteFade();
    CameraManager::Get().UpdateMode();
    self->mScreens[0].FlushOam();
    self->mScreens[1].FlushOam();
}

void SpriteManager::EndFrame() {
    DC_FlushRange(&mScreens[0], 0x400);
    DC_FlushRange(&mScreens[1], 0x400);
    CameraManager::Get().SwapBuffers();
    QueueFrameCallback(EndFrameCallback, this);
}

void SpriteManager::Init() {
    mScreens[0].SetBgIndex(0);
    mScreens[1].SetBgIndex(1);
    for (u8 i = 0; i < 8; i++) {
        mSlotUsed[i] = 0;
    }
}

void SpriteManager::func_02026d90() {
    switch (mMode) {
        case 3:
        case 5:
        case 6:
        case 7:
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            break;
        case 9:
            GX_SetBankForBG(2);
            break;
    }
}

#define SET_POWCNT(extra) (reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | (extra) | 0x200)

void SpriteManager::SetupMode(u32 unk1, u32 mode) {
    InitOSHeapAllocator((u8 *) this + 0x814, 0, GetGameHeapHandle());
    ResetVram(unk1 & 0xff);
    mMode = mode;
    switch (mode) {
        case 1:
            GX_SetBankForBG(1);
            GX_SetBankForOBJ(2);
            GX_SetBankForBGExtPltt(0x10);
            GX_SetBankForOBJExtPltt(0x20);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(3);
            mScreens[1].SetObjVramMode(3);
            SET_POWCNT(2);
            break;
        case 2:
            GX_SetBankForBG(3);
            GX_SetBankForOBJ(0x10);
            GX_SetBankForBGExtPltt(0x40);
            GX_SetBankForOBJExtPltt(0x20);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(3);
            mScreens[1].SetObjVramMode(3);
            SET_POWCNT(2);
            break;
        case 3:
            GX_SetBankForTex(1);
            GX_SetBankForTexPltt(0x10);
            GX_SetBankForBG(2);
            GX_SetBankForOBJ(0x20);
            GX_SetBankForBGExtPltt(0x40);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(3);
            mScreens[1].SetObjVramMode(8);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(1, 0x10000);
            break;
        case 4:
            GX_SetBankForTex(1);
            GX_SetBankForTexPltt(0x10);
            GX_SetBankForOBJ(2);
            GX_SetBankForOBJExtPltt(0x20);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(1);
            mScreens[1].SetObjVramMode(8);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(1, 0x10000);
            break;
        case 5:
            GX_SetBankForTex(3);
            GX_SetBankForTexPltt(0x10);
            GX_SetBankForOBJ(0x20);
            GX_SetBankForOBJExtPltt(0x40);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(1);
            mScreens[1].SetObjVramMode(8);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(2, 0x10000);
            break;
        case 6:
            GX_SetBankForTex(3);
            GX_SetBankForTexPltt(0x60);
            GX_SetBankForOBJ(0x10);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(2);
            mScreens[1].SetObjVramMode(8);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(2, 0x8000);
            break;
        case 7:
            GX_SetBankForTex(3);
            GX_SetBankForTexPltt(0x10);
            GX_SetBankForOBJ(0x60);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(8);
            GX_SetBankForSubBGExtPltt(0x80);
            GX_SetBankForSubOBJExtPltt(0x100);
            mScreens[0].SetObjVramMode(1);
            mScreens[1].SetObjVramMode(3);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(2, 0x10000);
            break;
        case 8:
            GX_SetBankForTex(3);
            GX_SetBankForTexPltt(0x40);
            GX_SetBankForBG(8);
            GX_SetBankForBGExtPltt(0x20);
            GX_SetBankForOBJ(0x10);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubBGExtPltt(0x80);
            mScreens[0].SetObjVramMode(3);
            mScreens[1].SetObjVramMode(3);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(2, 0x4000);
            break;
        case 9:
            GX_SetBankForTex(1);
            GX_SetBankForTexPltt(0x10);
            GX_SetBankForBG(2);
            GX_SetBankForOBJ(0x20);
            GX_SetBankForBGExtPltt(0x40);
            GX_SetBankForSubBG(4);
            GX_SetBankForSubOBJ(0x100);
            GX_SetBankForSubBGExtPltt(0x80);
            mScreens[0].SetObjVramMode(1);
            mScreens[1].SetObjVramMode(3);
            SET_POWCNT(0xe);
            Init3D();
            SetupTexAndPltt(1, 0x10000);
            break;
    }
}

void SpriteManager::ResetVram(u32 unk1) {
    if (unk1 != 1) {
        return;
    }
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForSubBG();
    func_02002dec();
    func_02002e00();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_ResetBankForSubOBJ();
    GX_SetBankForLCDC(0x1ff);
    MI_DmaFill32(3, (void *) HW_LCDC_VRAM_A, 0, 0xa4000);
    MIi_CpuClear16(0xc0, (void *) HW_OAM, 0x800);
    MI_DmaFill32(3, (void *) HW_BG_PLTT, 0, 0x800);
    GX_ResetBankForLCDC();
}

void SpriteManager::SetupTexAndPltt(u32 unk1, u32 unk2) {
    SetupTexSlots(unk1, 1);
    SetupPlttLnkMan(unk2, sBuffer_0220e900, 0x800, 1);
}

void SpriteManager::ResetSlots() {
    ResetTexSlots();
    for (u8 i = 0; i < 8; i++) {
        mSlotUsed[i] = 0;
    }
}

void SpriteManager::Init3D() {
    InitG3d();
    G3X_InitMtxStack();
    REG_G3_DISP3DCNT = REG_G3_DISP3DCNT & 0xffffcffd;
    G3X_SetToonTable(gToonTable);
    REG_G3_DISP3DCNT = (REG_G3_DISP3DCNT & ~0x3000) | 0x10;
    REG_G3_DISP3DCNT = REG_G3_DISP3DCNT & 0xcffb;
    REG_G3_DISP3DCNT = (REG_G3_DISP3DCNT & ~0x3000) | 0x8;
    reg_G3_VIEWPORT = 0xbfff0000;
    reg_G3_SWAP_BUFFERS = 3;
    REG_G3_DISP3DCNT = (REG_G3_DISP3DCNT & ~0x3000) | 0x20;
    G3X_SetEdgeColorTable(gEdgeColorTable);
    G3X_SetClearColor(0x7fff, 0, 0x7fff, 0x3f, 0);
    G3_Shininess(gShininessTable);
}

void SpriteManager::SaveSlot(s32 index) {
    if (index >= 8) {
        return;
    }
    SaveTexSlotRanges(&mSlots[index]);
    mSlotUsed[index] = 1;
}

void SpriteManager::RestoreSlot(s32 index) {
    if (mSlotUsed[index] == 0) {
        return;
    }
    RestoreTexSlotRanges(&mSlots[index]);
}

void SpriteManager::ClearSlotUsed(s32 index) {
    mSlotUsed[index] = 0;
}

void SpriteManager::SetSlot(s32 index, const TexSlotRanges *src) {
    if (src == NULL) {
        return;
    }
    mSlotUsed[index] = 1;
    mSlots[index] = *src;
}
