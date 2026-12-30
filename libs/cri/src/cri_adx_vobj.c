/* CRI ADX voice object (create/destroy/control) */
#include "cri_adx_vobj.h"
#include "cri_misc_tail.h"
#include "cri_err.h"
#include "cri_adx_vol.h"
#include "cri_adx_err.h"
#include "cri_mpa_dec.h"
#include "cri_adx_pool.h"
#include "cri_mem_blk.h"
#include "cri_fader.h"
#include "cri_fade_grp.h"
#pragma dont_inline on

                   /* 0xe0 */

extern void *memset(void *, int, int);
int PoolObjInit(PoolObj *obj, PoolCfg *cfg, char *buf, int size) {
    unsigned long i;
    int used;
    CriMemSrc source;
    int handleSize;
    used = 0;
    if (obj->mInitialized == 1 || obj->mInitializing == 1) {
        SendErrWrapper("E2003052806 ACSSND_Init : Already initialized.");
        return 0;
    }
    CriFadeGrpReset(obj);
    obj->mInitializing = 1;
    obj->cfg = *cfg;
    __clear(&source, sizeof(CriMemSrc));
    source.a = cfg->mNch;
    if (cfg->mUseAix == 1) {
        source.b = cfg->mTrackCount;
    } else {
        source.b = 1;
    }
    source.c = cfg->mForceMono;
    if (cfg->mUseCrossFade == 1) {
        obj->mUseCrossFade = 1;
        obj->cnt = 2;
    } else {
        obj->mUseCrossFade = 0;
        obj->cnt = 1;
    }
    for (i = 0; (int) i < obj->cnt; i++) {
        if (cfg->mUseAix == 0) {
            CriMemBlk *v = CriMemBlkCreate(buf + used, 0xc);
            obj->slot[i] = v;
            if (v == 0) {
                SendErrWrapper("E2003091204 ACSSND_Init : Failed to create ACSSBADX.");
                PoolObjReleaseParts(obj);
                return 0;
            }
            used += 0xc;
            if (cfg->mForceMono != 0) {
                handleSize =
                    cfg->w10 * (((((cfg->w8 / 1000) * 2500) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) +
                    0x2900;
            } else {
                handleSize =
                    cfg->w10 *
                        (((((cfg->w8 / 1000) * (cfg->mNch * 2500)) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 +
                         0x24) +
                    ((cfg->mNch * 0x1460) << 1) + 0x40;
            }
            if (v->vt->unk00(v, &source, buf + used, handleSize) == 0) {
                SendErrWrapper("E2003052808 ACSSND_Init : Failed to create ADXT handle.");
                PoolObjReleaseParts(obj);
                return 0;
            }
            used += handleSize;
            obj->ent[i].mBlk = obj->slot[i];
        }
        obj->ent[i].mFader = CriFaderCreate(buf + used, 0x44);
        if (obj->ent[i].mFader == 0) {
            SendErrWrapper("E2003091203 ACSSND_Init : Failed to create fader handle.");
            PoolObjReleaseParts(obj);
            return 0;
        }
        used += 0x44;
    }
    obj->idx = 0;
    obj->cur = obj->ent[obj->idx].mBlk;
    if (cfg->mUseAhx == 1) {
        obj->mAhxWork = buf + used;
        used += obj->cnt * 0x1800;
    }
    obj->req.name = obj->mNameBuf = buf + used;
    used += 0x100;
    if (cfg->mUseAix == 1) {
        obj->mTrackVolumes = (int *) (buf + used);
        used += cfg->mTrackCount * 4;
        memset(obj->mTrackVolumes, 0, cfg->mTrackCount * 4);
    }
    if (used > size) {
        SendErrWrapper("E2003052809 ACSSND_Init : Specified work area size is too small.");
        PoolObjReleaseParts(obj);
        return 0;
    }
    obj->mInitialized = 1;
    obj->mInitializing = 0;
    return 1;
}

/* slot[] and ent[].mFader are not cleared; CriFadeGrpReset clears them on the next PoolObjInit. */
void PoolObjReleaseParts(PoolObj *obj) {
    int i;
    if (obj->mInitialized != 1 && obj->mInitializing != 1) {
        return;
    }
    obj->mInitialized = 0;
    obj->mInitializing = 0;
    for (i = 0; i < obj->cnt; i++) {
        func_020506e0(obj->ent[i].mFader);
        if (obj->slot[i] != 0) {
            obj->slot[i]->vt->unk04(obj->slot[i]);
            if (obj->cfg.mUseAix == 0) {
                func_02050ea8(obj->slot[i]);
            }
        }
    }
}

int PoolObjIsInit(PoolObj *obj) {
    return obj->mInitialized;
}

void PoolObjStart(PoolObj *obj, const char *fileName) {
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052810 ACSSND_StartFname : Not initialized.");
        return;
    }
    obj->req.kind = 0;
    CriCopyStringN(obj->req.name, 0x100, fileName, 0x100);
    func_0204fe20(obj, &obj->req);
}

/* Nothing while the current voice reports state 0; else func_0205012c (mode 2): a fade-out first when the voice
   reports state 2 (and mPaused is 0), else an immediate stop. */
void PoolObjStop(PoolObj *obj) {
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052901 ACSSND_Stop : Not initialized.");
        return;
    }
    if (obj->cur->vt->unk28(obj->cur) == 0) {
        return;
    }
    func_0204ed2c();
    func_0205012c(obj, &obj->ent[obj->idx], 0, 2);
    func_0204ed38();
}

void PoolObjPause(PoolObj *obj, int paused) {
    int i;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052902 ACSSND_Pause : Not initialized.");
        return;
    }
    func_0204ed2c();
    for (i = 0; i < obj->cnt; i++) {
        obj->ent[i].mBlk->vt->unk20(obj->ent[i].mBlk, paused);
    }
    obj->mPaused = paused;
    func_0204ed38();
}

int PoolObjGetStatePause(PoolObj *obj) {
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003062001 ACSSND_GetStatPause : Not initialized.");
        return 4;
    }
    return obj->cur->vt->unk24(obj->cur);
}

int PoolObjGetState(PoolObj *obj) {
    int state;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003060200 ACSSND_GetStat : Not initialized.");
        return 4;
    }
    state = obj->cur->vt->unk28(obj->cur);
    if (state == 3) {
        if (CriFaderGetState(obj->ent[obj->idx].mFader) != 0) {
            state = 2;
        }
    }
    return state;
}

int PoolObjGetDuckRole(PoolObj *obj) {
    return obj->cfg.mDuckRole;
}

/* mVolume (the target of the next fade-in) is always set; while the slot's fade-out runs (mFadeState == 1) only that is
 * stored. */
void PoolObjSetVolume(PoolObj *obj, int volume) {
    PoolEnt *entries;
    PoolEnt *entry;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052903 ACSSND_SetOutVol : Not initialized.");
        return;
    }
    func_0204ed2c();
    entries = obj->ent;
    entry = &entries[obj->idx];
    obj->mVolume = volume;
    if (entry->mFadeState != 1) {
        func_02050268(obj, &entries[obj->idx], 0, 0, volume);
    }
    func_0204ed38();
}

void PoolObjSetFadeOutFrames(PoolObj *obj, int frames) {
    obj->mFadeOutFrameCount = frames;
}
void PoolObjSetFadeInFrames(PoolObj *obj, int frames) {
    obj->mFadeInFrameCount = frames;
}
void PoolObjSetVolumeFrames(PoolObj *obj, int frames) {
    obj->mVolumeFrameCount = frames;
}
void PoolObjSetFadeDelay(PoolObj *obj, int delay) {
    obj->mFadeDelay = delay;
}
void PoolObjSetFadeHoldFrames(PoolObj *obj, int frames) {
    obj->mFadeHoldFrameCount = frames;
}

/* when cfg.mUseAix is 1, adx is passed on unset */
void PoolObjAttachAhx(PoolObj *obj) {
    int i;
    Adx *adx;
    int offset;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052911 ACSSND_AttachAhx : Not initialized.");
        return;
    }
    if (obj->cfg.mUseAhx == 0) {
        SendErrWrapper("E2003052912 ACSSND_AttachAhx : Can't use AHX.");
        return;
    }
    for (i = 0; i < obj->cnt; i++) {
        offset = i * 0x1800;
        if (obj->cfg.mUseAix == 1) {
            func_0204fc00(obj, i);
        } else {
            adx = PoolObjGetAdx(obj, i);
        }
        func_0204bdfc(adx, obj->mAhxWork + offset, 0x1800);
    }
}

void PoolObjDetachAhx(PoolObj *obj) {
    int i;
    Adx *adx;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052913 ACSSND_DetachAhx : Not initialized.");
        return;
    }
    if (obj->cfg.mUseAhx == 0) {
        SendErrWrapper("E2003052914 ACSSND_DetachAhx : Can't use AHX.");
        return;
    }
    i = 0;
    if (obj->cnt <= 0) {
        return;
    }
    for (; i < obj->cnt; i++) {
        if (obj->cfg.mUseAix == 1) {
            func_0204fc00(obj, i);
        } else {
            adx = PoolObjGetAdx(obj, i);
        }
        func_0204bf1c(adx);
    }
}

Adx *PoolObjGetAdx(PoolObj *obj, int index) {
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052906 ACSSND_GetAdxt : Not initialized.");
        return 0;
    }
    if (obj->cfg.mUseAix == 1) {
        return 0;
    }
    if (index < 0 || index >= obj->cnt) {
        return 0;
    }
    return obj->slot[index]->vt->unk40(obj->slot[index]);
}

int PoolObjGetAdxCount(PoolObj *obj) {
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052907 ACSSND_GetNumAdxt : Not initialized.");
        return 0;
    }
    if (obj->cfg.mUseAix == 1) {
        return 0;
    }
    return obj->cnt;
}
