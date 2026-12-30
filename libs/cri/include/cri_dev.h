#ifndef CRI_DEV_H
#define CRI_DEV_H

#include "cri_state.h"
typedef struct CriDev {
    int (*f0)();        /* 0x00 */
    int pad4;
    int (*f8)();        /* 0x08 */
    int padc;
    int (*f10)();       /* 0x10 */
    int (*f14)();       /* 0x14 */
    int (*f18)(void *, int, int);       /* 0x18 */
    int (*f1c)();       /* 0x1c */
    int (*f20)(void *, int, int);       /* 0x20 */
    int pad24, pad28;
    int (*f2c)();       /* 0x2c */
    int pad30[12];
    int (*f60)();       /* 0x60 */
} CriDev;

/* open handle: 8-byte slot */
typedef struct CriDevHandle {
    CriDev *dev;
    void *obj;
} CriDevHandle;

void CriDevSetDefaultName(char *path);
CriDevHandle *CriDevAllocHandle(char *path, int arg1, int arg2);
void CriDevDeallocHandle(CriDevHandle *h);
int CriDevGetPos(CriDevHandle *h);
int CriDevSetPos(CriDevHandle *h, int a, int b);
int CriDevRead(CriDevHandle *h, int a, void *b);
void CriDevAdvanceAll(void);
int CriDevGetState(CriDevHandle *h);
int CriDevGetSizeByPath(char *path);
int CriDevGetSize(CriDevHandle *h);
void CriDevSetCallback(int a, int b);
int func_020470e0(CriDevHandle *h);
void func_0204712c(int a, int b);

#endif
