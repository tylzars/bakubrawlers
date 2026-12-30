#include "cri_mem_blk.h"
#include "cri_adx_obj.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_pool.h"
#include "cri_adx_vol.h"
char data_020b0078[] = "E2003052800 ACSSBADX_Create : Work pointor is NULL.";
char data_020b00ac[] = "E2003091200 ACSSBADX_Create : Work size is too small.";
char data_020b00e4[] = "E2003052802 ACSSBADX_CreateHndl : Failed to create handle.";

/* CRI audio: CriMemBlk, a 0xc-byte object with a vtable around one Adx object (its other functions are in
   cri_adx_vol.c) */

/* vtable gCriMemBlkVt: CriMemBlkAllocAdx, CriMemBlkDeallocAdx, CriMemBlkRequestStartFile,
   CriMemBlkRequestStartFileRange here, then CriMemBlkStartAfs.. CriMemBlkGetAdx (cri_adx_vol.c) */

extern char data_020b0078[], data_020b00ac[], data_020b00e4[];

CriMemBlk *CriMemBlkCreate(void *work, unsigned size) {
    CriMemBlk *m = work;
    if (m == 0) {
        SendErrWrapper(data_020b0078);
        return 0;
    }
    if (size < 0xc) {
        SendErrWrapper(data_020b00ac);
        return 0;
    }
    CriMemBlkReset(m);
    return m;
}

void func_02050ea8(CriMemBlk *m) {
    if (m == 0) {
        return;
    }
    CriMemBlkReset(m);
}

int CriMemBlkAllocAdx(CriMemBlk *m, CriMemSrc *s, void *work, int size) {
    if (s->c != 0) {
        m->adx = AdxAllocNch1(work, size - 0xc);
    } else {
        m->adx = AdxAlloc(s->a, work, size - 0xc);
    }
    if (m->adx == 0) {
        SendErrWrapper(data_020b00e4);
        return 0;
    }
    m->src = s->a;
    return 1;
}

void CriMemBlkDeallocAdx(CriMemBlk *m) {
    if (m->adx == 0) {
        return;
    }
    AdxDealloc(m->adx);
    m->adx = 0;
}

void CriMemBlkRequestStartFile(CriMemBlk *m, const char *name) {
    AdxRequestStartFile(m->adx, name);
}

void CriMemBlkRequestStartFileRange(CriMemBlk *m, const char *name, int off, int len) {
    AdxRequestStartFileRange(m->adx, name, off, len);
}
