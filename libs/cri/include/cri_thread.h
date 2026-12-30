#ifndef CRI_THREAD_H
#define CRI_THREAD_H

#include "cri_state.h"
typedef struct CriCfg {
    int mVBlankPriority, mFsPriority, mIdlePriority;    /* 0x00, 0x04, 0x08 */
    void *mVBlankStack;                 /* 0x0c */
    void *mFsStack;                 /* 0x10 */
    void *mIdleStack;                 /* 0x14 */
    int mVBlankStackSize, mFsStackSize, mIdleStackSize;    /* 0x18, 0x1c, 0x20 */
} CriCfg;

void CriSetupFs(void);
void CriThreadWaitVBlank(void);
void CriThreadExecMain(void);
void CriThreadLockEnter(void);
void CriThreadLockLeave(void);
void CriThreadSetTextCallback(void *func, void *arg);
int CriSetupThreads(unsigned mode, CriCfg *cfg);
int CriThreadIsStarted(void);
int CriStopThreads(void);
int CriThreadGetRefCount(void);

#endif
