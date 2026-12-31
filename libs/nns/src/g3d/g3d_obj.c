// NitroSystem G3d: animation objects, render objects, texture / material binding.
#include <nnsys/private/nns_g3d.h>
#include <nitro/private/geom.h>

u32 GetAnmObjSize(u8 *anm, u8 *mdl) {
    if (anm == 0 || mdl == 0) {
        return 0;
    }
    switch (*anm) {
        case 'M':
            return (mdl[0x18] * 2 + 0x1c) & ~3;
        case 'J':
        case 'V':
            return (mdl[0x17] * 2 + 0x1c) & ~3;
        default:
            return 0;
    }
}

typedef void (*AnmInitCall)(AnmObj *, u8 *, u8 *);
typedef struct {
    u8 category;
    u8 pad;
    u16 revision;
    AnmInitCall init;
} AnmInit;
extern u32 NNS_G3dAnmFmtNum;
extern AnmInit NNS_G3dAnmObjInitFuncArray[];

void InitAnmObj(AnmObj *anmObj, u8 *anm, void *mdl, void *tex) {
    u32 i;
    anmObj->frame = 0;
    anmObj->res = anm;
    anmObj->next = 0;
    anmObj->prio = 0x7f;
    anmObj->weight = 0x1000;
    anmObj->tex = tex;
    anmObj->mapCount = 0;
    anmObj->mAnmFunc = 0;
    for (i = 0; i < NNS_G3dAnmFmtNum; i++) {
        if (anm[0] == NNS_G3dAnmObjInitFuncArray[i].category &&
            *(u16 *) (anm + 2) == NNS_G3dAnmObjInitFuncArray[i].revision) {
            if (NNS_G3dAnmObjInitFuncArray[i].init != 0) {
                NNS_G3dAnmObjInitFuncArray[i].init(anmObj, anm, mdl);
            }
            return;
        }
    }
}
void EnableAnmObjID(AnmObj *anmObj, s32 id) {
    if (id < 0 || id >= anmObj->mapCount) {
        return;
    }
    if (anmObj->map[id] & 0x100) {
        anmObj->map[id] &= ~0x200;
    }
}

typedef struct {
    u32 flags;
    void *model;
    AnmObj *matAnims;
    u32 mFuncBlendMat;
    AnmObj *jointAnims;
    u32 mFuncBlendJnt;
    AnmObj *visAnims;
    u32 mFuncBlendVis;
    void *cb;
    u8 cbSlot;
    u8 cbStage;
} RenderObj;
typedef BOOL (*BlendVisFn)(u32 *out, AnmObj *o, u32 idx);
typedef BOOL (*BlendJntFn)(u8 *out, AnmObj *list, u32 idx);
typedef BOOL (*BlendMatFn)(void *out, AnmObj *o, u32 idx);
extern BlendMatFn NNS_G3dFuncBlendMatDefault;
extern BlendJntFn NNS_G3dFuncBlendJntDefault;
extern BlendVisFn NNS_G3dFuncBlendVisDefault;
void InitRenderObj(u32 *renderObj, void *mdl) {
    MIi_CpuClear32(0, renderObj, 0x54);
    renderObj[3] = (u32) NNS_G3dFuncBlendMatDefault;
    renderObj[5] = (u32) NNS_G3dFuncBlendJntDefault;
    renderObj[7] = (u32) NNS_G3dFuncBlendVisDefault;
    renderObj[1] = (u32) mdl;
}
void InsertAnmObjByPrio(AnmObj **head, AnmObj *newObj) {   // insert into the priority-ordered animation list
    AnmObj *cur = *head;
    AnmObj *nx;
    if (cur == 0) {
        *head = newObj;
        return;
    }
    nx = cur->next;
    if (nx == 0) {
        if (cur->prio > newObj->prio) {
            AnmObj *t = newObj;
            while (t->next != 0) {
                t = t->next;
            }
            t->next = cur;
            *head = newObj;
        } else {
            cur->next = newObj;
        }
        return;
    }
    while (nx != 0) {
        if (nx->prio >= newObj->prio) {
            AnmObj *t = newObj;
            while (t->next != 0) {
                t = t->next;
            }
            cur->next = newObj;
            t->next = nx;
            return;
        }
        cur = nx;
        nx = nx->next;
    }
    cur->next = newObj;
}
void CollectAnmObjMapBits(u32 *bits, AnmObj *list) {   // collect the ids driven by a list of animations
    if (list == 0) {
        return;
    }
    do {
        s32 i;
        for (i = 0; i < list->mapCount; i++) {
            if (list->map[i] & 0x100) {
                bits[i >> 5] |= 1 << (i & 0x1f);
            }
        }
        list = list->next;
    } while (list != 0);
}
void AddAnmObjToRenderObj(u8 *r, AnmObj *anmObj) {
    if (anmObj == 0 || anmObj->res == 0) {
        return;
    }
    switch (*(u8 *) anmObj->res) {
        case 'M':
            CollectAnmObjMapBits((u32 *) (r + 0x3c), anmObj);
            InsertAnmObjByPrio((AnmObj **) (r + 0x8), anmObj);
            break;
        case 'J':
            CollectAnmObjMapBits((u32 *) (r + 0x44), anmObj);
            InsertAnmObjByPrio((AnmObj **) (r + 0x10), anmObj);
            break;
        case 'V':
            CollectAnmObjMapBits((u32 *) (r + 0x4c), anmObj);
            InsertAnmObjByPrio((AnmObj **) (r + 0x18), anmObj);
            break;
    }
}
BOOL UnlinkAnmObj(AnmObj **head, AnmObj *anmObj) {   // unlink from an animation list
    AnmObj *nx;
    AnmObj *cur;
    cur = *head;
    if (cur == 0) {
        return 0;
    }
    if (cur == anmObj) {
        *head = cur->next;
        anmObj->next = 0;
        return 1;
    }
    nx = cur->next;
    while (nx != 0) {
        if (nx == anmObj) {
            cur->next = nx->next;
            nx->next = 0;
            return 1;
        }
        cur = nx;
        nx = nx->next;
    }
    return 0;
}
void RemoveAnmObjFromRenderObj(u8 *r, AnmObj *anmObj) {
    if (!UnlinkAnmObj((AnmObj **) (r + 0x8), anmObj) && !UnlinkAnmObj((AnmObj **) (r + 0x10), anmObj) &&
        !UnlinkAnmObj((AnmObj **) (r + 0x18), anmObj)) {
        return;
    }
    *(u32 *) r |= 0x10;
}
void NNS_G3dRenderObjSetCallBack(u8 *renderObj, void *callback, u32 unused, u32 slot, u32 stage) {
    *(void **) (renderObj + 0x20) = callback;
    renderObj[0x24] = slot;
    renderObj[0x25] = stage;
}
void ClearRenderObjCallback(u8 *renderObj) {
    *(void **) (renderObj + 0x20) = 0;
    renderObj[0x24] = 0;
    renderObj[0x25] = 0;
}
void SetRenderObjInitCallback(u8 *renderObj, void *callback) {
    *(void **) (renderObj + 0x28) = callback;
}
u32 GetTexSize(ResTex *tex) {
    return tex ? tex->texSize << 3 : 0;
}
u32 GetTex4x4Size(ResTex *tex) {
    return tex ? tex->tex4x4Size << 3 : 0;
}
void NNS_G3dTexSetTexKey(ResTex *tex, u32 key, u32 key4x4) {
    if (key != 0) {
        tex->texKey = key;
    }
    if (key4x4 != 0) {
        tex->tex4x4Key = key4x4;
    }
}
void LoadResTex(ResTex *tex, BOOL begin) {
    if (begin) {
        GX_BeginLoadTex();
    }
    if (tex->texSize << 3) {
        GX_LoadTex((u8 *) tex + tex->texOfs, (u16) tex->texKey << 3, tex->texSize << 3);
        tex->texLoaded |= 1;
    }
    if (tex->tex4x4Size << 3) {
        u32 key;
        u32 off;
        u32 idx;
        u32 size;
        size = tex->tex4x4Size << 3;
        key = tex->tex4x4Key << 16;
        off = key >> 13;
        idx = tex->tex4x4IdxOfs;
        GX_LoadTex((u8 *) tex + tex->tex4x4Ofs, off, size);
        GX_LoadTex((u8 *) tex + idx, (((0x1ffff & (key >> 13)) >> 1) + 0x20000) + ((off & 0x40000) >> 2), size >> 1);
        tex->tex4x4Loaded |= 1;
    }
    if (begin) {
        GX_EndLoadTex();
    }
}
void TakeTexKeys(ResTex *tex, u32 *key, u32 *key4x4) {
    if (key != 0) {
        tex->texLoaded &= ~1;
        *key = tex->texKey;
        tex->texKey = 0;
    }
    if (key4x4 != 0) {
        tex->tex4x4Loaded &= ~1;
        *key4x4 = tex->tex4x4Key;
        tex->tex4x4Key = 0;
    }
}
u32 GetPlttSize(ResTex *tex) {
    return tex ? tex->plttSize << 3 : 0;
}
void SetPlttKey(ResTex *tex, u32 key) {
    tex->plttKey = key;
}
void LoadResPltt(ResTex *tex, BOOL begin) {
    if (begin) {
        GX_BeginLoadTexPltt();
    }
    GX_LoadTexPltt((u8 *) tex + tex->plttOfs, (tex->plttKey << 16) >> 13, tex->plttSize << 3);
    tex->plttLoaded |= 1;
    if (begin) {
        GX_EndLoadTexPltt();
    }
}
u32 TakePlttKey(ResTex *tex) {
    u32 key;
    tex->plttLoaded &= ~1;
    key = tex->plttKey;
    tex->plttKey = 0;
    return key;
}

static inline u8 *MatByIdx(ResMat *mat, u32 idx) {   // material data by index (inlined)
    if (mat != 0) {
        u32 *e = DictEntry(&mat->dict, idx);
        if (e != 0) {
            return (u8 *) mat + *e;
        }
    }
    return 0;
}
typedef struct {
    u32 imageParam;
    u32 size;
} TexInfo;

void ApplyTexToMatList(ResMat *mat, MatList *list, ResTex *tex, TexInfo *info) { // bind one texture to its materials
    u8 *idx = (u8 *) mat + list->idxOfs;
    u32 key;
    u32 i;
    if ((info->imageParam & 0x1c000000) != 0x14000000) {
        key = (u16) tex->texKey & ~0xe0000000;
    } else {
        key = (u16) tex->tex4x4Key & ~0xe0000000;
    }
    for (i = 0; i < list->count; i++) {
        MatData *m = (MatData *) MatByIdx(mat, idx[i]);
        u32 w, h;
        m->texParam |= info->imageParam + key;
        w = info->size & 0x7ff;
        h = (info->size & (0x7ff << 11)) >> 11;
        if (w == m->texW) {
            m->scaleS = 0x1000;
        } else {
            m->scaleS = FX_Div(w << 12, m->texW << 12);
        }
        if (h == m->texH) {
            m->scaleT = 0x1000;
        } else {
            m->scaleT = FX_Div(h << 12, m->texH << 12);
        }
    }
    list->flag |= 1;
}
void RemoveTexFromMatList(ResMat *mat, MatList *list) { // undo a texture binding
    u8 *idx = (u8 *) mat + list->idxOfs;
    u32 i;
    for (i = 0; i < list->count; i++) {
        MatData *m = (MatData *) MatByIdx(mat, idx[i]);
        m->texParam &= 0xc00f0000;
        m->scaleS = 0x1000;
        m->scaleT = 0x1000;
    }
    list->flag &= ~1;
}

static inline ResMat *MdlMat(ResMdl *mdl) {
    if (mdl != 0 && mdl->ofsMat != 0) {
        return (ResMat *) ((u8 *) mdl + mdl->ofsMat);
    }
    return 0;
}
BOOL ApplyResTexToMdl(ResMdl *mdl, ResTex *tex) {
    ResMat *mat = MdlMat(mdl);
    Dict *d = (Dict *) ((u8 *) mat + mat->texListOfs);
    u32 i;
    BOOL ok;
    ok = 1;
    for (i = 0; i < d->num; i++) {
        u8 *name = DictName(d, i);
        TexInfo *info = tex == 0 ? 0 : FindDictEntryByName(&tex->texDict, (char *) name);
        if (info != 0) {
            MatList *l = DictEntry(d, i);
            if (!(l->flag & 1)) {
                ApplyTexToMatList(mat, l, tex, info);
            }
        } else {
            ok = 0;
        }
    }
    return ok;
}
void RemoveResTexFromMdl(ResMdl *mdl) {
    ResMat *mat = MdlMat(mdl);
    Dict *d = (Dict *) ((u8 *) mat + mat->texListOfs);
    u32 i;
    for (i = 0; i < d->num; i++) {
        MatList *l = DictEntry(d, i);
        if (l->flag & 1) {
            RemoveTexFromMatList(mat, l);
        }
    }
}
void ApplyPlttToMatList(ResMat *mat, MatList *list, ResTex *tex, u16 *info) { // bind one palette to its materials
    u8 *idx = (u8 *) mat + list->idxOfs;
    u16 off = info[0];
    u16 key = (u16) tex->plttKey & ~0xe0000000;
    u32 i;
    if (!(info[1] & 1)) {
        off = off >> 1;
        key = key >> 1;
    }
    for (i = 0; i < list->count; i++) {
        MatData *m = (MatData *) MatByIdx(mat, idx[i]);
        m->plttBase = (u16) (off + key);
    }
    list->flag |= 1;
}
BOOL ApplyResPlttToMdl(ResMdl *mdl, ResTex *tex) {
    ResMat *mat = MdlMat(mdl);
    Dict *d = (Dict *) ((u8 *) mat + mat->plttListOfs);
    u32 i;
    BOOL ok;
    ok = 1;
    for (i = 0; i < d->num; i++) {
        u8 *name = DictName(d, i);
        u16 *info = (tex == 0 || tex->plttDictOfs == 0)
                        ? 0
                        : FindDictEntryByName((Dict *) ((u8 *) tex + tex->plttDictOfs), (char *) name);
        if (info != 0) {
            MatList *l = DictEntry(d, i);
            if (!(l->flag & 1)) {
                ApplyPlttToMatList(mat, l, tex, info);
            }
        } else {
            ok = 0;
        }
    }
    return ok;
}
void ClearMdlPlttListFlags(ResMdl *mdl) {
    ResMat *mat = MdlMat(mdl);
    Dict *d = (Dict *) ((u8 *) mat + mat->plttListOfs);
    u32 i;
    for (i = 0; i < d->num; i++) {
        MatList *l = DictEntry(d, i);
        if (l->flag & 1) {
            l->flag &= ~1;
        }
    }
}
static inline ResMdl *MdlByIdx(ResMdlSet *set, u32 idx) {
    if (set != 0) {
        u32 *e = DictEntry(&set->dict, idx);
        if (e != 0) {
            return (ResMdl *) ((u8 *) set + *e);
        }
    }
    return 0;
}
BOOL ApplyResTexToMdlSet(ResMdlSet *set, ResTex *tex) {
    u32 i;
    BOOL ok;
    ok = 1;
    for (i = 0; i < set->dict.num; i++) {
        ResMdl *mdl = MdlByIdx(set, i);
        ok &= ApplyResTexToMdl(mdl, tex);
        ok &= ApplyResPlttToMdl(mdl, tex);
    }
    return ok;
}
void RemoveResTexFromMdlSet(ResMdlSet *set) {
    u32 i;
    for (i = 0; i < set->dict.num; i++) {
        ResMdl *mdl = MdlByIdx(set, i);
        RemoveResTexFromMdl(mdl);
        ClearMdlPlttListFlags(mdl);
    }
}
