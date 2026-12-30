#ifndef CRI_DEV_H
#define CRI_DEV_H

#include "cri_state.h"
typedef struct CriDev {
    int (*mAdvance)();        /* 0x00 */
    int mSetCallback;
    int (*mGetSizeByPath)();        /* 0x08 */
    int padc;
    int (*mOpen)();       /* 0x10 */
    int (*mClose)();       /* 0x14 */
    int (*mSetPos)(void *, int, int);       /* 0x18 */
    int (*mGetPos)();       /* 0x1c */
    int (*mRead)(void *, int, void *);    /* 0x20 */
    int pad24, pad28;
    int (*mGetState)();       /* 0x2c */
    int pad30[12];
    int (*mControl)();       /* 0x60 */
} CriDev;

/* open handle: 8-byte slot */
typedef struct CriDevHandle {
    CriDev *dev;
    void *obj;
} CriDevHandle;

void CriDevSetDefaultName(char *path);
CriDevHandle *CriDevAllocHandle(char *path, int openArg, int readWrite);
void CriDevDeallocHandle(CriDevHandle *devHandle);
int CriDevGetPos(CriDevHandle *devHandle);
int CriDevSetPos(CriDevHandle *devHandle, int offset, int whence);
int CriDevRead(CriDevHandle *devHandle, int sectorCount, void *buf);
void CriDevAdvanceAll(void);
int CriDevGetState(CriDevHandle *devHandle);
int CriDevGetSizeByPath(char *path);
int CriDevGetSize(CriDevHandle *devHandle);
void CriDevSetCallback(int callback, int arg);
int CriDevIsAvailableRetry(CriDevHandle *devHandle);
void CriDevErrCallback(int arg, int msg);

#endif
