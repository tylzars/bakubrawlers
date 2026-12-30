/* CRI "ADX mixer" high level API and error output */
#include "cri_thread.h"
#include "cri_wave_ch.h"
#include "cri_file.h"
#include "cri_adx_vobj.h"
#include "cri_adx_api.h"
#include "cri_adx_pool.h"
#include "cri_fs.h"
#include "cri_init.h"
#include <nitro/private/fs_dev.h>

typedef struct CriMemCfg {
    void *(*alloc)(unsigned);
    void (*free)(void *);
} CriMemCfg;

typedef struct CriOpen {           /* argument block of CriHdlAllocEx */
    CriMemCfg *mem;
    void *buf;
    int mNch;
    int mUseCrossFade;
    int mUseAhx;
} CriOpen;

struct CriElem;
typedef struct CriHdl {
    int pad;
    struct CriElem *mElem;
} CriHdl;
typedef struct CriElem {           /* 0x68 bytes */
    PoolObj *mObj;                    /* 0x00 */
    void *work;                    /* 0x04 */
    CriHdl hdl; /* 0x08, handed out to callers */          /* 0x0c */
    CriMemCfg mem;                 /* 0x10 */
    int mUseAhx;
    FSFile file;                   /* 0x1c */
    int pad64;
} CriElem;
/* 0x200 bytes */
typedef struct CriGlob {
    signed char mUseThreads;             /* 0x00 */
    unsigned char mHdlCount;           /* 0x01 */
    signed char ch;                /* 0x02 */
    CriElem elems[4];              /* 0x04 */
    void *mExtraWork;                    /* 0x1a4 */
    CriMemCfg mem;                 /* 0x1a8 */
    void *stacks[3];               /* 0x1b0 the three 0x1000-byte thread stacks CriGlobInit allocates */
    char errText[0x40];            /* 0x1bc */
    void (*err)(const char *);     /* 0x1fc */
} CriGlob;

/* thread configuration handed to CriSetupThreads (cri_thread.c, same layout as its CriCfg there): three thread
   priorities, three stacks, three stack sizes */

// Function names and messages of the error reports.
static const char *sFnCreate = "criSsPly_Create";
static const char *sFnDestroy = "criSsPly_Destroy";
static const char *sFnStop = "criSsPly_Stop";
unsigned char gCriGlobRefCount = 0; /* set while the player is initialised */
static const char *sFnSetVolume = "criSsPly_SetVolume";
static const char *sFnSetFadeTime = "criSsPly_SetFadeTime";
static const char *sMsgNotInitialized = "CRISS is not initialized.";
static const char *sFnPause = "criSsPly_Pause";
static const char *sMsgHeapIfNull = "CriSsHeapIf is null.";
static const char *sFnSetLpFlg = "criSsPly_SetLpFlg";
static const char *sMsgFilenameNull = "filename is null.";
static const char *sFnPlay = "criSsPly_Play";
static const char *sMsgHandleNull = "handle is null.";
static const char *sFnGetStatus = "criSsPly_GetStatus";
CriGlob gCriGlob;

extern int sprintf(char *, const char *, ...);
extern void CriGlobDefaultErrCallback(void);
extern void CriGlobTextCallback(int, const char *);
extern void CriGlobSendErr(const char *, const char *);
extern void CriGlobFreeWork(void);
extern double log10(double);
CriElem *CriHdlGetElem(CriHdl *hdl);
void CriElemCloseFile(CriElem *elem);
void *CriHdlAllocEx(CriOpen *open);
void CriGlobInit(CriMemCfg *cfg, int idCount, const void *ids, void (*errCallback)(const char *), int useThreads);

void CriGlobInitWithThreads(CriMemCfg *cfg, int idCount, const void *ids, void (*errCallback)(const char *)) {
    CriGlobInit(cfg, idCount, ids, errCallback, 1);
}

/* Counted: only the first call sets up. The useThreads == 0 branch (no threads) does not run in this build: the only
   caller, CriGlobInitWithThreads, passes 1. */
void CriGlobInit(CriMemCfg *cfg, int idCount, const void *ids, void (*errCallback)(const char *), int useThreads) {
    if (gCriGlobRefCount != 0) {
        gCriGlobRefCount++;
        return;
    }
    MI_CpuFill8(&gCriGlob, 0, sizeof(gCriGlob));
    if (errCallback == 0) {
        gCriGlob.err = (void (*)(const char *)) CriGlobDefaultErrCallback;
    } else {
        gCriGlob.err = errCallback;
    }
    if (cfg == 0) {
        CriGlobSendErr("cri_ss_initialize", sMsgHeapIfNull);
        return;
    }
    CriSetupFs();
    gCriGlob.mem = *cfg;
    if (useThreads == 0) {
        CriSetupThreads(1, 0);
        gCriGlob.mUseThreads = 0;
    } else {
        CriCfg threadCfg;
        threadCfg.mVBlankPriority = 12;
        threadCfg.mFsPriority = 14;
        threadCfg.mIdlePriority = 24;
        gCriGlob.stacks[0] = cfg->alloc(0x1000);
        gCriGlob.stacks[1] = cfg->alloc(0x1000);
        gCriGlob.stacks[2] = cfg->alloc(0x1000);
        threadCfg.mVBlankStack = gCriGlob.stacks[0];
        threadCfg.mFsStack = gCriGlob.stacks[1];
        threadCfg.mIdleStack = gCriGlob.stacks[2];
        threadCfg.mVBlankStackSize = 0x1000;
        threadCfg.mFsStackSize = 0x1000;
        threadCfg.mIdleStackSize = 0x1000;
        CriSetupThreads(2, &threadCfg);
        gCriGlob.mUseThreads = 1;
    }
    CriInit();
    GlobalPoolAddRef();
    GlobalPoolDisableDuck();
    CriThreadSetTextCallback(CriGlobTextCallback, 0);
    ChSetChannelIds(ids, idCount);
    gCriGlob.ch = 2;
    gCriGlobRefCount = 1;
}

void CriGlobExit(void) {
    if (gCriGlobRefCount == 0) {
        return;
    }
    if (gCriGlobRefCount == 1) {
        CriGlobFreeWork();
        GlobalPoolReleaseRef();
        CriExit();
        CriStopThreads();
        if (gCriGlob.mUseThreads != 0) {
            gCriGlob.mem.free(gCriGlob.stacks[2]);
            gCriGlob.mem.free(gCriGlob.stacks[1]);
            gCriGlob.mem.free(gCriGlob.stacks[0]);
        }
    }
    gCriGlobRefCount--;
}

/* The run mode is 2 in this build (CriSetupThreads(2, ...)), so CriExecMain runs CriFuncTableRun5 only. */
void CriGlobUpdate(void) {
    if (gCriGlobRefCount != 0) {
        CriThreadExecMain();
    }
}

void CriGlobExecVBlank(void) {
    if (gCriGlobRefCount != 0 && gCriGlob.mUseThreads != 0) {
        CriThreadExecVBlank(0);
    }
}

void CriGlobWaitVBlank(void) {
    if (gCriGlobRefCount != 0 && gCriGlob.mUseThreads != 0) {
        CriThreadWaitVBlank();
    }
}

void *CriHdlAlloc(CriMemCfg *cfg, int nch, int crossFade) {
    CriOpen open;
    open.mem = cfg;
    open.buf = 0;
    open.mNch = nch;
    open.mUseCrossFade = crossFade;
    open.mUseAhx = 1;
    return CriHdlAllocEx(&open);
}

void *CriHdlAllocEx(CriOpen *open) {
    CriElem *elem;
    CriCfg unused;              /* never read or written: only its size (0x24 bytes, CriCfg's) in the frame matters */
    PoolCfg poolCfg;
    int size;
    int i;

    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnCreate, sMsgNotInitialized);
        return 0;
    }
    if (open->mem == 0 && open->buf == 0) {
        CriGlobSendErr(sFnCreate, sMsgHeapIfNull);
        return 0;
    }
    if (open->mem != 0 && (open->mem->alloc == 0 || open->mem->free == 0)) {
        CriGlobSendErr(sFnCreate, sMsgHeapIfNull);
        return 0;
    }
    if (open->mNch == 0 || (unsigned) open->mNch > 2) {
        CriGlobSendErr(sFnCreate, "number of channels is invalid.");
        return 0;
    }
    elem = CriHdlGetElem(0);
    if (elem == 0) {
        return 0;
    }
    size = (gCriGlob.ch + 1) * 0x1ff6;
    MI_CpuFill8(&poolCfg, 0, 0x28);
    poolCfg.w0 = 1;
    poolCfg.mNch = open->mNch;
    poolCfg.w8 = size;
    poolCfg.mTrackCount = 0;
    poolCfg.w10 = 1;
    poolCfg.mDuckRole = 1;
    poolCfg.mUseCrossFade = open->mUseCrossFade;
    poolCfg.mUseAhx = open->mUseAhx;
    poolCfg.mUseAix = 0;
    size = GlobalPoolComputeWorkSize(&poolCfg);
    if (open->mem == 0) {
        elem->work = open->buf;
    } else {
        elem->work = open->mem->alloc(size);
    }
    elem->mObj = GlobalPoolAllocObj(&poolCfg, elem->work, size);
    if (elem->mObj == 0) {
        CriGlobSendErr(sFnCreate, "ADXCS cannot be created.");
        return 0;
    }
    GlobalPoolSetObjFadeOutFrames(elem->mObj, 0x10);
    GlobalPoolSetObjFadeInFrames(elem->mObj, 0);
    GlobalPoolSetObjVolumeFrames(elem->mObj, 0);
    GlobalPoolSetObjFadeDelay(elem->mObj, 0);
    GlobalPoolSetObjFadeHoldFrames(elem->mObj, 0);
    if (open->mUseAhx != 0) {
        GlobalPoolAttachObjAhx(elem->mObj);
    }
    elem->mUseAhx = open->mUseAhx;
    if (open->mem != 0) {
        elem->mem = *open->mem;
    } else {
        elem->mem.alloc = 0;
        elem->mem.free = 0;
    }
    elem->hdl.mElem = elem;
    for (i = 0; i < GlobalPoolGetObjAdxCount(elem->mObj); i++) {
        AdxSetSpreadMono(GlobalPoolGetObjAdx(elem->mObj, i), 1);
    }
    FS_InitFile(&elem->file);
    gCriGlob.mHdlCount++;
    return &elem->hdl;
}

void CriHdlDealloc(CriHdl *hdl) {
    CriElem *elem;
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnDestroy, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnDestroy, sMsgHandleNull);
        return;
    }
    elem = CriHdlGetElem(hdl);
    if (elem == 0) {
        CriGlobSendErr(sFnDestroy, "Invalid handle.");
        return;
    }
    if (elem->mUseAhx != 0) {
        GlobalPoolDetachObjAhx(elem->mObj);
    }
    GlobalPoolDeallocObj(elem->mObj);
    elem->mObj = 0;
    if (elem->mem.free != 0) {
        elem->mem.free(elem->work);
    }
    CriElemCloseFile(elem);
    gCriGlob.mHdlCount--;
}

int CriHdlGetState(CriHdl *hdl) {
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnGetStatus, sMsgNotInitialized);
        return 0;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnGetStatus, sMsgHandleNull);
        return 0;
    }
    {
        int state = GlobalPoolGetObjState(CriHdlGetElem(hdl)->mObj);
        if (state == 0) {
            return 0;
        }
        if (state == 1) {
            return 1;
        }
        if (state == 2) {
            return 2;
        }
        if (state == 3) {
            return 3;
        }
        return 0;
    }
}

void CriHdlStart(CriHdl *hdl, const char *path) {
    CriElem *elem;
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnPlay, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnPlay, sMsgHandleNull);
        return;
    }
    if (path == 0) {
        CriGlobSendErr(sFnPlay, sMsgFilenameNull);
        return;
    }
    elem = CriHdlGetElem(hdl);
    CriElemCloseFile(elem);
    GlobalPoolStartObj(elem->mObj, path);
}

/* Through PoolObjStop and CriFadeGrpStartFadeOut: when the voice reports state 2 (and the object's mPaused is 0) it
   fades out first, else it stops at once. */
void CriHdlStop(CriHdl *hdl) {
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnStop, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnStop, sMsgHandleNull);
        return;
    }
    GlobalPoolStopObj(CriHdlGetElem(hdl)->mObj);
}

void CriHdlPause(CriHdl *hdl, int paused) {
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnPause, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnPause, sMsgHandleNull);
        return;
    }
    GlobalPoolPauseObj(CriHdlGetElem(hdl)->mObj, paused);
}

/* level < 0.01 gives -960, level >= 1 gives 0, in between 200 * log10(level) (-400..0); then the same call as CriHdlSetVolume. */
void CriHdlSetVolumeFloat(CriHdl *hdl, float level) {
    CriElem *elem;
    int volume;
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnSetVolume, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnSetVolume, sMsgHandleNull);
        return;
    }
    elem = CriHdlGetElem(hdl);
    if (level < 0.01f) {
        volume = -960;
    } else if (level >= 1.0f) {
        volume = 0;
    } else {
        volume = (int) (10.0f * (20.0f * (float) log10(level)));
    }
    GlobalPoolSetObjVolume(elem->mObj, volume);
}

/* volume is the fader target level: 0 full, lower is quieter; CriMemBlkSetVolume raises it to at least -960 on the way. */
void CriHdlSetVolume(CriHdl *hdl, int volume) {
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnSetVolume, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnSetVolume, sMsgHandleNull);
        return;
    }
    GlobalPoolSetObjVolume(CriHdlGetElem(hdl)->mObj, volume);
}

void CriHdlSetFadeTime(CriHdl *hdl, unsigned fadeInMs, unsigned fadeOutMs) {
    CriElem *elem;
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnSetFadeTime, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnSetFadeTime, sMsgHandleNull);
        return;
    }
    elem = CriHdlGetElem(hdl);
    GlobalPoolSetObjFadeOutFrames(elem->mObj, (int) ((16.6f + (float) fadeOutMs) / 16.7f));
    GlobalPoolSetObjFadeInFrames(elem->mObj, (int) ((16.6f + (float) fadeInMs) / 16.7f));
}

void CriGlobFreeWork(void) {
    CriMemCfg *mem;
    if (gCriGlobRefCount != 0 && (mem = &gCriGlob.mem, gCriGlob.mExtraWork != 0)) {
        mem->free(gCriGlob.mExtraWork);
        gCriGlob.mExtraWork = 0;
    }
}

CriElem *CriHdlGetElem(CriHdl *hdl) {
    CriElem *elem = 0;
    int i;
    if (hdl == 0) {
        for (i = 0; i < 4; i++) {
            if (gCriGlob.elems[i].mObj == 0) {
                elem = &gCriGlob.elems[i];
                break;
            }
        }
    } else {
        elem = hdl->mElem;
    }
    return elem;
}

/* FS_CloseFile(&elem->file) when its stat bit 0x10 is set. The close never happens in this build: elem->file is only
   FS_InitFile'd, and only the FS open functions set that bit. */
void CriElemCloseFile(CriElem *elem) {
    int isOpen;
    if (elem->file.stat & 0x10) {
        isOpen = 1;
    } else {
        isOpen = 0;
    }
    if (isOpen != 0) {
        FS_CloseFile(&elem->file);
    }
}

void CriGlobTextCallback(int unused, const char *message) {
    gCriGlob.err(message);
}

void CriGlobDefaultErrCallback(void) {}

void CriGlobSendErr(const char *function, const char *message) {
    sprintf(gCriGlob.errText, "%s:%s", function, message);
    gCriGlob.err(gCriGlob.errText);
}

// Nothing in the game calls this one.
void CriHdlSetLoopFlag(CriHdl *hdl, int flag) {
    if (gCriGlobRefCount == 0) {
        CriGlobSendErr(sFnSetLpFlg, sMsgNotInitialized);
        return;
    }
    if (hdl == 0) {
        CriGlobSendErr(sFnSetLpFlg, sMsgHandleNull);
        return;
    }
}
