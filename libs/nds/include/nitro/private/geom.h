#pragma once
/* Matrix, division and geometry-engine functions of the SDK that the library units share. */

#include <nitro/fx_types.h>

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Identity43_(MtxFx43 *m);
void MTX_Concat43(const MtxFx43 *a, const MtxFx43 *b, MtxFx43 *ab);
void MTX_ScaleApply43(const MtxFx43 *src, MtxFx43 *dst, fx32 x, fx32 y, fx32 z);
int MTX_Inverse43(const MtxFx43 *src, MtxFx43 *dst);
void MTX_Concat44(const MtxFx44 *a, const MtxFx44 *b, MtxFx44 *ab);
void MTX_Copy43To44_(const MtxFx43 *src, MtxFx44 *dst);
void MTX_Copy44To43_(const MtxFx44 *src, MtxFx43 *dst);

fx32 FX_Div(fx32 num, fx32 den);
void FX_DivAsync(fx32 num, fx32 den);
fx32 FX_GetDivResult(void);
fx64 FX_InvFx64c(fx32 x);

// geometry engine (g3c, g3x, g3_fifo)
void G3_MultMtx33(const MtxFx33 *mtx);
void G3_MultMtx43(const MtxFx43 *mtx);
int G3X_GetClipMtx(MtxFx44 *dst);
int G3X_GetVectorMtx(MtxFx33 *dst);
void NNS_G3dGeBufferOP_N(u32 cmd, const void *params, u32 count);
void SendFifoCommandBlock(const void *data, u32 size);
void FlushFifoCommandBuffer(void);

#ifdef __cplusplus
}
#endif
