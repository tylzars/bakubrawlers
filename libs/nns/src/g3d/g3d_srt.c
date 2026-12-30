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

// Node matrix cache owned by the G3d state (pointer at data_020baf00, bit set at +0xc4 (Rs::nodeCacheBits),
// 6-word records).
typedef struct {
    u32 pad[0x31];
    u32 bits[1];
} NodeCache;
extern NodeCache *data_020baf00;
extern s32 data_020bbd04[][6];

void func_02034d5c(u32 *m, s32 *v, u8 *idx, u32 flags) {   // combine a node translation with the cached parent
    u32 a = idx[1];
    u32 b = idx[2];
    if (flags & 4) {
        m[0] |= 1;
        if (data_020baf00->bits[b >> 5] & (1 << (b & 0x1f))) {
            data_020baf00->bits[a >> 5] |= 1 << (a & 0x1f);
            m[0] |= 0x18;
            return;
        }
        MIi_CpuCopy32(data_020bbd04[b], data_020bbd04[a], 0x18);
        MIi_CpuCopy32(data_020bbd04[b], &m[4], 0x18);
        return;
    }
    m[1] = v[0];
    m[2] = v[1];
    m[3] = v[2];
    if (data_020baf00->bits[b >> 5] & (1 << (b & 0x1f))) {
        MIi_CpuCopy32(v, data_020bbd04[a], 0x18);
        data_020baf00->bits[a >> 5] &= ~(1 << (a & 0x1f));
        m[0] |= 0x18;
        return;
    }
    data_020baf00->bits[a >> 5] &= ~(1 << (a & 0x1f));
    data_020bbd04[a][0] = FxMul(v[0], data_020bbd04[b][0]);
    data_020bbd04[a][1] = FxMul(v[1], data_020bbd04[b][1]);
    data_020bbd04[a][2] = FxMul(v[2], data_020bbd04[b][2]);
    data_020bbd04[a][3] = FxMul(v[3], data_020bbd04[b][3]);
    data_020bbd04[a][4] = FxMul(v[4], data_020bbd04[b][4]);
    data_020bbd04[a][5] = FxMul(v[5], data_020bbd04[b][5]);
    MIi_CpuCopy32(data_020bbd04[b], &m[4], 0x18);
}
void func_02034f78(u32 *mm) {   // load the texture matrix (translation form)
    GeBuf t;

    if (mm[0] & 8) {
        t.cmd = 0x101710;
    } else {
        t.cmd = 0x101910;
    }
    t.mode = 3;
    t.m[11] = 0;
    t.m[8] = 0;
    t.m[7] = 0;
    t.m[6] = 0;
    t.m[5] = 0;
    t.m[3] = 0;
    t.m[2] = 0;
    t.m[1] = 0;
    t.mode2 = 2;
    if (mm[0] & 4) {
        t.m[9] = 0;
        t.m[10] = 0;
        if (mm[0] & 1) {
            t.m[0] = 0x1000;
            t.m[4] = 0x1000;
        } else {
            t.m[0] = mm[6];
            t.m[4] = mm[7];
        }
    } else if (mm[0] & 1) {
        t.m[9] = -(P32(mm, 0x24) << 4) * PU16(mm, 0x2c);
        t.m[10] = -(P32(mm, 0x28) << 4) * PU16(mm, 0x2e);
        t.m[0] = 0x1000;
        t.m[4] = 0x1000;
    } else {
        t.m[9] = -(s32) (((long long) P32(mm, 0x18) * P32(mm, 0x24)) >> 8) * PU16(mm, 0x2c);
        t.m[10] = -(s32) (((long long) P32(mm, 0x1c) * P32(mm, 0x28)) >> 8) * PU16(mm, 0x2e);
        t.m[0] = mm[6];
        t.m[4] = mm[7];
    }
    if (mm[12] != 0x1000) {
        t.m[0] = FxMul(mm[12], t.m[0]);
        t.m[9] = FxMul(mm[12], t.m[9]);
    }
    if (mm[13] != 0x1000) {
        t.m[4] = FxMul(mm[13], t.m[4]);
        t.m[10] = FxMul(mm[13], t.m[10]);
    }
    {
        u32 *b = (u32 *) &t;
        NNS_G3dGeBufferOP_N(t.cmd, b + 1, 14);
    }
}

#define W16 PU16(p, 0x2c)
#define H16 PU16(p, 0x2e)
void FillTexMtxNoResetScaleRotateTranslate(s32 *out, u8 *p) {   // scale, rotate and translate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 c = PS16(p, 0x22);
    s32 sS = P32(p, 0x18);
    s32 s = PS16(p, 0x20);
    s32 sT = P32(p, 0x1c);
    s32 r7 = FxMul(sS, c);
    s32 r6 = FxMul(sS, s);
    s32 r5 = FxMul(sT, c);
    s32 r4 = FxMul(sT, s);
    s32 a, b;
    out[0] = r7;
    out[5] = r5;
    out[1] = (r4 * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = (-(s32) W16 << 11) - P32(p, 0x24) * W16;
    a = P32(p, 0x28) * H16 + (-(s32) H16 << 11);
    out[12] = (s32) ((((long long) r7 * b) - ((long long) r6 * a)) >> 8) + (W16 << 15);
    out[13] = (s32) ((((long long) r4 * b) + ((long long) r5 * a)) >> 8) + (H16 << 15);
    out[4] = (-r6 * FX_GetDivResult()) >> 12;
}
void func_0203524c(s32 *out, u8 *p) {   // rotate and translate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 a, b;
    out[0] = PS16(p, 0x22);
    out[5] = PS16(p, 0x22);
    out[1] = (PS16(p, 0x20) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = (-(s32) W16 << 11) - P32(p, 0x24) * W16;
    a = P32(p, 0x28) * H16 + (-(s32) H16 << 11);
    out[12] = (s32) ((((long long) PS16(p, 0x22) * b) - ((long long) PS16(p, 0x20) * a)) >> 8) + (W16 << 15);
    out[13] = (s32) ((((long long) PS16(p, 0x20) * b) + ((long long) PS16(p, 0x22) * a)) >> 8) + (H16 << 15);
    out[4] = (-PS16(p, 0x20) * FX_GetDivResult()) >> 12;
}
void func_02035334(s32 *out, u8 *p) {   // scale and translate about the texture centre
    s32 a, b;
    s32 tx, ty;
    u32 w, h;
    out[0] = P32(p, 0x18);
    out[5] = P32(p, 0x1c);
    out[1] = 0;
    ty = P32(p, 0x28);
    tx = P32(p, 0x24);
    h = H16;
    a = ty * h + (-(s32) h << 11);
    w = W16;
    b = (-(s32) w << 11) - tx * w;
    out[12] = (s32) (((long long) P32(p, 0x18) * b) >> 8) + (w << 15);
    out[13] = (s32) (((long long) P32(p, 0x1c) * a) >> 8) + (H16 << 15);
    out[4] = 0;
}
void FillTexMtxNoResetTranslate(s32 *out, u8 *p) {   // translate only
    out[0] = 0x1000;
    out[5] = 0x1000;
    out[1] = 0;
    out[12] = (-P32(p, 0x24) * W16) << 4;
    out[13] = (P32(p, 0x28) * H16) << 4;
    out[4] = 0;
}
void FillTexMtxNoResetScaleRotate(s32 *out, u8 *p) {   // scale and rotate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 c = PS16(p, 0x22);
    s32 sS = P32(p, 0x18);
    s32 s = PS16(p, 0x20);
    s32 sT = P32(p, 0x1c);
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
void FillTexMtxNoResetRotate(s32 *out, u8 *p) {   // rotate about the texture centre
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 a, b;
    out[0] = PS16(p, 0x22);
    out[5] = PS16(p, 0x22);
    out[1] = (PS16(p, 0x20) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    b = -(s32) W16 << 11;
    a = -(s32) H16 << 11;
    out[12] = (s32) ((((long long) PS16(p, 0x22) * b) - ((long long) PS16(p, 0x20) * a)) >> 8) + (W16 << 15);
    out[13] = (s32) ((((long long) PS16(p, 0x20) * b) + ((long long) PS16(p, 0x22) * a)) >> 8) + (H16 << 15);
    out[4] = (-PS16(p, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxNoResetScale(s32 *out, u8 *p) {   // scale about the texture centre
    out[0] = P32(p, 0x18);
    out[5] = P32(p, 0x1c);
    out[1] = 0;
    out[12] = ((0x1000 - P32(p, 0x18)) * W16) << 3;
    out[13] = ((0x1000 - P32(p, 0x1c)) * H16) << 3;
    out[4] = 0;
}
void func_0203561c(s32 *out, u8 *p) {
    out[0] = 0x1000;
    out[1] = 0;
    out[4] = 0;
    out[5] = 0x1000;
    out[12] = 0;
    out[13] = 0;
}
typedef void (*MtxSampleFn5840)(s32 *out, u8 *p);
extern MtxSampleFn5840 data_020a5840[8];
void func_02035640(u32 *mm) {   // load the texture matrix built from a texture SRT (centre-rotate family)
    GeBuf4 t;
    if (mm[0] & 8) {
        t.cmd = 0x101610;
    } else {
        t.cmd = 0x101810;
    }
    t.mode = 3;
    t.mode2 = 2;
    t.m[14] = 0;
    t.m[15] = 0x1000;
    t.m[11] = 0;
    t.m[10] = 0;
    t.m[9] = 0;
    t.m[8] = 0;
    t.m[7] = 0;
    t.m[6] = 0;
    t.m[3] = 0;
    t.m[2] = 0;
    data_020a5840[mm[0] & 7](t.m, (u8 *) mm);
    if (mm[12] != 0x1000) {
        t.m[0] = FxMul(mm[12], t.m[0]);
        t.m[1] = FxMul(mm[12], t.m[1]);
        t.m[12] = FxMul(mm[12], t.m[12]);
    }
    if (mm[13] != 0x1000) {
        t.m[4] = FxMul(mm[13], t.m[4]);
        t.m[5] = FxMul(mm[13], t.m[5]);
        t.m[13] = FxMul(mm[13], t.m[13]);
    }
    {
        u32 *b = (u32 *) &t;
        NNS_G3dGeBufferOP_N(t.cmd, b + 1, 0x12);
    }
}
void FillTexMtxAfterResetScaleRotateTranslate(s32 *out, u8 *p) {
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 c = PS16(p, 0x22);
    s32 sS = P32(p, 0x18);
    s32 s = PS16(p, 0x20);
    s32 sT = P32(p, 0x1c);
    s32 r4, r5, t12, t13;
    long long x, y;

    out[0] = FxMul(sS, c);
    r5 = FxMul(sS, s);
    r4 = FxMul(sT, c);
    out[5] = r4;
    out[1] = (FxMul(sT, s) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    x = (((long long) P32(p, 0x24) * PS16(p, 0x20)) - ((long long) P32(p, 0x28) * PS16(p, 0x22))) >> 12;
    y = (((long long) P32(p, 0x24) * PS16(p, 0x22)) + ((long long) P32(p, 0x28) * PS16(p, 0x20))) >> 12;
    t13 = r4 + (s32) ((x * P32(p, 0x1c)) >> 12) - 0x1000;
    out[12] = ((s32) W16 * (r5 - (s32) ((y * P32(p, 0x18)) >> 12))) << 4;
    out[13] = (-(s32) H16 * t13) << 4;
    out[4] = (-r5 * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetRotateTranslate(s32 *out, u8 *p) {   // rotate and translate (translation in the rotated frame)
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    s32 q = FX_DivAsync(h, w);
    s32 x, y;
    out[0] = PS16(p, 0x22);
    out[5] = PS16(p, 0x22);
    out[1] = (PS16(p, 0x20) * FX_GetDivResult()) >> 12;
    q = FX_DivAsync(w, h);
    x = (s32) ((((long long) P32(p, 0x24) * PS16(p, 0x22)) + ((long long) P32(p, 0x28) * PS16(p, 0x20))) >> 12);
    y = (s32) ((((long long) P32(p, 0x24) * PS16(p, 0x20)) - ((long long) P32(p, 0x28) * PS16(p, 0x22))) >> 12);
    out[12] = (W16 * (PS16(p, 0x20) - x)) << 4;
    out[13] = (-(s32) H16 * (PS16(p, 0x22) + y - 0x1000)) << 4;
    out[4] = (-PS16(p, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetScaleTranslate(s32 *out, u8 *p) {   // scale and translate
    s32 m;
    out[0] = P32(p, 0x18);
    out[5] = P32(p, 0x1c);
    out[1] = 0;
    m = FxMul(-P32(p, 0x28), P32(p, 0x1c));
    out[12] = (W16 * -FxMul(P32(p, 0x24), P32(p, 0x18))) << 4;
    out[13] = (-(s32) H16 * (P32(p, 0x1c) + m - 0x1000)) << 4;
    out[4] = 0;
}
void func_02035a40(s32 *out, u8 *p) {   // translate only
    s32 tx, ty;
    u32 w;
    out[0] = 0x1000;
    out[5] = 0x1000;
    out[1] = 0;
    tx = P32(p, 0x24);
    w = W16;
    ty = -P32(p, 0x28);
    out[12] = (w * -tx) << 4;
    out[13] = (-(s32) H16 * ty) << 4;
    out[4] = 0;
}
void FillTexMtxAfterResetScaleRotate(s32 *out, u8 *p) {   // scale and rotate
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
    c = PS16(p, 0x22);
    sS = P32(p, 0x18);
    s = PS16(p, 0x20);
    sT = P32(p, 0x1c);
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
void func_02035b60(s32 *out, u8 *p) {   // rotate only
    s32 w = W16 << 12;
    s32 h = H16 << 12;
    FX_DivAsync(h, w);
    out[0] = PS16(p, 0x22);
    out[5] = PS16(p, 0x22);
    out[1] = (PS16(p, 0x20) * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    out[12] = (W16 * PS16(p, 0x20)) << 4;
    out[13] = (-(s32) H16 * (PS16(p, 0x22) - 0x1000)) << 4;
    out[4] = (-PS16(p, 0x20) * FX_GetDivResult()) >> 12;
}
void FillTexMtxAfterResetScale(s32 *out, u8 *p) {   // scale only
    out[0] = P32(p, 0x18);
    out[5] = P32(p, 0x1c);
    out[1] = 0;
    out[12] = 0;
    out[13] = (-(s32) H16 * (P32(p, 0x1c) - 0x1000)) << 4;
    out[4] = 0;
}
void func_02035c44(s32 *out, u8 *p) {
    out[0] = 0x1000;
    out[1] = 0;
    out[4] = 0;
    out[5] = 0x1000;
    out[12] = 0;
    out[13] = 0;
}

MtxSampleFn5840 data_020a5840[8] = {
    FillTexMtxNoResetScaleRotateTranslate, func_0203524c, func_02035334, FillTexMtxNoResetTranslate,
    FillTexMtxNoResetScaleRotate, FillTexMtxNoResetRotate, FillTexMtxNoResetScale, func_0203561c,
};

extern MtxSampleFn5840 data_020a5860[8];
typedef struct {
    u32 cmd;
    u32 n;
    s32 out[16];
    u32 last;
} TexCmd;
void func_02035c68(u32 *m) {   // load the texture matrix, forcing identity parts for unset components
    TexCmd c;
    if (m[0] & 8) {
        c.cmd = 0x101610;
    } else {
        c.cmd = 0x101810;
    }
    c.n = 3;
    c.last = 2;
    c.out[15] = 0x1000;
    c.out[14] = 0;
    c.out[11] = 0;
    c.out[10] = 0;
    c.out[9] = 0;
    c.out[8] = 0;
    c.out[7] = 0;
    c.out[6] = 0;
    c.out[3] = 0;
    c.out[2] = 0;
    if (m[0] & 1) {
        m[7] = 0x1000;
        m[6] = 0x1000;
    }
    if (m[0] & 2) {
        *(s16 *) ((u8 *) m + 0x22) = 0x1000;
        *(s16 *) ((u8 *) m + 0x20) = 0;
    }
    if (m[0] & 4) {
        m[10] = 0;
        m[9] = 0;
    }
    data_020a5860[m[0] & 7](c.out, (u8 *) m);
    if (m[12] != 0x1000) {
        c.out[0] = FxMul(m[12], c.out[0]);
        c.out[1] = FxMul(m[12], c.out[1]);
        c.out[12] = FxMul(m[12], c.out[12]);
    }
    if (m[13] != 0x1000) {
        c.out[4] = FxMul(m[13], c.out[4]);
        c.out[5] = FxMul(m[13], c.out[5]);
        c.out[13] = FxMul(m[13], c.out[13]);
    }
    NNS_G3dGeBufferOP_N(c.cmd, (u32 *) &c + 1, 0x12);
}

MtxSampleFn5840 data_020a5860[8] = {
    FillTexMtxAfterResetScaleRotateTranslate, FillTexMtxAfterResetRotateTranslate, FillTexMtxAfterResetScaleTranslate, func_02035a40,
    FillTexMtxAfterResetScaleRotate, func_02035b60, FillTexMtxAfterResetScale, func_02035c44,
};
