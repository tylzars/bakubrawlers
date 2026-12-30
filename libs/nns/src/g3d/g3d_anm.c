// NitroSystem G3d: animation data evaluation (material colour, texture SRT, ...).
#include <nnsys/private/nns_g3d.h>
#include <nitro/private/geom.h>
#define U16(p, o) (*(u16 *) ((u8 *) (p) + (o)))
#define U32(p, o) (*(u32 *) ((u8 *) (p) + (o)))
#define U8(p, o) (*((u8 *) (p) + (o)))

typedef void (*AnmMatFn)(u32 *out, u8 *obj, u32 idx);
typedef void (*AnmNodeFn)(u8 *out, u8 *obj, u32 idx);
extern AnmMatFn NNS_G3dFuncAnmMatNsBmaDefault;
extern AnmNodeFn NNS_G3dFuncAnmMatNsBtaDefault;
extern s32 FindDictIndexByName(Dict *dict, const u8 *name);
extern AnmNodeFn NNS_G3dFuncAnmMatNsBtpDefault;
typedef void (*AnmVisFn)(u32 *out, u8 *obj, u32 idx);
extern AnmVisFn NNS_G3dFuncAnmVisNsBvaDefault;
static inline s32 FxMul(s32 a, s32 b) {
    return (s32) (((long long) a * b) >> 12);
}
#define P32(p, o) (*(s32 *) ((u8 *) (p) + (o)))
#define PS16(p, o) (*(s16 *) ((u8 *) (p) + (o)))
#define PU16(p, o) (*(u16 *) ((u8 *) (p) + (o)))
typedef void (*MtxSampleFn5820)(s32 *out, u8 *p);
extern MtxSampleFn5820 calcTexMtx_[8];
static inline s32 SampleAt(u8 *p, u32 info, u32 i) {
    if (info & 0x10000000) {
        return *(s16 *) (p + i * 2);
    }
    return *(s32 *) (p + i * 4);
}
static inline s32 SampleBlend(u8 *p, u32 info, u32 i) {
    s32 a, b;
    if (!(info & 0x10000000)) {
        a = *(s32 *) (p + i * 4);
        b = *(s32 *) (p + i * 4 + 4);
    } else {
        a = *(s16 *) (p + i * 2);
        b = *(s16 *) (p + i * 2 + 2);
    }
    return (a + b) >> 1;
}

static inline u16 Blend555(u8 *p, u32 a) {
    u32 v1 = *(u16 *) (p + a * 2);
    u32 v2;
    p += a * 2;
    v2 = *(u16 *) (p + 2);
    return (u16) ((((v1 & 0x7c1f) + (v2 & 0x7c1f)) >> 1 & 0x7c1f) | ((((v1 & 0x3e0) + (v2 & 0x3e0)) >> 1) & 0x3e0));
}
u16 GetMatColAnmValue_(u8 *base, u32 info, u32 idx) {   // read one 5-5-5 colour from an animation track
    u8 *p;
    u32 last;
    u32 rem;
    u32 c;
    u32 d;
    u32 v1;
    u32 v2;
    if (info & 0x20000000) {
        return (u16) info;
    }
    p = base + (u16) info;
    if ((info & 0xc0000000) == 0) {
        return *(u16 *) (p + idx * 2);
    }
    last = (info & 0x1fff0000) >> 16;
    if (info & 0x40000000) {
        if (idx & 1) {
            if (idx > last) {
                return *(u16 *) ((p + (last & ~1)) + 2);
            }
            rem = idx >> 1;
            goto blend;
        }
        return *(u16 *) (p + (idx & ~1));
    }
    rem = idx & 3;
    if (rem != 0) {
        if (idx > last) {
            return *(u16 *) (p + (last >> 2) * 2 + rem * 2);
        }
        if (idx & 1) {
            if (idx & 2) {
                d = idx >> 2;
                c = d + 1;
            } else {
                c = idx >> 2;
                d = c + 1;
            }
            v1 = *(u16 *) (p + c * 2);
            v2 = *(u16 *) (p + d * 2);
            return (u16) ((((v1 & 0x7c1f) + (v1 & 0x7c1f) + (v1 & 0x7c1f) + (v2 & 0x7c1f)) >> 2 & 0x7c1f) |
                          ((((v1 & 0x3e0) + (v1 & 0x3e0) + (v1 & 0x3e0) + (v2 & 0x3e0)) >> 2) & 0x3e0));
        }
        rem = idx >> 2;
        goto blend;
    }
    idx >>= 2;
    return *(u16 *) (p + idx * 2);
blend:
    return Blend555(p, rem);
}
u32 GetMatColAnmuAlphaValue_(u8 *base, u32 info, u32 idx) {   // read one byte from an animation track
    u8 *p;
    u8 *q;
    u32 rem;
    u32 last;
    u32 a, b;
    u32 v1, v2;
    if (info & 0x20000000) {
        return (u16) info;
    }
    p = base + (u16) info;
    if ((info & 0xc0000000) == 0) {
        return p[idx];
    }
    last = (info & 0x1fff0000) >> 16;
    if (info & 0x40000000) {
        if (idx & 1) {
            if (idx > last) {
                q = p + (last >> 1);
                return q[1];
            }
            q = p + (idx >> 1);
            return (u32) (q[0] + q[1]) << 15 >> 16;
        }
        return p[idx >> 1];
    }
    rem = idx & 3;
    if (rem != 0) {
        if (idx > last) {
            q = p + (last >> 2);
            return q[rem];
        }
        if (idx & 1) {
            if (idx & 2) {
                idx >>= 2;
                a = idx + 1;
            } else {
                a = idx >> 2;
                idx = a + 1;
            }
            v1 = p[a] * 3;
            v2 = p[idx];
            return (u32) (v1 + v2) << 14 >> 16;
        }
        q = p + (idx >> 2);
        return (u32) (q[0] + q[1]) << 15 >> 16;
    }
    return p[idx >> 2];
}
void NNSi_G3dAnmObjInitNsBma(AnmObj *anmObj, u8 *anm, u8 *mdl) {   // map material animation entries to materials
    u8 *obj = (u8 *) anmObj;
    u32 i;
    u8 *mat;
    u32 n;
    if (mdl != 0 && U32(mdl, 8) != 0) {
        mat = mdl + U32(mdl, 8);
    } else {
        mat = 0;
    }
    U32(obj, 0xc) = (u32) NNS_G3dFuncAnmMatNsBmaDefault;
    n = U8(mdl, 0x18);
    U8(obj, 0x19) = n;
    MIi_CpuClear16(0, obj + 0x1a, n * 2);
    for (i = 0; i < U8(anm, 9); i++) {
        u8 *name = DictName((Dict *) (anm + 8), i);
        s32 r = mat == 0 ? -1 : FindDictIndexByName((Dict *) (mat + 4), name);
        if (r >= 0) {
            ((u16 *) (obj + 0x1a))[r] = i | 0x100;
        }
    }
}
// entry idx of the animation's data dictionary, or 0 when idx is out of range
static inline u32 *AnmEntryByIdx(u8 *res, u32 idx) {
    u8 *d = res + 8;
    if (d != 0 && (u16) idx < (u32) U8(res, 9)) {
        u8 *t = d + U16(res, 0xe);
        return (u32 *) (t + 4 + *(u16 *) t * (u16) idx);
    }
    return 0;
}
void NNSi_G3dAnmCalcNsBma(u32 *out, u8 *obj, u32 idx) {   // material colour animation at the current frame
    u8 *res = (u8 *) U32(obj, 8);
    u32 frame = (u32) ((s32) U32(obj, 0) >> 12);
    u32 *e = AnmEntryByIdx(res, idx);
    u32 a, b;
    a = GetMatColAnmValue_(res, e[0], frame);
    b = GetMatColAnmValue_(res, e[1], frame);
    out[1] = a | (b << 16) | (((out[1] & 0x8000) != 0) << 15);
    a = GetMatColAnmValue_(res, e[3], frame);
    b = GetMatColAnmValue_(res, e[2], frame);
    out[2] = b | (a << 16) | (((out[2] & 0x8000) != 0) << 15);
    out[3] = (out[3] & ~0x1f0000) | (GetMatColAnmuAlphaValue_(res, e[4], frame) << 16);
}
s32 GetTexSRTAnmVectorVal_(u8 *base, u32 info, u32 value, u32 idx) {
    u32 last, rem;
    if (info & 0x20000000) {
        return value;
    }
    base += value;
    if (info & 0xc0000000) {
        last = (u16) info;
        if (info & 0x40000000) {
            if (idx & 1) {
                if (idx > last) {
                    idx = (last >> 1) + 1;
                    goto single;
                }
                idx = idx >> 1;
                goto blend;
            }
            idx = idx >> 1;
            goto single;
        }
        rem = idx & 3;
        if (rem) {
            if (idx > last) {
                idx = rem + (last >> 2);
                goto single;
            }
            if (idx & 1) {
                u32 a, b;
                s32 x, y;
                if (idx & 2) {
                    a = (idx >> 2) + 1;
                    b = idx >> 2;
                } else {
                    a = idx >> 2;
                    b = a + 1;
                }
                if (info & 0x10000000) {
                    x = *(s16 *) (base + a * 2);
                    y = *(s16 *) (base + b * 2);
                } else {
                    x = *(s32 *) (base + a * 4);
                    y = *(s32 *) (base + b * 4);
                }
                x *= 3;
                return (x + y) >> 2;
            }
            idx = idx >> 2;
            goto blend;
        }
        idx = idx >> 2;
        goto single;
    }
single:
    if (info & 0x10000000) {
        return *(s16 *) (base + idx * 2);
    }
    return *(s32 *) (base + idx * 4);
blend: {
    s32 x, y;
    if (info & 0x10000000) {
        s16 *q = (s16 *) base + idx;
        x = ((s16 *) base)[idx];
        y = q[1];
    } else {
        x = *(s32 *) (base + idx * 4);
        y = *(s32 *) (base + idx * 4 + 4);
    }
    return (x + y) >> 1;
}
}
u32 GetTexSRTAnmSinCosVal_(u8 *base, u32 info, u32 value, u32 idx) {   // read an interpolated pair of 16-bit values
    u8 *p;
    u32 last, rem, c;
    if (info & 0x20000000) {
        return value;
    }
    p = base + value;
    if ((info & 0xc0000000) != 0) {
        last = (u16) info;
        if (info & 0x40000000) {
            if (idx & 1) {
                if (idx > last) {
                    idx = (last >> 1) + 1;
                } else {
                    c = idx >> 1;
                    goto blend;
                }
            } else {
                idx >>= 1;
            }
        } else {
            rem = idx & 3;
            if (rem != 0) {
                if (idx > last) {
                    idx = rem + (last >> 2);
                } else if (idx & 1) {
                    u32 a, b;
                    s32 f0, f1, s0, s1;
                    if (idx & 2) {
                        b = idx >> 2;
                        a = b + 1;
                    } else {
                        a = idx >> 2;
                        b = a + 1;
                    }
                    f1 = *(s16 *) (p + a * 4 + 2);
                    f0 = *(s16 *) (p + a * 4);
                    s1 = *(s16 *) (p + b * 4 + 2);
                    s0 = *(s16 *) (p + b * 4);
                    return (u16) ((f0 + f0 + f0 + s0) >> 2) | (((f1 + f1 + f1 + s1) >> 2) << 16);
                } else {
                    c = idx >> 2;
                    goto blend;
                }
            } else {
                idx >>= 2;
            }
        }
    }
    return *(u32 *) (p + idx * 4);
blend: {
    s32 f0 = *(s16 *) (p + c * 4);
    s32 f1, s0, s1;
    p += c * 4;
    f1 = *(s16 *) (p + 2);
    s0 = *(s16 *) (p + 4);
    s1 = *(s16 *) (p + 6);
    return (u16) ((f0 + s0) >> 1) | (((f1 + s1) >> 1) << 16);
}
}
void GetTexSRTAnm_(u8 *res, u32 idx, u32 frame, u8 *out) {   // texture SRT animation entry at a frame
    u32 flags;
    s32 a, b;
    u32 pr;
    u32 *e;
    if (res + 8 != 0 && idx < U8(res, 9)) {
        u8 *t = res + 8 + U16(res, 0xe);
        e = (u32 *) (t + 4 + *(u16 *) t * idx);
    } else {
        e = 0;
    }
    flags = U32(out, 0);
    a = GetTexSRTAnmVectorVal_(res, e[6], e[7], frame);
    b = GetTexSRTAnmVectorVal_(res, e[8], e[9], frame);
    if (a == 0 && b == 0) {
        flags |= 4;
    } else {
        U32(out, 0x24) = a;
        U32(out, 0x28) = b;
        flags &= ~4;
    }
    pr = GetTexSRTAnmSinCosVal_(res, e[4], e[5], frame);
    if (pr == 0x10000000) {
        flags |= 2;
    } else {
        U16(out, 0x20) = pr;
        U16(out, 0x22) = pr >> 16;
        flags &= ~2;
    }
    a = GetTexSRTAnmVectorVal_(res, e[0], e[1], frame);
    b = GetTexSRTAnmVectorVal_(res, e[2], e[3], frame);
    if (a == 0x1000 && b == 0x1000) {
        flags |= 1;
    } else {
        U32(out, 0x18) = a;
        U32(out, 0x1c) = b;
        flags &= ~1;
    }
    U32(out, 0) = flags;
}
void NNSi_G3dAnmObjInitNsBta(AnmObj *anmObj, u8 *anm, u8 *mdl) {   // map texture SRT animation entries to materials
    u8 *obj = (u8 *) anmObj;
    u32 i;
    u8 *mat;
    u32 n;
    if (mdl != 0 && U32(mdl, 8) != 0) {
        mat = mdl + U32(mdl, 8);
    } else {
        mat = 0;
    }
    U32(obj, 0xc) = (u32) NNS_G3dFuncAnmMatNsBtaDefault;
    n = U8(mdl, 0x18);
    U8(obj, 0x19) = n;
    MIi_CpuClear16(0, obj + 0x1a, n * 2);
    for (i = 0; i < U8(anm, 9); i++) {
        u8 *name = DictName((Dict *) (anm + 8), i);
        s32 r = mat == 0 ? -1 : FindDictIndexByName((Dict *) (mat + 4), name);
        if (r >= 0) {
            ((u16 *) (obj + 0x1a))[r] = i | 0x100;
        }
    }
}
void NNSi_G3dAnmCalcNsBta(u8 *out, u8 *obj, u32 idx) {   // texture SRT animation for one material
    GetTexSRTAnm_((u8 *) U32(obj, 8), (u16) idx, (s32) U32(obj, 0) >> 12, out);
    U32(out, 0x10) = (U32(out, 0x10) & ~0xc0000000) | 0x40000000;
    U32(out, 0) |= 8;
}
void NNSi_G3dAnmObjInitNsBtp(AnmObj *anmObj, u8 *anm, u8 *mdl) { // map texture pattern animation entries to materials
    u8 *obj = (u8 *) anmObj;
    u32 i;
    u8 *mat;
    u32 n;
    if (mdl != 0 && U32(mdl, 8) != 0) {
        mat = mdl + U32(mdl, 8);
    } else {
        mat = 0;
    }
    U32(obj, 0xc) = (u32) NNS_G3dFuncAnmMatNsBtpDefault;
    n = U8(mdl, 0x18);
    U8(obj, 0x19) = n;
    U32(obj, 8) = (u32) anm;
    MIi_CpuClear16(0, obj + 0x1a, U8(obj, 0x19) * 2);
    for (i = 0; i < U8(anm, 0xd); i++) {
        u8 *name = DictName((Dict *) (anm + 0xc), i);
        s32 r = mat == 0 ? -1 : FindDictIndexByName((Dict *) (mat + 4), name);
        if (r >= 0) {
            ((u16 *) (obj + 0x1a))[r] = i | 0x100;
        }
    }
}
void SetTexParamaters_(ResTex *tex, u8 *name, u8 *out) {   // texture pattern: texture image parameters and scale
    u32 *info = tex == 0 ? 0 : FindDictEntryByName(&tex->texDict, (char *) name);
    u32 key;
    u32 w, h;
    u32 t;
    if ((info[0] & 0x1c000000) != 0x14000000) {
        key = (u16) tex->texKey & ~0xe0000000;
    } else {
        key = (u16) tex->tex4x4Key & ~0xe0000000;
    }
    t = U32(out, 0x10) & 0xc00f0000;
    U32(out, 0x10) = t;
    U32(out, 0x10) = t | (info[0] + key);
    U16(out, 0x2c) = info[1] & 0x7ff;
    U16(out, 0x2e) = (info[1] & (0x7ff << 11)) >> 11;
    w = info[1] & 0x7ff;
    h = (info[1] & (0x7ff << 11)) >> 11;
    if (w == U16(out, 0x2c)) {
        U32(out, 0x30) = 0x1000;
    } else {
        U32(out, 0x30) = FX_Div(w << 12, U16(out, 0x2c) << 12);
    }
    {
        s32 s;
        if (h == U16(out, 0x2e)) {
            s = 0x1000;
        } else {
            s = FX_Div(h << 12, U16(out, 0x2e) << 12);
        }
        U32(out, 0x34) = s;
    }
}
void SetPlttParamaters_(ResTex *tex, u8 *name, u8 *out) {   // palette pattern
    u16 *info = (tex == 0 || tex->plttDictOfs == 0)
                    ? 0
                    : FindDictEntryByName((Dict *) ((u8 *) tex + tex->plttDictOfs), (char *) name);
    u16 key = (u16) tex->plttKey & ~0xe0000000;
    u16 off = info[0];
    if (!(info[1] & 1)) {
        off = off >> 1;
        key = key >> 1;
    }
    U32(out, 0x14) = off + key;
}
void NNSi_G3dAnmCalcNsBtp(u8 *out, u8 *obj, u32 idx) { // evaluate a texture pattern animation for one material
    u8 *res = (u8 *) U32(obj, 8);
    u8 *e = NNSi_G3dGetTexPatAnmFV(res, (u16) idx, (U32(obj, 0) << 4) >> 16);
    SetTexParamaters_((ResTex *) U32(obj, 0x14), NNSi_G3dGetTexPatAnmTexNameByIdx(res, U8(e, 2)), out);
    if (U8(e, 3) == 0xff) {
        return;
    }
    SetPlttParamaters_((ResTex *) U32(obj, 0x14), NNSi_G3dGetTexPatAnmPlttNameByIdx(res, U8(e, 3)), out);
}
void NNSi_G3dAnmObjInitNsBva(AnmObj *anmObj, u8 *anm, u8 *mdl) { // visibility animation object: every node is driven
    u8 *obj = (u8 *) anmObj;
    u32 i;
    U32(obj, 0xc) = (u32) NNS_G3dFuncAnmVisNsBvaDefault;
    U8(obj, 0x19) = U8(mdl, 0x17);
    U32(obj, 8) = (u32) anm;
    for (i = 0; i < U8(obj, 0x19); i++) {
        ((u16 *) (obj + 0x1a))[i] = i | 0x100;
    }
}
void NNSi_G3dAnmCalcNsBva(u32 *out, u8 *obj, u32 idx) { // node visibility bit at the current frame
    u8 *res = (u8 *) U32(obj, 8);
    s32 frame = (s32) U32(obj, 0) >> 12;
    u32 bit = frame * U16(res, 6) + idx;
    *out = ((u32 *) (res + 0xc))[bit >> 5] & (1 << (bit & 0x1f));
}
void NNSi_G3dSendJointSRTBasic(u32 *jointResult) { // send the pending matrix commands (mode without scale)
    if (!(jointResult[0] & 4)) {
        if (!(jointResult[0] & 2)) {
            NNS_G3dGeBufferOP_N(0x19, &jointResult[10], 12);
        } else {
            NNS_G3dGeBufferOP_N(0x1c, &jointResult[19], 3);
        }
    } else {
        if (!(jointResult[0] & 2)) {
            NNS_G3dGeBufferOP_N(0x1a, &jointResult[10], 9);
        }
    }
    if (!(jointResult[0] & 1)) {
        NNS_G3dGeBufferOP_N(0x1b, &jointResult[1], 3);
    }
}
void NNSi_G3dGetJointScaleBasic(u32 *jointResult, s32 *scale, u8 *unused,
                                u32 flags) { // set the translation of a node transform
    if (flags & 4) {
        jointResult[0] |= 1;
    } else {
        jointResult[1] = scale[0];
        jointResult[2] = scale[1];
        jointResult[3] = scale[2];
    }
    jointResult[0] |= 0x18;
}
void NNSi_G3dSendJointSRTMaya(u32 *jointResult) { // send the pending matrix commands (with deferred scale)
    BOOL scale = 0;
    if (!(jointResult[0] & 4)) {
        scale = 1;
    }
    if ((jointResult[0] & 0x20) && !(jointResult[0] & 8)) {
        if (scale) {
            NNS_G3dGeBufferOP_N(0x1c, &jointResult[19], 3);
            scale = 0;
        }
        NNS_G3dGeBufferOP_N(0x1b, &jointResult[4], 3);
    }
    if (!(jointResult[0] & 2)) {
        if (scale) {
            NNS_G3dGeBufferOP_N(0x19, &jointResult[10], 12);
        } else {
            NNS_G3dGeBufferOP_N(0x1a, &jointResult[10], 9);
        }
    } else {
        if (scale) {
            NNS_G3dGeBufferOP_N(0x1c, &jointResult[19], 3);
        }
    }
    if (!(jointResult[0] & 1)) {
        NNS_G3dGeBufferOP_N(0x1b, &jointResult[1], 3);
    }
}
typedef struct {
    u32 pad[0x31];
    u32 bits[1];
} NodeCache;
extern NodeCache *NNS_G3dRS;
typedef struct {
    s32 x, y, z;
} TV3;
typedef struct {
    TV3 head;
    TV3 trans;
} NodeTrans;
extern NodeTrans gScaleCache[];
void NNSi_G3dGetJointScaleMaya(u32 *jointResult, s32 *scale, u8 *idx,
                               u32 flags) { // record a node translation in the cache
    u32 f = idx[3];
    if (flags & 4) {
        jointResult[0] |= 1;
        if (f & 2) {
            u8 a = idx[1];
            NNS_G3dRS->bits[(u32) a >> 5] |= 1 << (a & 0x1f);
        }
    } else {
        jointResult[1] = scale[0];
        jointResult[2] = scale[1];
        jointResult[3] = scale[2];
        if (f & 2) {
            u8 a = idx[1];
            NNS_G3dRS->bits[(u32) a >> 5] &= ~(1 << (a & 0x1f));
            gScaleCache[a].trans.x = scale[3];
            gScaleCache[a].trans.y = scale[4];
            gScaleCache[a].trans.z = scale[5];
        }
    }
    if (f & 1) {
        u8 b = idx[2];
        jointResult[0] |= 0x20;
        if (NNS_G3dRS->bits[(u32) b >> 5] & (1 << (b & 0x1f))) {
            jointResult[0] |= 8;
        } else {
            *(TV3 *) &jointResult[4] = gScaleCache[b].trans;
        }
    }
    jointResult[0] |= 0x10;
}
void texmtxCalc_flag_(s32 *out, u8 *matResult) { // texture matrix from scale / rotation / translation
    s16 *p = (s16 *) matResult;
    u32 *pu = (u32 *) p;
    s32 w = *(u16 *) ((u8 *) p + 0x2c) << 12;
    s32 h = *(u16 *) ((u8 *) p + 0x2e) << 12;
    s32 sS, sT, s, c, r4, r5, r6, r7;
    FX_DivAsync(h, w);
    c = p[0x22 / 2];
    sS = *(s32 *) ((u8 *) p + 0x18);
    s = p[0x20 / 2];
    sT = *(s32 *) ((u8 *) p + 0x1c);
    r7 = FxMul(sS, s);
    r6 = FxMul(sS, c);
    r5 = FxMul(sT, s);
    r4 = FxMul(sT, c);
    out[0] = r6;
    out[0x14 / 4] = r4;
    out[4 / 4] = (-r5 * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    {
        s32 a = r5 - r4;
        s32 b = r7 + r6;
        s32 sc = *(s32 *) ((u8 *) p + 0x18);
        s32 tw = *(u16 *) ((u8 *) p + 0x2c);
        s32 tS = (s32) (((long long) sc * *(s32 *) ((u8 *) p + 0x24)) >> 8);
        out[0x30 / 4] = ((tw * (sc - b)) << 3) - tw * tS;
        {
            s32 sc2 = *(s32 *) ((u8 *) p + 0x1c);
            s32 th = *(u16 *) ((u8 *) p + 0x2e);
            s32 tT = (s32) (((long long) sc2 * *(s32 *) ((u8 *) p + 0x28)) >> 8);
            out[0x34 / 4] = ((th * (a - sc2 + 0x2000u)) << 3) + th * tT;
        }
    }
    out[0x10 / 4] = (r7 * FX_GetDivResult()) >> 12;
}
void texmtxCalc_flagS_(s32 *out, u8 *matResult) { // texture matrix: rotation with scale 1
    s32 w = PU16(matResult, 0x2c) << 12;
    s32 h = PU16(matResult, 0x2e) << 12;
    FX_DivAsync(h, w);
    out[0] = PS16(matResult, 0x22);
    out[5] = PS16(matResult, 0x22);
    out[1] = (-PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    out[12] = (PU16(matResult, 0x2c) * (-(PS16(matResult, 0x20) + PS16(matResult, 0x22)) + 0x1000u) << 3) -
              ((P32(matResult, 0x24) * PU16(matResult, 0x2c)) << 4);
    out[13] = (PU16(matResult, 0x2e) * (PS16(matResult, 0x20) - PS16(matResult, 0x22) + 0x1000u) << 3) +
              ((P32(matResult, 0x28) * PU16(matResult, 0x2e)) << 4);
    out[4] = (PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
}
void texmtxCalc_flagR_(s32 *out, u8 *matResult) { // texture matrix: scale and translate
    out[0] = P32(matResult, 0x18);
    out[5] = P32(matResult, 0x1c);
    out[1] = 0;
    out[12] = -(s32) (((long long) P32(matResult, 0x18) * P32(matResult, 0x24)) >> 8) * PU16(matResult, 0x2c);
    out[13] = (s32) (((long long) P32(matResult, 0x1c) * P32(matResult, 0x28)) >> 8) * PU16(matResult, 0x2e) +
              ((PU16(matResult, 0x2e) * (P32(matResult, 0x1c) * -2 + 0x2000)) << 3);
    out[4] = 0;
}
void texmtxCalc_flagRS_(s32 *out, u8 *matResult) { // texture matrix: translate only
    out[0] = 0x1000;
    out[5] = 0x1000;
    out[1] = 0;
    out[12] = (-(P32(matResult, 0x24) * PU16(matResult, 0x2c))) << 4;
    out[13] = (P32(matResult, 0x28) * PU16(matResult, 0x2e)) << 4;
    out[4] = 0;
}
void texmtxCalc_flagT_(s32 *out, u8 *matResult) {
    s32 w = PU16(matResult, 0x2c) << 12;
    s32 h = PU16(matResult, 0x2e) << 12;
    s32 r4, r5, r6, r7, c, sS, s, sT;
    FX_DivAsync(h, w);
    c = PS16(matResult, 0x22);
    sS = P32(matResult, 0x18);
    s = PS16(matResult, 0x20);
    sT = P32(matResult, 0x1c);
    r7 = FxMul(sS, s);
    r6 = FxMul(sS, c);
    r5 = FxMul(sT, s);
    r4 = FxMul(sT, c);
    out[0] = r6;
    out[5] = r4;
    out[1] = (-r5 * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    out[12] = (PU16(matResult, 0x2c) * (P32(matResult, 0x18) - (r7 + r6))) << 3;
    out[13] = (PU16(matResult, 0x2e) * (r5 - r4 - P32(matResult, 0x1c) + 0x2000u)) << 3;
    out[4] = (r7 * FX_GetDivResult()) >> 12;
}
void texmtxCalc_flagTS_(s32 *out, u8 *matResult) { // texture matrix: rotation only
    s32 w = PU16(matResult, 0x2c) << 12;
    s32 h = PU16(matResult, 0x2e) << 12;
    FX_DivAsync(h, w);
    out[0] = PS16(matResult, 0x22);
    out[5] = PS16(matResult, 0x22);
    out[1] = (-PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    out[12] = (PU16(matResult, 0x2c) * (-(PS16(matResult, 0x20) + PS16(matResult, 0x22)) + 0x1000u)) << 3;
    out[13] = (PU16(matResult, 0x2e) * (PS16(matResult, 0x20) - PS16(matResult, 0x22) + 0x1000u)) << 3;
    out[4] = (PS16(matResult, 0x20) * FX_GetDivResult()) >> 12;
}
void texmtxCalc_flagTR_(s32 *out, u8 *matResult) { // texture matrix: scale only
    s32 t;
    out[0] = P32(matResult, 0x18);
    out[5] = P32(matResult, 0x1c);
    out[1] = 0;
    out[12] = 0;
    out[13] = (PU16(matResult, 0x2e) * (-(P32(matResult, 0x1c) * 2) + 0x2000u)) << 3;
    out[4] = 0;
}
void texmtxCalc_flagTRS_(s32 *out, u8 *matResult) { // texture matrix: identity
    out[0] = 0x1000;
    out[1] = 0;
    out[4] = 0;
    out[5] = 0x1000;
    out[12] = 0;
    out[13] = 0;
}
void NNSi_G3dSendTexSRTMaya(u32 *matResult) { // load the texture matrix built from a texture SRT
    struct {
        u32 cmd;
        u32 mode;
        s32 mtx[16];
        u32 end;
    } t;
    if (matResult[0] & 8) {
        t.cmd = 0x101610;
    } else {
        t.cmd = 0x101810;
    }
    t.mode = 3;
    t.end = 2;
    t.mtx[14] = 0;
    t.mtx[11] = 0;
    t.mtx[10] = 0;
    t.mtx[9] = 0;
    t.mtx[8] = 0;
    t.mtx[7] = 0;
    t.mtx[6] = 0;
    t.mtx[3] = 0;
    t.mtx[2] = 0;
    t.mtx[15] = 0x1000;
    calcTexMtx_[matResult[0] & 7](t.mtx, (u8 *) matResult);
    if (matResult[12] != 0x1000) {
        t.mtx[0] = FxMul(matResult[12], t.mtx[0]);
        t.mtx[1] = FxMul(matResult[12], t.mtx[1]);
        t.mtx[12] = FxMul(matResult[12], t.mtx[12]);
    }
    if (matResult[13] != 0x1000) {
        t.mtx[4] = FxMul(matResult[13], t.mtx[4]);
        t.mtx[5] = FxMul(matResult[13], t.mtx[5]);
        t.mtx[13] = FxMul(matResult[13], t.mtx[13]);
    }
    NNS_G3dGeBufferOP_N(t.cmd, (u32 *) &t + 1, 0x12);
}
void NNSi_G3dSendJointSRTSi3d(u32 *jointResult) { // send the pending matrix commands (rotation / scale in one go)
    BOOL scale = 0;
    u32 deferred = jointResult[0] & 0x18;
    s32 v[3];
    if (deferred == 0) {
        NNS_G3dGeBufferOP_N(0x1b, &jointResult[7], 3);
    }
    if (!(jointResult[0] & 4)) {
        if (deferred != 0) {
            scale = 1;
        } else {
            v[0] = FxMul(jointResult[19], jointResult[4]);
            v[1] = FxMul(jointResult[20], jointResult[5]);
            v[2] = FxMul(jointResult[21], jointResult[6]);
            NNS_G3dGeBufferOP_N(0x1c, v, 3);
        }
    }
    if (!(jointResult[0] & 2)) {
        if (scale) {
            NNS_G3dGeBufferOP_N(0x19, &jointResult[10], 12);
        } else {
            NNS_G3dGeBufferOP_N(0x1a, &jointResult[10], 9);
        }
    } else {
        if (scale) {
            NNS_G3dGeBufferOP_N(0x1c, &jointResult[19], 3);
        }
    }
    if (deferred == 0) {
        NNS_G3dGeBufferOP_N(0x1b, &jointResult[4], 3);
    }
    if (!(jointResult[0] & 1)) {
        NNS_G3dGeBufferOP_N(0x1b, &jointResult[1], 3);
    }
}

MtxSampleFn5820 calcTexMtx_[8] = {
    texmtxCalc_flag_,     texmtxCalc_flagS_,      texmtxCalc_flagR_,  texmtxCalc_flagRS_,
    texmtxCalc_flagT_, texmtxCalc_flagTS_, texmtxCalc_flagTR_, texmtxCalc_flagTRS_,
};
