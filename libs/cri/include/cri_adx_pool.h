#ifndef CRI_ADX_POOL_H
#define CRI_ADX_POOL_H

#include "cri_adx_vobj.h"

int func_0204ecf0(PoolObj *a);
void func_0204ecfc(void);
void func_0204ed10(void);
void func_0204ed2c(void);
void func_0204ed38(void);
void func_0204ed44(void);
void func_0204ed48(void);
int PoolAddRef(Pool *p, const void *ver);
void PoolReleaseRef(Pool *p);
PoolObj *PoolAllocObj(Pool *p, PoolCfg *cfg, char *buf, int size);
void PoolDeallocObj(Pool *p, PoolObj *o);
int PoolComputeWorkSize(Pool *unused, PoolCfg *c);
void PoolAdvance(Pool *p);
void PoolAdvanceObj(Pool *p, PoolObj *o);
CriDuck *func_0204f2e4(Pool *p);
void PoolClear(Pool *p);
int PoolHasRef(Pool *p);
int func_0204f338(Pool *p);
void SendErrWrapper(const char *s);
PoolObj *PoolObjCreate(char *buf, unsigned size);
void func_0204f3b4(PoolObj *o);

#endif
