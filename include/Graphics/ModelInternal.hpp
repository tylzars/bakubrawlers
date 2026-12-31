#pragma once

#include "global.h"
#include "types.h"

#include <nitro/fx.h>
#include <nitro/mi.h>

#include "System/FileSystem.hpp"

// NNS G3d resource layouts used by the model helper classes (library data, declared by layout only).

// A texture block (NNSG3dResTex, "TEX0"): three info blocks for textures, 4x4 compressed textures and palettes.
struct NNSG3dResTex {
    /* 00 */ u32 mMagic;
    /* 04 */ u32 mSize;
    /* 08 */ u32 mTexHandle;
    /* 0c */ u16 mTexBlocks; // in units of 8 bytes
    /* 0e */ u16 mTexDictOfs;
    /* 10 */ u16 mTexState;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u32 mTexData;
    /* 18 */ u32 m4x4Handle;
    /* 1c */ u16 m4x4Blocks;
    /* 1e */ u16 m4x4DictOfs;
    /* 20 */ u16 m4x4State;
    /* 22 */ u16 mUnk_22;
    /* 24 */ u32 m4x4Data;
    /* 28 */ u32 m4x4IndexData;
    /* 2c */ u32 mPlttHandle;
    /* 30 */ u16 mPlttBlocks;
    /* 32 */ u16 mPlttState;
    /* 34 */ u16 mPlttNames;
    /* 36 */ u16 mUnk_36;
    /* 38 */ u32 mPlttData;
    /* 3c */
};

// Texture VRAM allocator hooks (NNS gfd function pointers).
extern u32 (*NNS_GfdDefaultFuncAllocTexVram)(u32 size, int is4x4, u32 opt);
extern int (*NNS_GfdDefaultFuncFreeTexVram)(u32 key);
extern u32 (*NNS_GfdDefaultFuncAllocPlttVram)(u32 size, int is4pltt, u32 opt);
extern int (*NNS_GfdDefaultFuncFreePlttVram)(u32 key);

extern "C" void DC_FlushRange(void *buffer, u32 size);
extern "C" void MIi_CpuCopy32(const void *src, void *dst, u32 size);

// A resource dictionary (NNSG3dResDict) as embedded in the model set block.
struct NNSG3dResDict {
    /* 00 */ u8 mRev;
    /* 01 */ u8 mCount;
    /* 02 */ u16 mByteSize;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mTableOfs;
};

// Model set block (NNSG3dResMdlSet, "MDL0").
struct NNSG3dResMdlSet {
    /* 00 */ u32 mMagic;
    /* 04 */ u32 mSize;
    /* 08 */ NNSG3dResDict mDict;
};

extern "C" NNSG3dResMdlSet *NNS_G3dGetMdlSet(void *file);
extern "C" void RemoveResTexFromMdlSet(NNSG3dResMdlSet *set);
extern "C" void ReleaseResFile(void *file);
extern "C" void SetupResFile(void *file);
extern "C" void ApplyResTexToMdlSet(NNSG3dResMdlSet *set, NNSG3dResTex *tex);

// Animation resource set (the dictionary count is at +9) and a running animation object.
struct NNSG3dResAnmSet {
    /* 00 */ u8 mUnk_00[9];
    /* 09 */ u8 mCount;
};
struct NNSG3dResAnm {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u16 mFrames;
};
struct NNSG3dAnmObj {
    /* 00 */ s32 mFrame;
    /* 04 */ u32 mWeight;
    /* 08 */ NNSG3dResAnm *mRes;
};

extern "C" NNSG3dResAnmSet *GetJntAnmSet(void *file);
extern "C" NNSG3dResAnmSet *GetVisAnmSet(void *file);
extern "C" NNSG3dResAnmSet *GetMatColAnmSet(void *file);
extern "C" NNSG3dResAnmSet *GetTexPatAnmSet(void *file);
extern "C" NNSG3dResAnmSet *GetTexSrtAnmSet(void *file);
extern "C" void EnableAnmObjID(NNSG3dAnmObj *obj, u32 id);
extern "C" void *GetFirstBlockEntryTarget(void *file, u32 index);
extern "C" u32 GetAnmObjSize(void *anm, void *model);
extern "C" void InitAnmObj(void *mem, void *anm, void *model, void *tex);

struct NNSG3dRenderObj {
    /* 00 */ u8 mUnk_00[0x2c];
    /* 2c */ void *mUserData;
};

// Render state passed to render callbacks.
struct NNSG3dRS {
    /* 00 */ u32 mSbcCommand;
    /* 04 */ NNSG3dRenderObj *mRenderObj;
    /* 08 */ u32 mFlags;
    /* 0c */ u8 mUnk_0c[0x24 - 0x0c];
    /* 24 */ void (*mCallback)(NNSG3dRS *); // slot[6] of the library state
    /* 28 */ u8 mUnk_28[0x92 - 0x28];
    /* 92 */ u8 mCallbackStage; // 3 = in the node command after the node is sent; no other value is tested
    /* 93 */ u8 mUnk_93[0xae - 0x93];
    // node index set by the node command (SBC opcode 6), which also sets mFlags & 0x10 before the callback runs, so
    // the game's mFlags & 0x10 tests always pass in this build
    /* ae */ u8 mNodeIndex;
};

extern "C" void InitRenderObj(void *renderObj, void *model);
extern "C" void AddAnmObjToRenderObj(void *renderObj, NNSG3dAnmObj *obj);
extern "C" void RemoveAnmObjFromRenderObj(void *renderObj, NNSG3dAnmObj *obj);
extern "C" void NNS_G3dRenderObjSetCallBack(void *renderObj, void (*callback)(NNSG3dRS *), u32 unused, u32 slot,
                                            u32 stage);
extern "C" void ClearRenderObjCallback(void *renderObj);
extern "C" void NNS_G3dGetCurrentMtx(MtxFx43 *mtx, void *vectorMtx);
extern "C" void FlushFifoCommandBuffer();
extern "C" BOOL G3X_GetBoxTestResult(s32 *result);
extern "C" void SetG3dGlbTrans(const VecFx32 *trans);
extern "C" void SetG3dGlbScale(const VecFx32 *scale);
extern "C" void FlushG3dGlb();
extern "C" void NNS_G3dDraw(void *renderObj);

extern "C" void VEC_NormalizeS16(s16 *in, s16 *out);
extern "C" void NNS_G3dGlbLightColor(u32 index, u32 color);
extern "C" void NNS_G3dGlbLightVector(u32 index, s32 x, s32 y, s32 z);

extern "C" void MTX_ApplyRotY43(MtxFx43 *mtx, u16 angle);
extern "C" void MTX_ApplyRotX43(MtxFx43 *mtx, u16 angle);
extern "C" void MTX_ApplyRotZ43(MtxFx43 *mtx, u16 angle);
extern "C" void MTX_SetTranslation43(MtxFx43 *mtx, VecFx32 *pos);
