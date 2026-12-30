#ifndef CRI_ADX_API_H
#define CRI_ADX_API_H

#include "cri_adx_vobj.h"

void func_0204e844(int v);
int func_0204e854(void);
int func_0204e8ac(void);
int GlobalPoolAddRef(void);
void GlobalPoolReleaseRef(void);
PoolObj *GlobalPoolAllocObj(PoolCfg *a, char *b, int c);
void GlobalPoolDeallocObj(PoolObj *a);
int GlobalPoolComputeWorkSize(PoolCfg *a);
void func_0204ea6c(PoolObj *a, const char *b);
void func_0204ea9c(PoolObj *a);
void func_0204eac4(PoolObj *a, int b);
int func_0204eaf4(PoolObj *a);
void func_0204eb24(PoolObj *a, int b);
void func_0204eb54(PoolObj *a, int b);
void func_0204eb84(PoolObj *a, int b);
void func_0204ebb4(PoolObj *a, int b);
void func_0204ebe4(PoolObj *a, int b);
void func_0204ec14(PoolObj *a, int b);
void func_0204ec44(PoolObj *a);
void func_0204ec6c(PoolObj *a);
void *func_0204ec94(PoolObj *a, int b);
int func_0204eccc(PoolObj *a);

#endif
