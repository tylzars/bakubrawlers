#ifndef CRI_ADX_POOL_H
#define CRI_ADX_POOL_H

#include "cri_adx_vobj.h"

int GlobalPoolGetObjAdxCountInner(PoolObj *obj);
void GlobalPoolDisableDuck(void);
void GlobalPoolDisableDuckInner(void);
void PoolLockEnter(void);
void PoolLockLeave(void);
void GlobalPoolApiEnter(void);
void GlobalPoolApiLeave(void);
int PoolAddRef(Pool *pool, const void *version);
void PoolReleaseRef(Pool *pool);
PoolObj *PoolAllocObj(Pool *pool, PoolCfg *cfg, char *buf, int size);
void PoolDeallocObj(Pool *pool, PoolObj *obj);
int PoolComputeWorkSize(Pool *unused, PoolCfg *cfg);
void PoolAdvance(Pool *pool);
void PoolAdvanceObj(Pool *pool, PoolObj *obj);
CriDuck *PoolGetDuck(Pool *pool);
void PoolClear(Pool *pool);
int PoolHasRef(Pool *pool);
int PoolExecServer(Pool *pool);
void SendErrWrapper(const char *msg);
PoolObj *PoolObjCreate(char *buf, unsigned size);
void PoolObjDestroy(PoolObj *obj);

#endif
