#ifndef CRI_ADX_API_H
#define CRI_ADX_API_H

#include "cri_adx_vobj.h"

void CriSetRunMode(int mode);
int CriExecMain(void);
int CriExecVBlank(void);
int GlobalPoolAddRef(void);
void GlobalPoolReleaseRef(void);
PoolObj *GlobalPoolAllocObj(PoolCfg *cfg, char *buf, int size);
void GlobalPoolDeallocObj(PoolObj *obj);
int GlobalPoolComputeWorkSize(PoolCfg *cfg);
void GlobalPoolStartObj(PoolObj *obj, const char *fileName);
void GlobalPoolStopObj(PoolObj *obj);
void GlobalPoolPauseObj(PoolObj *obj, int paused);
int GlobalPoolGetObjState(PoolObj *obj);
void GlobalPoolSetObjVolume(PoolObj *obj, int volume);
void GlobalPoolSetObjFadeOutFrames(PoolObj *obj, int frames);
void GlobalPoolSetObjFadeInFrames(PoolObj *obj, int frames);
void GlobalPoolSetObjVolumeFrames(PoolObj *obj, int frames);
void GlobalPoolSetObjFadeDelay(PoolObj *obj, int delay);
void GlobalPoolSetObjFadeHoldFrames(PoolObj *obj, int frames);
void GlobalPoolAttachObjAhx(PoolObj *obj);
void GlobalPoolDetachObjAhx(PoolObj *obj);
void *GlobalPoolGetObjAdx(PoolObj *obj, int index);
int GlobalPoolGetObjAdxCount(PoolObj *obj);

#endif
