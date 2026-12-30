#include "cri_adx_api.h"
#include "cri_adx_vobj.h"
#include "cri_adx_pool.h"
#include "cri_err.h"
#include "cri_thread.h"
extern int gCriRunMode;
extern Pool *gGlobalPool;
extern char gCriAdxcsVersion[];
const char *const gCriAdxcsVersionPtr = gCriAdxcsVersion;

int CriFuncTableRunAll(void);
int CriResolveRunMode(int mode);
PoolObj *GlobalPoolAllocObjInner(PoolCfg *cfg, char *buf, int size);
void GlobalPoolDeallocObjInner(PoolObj *obj);
int GlobalPoolComputeWorkSizeInner(PoolCfg *cfg);
void GlobalPoolStartObjInner(PoolObj *obj, const char *fileName);
void GlobalPoolStopObjInner(PoolObj *obj);
void GlobalPoolPauseObjInner(PoolObj *obj, int paused);
int GlobalPoolGetObjStateInner(PoolObj *obj);
void GlobalPoolSetObjVolumeInner(PoolObj *obj, int volume);
void GlobalPoolSetObjFadeOutFramesInner(PoolObj *obj, int frames);
void GlobalPoolSetObjFadeInFramesInner(PoolObj *obj, int frames);
void GlobalPoolSetObjVolumeFramesInner(PoolObj *obj, int frames);
void GlobalPoolSetObjFadeDelayInner(PoolObj *obj, int delay);
void GlobalPoolSetObjFadeHoldFramesInner(PoolObj *obj, int frames);
void GlobalPoolAttachObjAhxInner(PoolObj *obj);
void GlobalPoolDetachObjAhxInner(PoolObj *obj);
void *GlobalPoolGetObjAdxInner(PoolObj *obj, int index);

int gCriRunMode = -1;

void CriSetRunMode(int mode) {
    gCriRunMode = mode;
}

int CriExecMain(void) {
    switch (CriResolveRunMode(gCriRunMode)) {
        case -1:
            break;
        case 1:
            CriFuncTableRunAll();
            break;
        case 2:
            CriFuncTableRun5();
            break;
        case 3:
            CriFuncTableRun6();
            CriFuncTableRun7();
            break;
    }
    return 0;
}

int CriExecVBlank(void) {
    switch (CriResolveRunMode(gCriRunMode)) {
        case -1:
        case 0:
        case 1:
            break;
        case 2:
            CriFuncTableRun0();
            break;
        case 3:
            CriFuncTableRun0();
            CriFuncTableRun1();
            CriFuncTableRun2();
            CriFuncTableRun3();
            CriFuncTableRun5();
            break;
    }
    return 0;
}

int CriFuncTableRunAll(void) {
    CriFuncTableRun0();
    CriFuncTableRun1();
    CriFuncTableRun2();
    CriFuncTableRun3();
    CriFuncTableRun4();
    CriFuncTableRun5();
    CriFuncTableRun6();
    CriFuncTableRun7();
    return 0;
}

int CriResolveRunMode(int mode) {
    if (mode != -1) {
        return mode;
    }
    if (CriThreadIsStarted() == 1) {
        return 2;
    }
    return 1;
}

int GlobalPoolAddRef(void) {
    return PoolAddRef(gGlobalPool, gCriAdxcsVersionPtr);
}   /* PoolAddRef reads no 2nd argument */
void GlobalPoolReleaseRef(void) {
    PoolReleaseRef(gGlobalPool);
}   /* PoolReleaseRef is void: no result */
PoolObj *GlobalPoolAllocObj(PoolCfg *cfg, char *buf, int size) {
    PoolObj *obj;
    GlobalPoolApiEnter();
    obj = GlobalPoolAllocObjInner(cfg, buf, size);
    GlobalPoolApiLeave();
    return obj;
}
PoolObj *GlobalPoolAllocObjInner(PoolCfg *cfg, char *buf, int size) {
    return PoolAllocObj(gGlobalPool, cfg, buf, size);
}
void GlobalPoolDeallocObj(PoolObj *obj) {
    GlobalPoolApiEnter();
    GlobalPoolDeallocObjInner(obj);
    GlobalPoolApiLeave();
}
void GlobalPoolDeallocObjInner(PoolObj *obj) {
    PoolDeallocObj(gGlobalPool, obj);
}
int GlobalPoolComputeWorkSize(PoolCfg *cfg) {
    int size;
    GlobalPoolApiEnter();
    size = GlobalPoolComputeWorkSizeInner(cfg);
    GlobalPoolApiLeave();
    return size;
}
int GlobalPoolComputeWorkSizeInner(PoolCfg *cfg) {
    return PoolComputeWorkSize(gGlobalPool, cfg);
}
void GlobalPoolStartObj(PoolObj *obj, const char *fileName) {
    GlobalPoolApiEnter();
    GlobalPoolStartObjInner(obj, fileName);
    GlobalPoolApiLeave();
}
void GlobalPoolStartObjInner(PoolObj *obj, const char *fileName) {
    PoolObjStart(obj, fileName);
}
void GlobalPoolStopObj(PoolObj *obj) {
    GlobalPoolApiEnter();
    GlobalPoolStopObjInner(obj);
    GlobalPoolApiLeave();
}
void GlobalPoolStopObjInner(PoolObj *obj) {
    PoolObjStop(obj);
}
void GlobalPoolPauseObj(PoolObj *obj, int paused) {
    GlobalPoolApiEnter();
    GlobalPoolPauseObjInner(obj, paused);
    GlobalPoolApiLeave();
}
void GlobalPoolPauseObjInner(PoolObj *obj, int paused) {
    PoolObjPause(obj, paused);
}
int GlobalPoolGetObjState(PoolObj *obj) {
    int state;
    GlobalPoolApiEnter();
    state = GlobalPoolGetObjStateInner(obj);
    GlobalPoolApiLeave();
    return state;
}
int GlobalPoolGetObjStateInner(PoolObj *obj) {
    return PoolObjGetState(obj);
}
void GlobalPoolSetObjVolume(PoolObj *obj, int volume) {
    GlobalPoolApiEnter();
    GlobalPoolSetObjVolumeInner(obj, volume);
    GlobalPoolApiLeave();
}
void GlobalPoolSetObjVolumeInner(PoolObj *obj, int volume) {
    PoolObjSetVolume(obj, volume);
}
void GlobalPoolSetObjFadeOutFrames(PoolObj *obj, int frames) {
    GlobalPoolApiEnter();
    GlobalPoolSetObjFadeOutFramesInner(obj, frames);
    GlobalPoolApiLeave();
}
void GlobalPoolSetObjFadeOutFramesInner(PoolObj *obj, int frames) {
    PoolObjSetFadeOutFrames(obj, frames);
}
void GlobalPoolSetObjFadeInFrames(PoolObj *obj, int frames) {
    GlobalPoolApiEnter();
    GlobalPoolSetObjFadeInFramesInner(obj, frames);
    GlobalPoolApiLeave();
}
void GlobalPoolSetObjFadeInFramesInner(PoolObj *obj, int frames) {
    PoolObjSetFadeInFrames(obj, frames);
}
void GlobalPoolSetObjVolumeFrames(PoolObj *obj, int frames) {
    GlobalPoolApiEnter();
    GlobalPoolSetObjVolumeFramesInner(obj, frames);
    GlobalPoolApiLeave();
}
void GlobalPoolSetObjVolumeFramesInner(PoolObj *obj, int frames) {
    PoolObjSetVolumeFrames(obj, frames);
}
void GlobalPoolSetObjFadeDelay(PoolObj *obj, int delay) {
    GlobalPoolApiEnter();
    GlobalPoolSetObjFadeDelayInner(obj, delay);
    GlobalPoolApiLeave();
}
void GlobalPoolSetObjFadeDelayInner(PoolObj *obj, int delay) {
    PoolObjSetFadeDelay(obj, delay);
}
void GlobalPoolSetObjFadeHoldFrames(PoolObj *obj, int frames) {
    GlobalPoolApiEnter();
    GlobalPoolSetObjFadeHoldFramesInner(obj, frames);
    GlobalPoolApiLeave();
}
void GlobalPoolSetObjFadeHoldFramesInner(PoolObj *obj, int frames) {
    PoolObjSetFadeHoldFrames(obj, frames);
}
void GlobalPoolAttachObjAhx(PoolObj *obj) {
    GlobalPoolApiEnter();
    GlobalPoolAttachObjAhxInner(obj);
    GlobalPoolApiLeave();
}
void GlobalPoolAttachObjAhxInner(PoolObj *obj) {
    PoolObjAttachAhx(obj);
}
void GlobalPoolDetachObjAhx(PoolObj *obj) {
    GlobalPoolApiEnter();
    GlobalPoolDetachObjAhxInner(obj);
    GlobalPoolApiLeave();
}
void GlobalPoolDetachObjAhxInner(PoolObj *obj) {
    PoolObjDetachAhx(obj);
}
void *GlobalPoolGetObjAdx(PoolObj *obj, int index) {
    void *adx;
    GlobalPoolApiEnter();
    adx = GlobalPoolGetObjAdxInner(obj, index);
    GlobalPoolApiLeave();
    return adx;
}
void *GlobalPoolGetObjAdxInner(PoolObj *obj, int index) {
    return PoolObjGetAdx(obj, index);
}
int GlobalPoolGetObjAdxCount(PoolObj *obj) {
    int count;
    GlobalPoolApiEnter();
    count = GlobalPoolGetObjAdxCountInner(obj);
    GlobalPoolApiLeave();
    return count;
}
