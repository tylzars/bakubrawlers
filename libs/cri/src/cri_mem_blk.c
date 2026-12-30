#include "cri_mem_blk.h"
#include "cri_adx_obj.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_pool.h"
#include "cri_adx_vol.h"
char gCriMemBlkNullWorkMsg[] = "E2003052800 ACSSBADX_Create : Work pointor is NULL.";
char gCriMemBlkSmallWorkMsg[] = "E2003091200 ACSSBADX_Create : Work size is too small.";
char gCriMemBlkCreateHndlMsg[] = "E2003052802 ACSSBADX_CreateHndl : Failed to create handle.";

/* CRI audio: CriMemBlk, a 0xc-byte object with a vtable around one Adx object (its other functions are in
   cri_adx_vol.c) */

/* vtable gCriMemBlkVt: CriMemBlkAllocAdx, CriMemBlkDeallocAdx, CriMemBlkRequestStartFile,
   CriMemBlkRequestStartFileRange here, then CriMemBlkStartAfs.. CriMemBlkGetAdx (cri_adx_vol.c) */

extern char gCriMemBlkNullWorkMsg[], gCriMemBlkSmallWorkMsg[], gCriMemBlkCreateHndlMsg[];

CriMemBlk *CriMemBlkCreate(void *work, unsigned size) {
    CriMemBlk *blk = work;
    if (blk == 0) {
        SendErrWrapper(gCriMemBlkNullWorkMsg);
        return 0;
    }
    if (size < 0xc) {
        SendErrWrapper(gCriMemBlkSmallWorkMsg);
        return 0;
    }
    CriMemBlkReset(blk);
    return blk;
}

void CriMemBlkDestroy(CriMemBlk *blk) {
    if (blk == 0) {
        return;
    }
    CriMemBlkReset(blk);
}

int CriMemBlkAllocAdx(CriMemBlk *blk, CriMemSrc *cfg, void *work, int size) {
    if (cfg->mForceMono != 0) {
        blk->adx = AdxAllocNch1(work, size - 0xc);
    } else {
        blk->adx = AdxAlloc(cfg->mNch, work, size - 0xc);
    }
    if (blk->adx == 0) {
        SendErrWrapper(gCriMemBlkCreateHndlMsg);
        return 0;
    }
    blk->mNch = cfg->mNch;
    return 1;
}

void CriMemBlkDeallocAdx(CriMemBlk *blk) {
    if (blk->adx == 0) {
        return;
    }
    AdxDealloc(blk->adx);
    blk->adx = 0;
}

void CriMemBlkRequestStartFile(CriMemBlk *blk, const char *name) {
    AdxRequestStartFile(blk->adx, name);
}

void CriMemBlkRequestStartFileRange(CriMemBlk *blk, const char *name, int offset, int length) {
    AdxRequestStartFileRange(blk->adx, name, offset, length);
}
