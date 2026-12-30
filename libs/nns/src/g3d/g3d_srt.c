// NitroSystem G3d: texture SRT matrix builders (the "rotate about centre" family) and node matrix cache.

#include <nnsys/private/nns_g3d.h>
#define U32(p, o) (*(u32 *) ((u8 *) (p) + (o)))
#define P32(p, o) (*(s32 *) ((u8 *) (p) + (o)))
#define PS16(p, o) (*(s16 *) ((u8 *) (p) + (o)))
#define PU16(p, o) (*(u16 *) ((u8 *) (p) + (o)))
extern void NNS_G3dGeBufferOP_N(u32 cmd, const void *params, u32 count);   // geometry command
extern s32 FX_DivAsync(s32 a, s32 b);
extern s32 FX_GetDivResult();
extern void MIi_CpuCopy32(const void *src, void *dst, u32 size);
static inline s32 FxMul(s32 a, s32 b) {
    return (s32) (((long long) a * b) >> 12);
}

typedef struct {
    u32 cmd;
    u32 mode;
    s32 m[12];
    u32 mode2;
} GeBuf;
typedef struct {
    u32 cmd;
    u32 mode;
    s32 m[16];
    u32 mode2;
} GeBuf4;

// Node matrix cache owned by the G3d state (pointer at NNS_G3dRS, bit set at +0xc4 (Rs::nodeCacheBits),
// 6-word records).
typedef struct {
    u32 pad[0x31];
    u32 bits[1];
} NodeCache;
extern NodeCache *NNS_G3dRS;
extern s32 gScaleCache[][6];

void NNSi_G3dGetJointScaleSi3d(u32 *jointResult, s32 *scale, u8 *idx,
                               u32 flags) {   // combine a node translation with the cached parent
    u32 a = idx[1];
    u32 b = idx[2];
    if (flags & 4) {
        jointResult[0] |= 1;
        if (NNS_G3dRS->bits[b >> 5] & (1 << (b & 0x1f))) {
            NNS_G3dRS->bits[a >> 5] |= 1 << (a & 0x1f);
            jointResult[0] |= 0x18;
            return;
        }
        MIi_CpuCopy32(gScaleCache[b], gScaleCache[a], 0x18);
        MIi_CpuCopy32(gScaleCache[b], &jointResult[4], 0x18);
        return;
    }
    jointResult[1] = scale[0];
    jointResult[2] = scale[1];
    jointResult[3] = scale[2];
    if (NNS_G3dRS->bits[b >> 5] & (1 << (b & 0x1f))) {
        MIi_CpuCopy32(scale, gScaleCache[a], 0x18);
        NNS_G3dRS->bits[a >> 5] &= ~(1 << (a & 0x1f));
        jointResult[0] |= 0x18;
        return;
    }
    NNS_G3dRS->bits[a >> 5] &= ~(1 << (a & 0x1f));
    gScaleCache[a][0] = FxMul(scale[0], gScaleCache[b][0]);
    gScaleCache[a][1] = FxMul(scale[1], gScaleCache[b][1]);
    gScaleCache[a][2] = FxMul(scale[2], gScaleCache[b][2]);
    gScaleCache[a][3] = FxMul(scale[3], gScaleCache[b][3]);
    gScaleCache[a][4] = FxMul(scale[4], gScaleCache[b][4]);
    gScaleCache[a][5] = FxMul(scale[5], gScaleCache[b][5]);
    MIi_CpuCopy32(gScaleCache[b], &jointResult[4], 0x18);
}
void NNSi_G3dSendTexSRTSi3d(u32 *mm) {   // load the texture matrix (translation form)
    GeBuf geBuf;

    if (mm[0] & 8) {
        geBuf.cmd = 0x101710;
    } else {
        geBuf.cmd = 0x101910;
    }
    geBuf.mode = 3;
    geBuf.m[11] = 0;
    geBuf.m[8] = 0;
    geBuf.m[7] = 0;
    geBuf.m[6] = 0;
    geBuf.m[5] = 0;
    geBuf.m[3] = 0;
    geBuf.m[2] = 0;
    geBuf.m[1] = 0;
    geBuf.mode2 = 2;
    if (mm[0] & 4) {
        geBuf.m[9] = 0;
        geBuf.m[10] = 0;
        if (mm[0] & 1) {
            geBuf.m[0] = 0x1000;
            geBuf.m[4] = 0x1000;
        } else {
            geBuf.m[0] = mm[6];
            geBuf.m[4] = mm[7];
        }
    } else if (mm[0] & 1) {
        geBuf.m[9] = -(P32(mm, 0x24) << 4) * PU16(mm, 0x2c);
        geBuf.m[10] = -(P32(mm, 0x28) << 4) * PU16(mm, 0x2e);
        geBuf.m[0] = 0x1000;
        geBuf.m[4] = 0x1000;
    } else {
        geBuf.m[9] = -(s32) (((long long) P32(mm, 0x18) * P32(mm, 0x24)) >> 8) * PU16(mm, 0x2c);
        geBuf.m[10] = -(s32) (((long long) P32(mm, 0x1c) * P32(mm, 0x28)) >> 8) * PU16(mm, 0x2e);
        geBuf.m[0] = mm[6];
        geBuf.m[4] = mm[7];
    }
    if (mm[12] != 0x1000) {
        geBuf.m[0] = FxMul(mm[12], geBuf.m[0]);
        geBuf.m[9] = FxMul(mm[12], geBuf.m[9]);
    }
    if (mm[13] != 0x1000) {
        geBuf.m[4] = FxMul(mm[13], geBuf.m[4]);
        geBuf.m[10] = FxMul(mm[13], geBuf.m[10]);
    }
    {
        u32 *b = (u32 *) &geBuf;
        NNS_G3dGeBufferOP_N(geBuf.cmd, b + 1, 14);
    }
}

#define W16 PU16(matResult, 0x2c)
#define H16 PU16(matResult, 0x2e)
void FillTexMtxNoResetScaleRotateTranslate(s32 *out,
                                           u8 *matResult) {   // scale, rotate and translate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 c = PS16(matResult, 0x22);
    s32 sS = P32(matResult, 0x18);
    s32 s = PS16(matResult, 0x20);
    s32 sT = P32(matResult, 0x1c);
    s32 r7 = FxMul(sS, c);
    s32 r6 = FxMul(sS, s);
    s32 r5 = FxMul(sT, c);
    s32 r4 = FxMul(sT, s);
    s32 a, b;
    out[0] = r7;
    out[5] = r5;
    out[1] = (r4 * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = (-(s32) W16 << 11) - P32(matResult, 0x24) * W16;
    a = P32(matResult, 0x28) * H16 + (-(s32) H16 << 11);
    out[12] = (s32) ((((long long) r7 * b) - ((long long) r6 * a)) >> 8) + (W16 << 15);
    out[13] = (s32) ((((long long) r4 * b) + ((long long) r5 * a)) >> 8) + (H16 << 15);
    out[4] = (-r6 * FX_GetDivResult()) >> 12;
}
void FillTexMtxNoResetRotateTranslate(s32 *out, u8 *matResult) {   // rotate and translate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 a, b;
    out[0] = PS16(matResult, 0x22);
    out[5] = PS16(matResult, 0x22);
    out[1] = (PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = (-(s32) W16 << 11) - P32(matResult, 0x24) * W16;
    a = P32(matResult, 0x28) * H16 + (-(s32) H16 << 11);
    out[12] =
        (s32) ((((long long) PS16(matResult, 0x22) * b) - ((long long) PS16(matResult, 0x20) * a)) >> 8) + (W16 << 15);
    out[13] =
        (s32) ((((long long) PS16(matResult, 0x20) * b) + ((long long) PS16(matResult, 0x22) * a)) >> 8) + (H16 << 15);
    out[4] = (-PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxNoResetScaleTranslate(s32 *out, u8 *matResult) {   // scale and translate about the texture centre
    s32 a, b;
    s32 tx, ty;
    u32 w, h;
    out[0] = P32(matResult, 0x18);
    out[5] = P32(matResult, 0x1c);
    out[1] = 0;
    ty = P32(matResult, 0x28);
    tx = P32(matResult, 0x24);
    h = H16;
    a = ty * h + (-(s32) h << 11);
    w = W16;
    b = (-(s32) w << 11) - tx * w;
    out[12] = (s32) (((long long) P32(matResult, 0x18) * b) >> 8) + (w << 15);
    out[13] = (s32) (((long long) P32(matResult, 0x1c) * a) >> 8) + (H16 << 15);
    out[4] = 0;
}
void FillTexMtxNoResetTranslate(s32 *out, u8 *matResult) {   // translate only
    out[0] = 0x1000;
    out[5] = 0x1000;
    out[1] = 0;
    out[12] = (-P32(matResult, 0x24) * W16) << 4;
    out[13] = (P32(matResult, 0x28) * H16) << 4;
    out[4] = 0;
}
void FillTexMtxNoResetScaleRotate(s32 *out, u8 *matResult) {   // scale and rotate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 c = PS16(matResult, 0x22);
    s32 sS = P32(matResult, 0x18);
    s32 s = PS16(matResult, 0x20);
    s32 sT = P32(matResult, 0x1c);
    s32 r7 = FxMul(sS, c);
    s32 r6 = FxMul(sS, s);
    s32 r5 = FxMul(sT, c);
    s32 r4 = FxMul(sT, s);
    s32 a, b;
    out[0] = r7;
    out[5] = r5;
    out[1] = (r4 * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = -(s32) W16 << 11;
    a = -(s32) H16 << 11;
    out[12] = (s32) ((((long long) r7 * b) - ((long long) r6 * a)) >> 8) + (W16 << 15);
    out[13] = (s32) ((((long long) r4 * b) + ((long long) r5 * a)) >> 8) + (H16 << 15);
    out[4] = (-r6 * FX_GetDivResult()) >> 12;
}
void FillTexMtxNoResetRotate(s32 *out, u8 *matResult) {   // rotate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 a, b;
    out[0] = PS16(matResult, 0x22);
    out[5] = PS16(matResult, 0x22);
    out[1] = (PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = -(s32) W16 << 11;
    a = -(s32) H16 << 11;
    out[12] =
        (s32) ((((long long) PS16(matResult, 0x22) * b) - ((long long) PS16(matResult, 0x20) * a)) >> 8) + (W16 << 15);
    out[13] =
        (s32) ((((long long) PS16(matResult, 0x20) * b) + ((long long) PS16(matResult, 0x22) * a)) >> 8) + (H16 << 15);
    out[4] = (-PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxNoResetScale(s32 *out, u8 *matResult) {   // scale about the texture centre
    out[0] = P32(matResult, 0x18);
    out[5] = P32(matResult, 0x1c);
    out[1] = 0;
    out[12] = ((0x1000 - P32(matResult, 0x18)) * W16) << 3;
    out[13] = ((0x1000 - P32(matResult, 0x1c)) * H16) << 3;
    out[4] = 0;
}
void FillTexMtxNoResetIdentity(s32 *out, u8 *matResult) {
    out[0] = 0x1000;
    out[1] = 0;
    out[4] = 0;
    out[5] = 0x1000;
    out[12] = 0;
    out[13] = 0;
}
typedef void (*MtxSampleFn5840)(s32 *out, u8 *p);
extern MtxSampleFn5840 gTexMatrixFillTableNoReset[8];
void NNSi_G3dSendTexSRT3dsMax(u32 *mm) {   // load the texture matrix built from a texture SRT (centre-rotate family)
    GeBuf4 geBuf4;
    if (mm[0] & 8) {
        geBuf4.cmd = 0x101610;
    } else {
        geBuf4.cmd = 0x101810;
    }
    geBuf4.mode = 3;
    geBuf4.mode2 = 2;
    geBuf4.m[14] = 0;
    geBuf4.m[15] = 0x1000;
    geBuf4.m[11] = 0;
    geBuf4.m[10] = 0;
    geBuf4.m[9] = 0;
    geBuf4.m[8] = 0;
    geBuf4.m[7] = 0;
    geBuf4.m[6] = 0;
    geBuf4.m[3] = 0;
    geBuf4.m[2] = 0;
    gTexMatrixFillTableNoReset[mm[0] & 7](geBuf4.m, (u8 *) mm);
    if (mm[12] != 0x1000) {
        geBuf4.m[0] = FxMul(mm[12], geBuf4.m[0]);
        geBuf4.m[1] = FxMul(mm[12], geBuf4.m[1]);
        geBuf4.m[12] = FxMul(mm[12], geBuf4.m[12]);
    }
    if (mm[13] != 0x1000) {
        geBuf4.m[4] = FxMul(mm[13], geBuf4.m[4]);
        geBuf4.m[5] = FxMul(mm[13], geBuf4.m[5]);
        geBuf4.m[13] = FxMul(mm[13], geBuf4.m[13]);
    }
    {
        u32 *b = (u32 *) &geBuf4;
        NNS_G3dGeBufferOP_N(geBuf4.cmd, b + 1, 0x12);
    }
}
void FillTexMtxAfterResetScaleRotateTranslate(s32 *out, u8 *matResult) {
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 c = PS16(matResult, 0x22);
    s32 sS = P32(matResult, 0x18);
    s32 s = PS16(matResult, 0x20);
    s32 sT = P32(matResult, 0x1c);
    s32 r4, r5, t12, t13;
    long long x, y;

    out[0] = FxMul(sS, c);
    r5 = FxMul(sS, s);
    r4 = FxMul(sT, c);
    out[5] = r4;
    out[1] = (FxMul(sT, s) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    x = (((long long) P32(matResult, 0x24) * PS16(matResult, 0x20)) -
         ((long long) P32(matResult, 0x28) * PS16(matResult, 0x22))) >>
        12;
    y = (((long long) P32(matResult, 0x24) * PS16(matResult, 0x22)) +
         ((long long) P32(matResult, 0x28) * PS16(matResult, 0x20))) >>
        12;
    t13 = r4 + (s32) ((x * P32(matResult, 0x1c)) >> 12) - 0x1000;
    out[12] = ((s32) W16 * (r5 - (s32) ((y * P32(matResult, 0x18)) >> 12))) << 4;
    out[13] = (-(s32) H16 * t13) << 4;
    out[4] = (-r5 * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetRotateTranslate(s32 *out,
                                         u8 *matResult) {   // rotate and translate (translation in the rotated frame)
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 x, y;
    out[0] = PS16(matResult, 0x22);
    out[5] = PS16(matResult, 0x22);
    out[1] = (PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    x = (s32) ((((long long) P32(matResult, 0x24) * PS16(matResult, 0x22)) +
                ((long long) P32(matResult, 0x28) * PS16(matResult, 0x20))) >>
               12);
    y = (s32) ((((long long) P32(matResult, 0x24) * PS16(matResult, 0x20)) -
                ((long long) P32(matResult, 0x28) * PS16(matResult, 0x22))) >>
               12);
    out[12] = (W16 * (PS16(matResult, 0x20) - x)) << 4;
    out[13] = (-(s32) H16 * (PS16(matResult, 0x22) + y - 0x1000)) << 4;
    out[4] = (-PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetScaleTranslate(s32 *out, u8 *matResult) {   // scale and translate
    s32 m;
    out[0] = P32(matResult, 0x18);
    out[5] = P32(matResult, 0x1c);
    out[1] = 0;
    m = FxMul(-P32(matResult, 0x28), P32(matResult, 0x1c));
    out[12] = (W16 * -FxMul(P32(matResult, 0x24), P32(matResult, 0x18))) << 4;
    out[13] = (-(s32) H16 * (P32(matResult, 0x1c) + m - 0x1000)) << 4;
    out[4] = 0;
}
void FillTexMtxAfterResetTranslate(s32 *out, u8 *matResult) {   // translate only
    s32 tx, ty;
    u32 w;
    out[0] = 0x1000;
    out[5] = 0x1000;
    out[1] = 0;
    tx = P32(matResult, 0x24);
    w = W16;
    ty = -P32(matResult, 0x28);
    out[12] = (w * -tx) << 4;
    out[13] = (-(s32) H16 * ty) << 4;
    out[4] = 0;
}
void FillTexMtxAfterResetScaleRotate(s32 *out, u8 *matResult) {   // scale and rotate
    u32 c;
    s32 w;
    s32 sS;
    u32 h;
    s32 r6;
    s32 s;
    u32 sT;
    s32 r4;
    w = W16 << 12;
    h = H16 << 12;
    FX_DivAsync(h, w);
    c = PS16(matResult, 0x22);
    sS = P32(matResult, 0x18);
    s = PS16(matResult, 0x20);
    sT = P32(matResult, 0x1c);
    r6 = FxMul(sS, s);
    r4 = FxMul(sT, c);
    out[0] = FxMul(sS, c);
    out[5] = r4;
    out[1] = (FxMul(sT, s) * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    out[12] = (W16 * r6) << 4;
    out[13] = (-(s32) H16 * (r4 - 0x1000)) << 4;
    out[4] = (-r6 * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetRotate(s32 *out, u8 *matResult) {   // rotate only
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    FX_DivAsync(h, w);
    out[0] = PS16(matResult, 0x22);
    out[5] = PS16(matResult, 0x22);
    out[1] = (PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    out[12] = (W16 * PS16(matResult, 0x20)) << 4;
    out[13] = (-(s32) H16 * (PS16(matResult, 0x22) - 0x1000)) << 4;
    out[4] = (-PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetScale(s32 *out, u8 *matResult) {   // scale only
    out[0] = P32(matResult, 0x18);
    out[5] = P32(matResult, 0x1c);
    out[1] = 0;
    out[12] = 0;
    out[13] = (-(s32) H16 * (P32(matResult, 0x1c) - 0x1000)) << 4;
    out[4] = 0;
}
void FillTexMtxAfterResetIdentity(s32 *out, u8 *matResult) {
    out[0] = 0x1000;
    out[1] = 0;
    out[4] = 0;
    out[5] = 0x1000;
    out[12] = 0;
    out[13] = 0;
}

MtxSampleFn5840 gTexMatrixFillTableNoReset[8] = {
    FillTexMtxNoResetScaleRotateTranslate,
    FillTexMtxNoResetRotateTranslate,
    FillTexMtxNoResetScaleTranslate,
    FillTexMtxNoResetTranslate,
    FillTexMtxNoResetScaleRotate,
    FillTexMtxNoResetRotate,
    FillTexMtxNoResetScale,
    FillTexMtxNoResetIdentity,
};

extern MtxSampleFn5840 gTexMatrixFillTableAfterReset[8];
typedef struct {
    u32 cmd;
    u32 n;
    s32 out[16];
    u32 last;
} TexCmd;
void NNSi_G3dSendTexSRTXsi(u32 *matResult) {   // load the texture matrix, forcing identity parts for unset components
    TexCmd texCmd;
    if (matResult[0] & 8) {
        texCmd.cmd = 0x101610;
    } else {
        texCmd.cmd = 0x101810;
    }
    texCmd.n = 3;
    texCmd.last = 2;
    texCmd.out[15] = 0x1000;
    texCmd.out[14] = 0;
    texCmd.out[11] = 0;
    texCmd.out[10] = 0;
    texCmd.out[9] = 0;
    texCmd.out[8] = 0;
    texCmd.out[7] = 0;
    texCmd.out[6] = 0;
    texCmd.out[3] = 0;
    texCmd.out[2] = 0;
    if (matResult[0] & 1) {
        matResult[7] = 0x1000;
        matResult[6] = 0x1000;
    }
    if (matResult[0] & 2) {
        *(s16 *) ((u8 *) matResult + 0x22) = 0x1000;
        *(s16 *) ((u8 *) matResult + 0x20) = 0;
    }
    if (matResult[0] & 4) {
        matResult[10] = 0;
        matResult[9] = 0;
    }
    gTexMatrixFillTableAfterReset[matResult[0] & 7](texCmd.out, (u8 *) matResult);
    if (matResult[12] != 0x1000) {
        texCmd.out[0] = FxMul(matResult[12], texCmd.out[0]);
        texCmd.out[1] = FxMul(matResult[12], texCmd.out[1]);
        texCmd.out[12] = FxMul(matResult[12], texCmd.out[12]);
    }
    if (matResult[13] != 0x1000) {
        texCmd.out[4] = FxMul(matResult[13], texCmd.out[4]);
        texCmd.out[5] = FxMul(matResult[13], texCmd.out[5]);
        texCmd.out[13] = FxMul(matResult[13], texCmd.out[13]);
    }
    NNS_G3dGeBufferOP_N(texCmd.cmd, (u32 *) &texCmd + 1, 0x12);
}

MtxSampleFn5840 gTexMatrixFillTableAfterReset[8] = {
    FillTexMtxAfterResetScaleRotateTranslate,
    FillTexMtxAfterResetRotateTranslate,
    FillTexMtxAfterResetScaleTranslate,
    FillTexMtxAfterResetTranslate,
    FillTexMtxAfterResetScaleRotate,
    FillTexMtxAfterResetRotate,
    FillTexMtxAfterResetScale,
    FillTexMtxAfterResetIdentity,
};
