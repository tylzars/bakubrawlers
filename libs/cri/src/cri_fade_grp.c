/* CRI audio: fade group controller */
#include "cri_fade_grp.h"
#include "cri_adx_pool.h"
#include "cri_fader.h"

extern void *memset(void *, int, int);
extern double cos(double);   /* cos */
extern double sin(double);   /* sin */
extern double acos(double);   /* acos */
extern double asin(double);   /* asin */
extern double log10(double);   /* log10 */
extern double pow(double, double); /* pow */

Adx *func_0204fc00(PoolObj *g, int i) {
    if (g->mInitialized == 0) {
        SendErrWrapper("E2003052909 ACSSND_GetAixp : Not initialized.");
        return 0;
    }
    if (g->cfg.mUseAix == 0) {
        return 0;
    }
    if (i < 0 || i >= g->cnt) {
        return 0;
    }
    return g->slot[i]->vt->unk40(g->slot[i]);
}

void func_0204fc64(PoolObj *g, int v) {
    g->mVolumeOffset += v;
    g->mOffsetChanged = 1;
}

void func_0204fc7c(PoolObj *g) {
    g->mVolumeOffset = 0;
    g->mOffsetChanged = 0;
}

void CriFadeGrpAdvance(PoolObj *g) {
    int i;
    if (g->mInitialized == 0) {
        SendErrWrapper("E2003052915 ACSSND_ApplyAllVol : Not initialized.");
        return;
    }
    func_0204ed2c();
    if (g->state == 1) {
        func_02050414(g);
    }
    for (i = 0; i < g->cnt; i++) {
        if (g->mOffsetChanged == 1 || g->ent[i].mFadeState != 0) {
            CriFadeGrpSendValue(g, &g->ent[i]);
        }
    }
    func_020504c4(g);
    func_0204ed38();
}

void CriFadeGrpReset(PoolObj *g) {
    int i;
    unsigned char *p;
    g->cur = 0;
    g->prev = 0;
    g->idx = 0;
    g->prevIdx = 0;
    for (i = 0; i < 2; i++) {
        g->slot[i] = 0;
        p = (unsigned char *) &g->ent[i];
        p[0] = 0;
        p[1] = 0;
        p[2] = 0;
        p[3] = 0;
        p[4] = 0;
        p[5] = 0;
        p[6] = 0;
        p[7] = 0;
        p[8] = 0;
        p[9] = 0;
        p[10] = 0;
        p[11] = 0;
    }
    memset(&g->req, 0, sizeof(g->req));
    g->mInitialized = 0;
    g->mInitializing = 0;
    g->i60 = 0;
    g->mUseCrossFade = 0;
    g->mPaused = 0;
    g->mStartHeld = 0;
    g->i70 = 0;
    g->mAhxWork = 0;
    g->mNameBuf = 0;
    g->i7c = 0;
    memset(&g->cfg, 0, sizeof(g->cfg));
    g->cnt = 0;
    g->state = 0;
    g->mFadeOutFrameCount = 30;
    g->mFadeInFrameCount = 0;
    g->mVolumeFrameCount = 0;
    g->mFadeDelay = 0;
    g->mFadeHoldFrameCount = 60;
    g->mVolume = 0;
    g->mTrackVolumes = 0;
    g->mVolumeOffset = 0;
    g->mOffsetChanged = 0;
    g->mFadeCallback = 0;
    g->mNextVolume = 0;
    g->mHasNextVolume = 0;
}

void func_0204fe20(PoolObj *g, CriStartReq *arg) {
    int done = 0;
    int in;
    int out;
    if (g->mInitialized == 0) {
        SendErrWrapper("E2003060600 ACSSND_Start : Not initialized.");
        return;
    }
    func_0204ed2c();
    in = g->mFadeDelay;
    if (in < 0) {
        out = -in;
        in = 0;
    } else {
        out = 0;
    }
    if (g->mHasNextVolume == 1) {
        g->mVolume = g->mNextVolume;
        g->mNextVolume = 0;
        g->mHasNextVolume = 0;
    }
    if (g->mUseCrossFade != 0) {
        func_02050390(g);
        if (g->ent[g->prevIdx].mBlk->vt->unk28(g->ent[g->prevIdx].mBlk) != 0) {
            func_0205012c(g, &g->ent[g->prevIdx], out, 2);
        }
        if (g->ent[g->prevIdx].mBlk->vt->unk28(g->ent[g->prevIdx].mBlk) == 2) {
            func_02050080(g, &g->ent[g->idx], in, 0);
        } else {
            func_02050080(g, &g->ent[g->idx], 0, 0);
        }
        done = 1;
    } else {
        if (g->cur->vt->unk28(g->cur) != 0) {
            func_0205012c(g, &g->ent[g->idx], 0, 1);
        } else {
            func_02050080(g, &g->ent[g->idx], 0, 0);
            done = 1;
        }
    }
    func_0204ed38();
    if (done != 1) {
        return;
    }
    CriFadeGrpSendValue(g, &g->ent[g->idx]);
    func_0204ffc8(g, arg);
}

void func_0204ffc8(PoolObj *g, CriStartReq *req) {
    switch (req->kind) {
        case 0:
            g->cur->vt->unk08(g->cur, req->name);
            break;
        case 1:
            g->cur->vt->unk0c(g->cur, req->name, req->off, req->len);
            break;
        case 2:
            g->cur->vt->unk10(g->cur, req->part, req->no);
            break;
        case 3:
            g->cur->vt->unk14(g->cur, req->buf, req->size);
            break;
        case 4:
            g->cur->vt->unk18(g->cur, req->hdr, req->idx);
            break;
    }
}

void func_02050080(PoolObj *g, PoolEnt *s, int a, int b) {
    CriFader *f = s->mFader;
    CriFadeGrpSetState(g, 1);
    g->cur->vt->unk20(g->cur, 1);
    g->mStartHeld = 1;
    CriFaderSetValue(f, -960);
    CriFaderStart(f, g->mVolume, g->mFadeInFrameCount, a, g->mFadeHoldFrameCount);
    CriFaderSetRampStartCallback(f, CriFadeGrpCallCallback, g, 1);
    CriFaderSetEndCallback(f, CriFadeGrpCallCallback, g, 4);
    s->mFadeState = 2;
    s->mode = b;
}

void func_0205012c(PoolObj *g, PoolEnt *s, int a, int b) {
    CriFader *f = s->mFader;
    CriFadeGrpSetState(g, 1);
    if (s->mBlk == g->cur) {
        if (g->mPaused == 0 && g->mStartHeld == 1) {
            g->cur->vt->unk20(g->cur, 0);
        }
        g->mStartHeld = 0;
    }
    if (s->mBlk->vt->unk28(s->mBlk) == 2 && g->mPaused == 0) {
        CriFaderStart(f, -960, g->mFadeOutFrameCount, a, g->mFadeHoldFrameCount);
        CriFaderSetRampStartCallback(f, CriFadeGrpCallCallback, g, 0);
        CriFaderSetEndCallback(f, CriFadeGrpCallCallback, g, 3);
    } else {
        CriFaderStart(f, -960, 0, 0, 0);
        CriFaderSetRampStartCallback(f, CriFadeGrpCallCallback, g, 0);
        CriFaderSetEndCallback(f, CriFadeGrpCallCallback, g, 3);
        CriFaderSkipToEnd(f);
        s->mBlk->vt->unk1c(s->mBlk);
    }
    s->mFadeState = 1;
    s->mode = b;
}

void func_02050268(PoolObj *g, PoolEnt *s, int a, int b, int t) {
    CriFader *f = s->mFader;
    CriFadeGrpSetState(g, 1);
    CriFaderStart(f, t, g->mVolumeFrameCount, a, g->mFadeHoldFrameCount);
    CriFaderSetRampStartCallback(f, CriFadeGrpCallCallback, g, 2);
    CriFaderSetEndCallback(f, CriFadeGrpCallCallback, g, 5);
    s->mFadeState = 3;
    s->mode = b;
}

void CriFadeGrpSetState(PoolObj *g, int v) {
    g->state = v;
}

void func_020502f0(PoolObj *g, PoolEnt *s) {
    switch (s->mode) {
        case 0:
            break;
        case 1:
            func_0204ed2c();
            func_02050080(g, s, g->mFadeDelay > g->mFadeOutFrameCount ? g->mFadeDelay - g->mFadeOutFrameCount : 0, 0);
            func_0204ed38();
            CriFadeGrpSendValue(g, s);
            func_0204ffc8(g, &g->req);
            break;
        case 2:
            s->mBlk->vt->unk1c(s->mBlk);
            break;
        case 3:
            s->mBlk->vt->unk20(s->mBlk, 1);
            break;
    }
}

void func_02050390(PoolObj *g) {
    func_0204ed2c();
    if (g->mPaused == 0 && g->mStartHeld == 1) {
        g->cur->vt->unk20(g->cur, 0);
    }
    g->prevIdx = g->idx;
    g->idx = g->idx + 1;
    if (g->idx >= g->cnt) {
        g->idx = 0;
    }
    g->prev = g->ent[g->prevIdx].mBlk;
    g->cur = g->ent[g->idx].mBlk;
    func_0204ed38();
}

void func_02050414(PoolObj *g) {
    int i;
    if (g->mPaused == 1) {
        return;
    }
    if (g->mStartHeld == 1) {
        if (CriFaderGetState(g->ent[g->idx].mFader) != 1) {
            if (g->cur->vt->unk28(g->cur) != 2) {
                return;
            }
            g->cur->vt->unk20(g->cur, 0);
            g->mStartHeld = 0;
        }
    }
    for (i = 0; i < g->cnt; i++) {
        if (g->ent[i].mFadeState != 0) {
            CriFaderAdvance(g->ent[i].mFader);
        }
    }
}

void func_020504c4(PoolObj *g) {
    int i;
    PoolEnt *s;
    CriFader *f;
    if (g->state != 1) {
        return;
    }
    for (i = 0; i < g->cnt; i++) {
        s = &g->ent[i];
        f = s->mFader;
        if (g->slot[i]->vt->unk28(g->slot[i]) == 3) {
            CriFaderSkipToEnd(f);
        }
        if (CriFaderGetState(f) == 0 && s->mFadeState != 0) {
            s->mFadeState = 0;
            func_020502f0(g, s);
        }
    }
    if (CriFadeGrpNoFaderRunning(g) == 1) {
        if (g->mFadeCallback != 0) {
            g->mFadeCallback(g, 6);
        }
        CriFadeGrpSetState(g, 0);
    }
}

void CriFadeGrpSendValue(PoolObj *g, PoolEnt *s) {
    int i;
    CriFader *f = s->mFader;
    if (g->cfg.mUseAix == 1) {
        for (i = 0; i < g->cfg.mTrackCount; i++) {
            int v = g->mVolumeOffset + (CriFaderGetValue(f) + g->mTrackVolumes[i]);
            s->mBlk->vt->unk34(s->mBlk, i, v);
        }
    } else {
        int v = CriFaderGetValue(f);
        s->mBlk->vt->unk2c(s->mBlk, g->mVolumeOffset + v);
    }
}

int CriFadeGrpNoFaderRunning(PoolObj *g) {
    int i;
    int r = 0;
    for (i = 0; i < g->cnt; i++) {
        if (CriFaderGetState(g->ent[i].mFader) != 0) {
            break;
        }
    }
    if (i == g->cnt) {
        r = 1;
    }
    return r;
}

/* g->mFadeCallback(g, ev): the callback the group installs as its faders' ramp-start and end callbacks (func_02050080,
   func_0205012c, func_02050268). */
void CriFadeGrpCallCallback(PoolObj *g, int ev) {
    if (g != 0 && g->mFadeCallback != 0) {
        g->mFadeCallback(g, ev);
    }
}

CriFader *CriFaderCreate(void *work, unsigned size) {
    CriFader *f = work;
    if (f == 0) {
        SendErrWrapper("E2003052803 ACSFDR_Create : Work pointor is NULL.");
        return 0;
    }
    if (size < 0x44) {
        SendErrWrapper("E2003091202 ACSFDR_Create : Work size is too small.");
        return 0;
    }
    CriFaderReset(f);
    return f;
}

void func_020506e0(CriFader *f) {
    if (f == 0) {
        return;
    }
    CriFaderReset(f);
}

int CriFaderGetState(CriFader *f) {
    return f->st;
}

int CriFaderGetValue(CriFader *f) {
    return f->i1c;
}

void CriFaderSetValue(CriFader *f, int v) {
    f->i1c = v;
    f->i20 = CriFaderValueToLinear(f, v);
}

void CriFaderStart(CriFader *f, int a, int b, int c, int d) {
    f->i28 = f->i24;
    f->i24 = a;
    f->i4 = CriFaderComputeIncrement(f, f->i1c, a, b);
    f->i10 = c;
    f->i14 = d;
    f->i8 = 0;
    f->ic = 0;
    if (b > 0 || c > 0) {
        f->st = 1;
        return;
    }
    f->st = 2;
    CriFaderSetValue(f, a);
}

void CriFaderSkipToEnd(CriFader *f) {
    CriFaderSetValue(f, f->i24);
    f->st = 0;
    CriFaderCallEndCallback(f);
}

void CriFaderAdvance(CriFader *f) {
    int st = CriFaderGetState(f);
    if (st == 0) {
        return;
    }
    f->i8++;
    if (f->i8 < f->i10) {
        return;
    }
    if (st == 1) {
        st = 2;
        f->st = 2;
        CriFaderCallRampStartCallback(f);
    }
    if (st == 2) {
        int v = f->i20 + f->i4;
        f->i20 = v;
        if (v <= 0) {
            v = 0;
        }
        f->i20 = v;
        if (v >= 0x316938) {
            v = 0x316938;
        }
        f->i20 = v;
        f->i1c = CriFaderLinearToValue(f, v);
        if ((f->i4 > 0 && f->i1c >= f->i24) || (f->i4 < 0 && f->i1c <= f->i24) || f->i4 == 0) {
            CriFaderSetValue(f, f->i24);
            f->ic = f->i8;
            st = 3;
            f->st = 3;
        }
    }
    if (st == 3) {
        if (f->i8 - f->ic >= f->i14) {
            f->st = 0;
            CriFaderCallEndCallback(f);
        }
    }
}

/* The callback runs when CriFaderAdvance moves state 1 to 2; a CriFaderStart without ramp and delay (b, c <= 0)
   enters state 2 at once and never calls it. */
void CriFaderSetRampStartCallback(CriFader *f, PoolObjCb cb, PoolObj *a, int b) {
    f->cb1 = cb;
    f->a1 = a;
    f->b1 = b;
}

void CriFaderSetEndCallback(CriFader *f, PoolObjCb cb, PoolObj *a, int b) {
    f->cb2 = cb;
    f->a2 = a;
    f->b2 = b;
}

void CriFaderReset(CriFader *f) {
    unsigned char *p;
    f->st = 0;
    f->i4 = 0;
    f->i8 = 0;
    f->ic = 0;
    f->i10 = 0;
    f->i14 = 0;
    f->curve = 0;
    f->i1c = -960;
    f->i20 = 0;
    f->i24 = -960;
    f->i28 = -960;
    p = (unsigned char *) &f->cb1;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0;
    p[5] = 0;
    p[6] = 0;
    p[7] = 0;
    p[8] = 0;
    p[9] = 0;
    p[10] = 0;
    p[11] = 0;
    p[12] = 0;
    p[13] = 0;
    p[14] = 0;
    p[15] = 0;
    p[16] = 0;
    p[17] = 0;
    p[18] = 0;
    p[19] = 0;
    p[20] = 0;
    p[21] = 0;
    p[22] = 0;
    p[23] = 0;
}

int CriFaderComputeIncrement(CriFader *f, int a, int b, int c) {
    if (c <= 0) {
        return 0x316938;
    }
    return (CriFaderValueToLinear(f, b) - CriFaderValueToLinear(f, a)) / c;
}

int CriFaderLinearToValue(CriFader *f, int x) {
    float t;
    float s;
    if (x == 0) {
        return -960;
    }
    if (x == 0x316938) {
        return 0;
    }
    switch (f->curve) {
        case 0:
        default:
            t = (float) (200.0 * log10((double) ((float) x / 3238200.0f)));
            break;
        case 1:
            t = -960.0f + 960.0f * ((float) x / 3238200.0f);
            break;
        case 2:
            s = (float) sin((double) (1.5707964f * (float) x / 3238200.0f));
            t = (float) (200.0 * log10((double) (3238200.0f * s / 3238200.0f)));
            break;
        case 3:
            s = (float) cos((double) (1.5707964f * (float) x / 3238200.0f));
            t = (float) (200.0 * log10((double) (3238200.0f * (1.0f - s) / 3238200.0f)));
            break;
        case 4:
            s = (float) log10(960.0);
            t = 0.0f - (float) pow(10.0, (double) (s * (float) (0x316938 - x) / 3238200.0f));
            break;
    }
    if (!(t > -960.0f)) {
        t = -960.0f;
    }
    if (!(t < 0.0f)) {
        t = 0.0f;
    }
    return (int) t;
}

int CriFaderValueToLinear(CriFader *f, int x) {
    float t;
    float q;
    float L;
    if (x == 0) {
        return 0x316938;
    }
    if (x == -960) {
        return 0;
    }
    switch (f->curve) {
        case 0:
        default:
            t = 3238200.0f * (float) pow(10.0, (double) ((float) x / 200.0f));
            break;
        case 1:
            t = 3238200.0f * ((float) (x + 960) / 960.0f);
            break;
        case 2:
            t = 3238200.0f * (float) pow(10.0, (double) ((float) x / 200.0f));
            q = t / 3238200.0f;
            t = 3238200.0f * ((float) asin((double) q) / 1.5707964f);
            break;
        case 3:
            t = 3238200.0f * (float) pow(10.0, (double) ((float) x / 200.0f));
            q = t / 3238200.0f;
            t = 3238200.0f * ((float) acos((double) (1.0f - q)) / 1.5707964f);
            break;
        case 4:
            L = (float) log10(960.0);
            t = 3238200.0f * (float) log10((double) -x) / L;
            break;
    }
    if (!(t > 0.0f)) {
        t = 0.0f;
    }
    if (!(t < 3238200.0f)) {
        t = 3238200.0f;
    }
    return (int) t;
}

int CriFaderCallRampStartCallback(CriFader *f) {
    if (f->cb1 == 0) {
        return 0;
    }
    f->cb1(f->a1, f->b1);
    return 1;
}

int CriFaderCallEndCallback(CriFader *f) {
    if (f->cb2 == 0) {
        return 0;
    }
    f->cb2(f->a2, f->b2);
    return 1;
}
