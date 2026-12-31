// NitroSystem G3d: global state (G3dGlb), matrix helpers, resource setup.
#include <nnsys/private/nns_g3d.h>
#include <nitro/private/geom.h>
#define U16(p, o) (*(u16 *) ((u8 *) (p) + (o)))
#define U32(p, o) (*(u32 *) ((u8 *) (p) + (o)))
#define U8(p, o) (*((u8 *) (p) + (o)))
#define P32(p, o) (*(s32 *) ((u8 *) (p) + (o)))
extern void MIi_CpuCopy32(const void *src, void *dst, u32 size);
extern void MTX_Identity44_(void *m44);      // MTX_Identity44
extern void MTX_Identity33_(void *m33);      // MTX_Identity33
extern void MIi_CpuClearFast(u32 data, void *dst, u32 size);
extern void VEC_CrossProduct(void *a, void *b, void *dst);
extern void VEC_Normalize(void *src, void *dst);
static inline s32 FxMul(s32 a, s32 b) {
    return (s32) (((long long) a * b) >> 12);
}

// G3d global state (G3dGlb): one struct, which every access fits; the base translation/scale and the dirty flags sit at
// 0xe0/0xec/0xfc.
typedef union {
    u32 w[0x99];
    struct {
        u32 pad0[0x38];
        VecFx32 trans;
        VecFx32 scale;
        u32 pad;
        u32 flag;
    } s;
} G3dGlb;
extern G3dGlb NNS_G3dGlb;
extern G3dGlb NNS_G3dGlbAlias; // same address as NNS_G3dGlb: the second literal-pool word of FlushG3dGlb
#define GU (NNS_G3dGlb.w)
extern MtxFx44 gG3dGlbProjMtx, gG3dGlbInvProjMtx, gG3dGlbInvCameraProjMtx;
extern MtxFx43 gG3dGlbCameraMtx, gG3dGlbBaseRot, gG3dGlbInvCameraMtx, gG3dGlbSrtCameraMtx, gG3dGlbInvSrtCameraMtx;
extern u32 gG3dGlbLightVec[], gG3dGlbLightColor[];

void InitG3dGlb(void) {
    u32 *g = GU;
    g[0] = 0x17101610;
    g[1] = 0;
    g[0x48 / 4] = 2;
    g[0x7c / 4] = 0x32323232;
    g[0x90 / 4] = 0x60293130;
    g[0xa4 / 4] = 0x33333333;
    g[0xb8 / 4] = 0x2a1b19;
    MTX_Identity43_(&gG3dGlbCameraMtx);
    MTX_Identity44_(&gG3dGlbProjMtx);
    g[0x80 / 4] = 0x2d8b62d8;
    g[0x84 / 4] = 0x40000200;
    g[0x88 / 4] = 0x40000200 - 0xc0000001;
    g[0x8c / 4] = 0xc0080000;
    g[0x94 / 4] = 0x4210c210;
    g[0x98 / 4] = 0x4210c210;
    g[0x9c / 4] = 0x1f008f;
    g[0xa0 / 4] = 0xc0080000 - 0x90000;
    g[0xa8 / 4] = 0x7fff;
    g[0xac / 4] = 0x4000001f;
    g[0xb0 / 4] = 0x800003e0;
    g[0xb4 / 4] = 0x7e00 - 0x40000200;
    g[0xe0 / 4] = 0;
    g[0xe4 / 4] = 0;
    g[0xe8 / 4] = 0;
    MTX_Identity33_(&gG3dGlbBaseRot);
    g[0xec / 4] = 0x1000;
    g[0xf0 / 4] = 0x1000;
    g[0xf4 / 4] = 0x1000;
    g[0xf8 / 4] = 0;
    g[0xfc / 4] = 0;
    g[0x248 / 4] = 0;
    g[0x244 / 4] = 0;
    g[0x240 / 4] = 0;
    g[0x254 / 4] = 0;
    g[0x24c / 4] = 0;
    g[0x250 / 4] = 0x1000;
    g[0x25c / 4] = 0;
    g[0x258 / 4] = 0;
    g[0x260 / 4] = -0x1000;
}
void FlushG3dGlb(void) {
    NNS_G3dGeBufferOP_N(GU[0], (u32 *) &NNS_G3dGlbAlias + 1, 0x3e);
    GU[0xfc / 4] &= ~1;
    GU[0xfc / 4] &= ~2;
}
void SetG3dGlbTrans(const VecFx32 *trans) {
    if (trans == 0) {
        return;
    }
    NNS_G3dGlb.s.trans = *trans;
    NNS_G3dGlb.s.flag &= ~0xa4;
}
void SetG3dGlbScale(const VecFx32 *scale) {
    if (scale == 0) {
        return;
    }
    NNS_G3dGlb.s.scale = *scale;
    NNS_G3dGlb.s.flag &= ~0xa4;
}
void NNS_G3dGlbLightVector(u32 idx, s32 x, s32 y, s32 z) {
    s32 vx = x >> 3;
    s32 vy = y >> 3;
    s32 vz = z >> 3;
    gG3dGlbLightVec[idx] = (vx & 0x3ff) | ((vy & 0x3ff) << 10) | ((vz & 0x3ff) << 20) | (idx << 30);
}
void NNS_G3dGlbLightColor(u32 idx, u32 color) {
    gG3dGlbLightColor[idx] = color | (idx << 30);
}
void SetG3dGlbDiffAmb(u32 diffuse, u32 ambient, BOOL setVtx) {
    GU[0x94 / 4] = diffuse | (ambient << 16) | ((setVtx != 0) << 15);
}
void SetG3dGlbSpecEmi(u32 specular, u32 emission, BOOL shininess) {
    GU[0x98 / 4] = specular | (emission << 16) | ((shininess != 0) << 15);
}
void *NNS_G3dGlbGetInvV(void) { // inverse of the camera matrix (cached)
    if (!(GU[0xfc / 4] & 8)) {
        MTX_Inverse43(&gG3dGlbCameraMtx, &gG3dGlbInvCameraMtx);
        GU[0xfc / 4] |= 8;
    }
    return &gG3dGlbInvCameraMtx;
}
s32 InvertMtx44(s32 *src, s32 *dstp) { // MTX_Inverse44 (Gauss-Jordan, fixed point)
    s32 tmp[4][4];
    s32(*dst)[4] = (s32(*)[4]) dstp;
    s32 piv, i, j, k, best;
    MI_Copy64B(src, (s32 *) tmp);
    MTX_Identity44_(dstp);
    for (i = 0; i < 4; i++) {
        long long inv;
        piv = i;
        best = 0;
        for (j = i; j < 4; j++) {
            s32 v = tmp[j][i];
            if (v < 0) {
                v = -v;
            }
            if (v > best) {
                piv = j;
                best = v;
            }
        }
        if (best == 0) {
            return -1;
        }
        if (piv != i) {
            for (k = 0; k < 4; k++) {
                s32 t = tmp[i][k];
                tmp[i][k] = tmp[piv][k];
                tmp[piv][k] = t;
                t = dst[i][k];
                dst[i][k] = dst[piv][k];
                dst[piv][k] = t;
            }
        }
        inv = FX_InvFx64c(tmp[i][i]);
        for (k = 0; k < 4; k++) {
            tmp[i][k] = (s32) (((long long) tmp[i][k] * inv + 0x80000000LL) >> 32);
            dst[i][k] = (s32) (((long long) dst[i][k] * inv + 0x80000000LL) >> 32);
        }
        for (j = 0; j < 4; j++) {
            if (j != i) {
                s32 f = tmp[j][i];
                for (k = 0; k < 4; k++) {
                    tmp[j][k] -= FxMul(f, tmp[i][k]);
                    dst[j][k] -= FxMul(f, dst[i][k]);
                }
            }
        }
    }
    return 0;
}
void *GetG3dGlbInvProj(void) { // inverse of the projection matrix (cached)
    if (!(GU[0xfc / 4] & 0x10)) {
        InvertMtx44((s32 *) &gG3dGlbProjMtx, (s32 *) &gG3dGlbInvProjMtx);
        GU[0xfc / 4] |= 0x10;
    }
    return &gG3dGlbInvProjMtx;
}
void calcSrtCameraMtx_(void) { // base matrix = position * base scale, and its inverse
    MTX_Concat43(&gG3dGlbBaseRot, &gG3dGlbCameraMtx, &gG3dGlbSrtCameraMtx);
    MTX_ScaleApply43(&gG3dGlbSrtCameraMtx, &gG3dGlbSrtCameraMtx, GU[0xec / 4], GU[0xf0 / 4], GU[0xf4 / 4]);
    MTX_Inverse43(&gG3dGlbSrtCameraMtx, &gG3dGlbInvSrtCameraMtx);
}
void *NNS_G3dGlbGetWV(void) {
    if (!(GU[0xfc / 4] & 0x80)) {
        calcSrtCameraMtx_();
        GU[0xfc / 4] |= 0x80;
    }
    return &gG3dGlbSrtCameraMtx;
}
void *NNS_G3dGlbGetInvWV(void) {
    if (!(GU[0xfc / 4] & 0x80)) {
        calcSrtCameraMtx_();
        GU[0xfc / 4] |= 0x80;
    }
    return &gG3dGlbInvSrtCameraMtx;
}
void *GetG3dGlbInvCameraProj(void) { // product of the inverse camera and inverse projection matrices (cached)
    MtxFx44 tmp;
    if (!(GU[0xfc / 4] & 0x40)) {
        void *a = NNS_G3dGlbGetInvV();
        void *b = GetG3dGlbInvProj();
        MTX_Copy43To44_(a, &tmp);
        MTX_Concat44(b, &tmp, &gG3dGlbInvCameraProjMtx);
        GU[0xfc / 4] |= 0x40;
    }
    return &gG3dGlbInvCameraProjMtx;
}
BOOL NNSi_G3dAnmBlendMat(void *out, AnmObj *anmObj,
                         u32 idx) { // runs an animation list's callbacks; installed at RObj+0xc,
    // which the material handler calls per material
    BOOL r = 0;
    if (anmObj == 0) {
        return 0;
    }
    do {
        if (idx < anmObj->mapCount && (anmObj->map[idx] & 0x300) == 0x100) {
            void (*cb)(void *, AnmObj *, u32) = (void (*)(void *, AnmObj *, u32)) anmObj->mAnmFunc;
            if (cb != 0) {
                cb(out, anmObj, anmObj->map[idx] & 0xff);
                r = 1;
            }
        }
        anmObj = anmObj->next;
    } while (anmObj != 0);
    return r;
}
void blendScaleVec_(s32 *sum, s32 *addend, s32 ratio, u32 flag) { // accumulate a weighted vector
    if (flag != 0) {
        sum[0] += ratio;
        sum[1] += ratio;
        sum[2] += ratio;
    } else {
        sum[0] += (ratio * addend[0]) >> 12;
        sum[1] += (ratio * addend[1]) >> 12;
        sum[2] += (ratio * addend[2]) >> 12;
    }
}

typedef struct {
    u32 flags;
    s32 trans[3];
    s32 pivot[3];
    s32 pivot2[3];
    s32 rot[9];
    s32 rot2[3];
    s32 scale[3];
} JntResult;
BOOL NNSi_G3dAnmBlendJnt(u8 *out, AnmObj *list, u32 idx) { // blend the joint animations of a node
    u8 tmp[0x58];
    u8 keep[0x18];
    AnmObj *o;
    s32 total;
    s32 count;
    AnmObj *last;
    s32 n;
    s32 w;
    if (list == 0) {
        return 0;
    }
    if (list->next == 0) {
        if (idx < list->mapCount) {
            if ((list->map[idx] & 0x300) == 0x100) {
                void (*cb)(void *, AnmObj *, u32) = (void (*)(void *, AnmObj *, u32)) list->mAnmFunc;
                if (cb == 0) {
                    return 0;
                }
                cb(out, list, list->map[idx] & 0xff);
                return 1;
            }
            return 0;
        }
        return 0;
    }
    total = 0;
    count = 0;
    n = 0;
    o = list;
    do {
        if (idx < o->mapCount && (o->map[idx] & 0x300) == 0x100) {
            if (o->weight > 0x1000) {
                total += 0x1000;
            } else if (o->weight > 0) {
                total += o->weight;
            }
            last = o;
            count++;
        }
        o = o->next;
    } while (o != 0);
    if (total == 0) {
        return 0;
    }
    if (count == 1) {
        void (*cb)(void *, AnmObj *, u32) = (void (*)(void *, AnmObj *, u32)) last->mAnmFunc;
        u32 mi = last->map[idx];
        if (cb == 0) {
            return 0;
        }
        cb(out, last, mi & 0xff);
        return 1;
    }
    MIi_CpuClearFast(0, out, 0x58);
    U32(out, 0) = -1;
    do {
        if (idx < list->mapCount && (list->map[idx] & 0x300) == 0x100 && list->weight > 0 && list->mAnmFunc != 0) {
            ((void (*)(void *, AnmObj *, u32)) list->mAnmFunc)(tmp, list, list->map[idx] & 0xff);
            if (n == 0) {
                MIi_CpuCopy32(tmp + 0x28, keep + 0xc, 12);
                MIi_CpuCopy32(tmp + 0x40, keep, 12);
            }
            if (total == 0x1000) {
                w = list->weight;
            } else {
                w = FX_Div(list->weight, total);
            }
            blendScaleVec_((s32 *) (out + 4), (s32 *) (tmp + 4), w, U32(tmp, 0) & 1);
            blendScaleVec_((s32 *) (out + 0x10), (s32 *) (tmp + 0x10), w, U32(tmp, 0) & 8);
            blendScaleVec_((s32 *) (out + 0x1c), (s32 *) (tmp + 0x1c), w, U32(tmp, 0) & 0x10);
            if (!(U32(tmp, 0) & 4)) {
                P32(out, 0x4c) += FxMul(w, P32(tmp, 0x4c));
                P32(out, 0x50) += FxMul(w, P32(tmp, 0x50));
                P32(out, 0x54) += FxMul(w, P32(tmp, 0x54));
            }
            if (!(U32(tmp, 0) & 2)) {
                P32(out, 0x28) += (w * P32(tmp, 0x28)) >> 12;
                P32(out, 0x2c) += (w * P32(tmp, 0x2c)) >> 12;
                P32(out, 0x30) += (w * P32(tmp, 0x30)) >> 12;
                P32(out, 0x34) += (w * P32(tmp, 0x34)) >> 12;
                P32(out, 0x38) += (w * P32(tmp, 0x38)) >> 12;
                P32(out, 0x3c) += (w * P32(tmp, 0x3c)) >> 12;
            } else {
                P32(out, 0x28) += w;
                P32(out, 0x38) += w;
            }
            U32(out, 0) &= U32(tmp, 0);
        }
        list = list->next;
        n++;
    } while (list != 0);
    VEC_CrossProduct(out + 0x28, out + 0x34, out + 0x40);
    if (P32(out, 0x28) == 0 && P32(out, 0x2c) == 0 && P32(out, 0x30) == 0) {
        MIi_CpuCopy32(keep + 0xc, out + 0x28, 12);
    } else {
        VEC_Normalize(out + 0x28, out + 0x28);
    }
    if (P32(out, 0x40) == 0 && P32(out, 0x44) == 0 && P32(out, 0x48) == 0) {
        MIi_CpuCopy32(keep, out + 0x40, 12);
    } else {
        VEC_Normalize(out + 0x40, out + 0x40);
    }
    VEC_CrossProduct(out + 0x40, out + 0x28, out + 0x34);
    return 1;
}
BOOL NNSi_G3dAnmBlendVis(u32 *out, AnmObj *anmObj,
                         u32 idx) { // OR together the visibility results of all animations of a node
    BOOL r = 0;
    u32 t;
    *out = 0;
    do {
        if (idx < anmObj->mapCount && (anmObj->map[idx] & 0x300) == 0x100 && anmObj->mAnmFunc != 0) {
            ((void (*)(void *, AnmObj *, u32)) anmObj->mAnmFunc)(&t, anmObj, anmObj->map[idx] & 0xff);
            *out |= t;
            r = 1;
        }
        anmObj = anmObj->next;
    } while (anmObj != 0);
    return r;
}
// Sends the buffered commands (FlushFifoCommandBuffer), then reads the clip matrix into a (as 4x3) and the vector
// matrix into b, each only when non-NULL.
void NNS_G3dGetCurrentMtx(MtxFx43 *posMtx, MtxFx33 *vecMtx) {
    MtxFx44 buf;
    FlushFifoCommandBuffer();
    *(volatile u32 *) 0x4000440 = 0;
    *(volatile u32 *) 0x4000444 = 0;
    *(volatile u32 *) 0x4000454 = 0;
    if (posMtx != 0) {
        while (G3X_GetClipMtx(&buf) != 0) {
        }
        MTX_Copy44To43_(&buf, posMtx);
    }
    if (vecMtx != 0) {
        while (G3X_GetVectorMtx(vecMtx) != 0) {
        }
    }
    *(volatile u32 *) 0x4000448 = 1;
    *(volatile u32 *) 0x4000440 = 2;
}
extern void G3X_Init(void);
void InitG3d(void) {
    u32 v;
    G3X_Init();
    InitG3dGlb();
    v = *(volatile u32 *) 0x4000600;
    *(volatile u32 *) 0x4000600 = (v & ~0xc0000000) | 0x80000000;
}

extern u32 GetTexSize(ResTex *t);
extern u32 GetTex4x4Size(ResTex *t);
extern u32 GetPlttSize(ResTex *t);
extern void NNS_G3dTexSetTexKey(ResTex *t, u32 key, u32 key4x4);
extern void SetPlttKey(ResTex *t, u32 key);
extern void LoadResTex(ResTex *t, BOOL begin);
extern void LoadResPltt(ResTex *t, BOOL begin);
extern void TakeTexKeys(ResTex *t, u32 *key, u32 *key4x4);
extern u32 TakePlttKey(ResTex *t);
extern BOOL ApplyResTexToMdlSet(ResMdlSet *set, ResTex *t);
extern void RemoveResTexFromMdlSet(ResMdlSet *set);
extern u32 (*NNS_GfdDefaultFuncAllocTexVram)(u32 size, int is4x4, u32 opt);
extern int (*NNS_GfdDefaultFuncFreeTexVram)(u32 key);
extern u32 (*NNS_GfdDefaultFuncAllocPlttVram)(u32 size, int is4pltt, u32 opt);
extern int (*NNS_GfdDefaultFuncFreePlttVram)(u32 key);

static inline u8 *MatByIdx2(ResMat *mat, u32 idx) {
    if (mat != 0) {
        u32 *e = DictEntry(&mat->dict, idx);
        if (e != 0) {
            return (u8 *) mat + *e;
        }
    }
    return 0;
}
BOOL SetupResFile(void *file) { // allocate VRAM, upload textures, bind
    u32 magic = U32(file, 0);
    ResTex *tex;
    BOOL ok1;
    BOOL ok2;
    u32 sz4x4;
    u32 szP;
    u32 key;
    BOOL ok3;
    u32 key4x4;
    u32 keyP;
    u32 sz;
    switch (magic) {
        case 0x30414342:
        case 0x30414d42:
        case 0x30415642:
        case 0x30415442:
        case 0x30505442:
            goto yes;
        case 0x30444d42:
        case 0x30585442:
            break;
        default:
            goto no;
    }
    ok1 = 1;
    ok2 = 1;
    ok3 = 1;
    tex = NNS_G3dGetTex(file);
    if (tex != 0) {
        sz = GetTexSize(tex);
        sz4x4 = GetTex4x4Size(tex);
        szP = GetPlttSize(tex);
        if (sz != 0) {
            key = NNS_GfdDefaultFuncAllocTexVram(sz, 0, 0);
            if (key == 0) {
                ok1 = 0;
            }
        } else {
            key = 0;
        }
        if (sz4x4 != 0) {
            key4x4 = NNS_GfdDefaultFuncAllocTexVram(sz4x4, 1, 0);
            if (key4x4 == 0) {
                ok2 = 0;
            }
        } else {
            key4x4 = 0;
        }
        if (szP != 0) {
            keyP = NNS_GfdDefaultFuncAllocPlttVram(szP, tex->tex4x4Loaded & 0x8000, 0);
            if (keyP == 0) {
                ok3 = 0;
            }
        } else {
            keyP = 0;
        }
        if (!(ok1 && ok2 && ok3)) {
            if (ok3) {
                NNS_GfdDefaultFuncFreePlttVram(keyP);
            }
            if (ok2) {
                NNS_GfdDefaultFuncFreeTexVram(key4x4);
            }
            if (ok1) {
                NNS_GfdDefaultFuncFreeTexVram(key);
            }
            return 0;
        }
        NNS_G3dTexSetTexKey(tex, key, key4x4);
        SetPlttKey(tex, keyP);
        LoadResTex(tex, 1);
        LoadResPltt(tex, 1);
    }
    if (U32(file, 0) == 0x30444d42) {
        ResMdlSet *set = NNS_G3dGetMdlSet(file);
        if (tex != 0) {
            ApplyResTexToMdlSet(set, tex);
        }
    }
    return 1;
yes:
    return 1;
no:
    return 0;
}
void ReleaseResFile(void *file) { // release what SetupResFile set up
    u32 magic = U32(file, 0);
    ResTex *tex;
    u32 keyP, key, key4x4;
    switch (magic) {
        case 0x30414342:
        case 0x30414d42:
        case 0x30415642:
        case 0x30415442:
        case 0x30505442:
            return;
        case 0x30444d42: {
            ResMdlSet *set = NNS_G3dGetMdlSet(file);
            if (NNS_G3dGetTex(file) != 0) {
                RemoveResTexFromMdlSet(set);
            }
        } break;
        case 0x30585442:
            break;
        default:
            return;
    }
    tex = NNS_G3dGetTex(file);
    if (tex == 0) {
        return;
    }
    keyP = TakePlttKey(tex);
    TakeTexKeys(tex, &key, &key4x4);
    if (keyP != 0) {
        NNS_GfdDefaultFuncFreePlttVram(keyP);
    }
    if (key4x4 != 0) {
        NNS_GfdDefaultFuncFreeTexVram(key4x4);
    }
    if (key != 0) {
        NNS_GfdDefaultFuncFreeTexVram(key);
    }
}
void SetAllMaterialFlagBits(u8 *mdl, BOOL set, u32 mask) { // set or clear bits in every material's 16-bit flags
    u32 n = U8(mdl, 0x18);
    u32 i;
    ResMat *mat;
    if (mdl != 0 && U32(mdl, 8) != 0) {
        mat = (ResMat *) (mdl + U32(mdl, 8));
    } else {
        mat = 0;
    }
    for (i = 0; i < n; i++) {
        u16 *m = (u16 *) MatByIdx2(mat, i);
        if (set) {
            m[0x1e / 2] |= mask;
        } else {
            m[0x1e / 2] &= ~mask;
        }
    }
}
void SetAllMaterialPolyAttrMaskBits(u8 *mdl, BOOL set, u32 mask) { // set or clear bits in every material's 32-bit flags
    u32 n = U8(mdl, 0x18);
    u32 i;
    ResMat *mat;
    if (mdl != 0 && U32(mdl, 8) != 0) {
        mat = (ResMat *) (mdl + U32(mdl, 8));
    } else {
        mat = 0;
    }
    for (i = 0; i < n; i++) {
        u32 *m = (u32 *) MatByIdx2(mat, i);
        u32 v = m[0x10 / 4];
        if (set) {
            v |= mask;
        } else {
            v &= ~mask;
        }
        m[0x10 / 4] = v;
    }
}

// Lookup of a 16-byte name in a resource dictionary (linear for small dictionaries, Patricia tree otherwise).
static inline BOOL NameEq(const u32 *lhs, const u32 *rhs) {
    return lhs[0] == rhs[0] && lhs[1] == rhs[1] && lhs[2] == rhs[2] && lhs[3] == rhs[3];
}
void *FindDictEntryByName(Dict *dictp, const char *namep) { // data pointer by name, or NULL
    u8 *dict = (u8 *) dictp;
    const u32 *name = (const u32 *) namep;
    u8 n;
    u32 i;
    if (name == 0) {
        return 0;
    }
    n = U8(dict, 1);
    if (n < 16) {
        u32 n0 = name[0], n1 = name[1], n2 = name[2], n3 = name[3];
        for (i = 0; i < U8(dict, 1); i++) {
            u32 *e4 = (u32 *) DictName((Dict *) dict, i);
            if (e4[0] == n0 && e4[1] == n1 && e4[2] == n2 && e4[3] == n3) {
                if (dict != 0 && i < n) {
                    u8 *e = dict + *(u16 *) (dict + 6);
                    return e + 4 + *(u16 *) e * i;
                }
                return 0;
            }
        }
    } else {
        u8 *t = dict + 8;
        u8 *node;
        u8 *prev;
        u8 ref;
        u32 idx;
        u8 *ent;
        if (U8(t, 1) != 0) {
            node = t + U8(t, 1) * 4;
            ref = U8(node, 0);
            prev = t;
            while (U8(prev, 0) > ref) {
                u32 bit = (name[ref >> 5] >> (ref & 0x1f)) & 1;
                u32 next = U8(node, bit + 1);
                prev = node;
                node = t + next * 4;
                ref = U8(node, 0);
            }
            idx = U8(node, 3);
            if (dict != 0 && idx < n) {
                u8 *e = dict + *(u16 *) (dict + 6);
                ent = e + *(u16 *) (e + 2) + idx * 16;
            } else {
                ent = 0;
            }
            if (NameEq((u32 *) ent, name)) {
                if (dict != 0 && idx < n) {
                    u8 *e = dict + *(u16 *) (dict + 6);
                    return e + 4 + *(u16 *) e * idx;
                }
                return 0;
            }
        }
    }
    return 0;
}
s32 FindDictIndexByName(Dict *dictp, const u8 *namep) { // index by name, or -1
    u8 *dict = (u8 *) dictp;
    const u32 *name = (const u32 *) namep;
    u8 n;
    u32 i;
    if (name == 0) {
        return -1;
    }
    n = U8(dict, 1);
    if (n < 16) {
        u32 n0 = name[0], n1 = name[1], n2 = name[2], n3 = name[3];
        for (i = 0; i < U8(dict, 1); i++) {
            u32 *e4 = (u32 *) DictName((Dict *) dict, i);
            if (e4[0] == n0 && e4[1] == n1 && e4[2] == n2 && e4[3] == n3) {
                return i;
            }
        }
    } else {
        u8 *t = dict + 8;
        u8 *node;
        u8 *prev;
        u8 ref;
        u8 *ent;
        if (U8(t, 1) != 0) {
            node = t + U8(t, 1) * 4;
            ref = U8(node, 0);
            prev = t;
            while (U8(prev, 0) > ref) {
                u32 bit = (name[ref >> 5] >> (ref & 0x1f)) & 1;
                u32 next = U8(node, bit + 1);
                prev = node;
                node = t + next * 4;
                ref = U8(node, 0);
            }
            i = U8(node, 3);
            if (dict != 0 && i < n) {
                u8 *e = dict + *(u16 *) (dict + 6);
                ent = e + *(u16 *) (e + 2) + i * 16;
            } else {
                ent = 0;
            }
            if (NameEq((u32 *) ent, name)) {
                return i;
            }
        }
    }
    return -1;
}

G3dGlb NNS_G3dGlb;
