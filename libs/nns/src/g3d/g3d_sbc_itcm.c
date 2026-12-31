// NitroSystem G3d SBC renderer and its opcode handlers, in ITCM.
#include <nnsys/private/g3d_rs.h>
#include "registers.h"
#include <nitro/private/geom.h>

// material flag bits to the colour mask they select
extern const u32 matColorMask_[8];
// per pivot slot of a compressed rotation matrix: the output slots of a, b, +-b and +-a
extern const u8 sbcPivotUtil_[9][4];
extern u32 NNS_G3dGlb[];
extern MatSt gMatCache[];
extern MtxFx43 gG3dGlbCameraMtx;
extern SbcFn NNS_G3dFuncSbcTable[];                       // SBC opcode handlers, low 5 bits of the command byte
typedef void (*SbcTransFn)(u32 *m, s32 *v, u8 *idx, u32 flags);
typedef void (*SbcSendFn)(u32 *m);
extern SbcTransFn NNS_G3dGetJointScale_FuncArray[];
extern SbcSendFn NNS_G3dSendJointSRT_FuncArray[];
extern SbcSendFn NNS_G3dSendTexSRT_FuncArray[];
typedef struct MatRes MatRes;
typedef void (*SbcMatFn)(Rs *, u32, MatRes *, u32);
extern SbcMatFn NNS_G3dFuncSbcMatTable[];   // material handlers
typedef void (*SbcShpFn)(Rs *, u32, u32 *, u32);
extern SbcShpFn NNS_G3dFuncSbcShpTable[];   // dShp entry handlers (opcode 5; the entry's first u16
                                 // selects; 0 sends its command block)

extern s32 VEC_Mag(const s32 *v);
extern void VEC_Normalize(const s32 *src, s32 *dst);
extern void *NNS_G3dGlbGetWV(void);
extern void *NNS_G3dGlbGetInvWV(void);
extern void *NNS_G3dGlbGetInvV(void);
#define GXFIFO (reg_G3X_GXFIFO)

// Two geometry-command blocks kept in ITCM in front of the renderer: MTX_POP(1), MTX_MODE(2), MTX_LOAD_4x3, MTX_SCALE.
// NNSi_G3dFuncSbc_BB and NNSi_G3dFuncSbc_BBY fill in the translation and scale (and the second block's rotation) before
// sending.
typedef struct {
    u32 op; // packed command bytes 0x12, 0x10, 0x17, 0x1b
    u32 pop;
    u32 mode;
    s32 mtx[9]; // 3x3 part of the 4x3 load
    s32 trans[3];
    s32 scale[3];
} EnvCmd;

#pragma define_section ITCMDATA ".text"                                                                                \
                                ".text"
#pragma section ITCMDATA begin
EnvCmd gSbcBillboardCommands[2] = {
    {0x1b171012, 1, 2, {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000}, {0, 0, 0}, {0, 0, 0}},
    {0x1b171012, 1, 2, {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000}, {0, 0, 0}, {0, 0, 0}},
};
#pragma section ITCMDATA end
extern void G3_LoadMtx43(void *p);
extern u8 gEvpCache[]; // per-matrix cache entries, 100 bytes each: 4x4 position matrix then 3x3 normal matrix
#define MTX_MODE (reg_G3_MTX_MODE)
#define MTX_STORE (reg_G3_MTX_STORE)
#define MTX_RESTORE (reg_G3_MTX_RESTORE)
#define MTX_IDENTITY (reg_G3_MTX_IDENTITY)
#define NRM(k) acc.nrm[k] += (w64 * prevNrm->_[k]) >> 12
#define NRMALL                                                                                                         \
    NRM(0);                                                                                                            \
    NRM(1);                                                                                                            \
    NRM(2);                                                                                                            \
    NRM(3);                                                                                                            \
    NRM(4);                                                                                                            \
    NRM(5);                                                                                                            \
    NRM(6);                                                                                                            \
    NRM(7);                                                                                                            \
    NRM(8);
#define POS(k, e) acc.pos[k] += ((s64) (s32) w64 * pos->_[e]) >> 12

void G3dDrawInternal_Loop_(Rs *rs) {
    do {
        u32 c;
        rs->flag &= ~0x40;
        c = *rs->cmd;
        NNS_G3dFuncSbcTable[c & 0x1f](rs, c & 0xe0);
    } while (!(rs->flag & 0x20));
}

static inline u8 *ResAt(u8 *m, int ofs) {
    u32 o;
    if (m != 0 && (o = *(u32 *) (m + ofs)) != 0) {
        return m + o;
    }
    return 0;
}

void G3dDrawInternal_(Rs *rs, RObj *obj) {
    MIi_CpuClearFast(0, rs, 0x188);
    rs->nodeCacheBits[0] = 1;
    rs->flag = 1;
    if (obj->sbcOverride) {
        rs->cmd = obj->sbcOverride;
    } else {
        rs->cmd = obj->mdl + *(u32 *) (obj->mdl + 4);
    }
    rs->obj = obj;
    rs->dNode = obj->mdl != 0 ? (Dict *) (obj->mdl + 0x40) : 0;
    rs->dMat = (ResMat *) ResAt(obj->mdl, 8);
    rs->dShp = (Dict *) ResAt(obj->mdl, 0xc);
    rs->mFuncJntScale = NNS_G3dGetJointScale_FuncArray[obj->mdl[0x15]];
    rs->mFuncJntMtx = NNS_G3dSendJointSRT_FuncArray[obj->mdl[0x15]];
    rs->mFuncTexMtx = NNS_G3dSendTexSRT_FuncArray[obj->mdl[0x16]];
    rs->mdlScale = *(s32 *) (obj->mdl + 0x1c);
    rs->mdlScaleInv = *(s32 *) (obj->mdl + 0x20);
    if (*(u32 *) ((u8 *) obj + 0x20) != 0 && ((u8 *) obj)[0x24] < 0x20) {
        rs->slot[((u8 *) obj)[0x24]] = *(void **) ((u8 *) obj + 0x20);
        rs->slotStage[((u8 *) obj)[0x24]] = ((u8 *) obj)[0x25];
    }
    if (obj->flag & 1) {
        rs->flag |= 0x80;
    }
    if (obj->flag & 2) {
        rs->flag |= 0x100;
    }
    if (obj->flag & 4) {
        rs->flag |= 0x200;
    }
    if (obj->flag & 8) {
        rs->flag |= 0x400;
    }
    if (*(void (**)(Rs *))((u8 *) obj + 0x28) != 0) {
        (*(void (**)(Rs *))((u8 *) obj + 0x28))(rs);
    }
    G3dDrawInternal_Loop_(rs);
    obj->flag &= ~1;
}

typedef struct BitNode {
    u8 pad0[0x10];
    struct BitNode *next; // 0x10
    u8 pad14[5];
    u8 count; // 0x19
    u16 info[1]; // 0x1a
} BitNode;

void SbcUpdateHintVec_(u32 *bits, BitNode *node) {
    if (node == 0) {
        return;
    }
    do {
        int i;
        for (i = 0; i < node->count; i++) {
            if (node->info[i] & 0x100) {
                bits[i >> 5] |= 1 << (i & 0x1f);
            }
        }
        node = node->next;
    } while (node != 0);
}

void NNS_G3dDraw(void *p) {
    u8 *o = (u8 *) p;
    if ((*(u32 *) o & 0x10) == 0x10) {
        MIi_CpuClear32(0, o + 0x3c, 8);
        MIi_CpuClear32(0, o + 0x44, 8);
        MIi_CpuClear32(0, o + 0x4c, 8);
        if (*(BitNode **) (o + 8) != 0) {
            SbcUpdateHintVec_((u32 *) (o + 0x3c), *(BitNode **) (o + 8));
        }
        if (*(BitNode **) (o + 0x10) != 0) {
            SbcUpdateHintVec_((u32 *) (o + 0x44), *(BitNode **) (o + 0x10));
        }
        if (*(BitNode **) (o + 0x18) != 0) {
            SbcUpdateHintVec_((u32 *) (o + 0x4c), *(BitNode **) (o + 0x18));
        }
        *(u32 *) o &= ~0x10;
    }
    G3dDrawInternal_(NNS_G3dRS, (RObj *) o);
}

void NNSi_G3dFuncSbc_NOP(Rs *rs, u32 op) {
    rs->cmd++;
}

void NNSi_G3dFuncSbc_RET(Rs *rs, u32 op) {
    rs->flag |= 0x20;
}

void NNSi_G3dFuncSbc_NODE(Rs *rs, u32 op) {
    if (!(rs->flag & 0x200)) {
        u32 idx = rs->cmd[1];
        RObj *o;
        rs->curVisNode = idx;
        rs->flag |= 4;
        rs->pVis = &rs->visStore;
        o = rs->obj;
        if (*(u32 *) ((u8 *) o + 0x18) == 0 || !(*(u32 *) ((u8 *) o + 0x4c + (idx >> 5) * 4) & (1 << (idx & 0x1f))) ||
            (*(int (**)(s32 *, u32, u32))((u8 *) o + 0x1c))(rs->pVis, *(u32 *) ((u8 *) o + 0x18), idx) == 0) {
            *rs->pVis = rs->cmd[2] & 1;
        }
        if (*rs->pVis != 0) {
            rs->flag |= 1;
        } else {
            rs->flag &= ~1;
        }
    }
    rs->cmd += 3;
}

void NNSi_G3dFuncSbc_MTX(Rs *rs, u32 op) {
    u32 arg;
    if (!(rs->flag & 0x200) && (rs->flag & 1)) {
        arg = rs->cmd[1];
        if (!(rs->flag & 0x100)) {
            NNS_G3dGeBufferOP_N(0x14, &arg, 1);
        }
    }
    rs->cmd += 2;
}

static inline MatRes *MatLookup(ResMat *mat, u32 idx) {
    if (mat != 0) {
        u32 *e = DictEntry(&mat->dict, idx);
        if (e != 0) {
            return (MatRes *) ((u8 *) mat + *e);
        }
    }
    return 0;
}

void NNSi_G3dFuncSbc_MAT_InternalDefault(Rs *rs, u32 op, MatRes *md, u32 idx) {
    MatSt *cur;
    MatSt *buf;
    u32 *g;
    rs->curMat = idx;
    rs->flag |= 8;
    rs->pMat = rs->matStore;
    buf = *(MatSt **) ((u8 *) rs->obj + 0x38);
    if (buf != 0 && !(rs->flag & 0x80)) {
        cur = buf + idx;
        goto done;
    }
    if ((op == 0x20 || op == 0x40) && (rs->matDone[idx >> 5] & (1 << (idx & 0x1f)))) {
        if (buf != 0) {
            cur = buf + idx;
        } else {
            cur = gMatCache + idx;
        }
        goto done;
    }
    if (buf != 0) {
        rs->matDone[idx >> 5] |= 1 << (idx & 0x1f);
        cur = *(MatSt **) ((u8 *) rs->obj + 0x38) + idx;
    } else if (op == 0x40) {
        rs->matDone[idx >> 5] |= 1 << (idx & 0x1f);
        cur = gMatCache + idx;
    } else {
        cur = (MatSt *) rs->matStore;
    }
    cur->flag = 0;
    if (MatLookup(rs->dMat, idx)->flag & 0x20) {
        cur->flag |= 0x20;
    }
    g = NNS_G3dGlb;
    {
        u32 m = matColorMask_[(md->flag >> 6) & 7];
        cur->diffAmb = (g[0x94 / 4] & ~m) | (md->diffAmb & m);
        m = matColorMask_[(md->flag >> 9) & 7];
        cur->specEmi = (g[0x98 / 4] & ~m) | (md->specEmi & m);
        m = md->polyMask;
        cur->polyAttr = (g[0x9c / 4] & ~m) | (md->polyAttr & m);
    }
    cur->texParam = md->texParam;
    cur->plttBase = md->plttBase;
    if (md->flag & 1) {
        s32 *t = md->texMtx;
        if (!(md->flag & 2)) {
            cur->scaleS = t[0];
            cur->scaleT = t[1];
            t += 2;
        } else {
            cur->flag |= 1;
        }
        if (!(md->flag & 4)) {
            cur->rotSin = ((s16 *) t)[0];
            cur->rotCos = ((s16 *) t)[1];
            t += 1;
        } else {
            cur->flag |= 2;
        }
        if (!(md->flag & 8)) {
            cur->transS = t[0];
            cur->transT = t[1];
        } else {
            cur->flag |= 4;
        }
        cur->flag |= 8;
    }
    {
        RObj *o = rs->obj;
        u32 cb = *(u32 *) ((u8 *) o + 8);
        if (cb != 0 && (*(u32 *) ((u8 *) o + 0x3c + (idx >> 5) * 4) & (1 << (idx & 0x1f)))) {
            (*(void (**)(MatSt *, u32, u32))((u8 *) o + 0xc))(cur, cb, idx);
        }
    }
    if (cur->flag & 0x18) {
        cur->texW = md->texW;
        cur->texH = md->texH;
        cur->scaleW = md->scaleW;
        cur->scaleH = md->scaleH;
    }
done:
    rs->pMat = cur;
    if (cur->polyAttr & 0x1f0000) {
        u32 cmd[7];
        if (cur->flag & 0x20) {
            cur->polyAttr &= ~0x1f0000;
        }
        rs->flag &= ~2;
        if (rs->flag & 0x100) {
            return;
        }
        cmd[0] = 0x293130;
        cmd[1] = cur->diffAmb;
        cmd[2] = cur->specEmi;
        cmd[3] = cur->polyAttr;
        cmd[4] = 0x2b2a;
        cmd[5] = cur->texParam;
        cmd[6] = cur->plttBase;
        NNS_G3dGeBufferOP_N(cmd[0], &cmd[1], 6);
        if (cur->flag & 0x18) {
            ((void (*)(MatSt *)) rs->mFuncTexMtx)(cur);
        }
    } else {
        rs->flag |= 2;
    }
}

static inline u16 *DictPtr(ResMat *mat, u32 idx) {
    u16 *p;
    if (mat != 0) {
        u32 *e = DictEntry(&mat->dict, idx);
        if (e != 0) {
            return (u16 *) ((u8 *) mat + *e);
        }
    }
    return 0;
}

void NNSi_G3dFuncSbc_MAT(Rs *rs, u32 op) {
    if (!(rs->flag & 0x200)) {
        u32 idx = rs->cmd[1];
        if ((rs->flag & 1) || !(rs->flag & 8) || idx != rs->curMat) {
            u16 *p = DictPtr(rs->dMat, idx);
            NNS_G3dFuncSbcMatTable[*p](rs, op, (MatRes *) p, idx);
        }
    }
    rs->cmd += 2;
}

void NNSi_G3dFuncSbc_SHP_InternalDefault(Rs *rs, u32 op, u32 *data, u32 v1) {
    if (!(rs->flag & 0x100)) {
        SendFifoCommandBlock((u8 *) data + data[2], data[3]);
    }
}

static inline u16 *DictPtr2(Dict *dict, u32 idx) {
    if (dict != 0) {
        u32 *e = DictEntry(dict, idx);
        if (e != 0) {
            return (u16 *) ((u8 *) dict + *e);
        }
    }
    return 0;
}

void NNSi_G3dFuncSbc_SHP(Rs *rs, u32 op) {
    if (!(rs->flag & 0x200) && (rs->flag & 1) && !(rs->flag & 2)) {
        u32 idx = rs->cmd[1];
        u16 *p = DictPtr2(rs->dShp, idx);
        NNS_G3dFuncSbcShpTable[*p](rs, op, (u32 *) p, idx);
    }
    rs->cmd += 2;
}

static inline NodeRes *NodePtr(Dict *dict, u32 idx) {
    if (dict != 0) {
        u32 *e = DictEntry(dict, idx);
        if (e != 0) {
            return (NodeRes *) ((u8 *) dict + *e);
        }
    }
    return 0;
}

void NNSi_G3dFuncSbc_NODEDESC(Rs *rs, u32 op) {
    u32 arg;
    u32 arg2;
    u32 arg3;
    u32 idx = rs->cmd[1];
    u32 len = 4;
    NodeSt *s;
    u8 *buf;
    int cached;
    int skip;
    rs->curNode = idx;
    rs->flag |= 0x10;
    if (rs->flag & 0x400) {
        if (op == 0x40 || op == 0x60) {
            len++;
        }
        if (op == 0x20 || op == 0x60) {
            len++;
            if (!(rs->flag & 0x100)) {
                arg = rs->cmd[4];
                NNS_G3dGeBufferOP_N(0x14, &arg, 1);
            }
        }
        rs->cmd += len;
        return;
    }
    if (op == 0x40 || op == 0x60) {
        if (op == 0x40) {
            arg2 = rs->cmd[4];
        } else {
            arg2 = rs->cmd[5];
        }
        len++;
        if (!(rs->flag & 0x100)) {
            NNS_G3dGeBufferOP_N(0x14, &arg2, 1);
        }
    }
    s = (NodeSt *) rs->nodeStore;
    rs->pNode = s;
    buf = *(u8 **) ((u8 *) rs->obj + 0x34);
    if (buf != 0) {
        s = (NodeSt *) (buf + idx * 0x58);
        cached = !(rs->flag & 0x80);
    } else {
        cached = 0;
    }
    if (!cached) {
        NodeRes *n;
        s32 *p;
        s->flag = 0;
        if (*(u32 *) ((u8 *) rs->obj + 0x10) != 0 &&
            (*(int (**)(NodeSt *, u32, u32))((u8 *) rs->obj + 0x14))(s, *(u32 *) ((u8 *) rs->obj + 0x10), idx) != 0) {
            goto emit;
        }
        n = NodePtr(rs->dNode, idx);
        p = n->data;
        if (n->flag & 1) {
            s->flag |= 4;
        } else {
            s->trans[0] = p[0];
            s->trans[1] = p[1];
            s->trans[2] = p[2];
            p += 3;
        }
        if (n->flag & 2) {
            s->flag |= 2;
        } else if (n->flag & 8) {
            u32 k = (n->flag & 0xf0) >> 4;
            s32 a = ((s16 *) p)[1];
            s32 b = ((s16 *) p)[0];
            MI_Zero36B(s->mtx);
            s->mtx[k] = (n->flag & 0x100) ? -0x1000 : 0x1000;
            s->mtx[(&sbcPivotUtil_[0][0])[k * 4]] = b;
            s->mtx[(&sbcPivotUtil_[0][1])[k * 4]] = a;
            s->mtx[(&sbcPivotUtil_[0][2])[k << 2]] = (n->flag & 0x200) ? -a : a;
            s->mtx[(&sbcPivotUtil_[0][3])[k << 2]] = (n->flag & 0x400) ? -b : b;
            p += 1;
        } else {
            s->mtx[0] = n->mMtx00;
            s->mtx[1] = ((s16 *) p)[0];
            s->mtx[2] = ((s16 *) p)[1];
            s->mtx[3] = ((s16 *) p)[2];
            s->mtx[4] = ((s16 *) p)[3];
            s->mtx[5] = ((s16 *) p)[4];
            s->mtx[6] = ((s16 *) p)[5];
            s->mtx[7] = ((s16 *) p)[6];
            s->mtx[8] = ((s16 *) p)[7];
            p += 4;
        }
        (*(void (**)(NodeSt *, s32 *, u8 *, u32)) & rs->mFuncJntScale)(s, p, rs->cmd, n->flag);
    }
emit:
    rs->pNode = s;
    if (!(rs->flag & 0x100)) {
        (*(void (**)(NodeSt *)) & rs->mFuncJntMtx)(rs->pNode);
    }
    rs->pNode = 0;
    skip = 0;
    if (rs->slot[6] != 0) {
        skip = rs->slotStage[6];
    }
    if (skip == 3) {
        rs->flag &= ~0x40;
        ((void (*)(Rs *)) rs->slot[6])(rs);
        skip = rs->flag & 0x40;
    } else {
        skip = 0;
    }
    if (op == 0x20 || op == 0x60) {
        len++;
        if (skip == 0 && !(rs->flag & 0x100)) {
            arg3 = rs->cmd[4];
            NNS_G3dGeBufferOP_N(0x13, &arg3, 1);
        }
    }
    rs->cmd += len;
}

void NNSi_G3dFuncSbc_BB(Rs *rs, u32 op) {
    MtxFx44 clip;
    MtxFx44 t1;
    MtxFx44 t2;
    u32 arg2;
    u32 arg3;
    u32 len = 2;
    s32 *v0 = gSbcBillboardCommands[0].trans;
    s32 *v1 = gSbcBillboardCommands[0].scale;
    u32 g;
    if (rs->flag & 0x200) {
        if (op == 0x40 || op == 0x60) {
            len++;
        }
        if (op == 0x20 || op == 0x60) {
            len++;
        }
        rs->cmd += len;
        return;
    }
    if (op == 0x40 || op == 0x60) {
        len++;
        if (!(rs->flag & 0x100)) {
            if (op == 0x40) {
                arg2 = rs->cmd[2];
            } else {
                arg2 = rs->cmd[3];
            }
            NNS_G3dGeBufferOP_N(0x14, &arg2, 1);
        }
    }
    if (!(rs->flag & 0x100)) {
        FlushFifoCommandBuffer();
        GXFIFO = 0x151110;
        GXFIFO = 0;
        GXFIFO = 0;
        while (G3X_GetClipMtx(&clip) != 0) {
        }
        g = NNS_G3dGlb[0xfc / 4];
        if (g & 1) {
            MTX_Copy43To44_(NNS_G3dGlbGetWV(), &t1);
            MTX_Concat44(&clip, &t1, &clip);
        } else if (g & 2) {
            MTX_Copy43To44_(&gG3dGlbCameraMtx, &t2);
            MTX_Concat44(&clip, &t2, &clip);
        }
        v0[0] = clip._[12];
        v0[1] = clip._[13];
        v0[2] = clip._[14];
        v1[0] = VEC_Mag(&clip._[0]);
        v1[1] = VEC_Mag(&clip._[4]);
        v1[2] = VEC_Mag(&clip._[8]);
        g = NNS_G3dGlb[0xfc / 4];
        if (g & 1) {
            GXFIFO = 0x171012;
            MIi_CpuSend32(&gSbcBillboardCommands[0].pop, (void *) 0x04000400, 8);
            MIi_CpuSend32(NNS_G3dGlbGetInvWV(), (void *) 0x04000400, 0x30);
            GXFIFO = 0x1b19;
            MIi_CpuSend32(gSbcBillboardCommands[0].mtx, (void *) 0x04000400, 0x3c);
        } else if (g & 2) {
            GXFIFO = 0x171012;
            MIi_CpuSend32(&gSbcBillboardCommands[0].pop, (void *) 0x04000400, 8);
            MIi_CpuSend32(NNS_G3dGlbGetInvV(), (void *) 0x04000400, 0x30);
            GXFIFO = 0x1b19;
            MIi_CpuSend32(gSbcBillboardCommands[0].mtx, (void *) 0x04000400, 0x3c);
        } else {
            MIi_CpuSend32(&gSbcBillboardCommands[0], (void *) 0x04000400, 0x48);
        }
    }
    if (op == 0x20 || op == 0x60) {
        len++;
        if (!(rs->flag & 0x100)) {
            arg3 = rs->cmd[2];
            NNS_G3dGeBufferOP_N(0x13, &arg3, 1);
        }
    }
    rs->cmd += len;
}

void NNSi_G3dFuncSbc_BBY(Rs *rs, u32 op) {
    MtxFx44 clip;
    MtxFx44 t1;
    MtxFx44 t2;
    u32 arg2;
    u32 arg3;
    u32 len = 2;
    s32 *v0 = gSbcBillboardCommands[1].trans;
    s32 *v1 = gSbcBillboardCommands[1].scale;
    s32 *bb = gSbcBillboardCommands[1].mtx;
    u32 g;
    if (rs->flag & 0x200) {
        if (op == 0x40 || op == 0x60) {
            len++;
        }
        if (op == 0x20 || op == 0x60) {
            len++;
        }
        rs->cmd += len;
        return;
    }
    if (op == 0x40 || op == 0x60) {
        len++;
        if (!(rs->flag & 0x100)) {
            if (op == 0x40) {
                arg2 = rs->cmd[2];
            } else {
                arg2 = rs->cmd[3];
            }
            NNS_G3dGeBufferOP_N(0x14, &arg2, 1);
        }
    }
    if (!(rs->flag & 0x100)) {
        FlushFifoCommandBuffer();
        GXFIFO = 0x151110;
        GXFIFO = 0;
        GXFIFO = 0;
        while (G3X_GetClipMtx(&clip) != 0) {
        }
        g = NNS_G3dGlb[0xfc / 4];
        if (g & 1) {
            MTX_Copy43To44_(NNS_G3dGlbGetWV(), &t1);
            MTX_Concat44(&clip, &t1, &clip);
        } else if (g & 2) {
            MTX_Copy43To44_(&gG3dGlbCameraMtx, &t2);
            MTX_Concat44(&clip, &t2, &clip);
        }
        v0[0] = clip._[12];
        v0[1] = clip._[13];
        v0[2] = clip._[14];
        v1[0] = VEC_Mag(&clip._[0]);
        v1[1] = VEC_Mag(&clip._[4]);
        v1[2] = VEC_Mag(&clip._[8]);
        if (clip._[5] != 0 || clip._[6] != 0) {
            VEC_Normalize(&clip._[4], &bb[3]);
            bb[7] = -bb[5];
            bb[8] = bb[4];
        } else {
            VEC_Normalize(&clip._[8], &bb[6]);
            bb[5] = -bb[7];
            bb[4] = bb[8];
        }
        g = NNS_G3dGlb[0xfc / 4];
        if (g & 1) {
            GXFIFO = 0x171012;
            MIi_CpuSend32(&gSbcBillboardCommands[1].pop, (void *) 0x04000400, 8);
            MIi_CpuSend32(NNS_G3dGlbGetInvWV(), (void *) 0x04000400, 0x30);
            GXFIFO = 0x1b19;
            MIi_CpuSend32(gSbcBillboardCommands[1].mtx, (void *) 0x04000400, 0x3c);
        } else if (g & 2) {
            GXFIFO = 0x171012;
            MIi_CpuSend32(&gSbcBillboardCommands[1].pop, (void *) 0x04000400, 8);
            MIi_CpuSend32(NNS_G3dGlbGetInvV(), (void *) 0x04000400, 0x30);
            GXFIFO = 0x1b19;
            MIi_CpuSend32(gSbcBillboardCommands[1].mtx, (void *) 0x04000400, 0x3c);
        } else {
            MIi_CpuSend32(&gSbcBillboardCommands[1], (void *) 0x04000400, 0x48);
        }
    }
    if (op == 0x20 || op == 0x60) {
        len++;
        if (!(rs->flag & 0x100)) {
            arg3 = rs->cmd[2];
            NNS_G3dGeBufferOP_N(0x13, &arg3, 1);
        }
    }
    rs->cmd += len;
}

static inline u32 TestBit(const u32 *p, u32 i) {
    return p[i >> 5] & (1 << (i & 31));
}

// Entry of the model's matrix table, and of the cache in gEvpCache.
typedef struct { MtxFx43 pos; MtxFx33 nrm; } MtxPair;
typedef struct { MtxFx44 pos; MtxFx33 nrm; } MtxCache;

void NNSi_G3dFuncSbc_NODEMIX(Rs *rs, u32 v1) {
    struct {
        s32 pos[12];
        s32 nrm[9];
    } acc;
    s64 w64 = 0;
    u8 *mdl = rs->obj->mdl;
    u8 *cmd = rs->cmd;
    MtxPair *tbl = (MtxPair *) (mdl + *(u32 *) (mdl + 0x10));
    u32 n = cmd[2];
    MtxFx44 *pos;
    MtxFx33 *prevNrm;
    u32 j;
    int i;
    cmd += 3;
    MIi_CpuClearFast(0, &acc, sizeof(acc));
    FlushFifoCommandBuffer();
    MTX_MODE = 0;
    MTX_STORE = 1;
    MTX_IDENTITY = 0;
    MTX_MODE = 2;
    for (j = 0; j < n; j++) {
        u32 idx = cmd[1];
        u32 bit = TestBit(rs->mtxDone, idx);
        pos = (MtxFx44 *) (gEvpCache + idx * 100);
        if (!bit) {
            rs->mtxDone[idx >> 5] |= 1 << (idx & 31);
            MTX_RESTORE = cmd[0];
            MTX_MODE = 1;
            G3_MultMtx43(&tbl[idx].pos);
        }
        if (j != 0) {
            NRMALL
        }
        if (!bit) {
            while (G3X_GetClipMtx(pos)) {
            }
            MTX_MODE = 2;
            G3_MultMtx33(&tbl[idx].nrm);
        }
        w64 = cmd[2] << 4;
        POS(0, 0);
        POS(1, 1);
        POS(2, 2);
        POS(3, 4);
        POS(4, 5);
        POS(5, 6);
        POS(6, 8);
        POS(7, 9);
        POS(8, 10);
        POS(9, 12);
        POS(10, 13);
        POS(11, 14);
        cmd += 3;
        prevNrm = (MtxFx33 *) (gEvpCache + 0x40 + idx * 100);
        if (!bit) {
            while (G3X_GetVectorMtx(prevNrm)) {
            }
        }
    }
    NRMALL
    G3_LoadMtx43(acc.nrm);
    MTX_MODE = 1;
    G3_LoadMtx43(acc.pos);
    MTX_MODE = 0;
    MTX_RESTORE = 1;
    MTX_MODE = 2;
    MTX_STORE = rs->cmd[1];
    rs->cmd += (rs->cmd[2] + 1) * 3;
}

void NNSi_G3dFuncSbc_CALLDL(Rs *rs, u32 op) {
    if (!(rs->flag & 0x100)) {
        u8 *c = rs->cmd;
        u32 ofs = c[1] | (c[2] << 8) | (c[3] << 16) | (c[4] << 24);
        u32 size = c[5] | (c[6] << 8) | (c[7] << 16) | (c[8] << 24);
        SendFifoCommandBlock(c + ofs, size);
    }
    rs->cmd += 9;
}

void NNSi_G3dFuncSbc_POSSCALE(Rs *rs, u32 op) {
    if (!(rs->flag & 0x100) && !(rs->flag & 0x200)) {
        s32 v[3];
        if (op == 0) {
            v[0] = v[1] = v[2] = rs->mdlScale;
        } else {
            v[0] = v[1] = v[2] = rs->mdlScaleInv;
        }
        NNS_G3dGeBufferOP_N(0x1b, v, 3);
    }
    rs->cmd += 1;
}

SbcMatFn NNS_G3dFuncSbcMatTable[4] = {
    NNSi_G3dFuncSbc_MAT_InternalDefault,
    0,
    0,
    0,
};
SbcShpFn NNS_G3dFuncSbcShpTable[4] = {
    NNSi_G3dFuncSbc_SHP_InternalDefault,
    0,
    0,
    0,
};
SbcFn NNS_G3dFuncSbcTable[32] = {
    NNSi_G3dFuncSbc_NOP,
    NNSi_G3dFuncSbc_RET,
    NNSi_G3dFuncSbc_NODE,
    NNSi_G3dFuncSbc_MTX,
    NNSi_G3dFuncSbc_MAT,
    NNSi_G3dFuncSbc_SHP,
    NNSi_G3dFuncSbc_NODEDESC,
    NNSi_G3dFuncSbc_BB,
    NNSi_G3dFuncSbc_BBY,
    NNSi_G3dFuncSbc_NODEMIX,
    NNSi_G3dFuncSbc_CALLDL,
    NNSi_G3dFuncSbc_POSSCALE,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};
Rs *NNS_G3dRS;
MatSt gMatCache[64];
s32 gScaleCache[64][6];
u8 gEvpCache[0x1900];

extern const u32 matColorMask_[8] = {0, 0x7fff, 0x7fff0000, 0x7fff7fff, 0x8000, 0xffff, 0x7fff8000, 0x7fffffff};
extern const u8 sbcPivotUtil_[9][4] = {{4, 5, 7, 8}, {3, 5, 6, 8}, {3, 4, 6, 7}, {1, 2, 7, 8}, {0, 2, 6, 8},
                             {0, 1, 6, 7}, {1, 2, 4, 5}, {0, 2, 3, 5}, {0, 1, 3, 4}};
